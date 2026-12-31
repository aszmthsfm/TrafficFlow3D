#pragma once
#include <QString>
#include <QVector>
#include <QPointF>
#include <QColor>

struct Lane {
    QString id;
    float width = 3.0f;
    QVector<QPointF> shape;
};

struct Edge {
    QString id;
    QString fromJunc;
    QString toJunc;
    QString function;
    QVector<Lane> lanes;
};

struct Junction {
    QString id;
    QVector<QPointF> shape;
};

struct Vehicle {
    QString id;
    float x = 0.0f;
    float y = 0.0f;
    float angle = 0.0f;
    float length = 4.5f;
    float width = 1.8f;
    QColor color;

    QString currentEdgeId;
    int currentLaneIndex = 0;
    int currentShapeIndex = 0;
    float speed = 0.0f;
    int stuckFrames = 0;
    int missingFrames = 0;
};

struct TrafficStats {
    int vehicleCount = 0;
    int stoppedCount = 0;
    float avgSpeed = 0.0f;
    float maxSpeed = 0.0f;
    int currentFrame = 0;
    int totalFrames = 0;
};