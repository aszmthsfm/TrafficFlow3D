#include "QtWidgetsApplication1.h"
#include "ConfigLoader.h"
#include "RoadNetworkLoader.h"
#include "ControlPanel.h"
#include "InfoPanel.h"

#include <QDebug>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QPushButton>
#include <QStatusBar>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>

QtWidgetsApplication1::QtWidgetsApplication1(QWidget* parent)
    : QMainWindow(parent)
{
    initConfig();
    initData();
    initUI();
    applyTheme();
    initConnections();
    refreshAllViews();
}

QtWidgetsApplication1::~QtWidgetsApplication1() = default;

void QtWidgetsApplication1::initConfig() {
    m_config = ConfigLoader::load("config.json");
    resize(m_config.window.width, m_config.window.height);
    setWindowTitle(m_config.window.title);
}

void QtWidgetsApplication1::initData() {
    m_sharedData = std::make_shared<MapData>();
    m_sharedData->setConfig(m_config);

    const QString netPath = ConfigLoader::resolvePath(m_config.map.netFilePath);
    bool loaded = RoadNetworkLoader::load(netPath, m_sharedData);

    const QString simDir = ConfigLoader::resolvePath(m_config.sim.dataDir);
    bool simLoaded = m_sharedData->initPlayback(simDir);

    QRectF bounds = m_sharedData->bounds();
    if (loaded) {
        m_centerPos = bounds.center();
        m_mapHeight = static_cast<float>(bounds.height());
    }
    else {
        m_centerPos = QPointF(0, 0);
    }

    if (loaded && simLoaded) {
        statusBar()->showMessage(QString("Loaded road network (%1 edges) and %2 simulation frames.")
            .arg(m_sharedData->edges().size())
            .arg(m_sharedData->totalFrames()));
    }
    else if (loaded) {
        statusBar()->showMessage("Road network loaded. Click 'Open JSON...' to select simulation trajectory directory.");
    }
    else {
        statusBar()->showMessage("Warning: Failed to load road.net.xml. Check config.json paths.");
    }
}

void QtWidgetsApplication1::updateSelectedVehicleInfo() {
    if (!m_sharedData || !m_infoPanel) return;

    const QString selId = m_sharedData->getSelectedVehicleId();
    if (selId.isEmpty()) {
        m_infoPanel->updateVehicleInfo("No vehicle selected.\nClick any vehicle in the main viewport to inspect telemetry.");
        return;
    }

    const Vehicle* veh = m_sharedData->getVehicle(selId);
    if (veh) {
        const QString statusStr = (veh->missingFrames > 0)
            ? QString("Predicted (gap %1 frames)").arg(veh->missingFrames)
            : "Live";

        QString info = QString(
            "Vehicle Telemetry\n"
            "--------------------------\n"
            "ID       : %1\n"
            "Type     : %2\n"
            "Position : (%3, %4) m\n"
            "Speed    : %5 m/s (%6 km/h)\n"
            "Heading  : %7 deg\n"
            "Road ID  : %8\n"
            "Lane Idx : %9\n"
            "Size     : %10 x %11 m\n"
            "Tracking : %12")
            .arg(veh->id)
            .arg(veh->length > 6.0f ? "Heavy / Bus" : "Passenger Car")
            .arg(veh->x, 0, 'f', 2)
            .arg(veh->y, 0, 'f', 2)
            .arg(veh->speed, 0, 'f', 2)
            .arg(veh->speed * 3.6f, 0, 'f', 1)
            .arg(veh->angle, 0, 'f', 1)
            .arg(veh->currentEdgeId.isEmpty() ? "-" : veh->currentEdgeId)
            .arg(veh->currentLaneIndex)
            .arg(veh->length, 0, 'f', 1)
            .arg(veh->width, 0, 'f', 1)
            .arg(statusStr);

        m_infoPanel->updateVehicleInfo(info);
    }
    else {
        m_infoPanel->updateVehicleInfo("Vehicle " + selId + " has exited the monitored area.");
    }
}

