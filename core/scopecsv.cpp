#include "scopecsv.h"
#include "framepump.h"

#include <QSaveFile>
#include <QTextStream>
#include <cmath>

int scopeCsvRows(const WaveFrame &f)
{
    int rows = 0;
    for (const auto &ch : f.ch)
        if (ch.valid)
            rows = qMax(rows, int(ch.v.size()));
    return rows;
}

int writeScopeCsv(const QString &path, const WaveFrame &f, bool simulated,
                  bool whole, const QDateTime &savedAt)
{
    const int rows = scopeCsvRows(f);
    if (!rows || (whole && !f.full))
        return 0;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return 0;
    QTextStream out(&file);
    QList<int> chans;
    for (int c = 0; c < 2; ++c)
        if (f.ch[c].valid && !f.ch[c].v.isEmpty())
            chans << c;
    // Use one time column only for channels with identical sampling.
    const ChannelFrame &a = f.ch[chans.first()];
    bool shared = true;
    for (int c : chans) {
        const ChannelFrame &b = f.ch[c];
        if (b.v.size() != a.v.size() || std::abs(b.xinc - a.xinc) > 1e-15
            || std::abs(b.xorig - a.xorig) > 1e-12)
            shared = false;
    }
    out << (simulated ? "# SIMULATION " : "# ZOYI ") << (whole ? "whole record" : "shown frame") << ", "
        << savedAt.toString(Qt::ISODate) << ", timebase "
        << QString::number(f.scal, 'g', 6) << " s/div, seq " << f.seq << '\n';
    QStringList head;
    if (shared)
        head << QStringLiteral("time_s");
    for (int c : chans) {
        if (!shared)
            head << QStringLiteral("time%1_s").arg(c + 1);
        if (f.ch[c].isPeak())
            head << QStringLiteral("ch%1_min_V").arg(c + 1)
                 << QStringLiteral("ch%1_max_V").arg(c + 1);
        else
            head << QStringLiteral("ch%1_V").arg(c + 1);
    }
    out << head.join(QLatin1Char(',')) << '\n';
    for (int i = 0; i < rows; ++i) {
        QStringList cells;
        if (shared)
            cells << QString::number(a.xorig + i * a.xinc, 'g', 12);
        for (int c : chans) {
            const ChannelFrame &ch = f.ch[c];
            const bool have = i < ch.v.size();
            if (!shared)
                cells << (have ? QString::number(ch.xorig + i * ch.xinc, 'g', 12) : QString());
            cells << (have ? QString::number(ch.v.at(i), 'g', 7) : QString());
            if (ch.isPeak())
                cells << (have ? QString::number(ch.vHi.at(i), 'g', 7) : QString());
        }
        out << cells.join(QLatin1Char(',')) << '\n';
    }
    out.flush();
    return out.status() == QTextStream::Ok && file.commit() ? rows : 0;
}
