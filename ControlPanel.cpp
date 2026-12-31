#include "ControlPanel.h"
#include <QCheckBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>

ControlPanel::ControlPanel(int defaultFps, QWidget* parent) : QWidget(parent) {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    QGroupBox* group = new QGroupBox("Playback Controls");
    QVBoxLayout* groupLayout = new QVBoxLayout(group);
    groupLayout->setSpacing(8);

    // 第一行：帧率与播放按钮
    QHBoxLayout* row1 = new QHBoxLayout();
    row1->addWidget(new QLabel("Rate:"));

    m_spinFPS = new QSpinBox();
    m_spinFPS->setRange(1, 60);
    m_spinFPS->setValue(defaultFps);
    m_spinFPS->setSuffix(" FPS");
    m_spinFPS->setFixedWidth(86);
    row1->addWidget(m_spinFPS);

    m_btnStart = new QPushButton("Start");
    m_btnStart->setObjectName("primaryBtn");
    m_btnStop = new QPushButton("Pause");
    m_btnStop->setEnabled(false);
    m_btnRestart = new QPushButton("Restart");
    m_btnOpenDir = new QPushButton("Open JSON...");

    row1->addSpacing(8);
    row1->addWidget(m_btnStart);
    row1->addWidget(m_btnStop);
    row1->addWidget(m_btnRestart);
    row1->addSpacing(8);
    row1->addWidget(m_btnOpenDir);

    m_chkGhost = new QCheckBox("Gap Smoothing");
    m_chkGhost->setToolTip("Enable short-horizon dt-scaled inertia smoothing when frames drop a vehicle.");
    row1->addSpacing(8);
    row1->addWidget(m_chkGhost);
    row1->addStretch();

    // 第二行：时间轴进度条
    QHBoxLayout* row2 = new QHBoxLayout();
    row2->addWidget(new QLabel("Timeline:"));

    m_sliderFrame = new QSlider(Qt::Horizontal);
    m_sliderFrame->setRange(0, 0);
    m_sliderFrame->setEnabled(false);
    row2->addWidget(m_sliderFrame, 1);

    m_lblFrame = new QLabel("0 / 0");
    m_lblFrame->setMinimumWidth(85);
    m_lblFrame->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    row2->addWidget(m_lblFrame);

    groupLayout->addLayout(row1);
    groupLayout->addLayout(row2);
    mainLayout->addWidget(group);

    connect(m_btnStart, &QPushButton::clicked, this, &ControlPanel::startRequested);
    connect(m_btnStop, &QPushButton::clicked, this, &ControlPanel::stopRequested);
    connect(m_btnRestart, &QPushButton::clicked, this, &ControlPanel::restartRequested);
    connect(m_btnOpenDir, &QPushButton::clicked, this, &ControlPanel::openDataDirRequested);
    connect(m_spinFPS, &QSpinBox::valueChanged, this, &ControlPanel::fpsChanged);
    connect(m_chkGhost, &QCheckBox::toggled, this, &ControlPanel::ghostPredictionToggled);
    connect(m_sliderFrame, &QSlider::valueChanged, this, &ControlPanel::frameSeekRequested);
}

void ControlPanel::setFrameRange(int totalFrames) {
    m_totalFrames = std::max(0, totalFrames);
    QSignalBlocker blocker(m_sliderFrame);
    m_sliderFrame->setRange(0, std::max(0, m_totalFrames - 1));
    m_sliderFrame->setValue(0);
    m_sliderFrame->setEnabled(m_totalFrames > 1);
    m_lblFrame->setText(m_totalFrames > 0 ? QString("1 / %1").arg(m_totalFrames) : "0 / 0");
}

void ControlPanel::setCurrentFrame(int frameIndex) {
    if (m_totalFrames <= 0) {
        m_lblFrame->setText("0 / 0");
        return;
    }
    int clamped = std::clamp(frameIndex, 0, m_totalFrames - 1);
    QSignalBlocker blocker(m_sliderFrame);
    m_sliderFrame->setValue(clamped);
    m_lblFrame->setText(QString("%1 / %2").arg(clamped + 1).arg(m_totalFrames));
}

void ControlPanel::setRunningState(bool running) {
    m_btnStart->setEnabled(!running);
    m_btnStop->setEnabled(running);
}

void ControlPanel::setGhostPredictionChecked(bool enabled) {
    QSignalBlocker blocker(m_chkGhost);
    m_chkGhost->setChecked(enabled);
}