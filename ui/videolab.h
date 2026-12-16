#pragma once
#include "core/composite.h"
#include <QObject>

class QWidget;
class QHBoxLayout;
class QDialog;

// Floating monitors share the last capture without resizing the picture.
class VideoLab final : public QObject {
public:
    VideoLab(QHBoxLayout *controls, QWidget *parent);
    void setFrame(const composite::Picture &frame, const QImage &display);
    void closeAll();
    void addTiles(QHBoxLayout *controls, QHBoxLayout *row, QWidget *parent);
private:
    QDialog *windows[3];
    QWidget *plots[3];
    QWidget *tiles[3] = {};
};
