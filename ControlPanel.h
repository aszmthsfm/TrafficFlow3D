#pragma once
#include <QWidget>

class QPushButton;
class QSpinBox;
class QSlider;
class QLabel;
class QCheckBox;

class ControlPanel : public QWidget {
    Q_OBJECT
public:
    explicit ControlPanel(int defaultFps, QWidget* parent = nullptr);

    void setFrameRange(int totalFrames);
    void setCurrentFrame(int frameIndex);
    void setRunningState(bool running);
    void setGhostPredictionChecked(bool enabled);

signals:
    void startRequested();
    void stopRequested();
    void restartRequested();
    void fpsChanged(int newFps);
    void frameSeekRequested(int frameIndex);
    void openDataDirRequested();
    void ghostPredictionToggled(bool enabled);

private:
    QSpinBox* m_spinFPS = nullptr;
    QPushButton* m_btnStart = nullptr;
    QPushButton* m_btnStop = nullptr;
    QPushButton* m_btnRestart = nullptr;
    QPushButton* m_btnOpenDir = nullptr;
    QCheckBox* m_chkGhost = nullptr;
    QSlider* m_sliderFrame = nullptr;
    QLabel* m_lblFrame = nullptr;
    int m_totalFrames = 0;
};