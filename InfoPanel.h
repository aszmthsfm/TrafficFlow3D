#pragma once
#include <QWidget>
#include "Types.h"

class QLabel;
class QTextEdit;

class InfoPanel : public QWidget {
    Q_OBJECT
public:
    explicit InfoPanel(QWidget* parent = nullptr);

public slots:
    void updateTrafficStats(const TrafficStats& stats);
    void updateVehicleInfo(const QString& info);

private:
    QLabel* m_lblVehicles = nullptr;
    QLabel* m_lblAvgSpeed = nullptr;
    QLabel* m_lblMaxSpeed = nullptr;
    QLabel* m_lblStopped = nullptr;
    QTextEdit* m_textEdit = nullptr;
};