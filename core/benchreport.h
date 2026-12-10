#pragma once

#include <QImage>
#include <QString>
#include <QStringList>

// Everything a bench report needs. The desktop app fills it from the live
// view; the writer only draws it, so a test can make a report without a UI.
struct BenchReport {
    QImage plot;
    QString model;      // meter model, such as ZT703S
    QString firmware;   // meter firmware
    QString appVersion; // DGscope version
    QString mode;       // SCOP, DMM or GEN
    QString port;       // COM port or "virtual"
    QString madeAt;     // local date and time, already formatted
    QStringList settings;     // "Time/div: 500 us"
    QStringList measurements; // "CH1 Vpp 2.00 V"
};

// Writes a two-page A4 landscape PDF: the plot on page one, the settings and
// the measurements on page two. Returns false and sets `error` when the file
// cannot be made.
bool writeBenchReport(const QString &path, const BenchReport &report,
                      QString *error = nullptr);
