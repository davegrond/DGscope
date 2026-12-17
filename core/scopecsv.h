#pragma once

#include <QDateTime>
#include <QString>

struct WaveFrame;

int scopeCsvRows(const WaveFrame &frame);
// Return the number of rows only after a successful atomic replacement.
int writeScopeCsv(const QString &path, const WaveFrame &frame, bool simulated,
                  bool whole, const QDateTime &savedAt);
