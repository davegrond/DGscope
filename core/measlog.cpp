#include "measlog.h"

#include <cmath>

namespace measlog {
namespace {

// Stable, lower case column names: the readout tag is a label ("Puls %"),
// not something to build a header from.
const char *const kNames[meas::Count] = {"f",     "vpp", "rms", "period", "mean", "min",
                                         "max",   "acrms", "duty", "pulses", "", "fc",
                                         "amp",   "top", "bot"};

QString columnName(meas::Kind kind)
{
    return kind >= 0 && kind < meas::Count ? QLatin1String(kNames[kind]) : QString();
}

QString unitSuffix(meas::Kind kind)
{
    const QString unit = QString::fromLatin1(meas::unit(kind));
    if (unit == QLatin1String("%"))
        return QStringLiteral("pct");
    return unit;
}

} // namespace

QString Column::header() const
{
    QString name = QStringLiteral("ch%1_%2").arg(channel + 1).arg(columnName(kind));
    const QString suffix = unitSuffix(kind);
    if (!suffix.isEmpty())
        name += QLatin1Char('_') + suffix;
    return name;
}

Csv::Csv()
    : m_out(&m_file)
{
}

bool Csv::open(const QString &path, const QVector<Column> &columns, QString *error, const QString &source)
{
    close();
    if (columns.isEmpty()) {
        if (error)
            *error = QStringLiteral("no columns");
        return false;
    }
    m_file.setFileName(path);
    if (!m_file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (error)
            *error = m_file.errorString();
        return false;
    }
    m_out.resetStatus();
    m_path = path;
    m_rows = 0;
    QStringList head{QStringLiteral("time")};
    for (const Column &column : columns)
        head << column.header();
    m_source = source;
    if (!source.isEmpty()) head << QStringLiteral("source");
    m_out << head.join(QLatin1Char(',')) << '\n';
    m_out.flush();
    if (m_out.status() != QTextStream::Ok || !m_file.flush()) {
        if (error) *error = m_file.errorString();
        close();
        return false;
    }
    return true;
}

void Csv::close()
{
    if (!m_file.isOpen())
        return;
    m_out.flush();
    m_file.close();
}

bool Csv::write(const QString &stamp, const QVector<double> &values)
{
    if (!m_file.isOpen())
        return false;
    QStringList cells{stamp};
    cells.reserve(values.size() + 1);
    for (double value : values)
        cells << (std::isfinite(value) ? QString::number(value, 'g', 9) : QString());
    if (!m_source.isEmpty()) cells << m_source;
    m_out << cells.join(QLatin1Char(',')) << '\n';
    m_out.flush();
    if (m_out.status() != QTextStream::Ok || !m_file.flush()) {
        close();
        return false;
    }
    ++m_rows;
    return true;
}

} // namespace measlog
