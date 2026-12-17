#pragma once
#include "decode_uart.h"
#include <algorithm>
#include <cmath>

namespace dec {
struct BaudGuess {
    int baud = 0;
    bool invert = false;
};
inline void reverseLine(Line &line)
{
    line.initial = !line.initial;
    for (auto &edge : line.edges) edge.high = !edge.high;
}

// Score a bounded prefix. Reject harmonics without single-bit intervals,
// weak framing evidence and ambiguous candidates.
inline BaudGuess detectBaud(const Line &rx, double dt, UartOptions options = {})
{
    if (!(dt > 0) || !std::isfinite(dt) || rx.edges.size() < 7) return {};
    const auto n = std::min<size_t>(512, rx.edges.size());
    Line line;
    line.initial = rx.initial;
    line.edges.assign(rx.edges.begin(), rx.edges.begin()+n);
    line.samples = n < rx.edges.size() ? rx.edges[n].at : rx.samples;
    double best = 0, second = 0;
    BaudGuess guess;
    for (int baud : {300,600,1200,2400,4800,9600,14400,19200,28800,31250,38400,57600,
                     115200,230400,250000,460800,500000,921600,1000000,2000000}) {
        if (dt*baud > 0.25000001) break;
        int singles = 0, tested = 0;
        double fit = 0;
        for (size_t i = 1; i < n; ++i) {
            double bits = (line.edges[i].at-line.edges[i-1].at)*dt*baud;
            if (bits > 12) continue;
            ++tested;
            double error = std::abs(bits-std::round(bits));
            if (bits < 0.75 || error > 0.25) continue;
            fit += 1-error;
            singles += bits < 1.5;
        }
        if (singles < 2 || tested < 6 || fit < tested*0.68) continue;
        options.baud = baud;
        for (bool inverse : {false,true}) {
            if (inverse) reverseLine(line);
            Result result;
            decodeUart(line, dt, options, result);
            int good = 0, bad = 0;
            for (auto &event : result.events) {
                if (event.flags & Partial) continue;
                if (event.flags & ErrorFlags) ++bad;
                else if (event.kind == uart::Data) ++good;
            }
            const double idle = line.initial && line.edges.front().at*dt*baud >= 2 ? 0.12 : 0;
            if (inverse) reverseLine(line);
            if (good < 3 || bad*4 > good) continue;
            double score = (fit/tested + idle)*good/(good+bad)*std::sqrt(double(good));
            if (score > best) {
                second = best;
                best = score;
                guess = {baud, inverse};
            } else second = std::max(second, score);
        }
    }
    return second < best*0.97 ? guess : BaudGuess{};
}
}
