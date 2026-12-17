#pragma once
#include <QDialog>

class QHBoxLayout;
class QVBoxLayout;
class QPushButton;

// Common floating instrument case with native edge resizing.
class InstrumentWindow : public QDialog {
protected:
    InstrumentWindow(QWidget *parent, const QString &name, const QString &prefix,
                     const QString &caption, QSize initial);
    QVBoxLayout *contentLayout;
    QHBoxLayout *titleLayout;

    void paintEvent(QPaintEvent *event) override;
    void changeEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    Qt::Edges resizeEdges(QPoint pos) const;
    void updateWindowButtons();
    QPushButton *m_maximize = nullptr;
};
