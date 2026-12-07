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
    Square,   // square wave with TTL levels
    NotTtl,   // digital-looking, but the levels are not TTL
    Floating, // no stable two-level signal (noise, analog, ...)
};

struct Result {
    State state = State::Unknown;
    double low = 0.0;   // V, centre of the low plateau
    double high = 0.0;  // V, centre of the high plateau
    double noise = 0.0; // V RMS within both plateaus
    double confidence = 0.0; // 0..1, grows with the TTL margin
    const char *reason = "no data";
};

Result classify(const QVector<float> &volts, double sampleSec);

// Overlay text: "1" for a high or square line, "0" for a static low and "?"
// when the line is not a TTL logic level. Empty for Unknown.
QString badge(State state);

// English name, for tests and the diagnostic log.
const char *name(State state);

} // namespace logiclevel
