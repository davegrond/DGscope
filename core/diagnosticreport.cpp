#include "diagnosticreport.h"

#include <QStringList>

namespace {

QString shown(const QString &value)
{
    return value.isEmpty() ? QStringLiteral("—") : value;
}

}

QString diagnosticReport(const DiagnosticReportInput &input, bool english)
{
    const auto text = [english](const char *dutch, const char *translation) {
        return QString::fromUtf8(english ? translation : dutch);
    };

    QStringList lines;
    lines << text("DGscope diagnostisch rapport", "DGscope diagnostic report");
    lines << text("Gegenereerd: %1", "Generated: %1").arg(shown(input.generatedAt));
    lines << QString();
    lines << text("App: %1", "App: %1").arg(shown(input.appVersion));
    lines << text("Besturingssysteem: %1", "Operating system: %1").arg(shown(input.os));
    lines << text("Qt: %1", "Qt: %1").arg(shown(input.qt));
    lines << text("Taal: %1", "Language: %1").arg(english ? QStringLiteral("English")
                                                           : QStringLiteral("Nederlands"));
    lines << QString();
    lines << text("Verbinding", "Connection");
    if (input.connected) {
        lines << text("Status: verbonden", "Status: connected");
        if (!input.port.isEmpty())
            lines << text("Poort: %1", "Port: %1").arg(input.port);
    } else {
        lines << text("Status: niet verbonden", "Status: not connected");
    }

    QString meter = input.meterModel;
    if (!input.firmware.isEmpty()) {
        if (!meter.isEmpty())
            meter += QStringLiteral(" · ");
        meter += input.firmware;
    }
    if (!meter.isEmpty())
        lines << text("Meter: %1", "Meter: %1").arg(meter);
    if (!input.clock.isEmpty())
        lines << text("Klok (MHz): %1", "Clock (MHz): %1").arg(input.clock);
    if (!input.scpiVersion.isEmpty())
        lines << text("SCPI-versie: %1", "SCPI version: %1").arg(input.scpiVersion);

    lines << QString();
    lines << text("Dit rapport bevat geen meetwaarden of SCPI-verkeer.",
                  "This report contains no measurements or SCPI traffic.");
    return lines.join(QLatin1Char('\n'));
}
