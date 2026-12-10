#pragma once

#include <QString>

// The link mark on the plot: one short word that says whether the picture is
// the live meter. Kept out of WaveView so a test can check the words.
namespace liveMark {

// live: the link is open. ageMs: time since the last scope frame, -1 unknown.
// A frame older than a second is no longer live, because the meter sends
// about thirty a second.
inline QString text(bool live, int ageMs)
{
    if (!live)
        return QStringLiteral("NO LINK");
    if (ageMs < 0 || ageMs < 1000)
        return QStringLiteral("LIVE");
    return QStringLiteral("OLD %1 s").arg(ageMs / 1000.0, 0, 'f', 1);
}

} // namespace liveMark
