#pragma once

#include "framepump.h"

#include <QString>
#include <QVector>

#include <algorithm>
#include <cmath>

// Turns the newest part of a scope capture into audio, so a signal can be
// followed by ear while probing. The resampler and ring are plain code and
// testable; the Windows backend is a small waveOut stream.
namespace audio {

// Linear interpolation with a box filter when downsampling: a 1 MS/s capture
// straight to 48 kHz would otherwise fold everything above 24 kHz into a
// whistle.
inline QVector<float> resample(const QVector<float> &in, double inRate, double outRate,
                               int maxOut = 48000)
{
    QVector<float> out;
    if (in.size() < 2 || !(inRate > 0) || !(outRate > 0) || maxOut < 2)
        return out;
    const double duration = (in.size() - 1) / inRate;
    const int count = std::min(maxOut, int(duration * outRate) + 1);
    if (count < 2)
        return out;
    out.reserve(count);
    const double step = inRate / outRate;
    const int box = std::max(1, int(step));
    const int last = int(in.size()) - 1;
    for (int i = 0; i < count; ++i) {
        const double position = i * step;
        const int centre = std::clamp(int(std::lround(position)), 0, last);
        const int first = std::clamp(centre - box / 2, 0, std::max(0, last - box + 1));
        double sum = 0.0;
        int used = 0;
        for (int k = 0; k < box; ++k) {
            const int index = std::min(last, first + k);
            sum += in.at(index);
            ++used;
        }
        out.append(float(sum / std::max(1, used)));
    }
    return out;
}

class Ring {
public:
    explicit Ring(int capacity = 96000) : m_capacity(std::max(2, capacity))
    {
        m_buf.resize(m_capacity);
    }

    void clear()
    {
        m_head = 0;
        m_size = 0;
    }

    int size() const { return m_size; }
    int capacity() const { return m_capacity; }

    void append(const float *data, int count)
    {
        if (!data || count <= 0)
            return;
        if (count > m_capacity) {
            data += count - m_capacity;
            count = m_capacity;
        }
        for (int i = 0; i < count; ++i) {
            if (m_size == m_capacity) {
                m_buf[m_head] = data[i];
                m_head = (m_head + 1) % m_capacity;
            } else {
                m_buf[(m_head + m_size) % m_capacity] = data[i];
                ++m_size;
            }
        }
    }

    // Fills the rest with silence and returns how many samples were real.
    int read(float *out, int count)
    {
        if (!out || count <= 0)
            return 0;
        const int take = std::min(count, m_size);
        for (int i = 0; i < take; ++i)
            out[i] = m_buf[(m_head + i) % m_capacity];
        m_head = (m_head + take) % m_capacity;
        m_size -= take;
        for (int i = take; i < count; ++i)
            out[i] = 0.0f;
        return take;
    }

private:
    int m_capacity = 0;
    int m_head = 0;
    int m_size = 0;
    QVector<float> m_buf;
};

// Streams to the default output. On other platforms start() reports false and
// the rest of the app keeps working.
class Output {
public:
    Output();
    ~Output();
    Output(const Output &) = delete;
    Output &operator=(const Output &) = delete;

    bool start();
    void stop();
    bool running() const;
    void setVolume(int percent); // 0..100
    int volume() const;
    void setChannel(int channel); // 0 = CH1, 1 = CH2
    int channel() const;
    void push(const WaveFrame &frame);
    QString error() const;

private:
    struct Impl;
    Impl *d = nullptr;
};

} // namespace audio
