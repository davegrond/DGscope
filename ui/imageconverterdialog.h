#pragma once

#include "instrumentchrome.h"

#include <QImage>

class QListWidget;

class ImageConverterDialog final : public InstrumentDialog {
public:
    explicit ImageConverterDialog(QWidget *parent);

private:
    void chooseImages();
    void showImage(int row);
    void saveImage();
    void saveOnMeter();

    QListWidget *m_images;
    QLabel *m_preview;
    QLabel *m_status;
    QPushButton *m_save;
    QPushButton *m_saveOnMeter;
    QImage m_canvas;
};