void QtWidgetsApplication1::initUI() {
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    QHBoxLayout* mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // 左侧：主仿真视口
    m_leftMap = new MapWidget(this);
    m_leftMap->setStyle(MapWidget::STYLE_REALISTIC);
    m_leftMap->setConfig(m_config);
    m_leftMap->setData(m_sharedData);

    m_btnToggleView = new QPushButton("2D View", m_leftMap);
    m_btnToggleView->setObjectName("overlayBtn");
    m_btnToggleView->setGeometry(16, 16, 92, 32);
    m_btnToggleView->setCheckable(true);
    m_btnToggleView->setChecked(false);
    m_btnToggleView->show();

    connect(m_btnToggleView, &QPushButton::toggled, this, [this](bool checked) {
        m_btnToggleView->setText(checked ? "3D View" : "2D View");
        m_leftMap->set3D(checked);
        });

    m_btnSetView = new QPushButton("Reset View", m_leftMap);
    m_btnSetView->setObjectName("overlayBtn");
    m_btnSetView->setGeometry(116, 16, 96, 32);
    m_btnSetView->show();
    connect(m_btnSetView, &QPushButton::clicked, m_leftMap, &MapWidget::onResetView);

    float mainMapScale = static_cast<float>(height()) / std::max(1.0f, m_mapHeight) * 0.92f;
    m_leftMap->setFocus(static_cast<float>(m_centerPos.x()), static_cast<float>(m_centerPos.y()), mainMapScale);
    mainLayout->addWidget(m_leftMap, 11);

    // 右侧：协同监控面板
    QWidget* rightPanel = new QWidget(this);
    QVBoxLayout* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(10);

    // 1. 全局路网鹰眼图
    m_globalSceneMap = new MapWidget(this);
    m_globalSceneMap->setStyle(MapWidget::STYLE_FLAT);
    m_globalSceneMap->setConfig(m_config);
    m_globalSceneMap->setData(m_sharedData);
    m_globalSceneMap->setRotation(-90.0f);
    float globalScale = 600.0f / std::max(1.0f, m_mapHeight) * 0.9f;
    m_globalSceneMap->setFocus(static_cast<float>(m_centerPos.x()), static_cast<float>(m_centerPos.y()), globalScale);
    rightLayout->addWidget(createGroupedWidget("Global Network Overview (Rotated -90 deg)", m_globalSceneMap), 2);

    // 2. 仿真回放控制面板
    m_ctrlPanel = new ControlPanel(m_config.sim.targetFPS, this);
    m_ctrlPanel->setFrameRange(m_sharedData->totalFrames());
    m_ctrlPanel->setGhostPredictionChecked(m_sharedData->isGhostPredictionEnabled());
    rightLayout->addWidget(m_ctrlPanel, 0);

    // 3. 遥测信息与局部路口特写
    QWidget* dataZone = new QWidget();
    QHBoxLayout* dataLayout = new QHBoxLayout(dataZone);
    dataLayout->setContentsMargins(0, 0, 0, 0);
    dataLayout->setSpacing(10);

    m_infoPanel = new InfoPanel(this);
    dataLayout->addWidget(m_infoPanel, 1);

    QWidget* localZone = new QWidget();
    QVBoxLayout* localLayout = new QVBoxLayout(localZone);
    localLayout->setContentsMargins(0, 0, 0, 0);
    localLayout->setSpacing(8);

    m_localMap = new MapWidget(this);
    m_localMap->setStyle(MapWidget::STYLE_FLAT);
    m_localMap->setConfig(m_config);
    m_localMap->setData(m_sharedData);
    QPointF startPt = m_sharedData->getJunctionPosition("J2");
    if (startPt.isNull()) startPt = m_centerPos;
    m_localMap->setFocus(static_cast<float>(startPt.x()), static_cast<float>(startPt.y()), m_config.map.defaultLocalZoom);
    localLayout->addWidget(createGroupedWidget("Junction Focus View", m_localMap), 1);

    QGroupBox* btnGroup = new QGroupBox("Quick Junction Focus");
    btnGroup->setFixedHeight(64);
    QHBoxLayout* btnLayout = new QHBoxLayout(btnGroup);
    btnLayout->setSpacing(6);

    const QVector<QPair<QString, QString>> junctions = {
        { "J2", "J2" },{ "J11", "J11" },{ "J9", "J9" },{ "J1", "J1" }
    };
    for (const auto& item : junctions) {
        QPushButton* btn = new QPushButton(item.first);
        connect(btn, &QPushButton::clicked, this, [this, id = item.second]() { onJumpToJunction(id); });
        btnLayout->addWidget(btn);
    }

    localLayout->addWidget(btnGroup);
    dataLayout->addWidget(localZone, 1);
    rightLayout->addWidget(dataZone, 3);

    mainLayout->addWidget(rightPanel, 10);
}

