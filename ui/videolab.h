#pragma once
#include "core/composite.h"
#include <QWidget>
#include <functional>

// The picture and its line inspector stay together in every layout.
class VideoLab final : public QWidget {
public:
    explicit VideoLab(QWidget *picture, QWidget *parent);
    void setFrame(const composite::Picture &frame, const QImage &display);
    void setMode(int index);
    std::function<void(int)> selectMode;
protected:
    void resizeEvent(QResizeEvent *) override;
private:
    void arrange();
    QWidget *panes[4];
    int mode = 0, overview = 0;
};
