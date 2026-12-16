#pragma once

#include <QDialog>

class QPushButton;

class LogicAnalyzer final : public QDialog {
public:
    explicit LogicAnalyzer(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void changeEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    Qt::Edges resizeEdges(QPoint pos) const;
    void updateWindowButtons();
    QPushButton *m_maximize = nullptr;
};