void QtWidgetsApplication1::applyTheme() {
    setStyleSheet(R"(
        QMainWindow, QWidget {
            background-color: #161B22;
            color: #E6EDF3;
            font-family: "Segoe UI", "Microsoft YaHei UI", sans-serif;
            font-size: 13px;
        }
        QGroupBox {
            border: 1px solid #30363D;
            border-radius: 6px;
            margin-top: 10px;
            padding-top: 6px;
            font-weight: 600;
            color: #C9D1D9;
            background-color: #1C2128;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 6px;
            color: #8DDBB4;
        }
        QPushButton {
            background-color: #21262D;
            border: 1px solid #30363D;
            border-radius: 4px;
            padding: 5px 12px;
            color: #E6EDF3;
            font-weight: 500;
        }
        QPushButton:hover {
            background-color: #30363D;
            border-color: #8B949E;
        }
        QPushButton:pressed {
            background-color: #161B22;
        }
        QPushButton:disabled {
            color: #6E7681;
            background-color: #161B22;
            border-color: #21262D;
        }
        QPushButton#primaryBtn {
            background-color: #006446;
            border-color: #0A7A58;
            color: #FFFFFF;
        }
        QPushButton#primaryBtn:hover {
            background-color: #0A7A58;
        }
        QPushButton#overlayBtn {
            background-color: rgba(22, 27, 34, 215);
            border: 1px solid #0A7A58;
            border-radius: 5px;
            color: #E6EDF3;
            font-weight: 600;
        }
        QPushButton#overlayBtn:hover {
            background-color: rgba(10, 122, 88, 220);
            color: #FFFFFF;
        }
        QPushButton#overlayBtn:checked {
            background-color: #006446;
            border-color: #3FB984;
            color: #FFFFFF;
        }
        QSpinBox {
            background-color: #0D1117;
            border: 1px solid #30363D;
            border-radius: 4px;
            padding: 3px 6px;
            color: #E6EDF3;
        }
        QSlider::groove:horizontal {
            height: 6px;
            background: #0D1117;
            border-radius: 3px;
        }
        QSlider::sub-page:horizontal {
            background: #006446;
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            width: 14px;
            margin: -4px 0;
            border-radius: 7px;
            background: #3FB984;
        }
        QWidget#statsCard {
            background-color: #0D1117;
            border: 1px solid #30363D;
            border-radius: 5px;
        }
        QLabel#statKey {
            color: #8B949E;
            font-size: 11px;
            background: transparent;
        }
        QLabel#statVal {
            color: #56D39A;
            font-size: 15px;
            font-weight: 700;
            background: transparent;
        }
        QTextEdit {
            background-color: #0D1117;
            border: 1px solid #30363D;
            border-radius: 5px;
            padding: 6px;
            font-family: "Consolas", "Cascadia Code", monospace;
            font-size: 12px;
            color: #D2DCE6;
        }
        QStatusBar {
            background-color: #0D1117;
            color: #8B949E;
            border-top: 1px solid #30363D;
        }
    )");
}

