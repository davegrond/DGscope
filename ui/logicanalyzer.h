#pragma once
#include "core/logiccapture.h"

#include "instrumentwindow.h"

class LogicAnalyzer final : public InstrumentWindow {
public:
    explicit LogicAnalyzer(QWidget *parent = nullptr);

    logic::Capture preview() const { return m_preview; }
    logic::Capture capture() const { return m_capture; }
private:
    logic::Capture m_capture, m_preview;
};
