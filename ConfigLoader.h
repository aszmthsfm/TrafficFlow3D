#pragma once
#include "Config.h"
#include <QString>

class ConfigLoader {
public:
    static AppConfig load(const QString& configPath);
    // 按“原路径 -> 可执行目录 -> 上级工程目录”顺序自动定位资源，兼容 VS 调试与独立运行
    static QString resolvePath(const QString& path);
};