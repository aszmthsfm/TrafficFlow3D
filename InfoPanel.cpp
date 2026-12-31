#include "InfoPanel.h"
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QTextEdit>
#include <QTime>
#include <QVBoxLayout>

InfoPanel::InfoPanel(QWidget* parent) : QWidget(parent) {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    QGroupBox* group = new QGroupBox("Traffic Telemetry & Monitor");
    QVBoxLayout* layout = new QVBoxLayout(group);
    layout->setSpacing(8);

    // 顶部全局交通态势卡片
    QWidget* statsBox = new QWidget();
    statsBox->setObjectName("statsCard");
    QGridLayout* grid = new QGridLayout(statsBox);
    grid->setContentsMargins(10, 8, 10, 8);
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(4);

    m_lblVehicles = new QLabel("0");
    m_lblAvgSpeed = new QLabel("0.00 m/s");
    m_lblMaxSpeed = new QLabel("0.00 m/s");
    m_lblStopped = new QLabel("0");

    auto makeKey = [](const QString& text) {
        QLabel* l = new QLabel(text);
        l->setObjectName("statKey");
        return l;
        };

    m_lblVehicles->setObjectName("statVal");
    m_lblAvgSpeed->setObjectName("statVal");
    m_lblMaxSpeed->setObjectName("statVal");
    m_lblStopped->setObjectName("statVal");

    grid->addWidget(makeKey("Active Vehicles"), 0, 0);
    grid->addWidget(m_lblVehicles, 1, 0);
    grid->addWidget(makeKey("Stopped (<0.5 m/s)"), 0, 1);
    grid->addWidget(m_lblStopped, 1, 1);
    grid->addWidget(makeKey("Avg Speed"), 2, 0);
    grid->addWidget(m_lblAvgSpeed, 3, 0);
    grid->addWidget(makeKey("Peak Speed"), 2, 1);
    grid->addWidget(m_lblMaxSpeed, 3, 1);

    layout->addWidget(statsBox);

    // 底部选中车辆遥测详情
    m_textEdit = new QTextEdit();
    m_textEdit->setReadOnly(true);
    m_textEdit->setText("System Ready.\nClick any vehicle in the main viewport to inspect telemetry.");
    layout->addWidget(m_textEdit, 1);

    mainLayout->addWidget(group);
}

void InfoPanel::updateTrafficStats(const TrafficStats& stats) {
    m_lblVehicles->setText(QString::number(stats.vehicleCount));
    m_lblStopped->setText(QString::number(stats.stoppedCount));
    m_lblAvgSpeed->setText(QString("%1 m/s").arg(stats.avgSpeed, 0, 'f', 2));
    m_lblMaxSpeed->setText(QString("%1 m/s").arg(stats.maxSpeed, 0, 'f', 2));
}

void InfoPanel::updateVehicleInfo(const QString& info) {
    m_textEdit->setPlainText(info + "\n\nUpdated: " + QTime::currentTime().toString("HH:mm:ss"));
}