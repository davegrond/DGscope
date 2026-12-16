#pragma once
#include "core/composite.h"
#include "core/framepump.h"
#include <QWidget>
#include <functional>

class QComboBox;
class QLabel;
class QPushButton;
class QSlider;
class QTimer;
class VideoCanvas;
class VideoLab;

class VideoPanel final : public QWidget {
public:
    explicit VideoPanel(QWidget *parent);
    std::function<void(bool)> request;
    std::function<bool()> live;
    void receive(const WaveFrame &record);
    void held(const WaveFrame &record) { stopped = record.running ? WaveFrame{} : record; }
    void openProbe(int channel);
    void start();
    bool busy() const { return capturing; }
    QByteArray png() const;
    QString status() const;
    void cancel();
protected:
    void hideEvent(QHideEvent *event) override;
private:
    void consume(const composite::Signal &signal);
    void next();
    void render();
    void finish(const QString &message);
    void full();
    VideoCanvas *canvas;
    VideoLab *lab;
    QComboBox *fault;
    QSlider *strength;
    QLabel *notice, *diagnosis;
    QPushButton *capture, *save;
    QComboBox *source, *format, *quality, *pattern;
    QSlider *line, *light, *contrast, *sat, *noise;
    QTimer *timeout, *resume;
    QImage custom;
    composite::Stack stack;
    WaveFrame stopped;
    int attempts = 0, target = 1, sequence = -1;
    bool capturing = false;
};
