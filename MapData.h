#pragma once
#include <QString>
#include <QVector>
#include <QPointF>
#include <QRectF>
#include "Config.h"
#include "SimulationLoader.h"
#include "Types.h"

class MapData {
public:
    MapData();

    void setConfig(const AppConfig& config) { m_config = config; }

    const QVector<Edge>& edges() const { return m_edges; }
    const QVector<Junction>& junctions() const { return m_junctions; }
    const QVector<Vehicle>& vehicles() const { return m_vehicles; }
    QRectF bounds() const { return m_bounds; }
    QPointF getJunctionPosition(const QString& id) const;

    void clear();
    void addEdge(const Edge& edge) { m_edges.append(edge); }
    void addJunction(const Junction& junc) { m_junctions.append(junc); }
    void setBounds(const QRectF& rect) { m_bounds = rect; }

    void setSelectedVehicleId(const QString& id) { m_selectedVehicleId = id; }
    QString getSelectedVehicleId() const { return m_selectedVehicleId; }
    const Vehicle* getVehicle(const QString& id) const;

    bool initPlayback(const QString& directoryPath);
    void updateSimulationStep();
    void seekFrame(int frameIndex);
    void reset();

    int currentFrameIndex() const { return m_currentFrameIndex; }
    int totalFrames() const { return m_simLoader.frameCount(); }

    void setGhostPredictionEnabled(bool enabled) { m_config.sim.enableGhostPrediction = enabled; }
    bool isGhostPredictionEnabled() const { return m_config.sim.enableGhostPrediction; }

    TrafficStats computeStats() const;

private:
    QVector<Edge> m_edges;
    QVector<Junction> m_junctions;
    QVector<Vehicle> m_vehicles;
    QRectF m_bounds;
    AppConfig m_config;

    SimulationLoader m_simLoader;
    int m_currentFrameIndex = 0;
    QString m_selectedVehicleId;
};