void QtWidgetsApplication1::initConnections() {
    m_simTimer = new QTimer(this);
    m_simTimer->setInterval(1000 / std::max(1, m_config.sim.targetFPS));

    connect(m_simTimer, &QTimer::timeout, this, &QtWidgetsApplication1::onTimerTimeout);
    connect(m_leftMap, &MapWidget::selectionChanged, this, &QtWidgetsApplication1::updateSelectedVehicleInfo);

    connect(m_ctrlPanel, &ControlPanel::startRequested, this, &QtWidgetsApplication1::onStartClicked);
    connect(m_ctrlPanel, &ControlPanel::stopRequested, this, &QtWidgetsApplication1::onStopClicked);
    connect(m_ctrlPanel, &ControlPanel::restartRequested, this, &QtWidgetsApplication1::onRestartClicked);
    connect(m_ctrlPanel, &ControlPanel::openDataDirRequested, this, &QtWidgetsApplication1::onOpenDataDirClicked);
    connect(m_ctrlPanel, &ControlPanel::frameSeekRequested, this, &QtWidgetsApplication1::onFrameSeekRequested);
    connect(m_ctrlPanel, &ControlPanel::ghostPredictionToggled, this, &QtWidgetsApplication1::onGhostPredictionToggled);
    connect(m_ctrlPanel, &ControlPanel::fpsChanged, this, [this](int fps) {
        if (m_simTimer && fps > 0) m_simTimer->setInterval(1000 / fps);
        });
}

void QtWidgetsApplication1::refreshAllViews() {
    if (!m_sharedData) return;

    if (m_ctrlPanel) m_ctrlPanel->setCurrentFrame(m_sharedData->currentFrameIndex());
    if (m_infoPanel) m_infoPanel->updateTrafficStats(m_sharedData->computeStats());
    if (!m_sharedData->getSelectedVehicleId().isEmpty()) {
        updateSelectedVehicleInfo();
    }

    if (m_leftMap) m_leftMap->update();
    if (m_globalSceneMap) m_globalSceneMap->update();
    if (m_localMap) m_localMap->update();
}

void QtWidgetsApplication1::onTimerTimeout() {
    if (m_sharedData) m_sharedData->updateSimulationStep();
    refreshAllViews();
}

void QtWidgetsApplication1::onStartClicked() {
    if (!m_sharedData || m_sharedData->totalFrames() == 0) {
        statusBar()->showMessage("No JSON trajectory frames loaded. Click 'Open JSON...' first.");
        return;
    }
    if (m_simTimer) {
        m_simTimer->start();
        m_ctrlPanel->setRunningState(true);
    }
}

void QtWidgetsApplication1::onStopClicked() {
    if (m_simTimer) {
        m_simTimer->stop();
        m_ctrlPanel->setRunningState(false);
    }
}

void QtWidgetsApplication1::onRestartClicked() {
    if (m_sharedData) m_sharedData->reset();
    updateSelectedVehicleInfo();
    refreshAllViews();
}

void QtWidgetsApplication1::onOpenDataDirClicked() {
    onStopClicked();
    const QString dir = QFileDialog::getExistingDirectory(this, "Select Simulation JSON Directory");
    if (dir.isEmpty()) return;

    if (m_sharedData->initPlayback(dir)) {
        m_ctrlPanel->setFrameRange(m_sharedData->totalFrames());
        statusBar()->showMessage(QString("Loaded %1 frames from %2").arg(m_sharedData->totalFrames()).arg(dir));
    }
    else {
        m_ctrlPanel->setFrameRange(0);
        statusBar()->showMessage("No valid *.json frames found in: " + dir);
    }
    updateSelectedVehicleInfo();
    refreshAllViews();
}

void QtWidgetsApplication1::onFrameSeekRequested(int frameIndex) {
    if (m_sharedData) m_sharedData->seekFrame(frameIndex);
    refreshAllViews();
}

void QtWidgetsApplication1::onGhostPredictionToggled(bool enabled) {
    if (m_sharedData) m_sharedData->setGhostPredictionEnabled(enabled);
}

void QtWidgetsApplication1::onJumpToJunction(const QString& juncId) {
    if (!m_localMap || !m_sharedData) return;
    QPointF pt = m_sharedData->getJunctionPosition(juncId);
    if (pt.isNull()) pt = m_centerPos;
    m_localMap->setFocus(static_cast<float>(pt.x()), static_cast<float>(pt.y()), m_config.map.defaultLocalZoom);
}

QWidget* QtWidgetsApplication1::createGroupedWidget(const QString& title, QWidget* contentWidget) {
    QGroupBox* groupBox = new QGroupBox(title);
    QVBoxLayout* layout = new QVBoxLayout(groupBox);
    layout->setContentsMargins(4, 8, 4, 4);
    layout->addWidget(contentWidget);
    return groupBox;
}