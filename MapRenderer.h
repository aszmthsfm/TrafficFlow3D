#pragma once
#include <QOpenGLFunctions>
#include <QOpenGLTexture>
#include <QColor>
#include <memory>
#include "MapData.h"
#include "Config.h"

class MapRenderer : protected QOpenGLFunctions {
public:
    MapRenderer();
    ~MapRenderer();

    void initialize(const AppConfig& config, bool loadRealisticAssets = true);
    void cleanup();

    void render(const std::shared_ptr<MapData>& data,
        const AppConfig& config,
        bool is3D,
        int style);

private:
    struct ObjModel {
        GLuint listId = 0;
        float sizeX = 1.0f;
        float sizeY = 1.0f;
        float sizeZ = 1.0f;
    };

    void drawRealisticRoads(const std::shared_ptr<MapData>& data, const AppConfig& config);
    void drawFlatRoads(const std::shared_ptr<MapData>& data, const AppConfig& config);
    void drawVehicles(const std::shared_ptr<MapData>& data, bool is3D);

    void drawWideLane(const QVector<QPointF>& shape, float width, QColor color);
    void renderSingleLine(const QVector<QPointF>& shape, float offsetValue);
    void renderGeometricDashedLine(const QVector<QPointF>& shape, float offsetValue, float dashLen, float gapLen);
    void drawStopLine(const std::shared_ptr<MapData>& data, const QVector<QPointF>& shape, float laneWidth, bool isEnd);
    void draw3DVehicle(float length, float width, float height, QColor color);

    ObjModel loadObjModel(const QString& filePath);

private:
    QOpenGLTexture* m_roadTexture = nullptr;
    ObjModel m_carModel;
    ObjModel m_busModel;
};