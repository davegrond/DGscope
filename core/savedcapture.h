#pragma once

#include "framepump.h"

namespace savedCapture {

constexpr int MaxBytes = 128 * 1024 * 1024;
bool unpack(const QByteArray &input, QByteArray &output);
bool waveform(const QByteArray &data, WaveFrame &frame);
quint32 checksum(const QByteArray &data);
QString firmwareVersion(const QByteArray &data, const QString &model);

}
