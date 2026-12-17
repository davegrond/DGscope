#pragma once

#include "core/logiclevel.h"
#include "core/ripple.h"
#include <QElapsedTimer>

class WaveView;
struct WaveFrame;

// Keep the per-channel verdicts and rate limiting local to one scope view.
class MeasurementOverlays {
public:
    explicit MeasurementOverlays(WaveView &view) : m_view(view) {}

    void updateLogicLevels(const WaveFrame &frame);
    void clearLogicLevels();
    void updateRipple(const WaveFrame &frame, bool force = false);
    void clearRipple();

private:
    WaveView &m_view;
    logiclevel::State m_logicShown[2] = {logiclevel::State::Unknown, logiclevel::State::Unknown};
    logiclevel::State m_logicCandidate[2] = {logiclevel::State::Unknown, logiclevel::State::Unknown};
    int m_logicFrames[2] = {0, 0};
    ripple::Result m_rippleShown[2];
    ripple::Status m_rippleCandidate[2] = {ripple::Status::Unknown, ripple::Status::Unknown};
    int m_rippleFrames[2] = {0, 0};
    QElapsedTimer m_rippleClock;
};
