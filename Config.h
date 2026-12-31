#pragma once
#include <QString>
#include <QColor>
#include <QVector>

struct WindowConfig {
    int width = 1600;
    int height = 900;
    QString title = "TrafficFlow 3D - Qt6 & OpenGL Traffic Simulation Visualizer";
};

struct SimulationConfig {
    int targetFPS = 5;
    QString dataDir = "Json";
    float frameIntervalSec = 0.2f;       // 单帧物理时间步长 (秒)，需与数据采样周期一致
    bool enableGhostPrediction = false;  // 默认关闭惯性外推，可在界面实时开关
    int maxGhostFrames = 5;              // 最大容忍缺帧数
};

struct MapConfig {
    QString netFilePath = "road.net.xml";
    QString asphaltTexturePath = "assets/asphalt.jpg";
    QString carModelPath = "assets/car.obj";
    QString busModelPath = "assets/bus.obj";

    QColor backgroundColor = QColor(232, 241, 236);
    QColor junctionColor = QColor(128, 128, 128);
    QColor internalLaneColor = QColor(153, 204, 153);
    QColor roadColor = QColor(96, 112, 106);

    float internalLineWidth = 1.0f;
    float roadLineWidth = 2.5f;
    float defaultLocalZoom = 5.0f;
};

struct AppConfig {
    WindowConfig window;
    SimulationConfig sim;
    MapConfig map;
};