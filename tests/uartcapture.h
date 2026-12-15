#pragma once

#include "core/framepump.h"

// Synthetic 115200 baud, 8N1. More than the meter's 512-event buffer.
inline WaveFrame uartCapture()
{
    WaveFrame rec;
    rec.running = false;
    rec.full = true;
    rec.seq = 42;
    rec.recN = 65536;
    rec.baseInt = 1.0 / 1152000;
    rec.recT0 = -rec.recN / 2 * rec.baseInt;
    rec.recT1 = rec.recT0 + (rec.recN - 1) * rec.baseInt;
    rec.scal = 100e-6;
    auto &ch = rec.ch[0];
    ch.valid = true;
    ch.xorig = rec.recT0;
    ch.xinc = rec.baseInt;
    ch.vdiv = 1;
    ch.offs = -1.65;
    ch.yinc = ch.vdiv / kCodesPerDiv;
    ch.yorg = ch.offs / ch.yinc;
    ch.count = rec.recN;
    ch.v.fill(3.3f, rec.recN);
    const QByteArray message("DGscope 115200 8N1 ");
    for (int i = 0; i < 600; ++i) {
        const int word = (message[i % message.size()] << 1) | 0x200;
        for (int bit = 0; bit < 10; ++bit)
            for (int j = 0; j < 10; ++j)
                ch.v[2768 + 100*i + 10*bit + j] = (word & (1 << bit)) ? 3.3f : 0.f;
    }
    return rec;
}
