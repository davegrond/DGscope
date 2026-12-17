#pragma once
#include "core/logiccapture.h"

#include <QDialog>

class QPushButton;

class LogicAnalyzer final : public QDialog {
public:
    explicit LogicAnalyzer(QWidget *parent = nullptr);

    logic::Capture preview() const { return m_preview; }
    logic::Capture capture() const { return m_capture; }
protected:
    void paintEvent(QPaintEvent *event) override;
    void changeEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    logic::Capture m_capture, m_preview;
    Qt::Edges resizeEdges(QPoint pos) const;
    void updateWindowButtons();
    QPushButton *m_maximize = nullptr;
};
