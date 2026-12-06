#pragma once

#include <QString>

// Metadata for the feedback dialog. It must never contain measurements, SCPI
// traffic, serial numbers or file paths.
struct DiagnosticReportInput {
    QString generatedAt;
    QString appVersion;
    QString os;
    QString qt;
    bool connected = false;
    QString port;
    QString meterModel;
    QString firmware;
    QString clock;
    QString scpiVersion;
};

QString diagnosticReport(const DiagnosticReportInput &input, bool english);
