#pragma once
#include "core/measure.h"
#include "core/logiccapture.h"
#include <QDialog>
#include <functional>

class IcBrowser final : public QDialog {
public:
    explicit IcBrowser(QWidget *parent);
    std::function<logic::Capture()> digital, preview;
    std::function<meas::Result(int)> scope;
    std::function<QString()> meter;
    std::function<QString()> source;
    std::function<void()> analyzer;
    std::function<void()> generator;
};
