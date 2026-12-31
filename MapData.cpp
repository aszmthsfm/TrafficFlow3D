#include "MapData.h"
#include <QDebug>
#include <QMap>
#include <algorithm>
#include <cmath>

MapData::MapData() {
    m_bounds = QRectF(0, 0, 100, 100);
}

void MapData::clear() {
    m_edges.clear();
    m_junctions.clear();
    m_vehicles.clear();
    m_selectedVehicleId.clear();
    m_bounds = QRectF(0, 0, 100, 100);
}

QPointF MapData::getJunctionPosition(const QString& id) const {
    for (const auto& junc : m_junctions) {
        if (junc.id == id) {
            if (junc.shape.isEmpty()) return QPointF(0, 0);
            double sX = 0.0, sY = 0.0;
            for (const auto& pt : junc.shape) {
                sX += pt.x();
                sY += pt.y();
            }
            return QPointF(sX / junc.shape.size(), sY / junc.shape.size());
        }
    }
    return QPointF(0, 0);
}

bool MapData::initPlayback(const QString& directoryPath) {
    bool success = m_simLoader.init(directoryPath);
    m_currentFrameIndex = 0;
    m_vehicles.clear();
    m_selectedVehicleId.clear();

    if (success && m_simLoader.frameCount() > 0) {
        seekFrame(0);
    }
    else {
        qDebug() << "MapData: Failed to init playback from" << directoryPath;
    }
    return success;
}

void MapData::seekFrame(int frameIndex) {
    int count = m_simLoader.frameCount();
    if (count == 0) {
        m_vehicles.clear();
        m_currentFrameIndex = 0;
        return;
    }

    m_currentFrameIndex = std::clamp(frameIndex, 0, count - 1);
    m_vehicles = m_simLoader.loadFrame(m_currentFrameIndex);
}

void MapData::reset() {
    m_selectedVehicleId.clear();
    if (m_simLoader.frameCount() > 0) {
        seekFrame(0);
    }
    else {
        m_currentFrameIndex = 0;
        m_vehicles.clear();
    }
}

void MapData::updateSimulationStep() {
    int count = m_simLoader.frameCount();
    if (count == 0) return;

    int nextIndex = (m_currentFrameIndex + 1) % count;
    QVector<Vehicle> rawVehicles = m_simLoader.loadFrame(nextIndex);

    // 循环回到首帧，或未开启惯性平滑时，直接加载真实帧数据
    if (nextIndex == 0 || !m_config.sim.enableGhostPrediction) {
        m_vehicles = rawVehicles;
        m_currentFrameIndex = nextIndex;
        return;
    }

    QMap<QString, Vehicle> currentFrameMap;
    for (const auto& v : rawVehicles) {
        currentFrameMap.insert(v.id, v);
    }

    QVector<Vehicle> nextVehicles;
    const float dt = std::max(0.01f, m_config.sim.frameIntervalSec);
    const int maxGhost = std::max(1, m_config.sim.maxGhostFrames);

    for (const auto& oldVeh : m_vehicles) {
        if (currentFrameMap.contains(oldVeh.id)) {
            nextVehicles.append(currentFrameMap.take(oldVeh.id));
        }
        else {
            float distLeft = std::abs(oldVeh.x - static_cast<float>(m_bounds.left()));
            float distRight = std::abs(oldVeh.x - static_cast<float>(m_bounds.right()));
            float distTop = std::abs(oldVeh.y - static_cast<float>(m_bounds.top()));
            float distBottom = std::abs(oldVeh.y - static_cast<float>(m_bounds.bottom()));
            float minEdgeDist = std::min({ distLeft, distRight, distTop, distBottom });

            if (minEdgeDist >= 10.0f && oldVeh.missingFrames < maxGhost) {
                Vehicle ghostVeh = oldVeh;
                ghostVeh.missingFrames++;
                float rad = ghostVeh.angle * 3.14159265f / 180.0f;
                // 按物理时间步长 dt 积分位移，避免直接叠加 m/s 导致穿模
                ghostVeh.x += ghostVeh.speed * dt * std::sin(rad);
                ghostVeh.y += ghostVeh.speed * dt * std::cos(rad);
                nextVehicles.append(ghostVeh);
            }
        }
    }

    for (auto it = currentFrameMap.begin(); it != currentFrameMap.end(); ++it) {
        nextVehicles.append(it.value());
    }

    m_vehicles = nextVehicles;
    m_currentFrameIndex = nextIndex;
}

const Vehicle* MapData::getVehicle(const QString& id) const {
    if (id.isEmpty()) return nullptr;
    for (const auto& v : m_vehicles) {
        if (v.id == id) return &v;
    }
    return nullptr;
}

TrafficStats MapData::computeStats() const {
    TrafficStats stats;
    stats.vehicleCount = m_vehicles.size();
    stats.currentFrame = m_currentFrameIndex;
    stats.totalFrames = m_simLoader.frameCount();

    if (m_vehicles.isEmpty()) return stats;

    double speedSum = 0.0;
    for (const auto& v : m_vehicles) {
        speedSum += v.speed;
        if (v.speed > stats.maxSpeed) stats.maxSpeed = v.speed;
        if (v.speed < 0.5f) stats.stoppedCount++;
    }
    stats.avgSpeed = static_cast<float>(speedSum / m_vehicles.size());
    return stats;
}