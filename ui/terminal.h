#pragma once
#include <QDialog>
struct WaveFrame;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QCheckBox;

class Terminal : public QDialog {
public:
    explicit Terminal(QWidget *parent);
    void display(const WaveFrame &rec, bool simulated);

private:
    QComboBox *source, *baud, *format;
    QLabel *status;
    QPlainTextEdit *output;
    QCheckBox *invert;
};
