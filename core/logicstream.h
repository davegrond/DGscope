#pragma once
#include "logiccapture.h"

namespace logic {
// Software trigger state survives USB packet boundaries. Only retain depth
// bytes, including the requested history immediately before a match.
struct Stream {
    enum Mode { Free, Rising, Falling, Pattern, ShortHigh, MissingRise, UartStart };
    int mode = Free, channel = 0, mask = 255, value = 0, width = 1;
    int depth = 0, pre = 0, position = 0;
    qint64 count = 0, match = -1, lastRise = -1;
    bool previous = false, done = false;
    QByteArray ring;

    void start(int size, int percent)
    {
        depth = qBound(1, size, maxSamples);
        pre = int(qint64(depth)*qBound(0, percent, 99)/100);
        ring.resize(depth);
        count = position = 0;
        match = lastRise = -1;
        previous = done = false;
    }
    void feed(const QByteArray &bytes)
    {
        if (depth <= 0 || done) return;
        char *data = ring.data();
        for (unsigned char sample : bytes) {
            const bool high = sample & (1 << channel);
            const bool up = count && high && !previous;
            const bool down = count && !high && previous;
            if (match < 0 && count >= pre) {
                bool hit = false;
                switch (mode) {
                case Rising: hit = up; break;
                case Falling: hit = down; break;
                case Pattern: hit = (sample & mask) == (value & mask); break;
                case ShortHigh: hit = down && lastRise >= 0 && count-lastRise < width; break;
                case MissingRise: hit = !up && lastRise >= 0 && count-lastRise >= width; break;
                case UartStart: hit = down && count-qMax<qint64>(0,lastRise) >= width; break;
                }
                if (hit) match = count;
            }
            if (up) lastRise = count;
            previous = high;
            data[position] = char(sample);
            if (++position == depth) position = 0;
            ++count;
            if (match >= 0 && count-match == depth-pre) {
                done = true;
                break;
            }
        }
    }
    QByteArray snapshot() const
    {
        return count < depth ? ring.left(position) : ring.mid(position) + ring.left(position);
    }
};
}
