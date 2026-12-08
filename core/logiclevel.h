#pragma once

#include <QString>
#include <QVector>

// UI-free classification of the displayed part of a channel as a digital
// logic line. The input is calibrated volts, so probe attenuation and the
// meter's vertical scale are already applied. sampleSec is the time between
// two points (ChannelFrame::xinc).
namespace logiclevel {

enum class State {
    Unknown,  // no usable data (too short, no samples)
    High,     // static TTL high
    Low,      // static TTL low
    Square,   // digital square with two stable levels
    NotTtl,   // a steady level between the usual TTL thresholds
    Floating, // no stable two-level signal (noise, analog, ...)
};

// One contiguous plateau of a recognized digital line. The times are
// seconds from the first sample; the caller adds ChannelFrame::xorig.
struct Run {
    double start = 0.0;
    double end = 0.0;
    double mid = 0.0;   // s, centre of the plateau
    double volts = 0.0; // plateau level (Result::low or Result::high)
    bool high = false;
};

struct Result {
    State state = State::Unknown;
    double low = 0.0;   // V, centre of the low plateau
    double high = 0.0;  // V, centre of the high plateau
    double noise = 0.0; // V RMS within both plateaus
    double mean = 0.0;  // V, average of the window (for a floating ?)
    double confidence = 0.0; // 0..1, grows with a clean separation
    QVector<Run> runs;  // filled for Square and NotTtl
    const char *reason = "no data";
};

Result classify(const QVector<float> &volts, double sampleSec);

// Overlay text: "1" for a high or square line, "0" for a static low and "?"
// for a floating or ambiguous line. Empty for Unknown.
QString badge(State state);

// Overlay text for one plateau: 1/0 for a TTL square, ? when the levels are
// not TTL. Used by the per-period badges.
QString runBadge(State state, bool high);

// English name, for tests and the diagnostic log.
const char *name(State state);

} // namespace logiclevel
