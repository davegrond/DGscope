#pragma once

#include <QVector>

// UI-free detection of a periodic supply ripple. The input is calibrated
// volts, so probe attenuation and the meter's vertical scale are already
// applied. sampleSec is the time between two points (ChannelFrame::xinc).
namespace ripple {

enum class Status {
    Unknown,       // no usable data (too short, no samples)
    NoRipple,      // no stable periodic ripple (noise, DC, transients)
    TooFewCycles,  // periodic, but fewer than three full cycles
    LowResolution, // the peak-to-peak value is too small for the ADC
    Clipped,       // the signal reaches the acquisition limits
    Valid,
};

// The visible screen limits and one ADC step, from ChannelFrame. When known
// is false the analysis skips the clipping and resolution checks.
struct Limits {
    bool known = false;
    double minVolts = 0.0;
    double maxVolts = 0.0;
    double lsb = 0.0; // V per code
};

struct Result {
    Status status = Status::Unknown;
    double top = 0.0;      // V, robust upper edge of the ripple
    double bottom = 0.0;   // V, robust lower edge of the ripple
    double vpp = 0.0;      // V, top - bottom
    double frequency = 0.0; // Hz, from the median ripple period
    int cycles = 0;        // full periods used for the top/bottom medians
    const char *reason = "no data";

    bool valid() const { return status == Status::Valid; }
};

// samples: calibrated volts. peaks: optional bucket maxima for a peak-
// decimated frame (same size as samples, or empty). Returns a measurement
// only for a stable periodic ripple; otherwise status explains why not.
Result analyze(const QVector<float> &samples, const QVector<float> &peaks,
               double sampleSec, const Limits &limits = {});

// English name, for tests and the diagnostic log.
const char *name(Status status);

} // namespace ripple
