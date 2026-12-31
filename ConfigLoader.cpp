#include "ConfigLoader.h"
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>

static QColor hexToColor(const QString& hex, const QColor& fallback) {
    if (QColor::isValidColorName(hex)) {
        return QColor(hex);
    }
    return fallback;
}

QString ConfigLoader::resolvePath(const QString& path) {
    if (path.isEmpty()) return path;

    QFileInfo directInfo(path);
    if (directInfo.exists()) {
        return directInfo.absoluteFilePath();
    }

    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList searchBases = {
        appDir,
        QDir(appDir).filePath(".."),
        QDir(appDir).filePath("../.."),
        QDir::currentPath()
    };

    for (const QString& base : searchBases) {
        QString candidate = QDir(base).filePath(path);
        if (QFileInfo::exists(candidate)) {
            return QFileInfo(candidate).absoluteFilePath();
        }
    }

    // 兼容旧版直接放在根目录的资源（如 asphalt.jpg / car.obj / bus.obj）
    const QString fileNameOnly = QFileInfo(path).fileName();
    if (fileNameOnly != path) {
        for (const QString& base : searchBases) {
            QString candidate = QDir(base).filePath(fileNameOnly);
            if (QFileInfo::exists(candidate)) {
                return QFileInfo(candidate).absoluteFilePath();
            }
        }
    }

    return path;
}

AppConfig ConfigLoader::load(const QString& configPath) {
    AppConfig config;
    const QString resolvedPath = resolvePath(configPath);

    QFile file(resolvedPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "ConfigLoader: Could not open" << resolvedPath << "- Using defaults.";
        return config;
    }

    const QByteArray raw = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(raw);
    if (doc.isNull() || !doc.isObject()) {
        qDebug() << "ConfigLoader: Invalid JSON format in" << resolvedPath;
        return config;
    }

    QJsonObject root = doc.object();

    if (root.contains("window") && root["window"].isObject()) {
        QJsonObject winObj = root["window"].toObject();
        config.window.width = winObj["width"].toInt(config.window.width);
        config.window.height = winObj["height"].toInt(config.window.height);
        config.window.title = winObj["title"].toString(config.window.title);
    }

    if (root.contains("simulation") && root["simulation"].isObject()) {
        QJsonObject simObj = root["simulation"].toObject();
        config.sim.targetFPS = simObj["targetFPS"].toInt(config.sim.targetFPS);
        config.sim.dataDir = simObj["dataDir"].toString(config.sim.dataDir);
        config.sim.frameIntervalSec = static_cast<float>(simObj["frameIntervalSec"].toDouble(config.sim.frameIntervalSec));
        config.sim.enableGhostPrediction = simObj["enableGhostPrediction"].toBool(config.sim.enableGhostPrediction);
        config.sim.maxGhostFrames = simObj["maxGhostFrames"].toInt(config.sim.maxGhostFrames);
    }

    if (root.contains("map") && root["map"].isObject()) {
        QJsonObject mapObj = root["map"].toObject();
        config.map.netFilePath = mapObj["netFilePath"].toString(config.map.netFilePath);
        config.map.asphaltTexturePath = mapObj["asphaltTexturePath"].toString(config.map.asphaltTexturePath);
        config.map.carModelPath = mapObj["carModelPath"].toString(config.map.carModelPath);
        config.map.busModelPath = mapObj["busModelPath"].toString(config.map.busModelPath);

        config.map.backgroundColor = hexToColor(mapObj["backgroundColor"].toString(), config.map.backgroundColor);
        config.map.junctionColor = hexToColor(mapObj["junctionColor"].toString(), config.map.junctionColor);
        config.map.internalLaneColor = hexToColor(mapObj["internalLaneColor"].toString(), config.map.internalLaneColor);
        config.map.roadColor = hexToColor(mapObj["roadColor"].toString(), config.map.roadColor);

        config.map.internalLineWidth = static_cast<float>(mapObj["internalLineWidth"].toDouble(config.map.internalLineWidth));
        config.map.roadLineWidth = static_cast<float>(mapObj["roadLineWidth"].toDouble(config.map.roadLineWidth));
        config.map.defaultLocalZoom = static_cast<float>(mapObj["defaultLocalZoom"].toDouble(config.map.defaultLocalZoom));
    }

    qDebug() << "ConfigLoader: Loaded from" << resolvedPath;
    return config;
}