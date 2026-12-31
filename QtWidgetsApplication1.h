#pragma once

#include <QtWidgets/QMainWindow>
#include <memory>
#include "ui_QtWidgetsApplication1.h"
#include "MapData.h"
#include "MapWidget.h"
#include "Config.h"

class QTimer;
class QPushButton;
class ControlPanel;
class InfoPanel;

class QtWidgetsApplication1 : public QMainWindow {
    Q_OBJECT

public:
    explicit QtWidgetsApplication1(QWidget* parent = nullptr);
    ~QtWidgetsApplication1();

private slots:
    void onTimerTimeout();
    void onStartClicked();
    void onStopClicked();
    void onRestartClicked();
    void onOpenDataDirClicked();
    void onFrameSeekRequested(int frameIndex);
    void onGhostPredictionToggled(bool enabled);
    void onJumpToJunction(const QString& juncId);
    void updateSelectedVehicleInfo();

private:
    QWidget* createGroupedWidget(const QString& title, QWidget* contentWidget);
    void initConfig();
    void initData();
    void initUI();
    void initConnections();
    void applyTheme();
    void refreshAllViews();

private:
    Ui::QtWidgetsApplication1Class ui;

    AppConfig m_config;
    std::shared_ptr<MapData> m_sharedData;
    QTimer* m_simTimer = nullptr;

    MapWidget* m_leftMap = nullptr;
    MapWidget* m_globalSceneMap = nullptr;
    MapWidget* m_localMap = nullptr;

    ControlPanel* m_ctrlPanel = nullptr;
    InfoPanel* m_infoPanel = nullptr;

    QPushButton* m_btnToggleView = nullptr;
    QPushButton* m_btnSetView = nullptr;

    float m_mapHeight = 100.0f;
    QPointF m_centerPos;
};