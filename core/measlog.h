#pragma once

#include "core/measure.h"

#include <QFile>
#include <QString>
#include <QStringList>
#include <QTextStream>
#include <QVector>

// CSV log of the live measurements: one row per update, one column per
// (channel, measurement) couple. Comma separated and numeric, like the frame
// export and the multimeter log, so a spreadsheet opens it as it is.
namespace measlog {

struct Column {
    int channel = 0; // 0 = CH1
    meas::Kind kind = meas::Off;
    QString header() const; // "ch1_vpp_V"
};

class Csv {
public:
    Csv();

    bool open(const QString &path, const QVector<Column> &columns, QString *error = nullptr, const QString &source = {});
    void close();
    bool isOpen() const { return m_file.isOpen(); }
    QString path() const { return m_path; }
    int rows() const { return m_rows; }
    // One row; a non-finite value leaves its cell empty. Every row is
    // flushed, so a crash keeps the log up to its last update.
    bool write(const QString &stamp, const QVector<double> &values);

private:
    QFile m_file;
    QTextStream m_out;
    QString m_path, m_source;
    int m_rows = 0;
};

} // namespace measlog
