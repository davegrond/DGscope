#pragma once
#include "core/measure.h"
#include "core/logiccapture.h"
#include "instrumentwindow.h"
#include <functional>

class IcBrowser final : public InstrumentWindow {
public:
    explicit IcBrowser(QWidget *parent);
    std::function<logic::Capture()> digital, preview;
    std::function<meas::Result(int)> scope;
    // Empty means ready. Presets can switch AC to DC but never start acquisition.
    std::function<QString(int,bool)> scopeGuard;
    std::function<void(int,double)> scopePreset;
    std::function<QString()> meter;
    std::function<QString()> source;
    std::function<void()> analyzer;
    std::function<void()> generator;
};
