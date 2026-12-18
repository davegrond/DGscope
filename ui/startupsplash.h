#pragma once

#include <QLabel>
#include <QSplashScreen>

class ScopeBrand final : public QLabel {
public:
    explicit ScopeBrand(QWidget *parent);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QPixmap m_engraving;
    bool m_light = false;
};

class StartupSplash final : public QSplashScreen {
public:
    explicit StartupSplash(bool english);
    static QPixmap artwork(bool english, qreal scale);
    static QPixmap logo(qreal scale);

protected:
    // QSplashScreen normally hides on a click, even during startup.
    void mousePressEvent(QMouseEvent *event) override;
};
