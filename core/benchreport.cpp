#include "benchreport.h"

#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>

namespace {

constexpr int kDpi = 150;

// One block of text under a small heading. Wraps and returns the next y.
int drawBlock(QPainter &painter, const QRect &area, int y, const QString &heading,
              const QStringList &lines)
{
    QFont head = painter.font();
    head.setBold(true);
    head.setPixelSize(area.height() / 48);
    painter.setFont(head);
    painter.drawText(QRect(area.left(), y, area.width(), head.pixelSize() * 2),
                     Qt::AlignLeft | Qt::AlignVCenter, heading);
    y += head.pixelSize() * 2;

    QFont body = painter.font();
    body.setBold(false);
    body.setPixelSize(area.height() / 56);
    painter.setFont(body);
    const QString text = lines.isEmpty() ? QStringLiteral("--")
                                         : lines.join(QLatin1Char('\n'));
    QRect used;
    painter.drawText(QRect(area.left(), y, area.width(), area.height() / 2),
                     Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, text, &used);
    return y + used.height() + head.pixelSize();
}

} // namespace

bool writeBenchReport(const QString &path, const BenchReport &report, QString *error)
{
    const auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };
    if (path.isEmpty())
        return fail(QStringLiteral("no file name"));
    const QFileInfo info(path);
    if (!info.absoluteDir().exists() && !QDir().mkpath(info.absolutePath()))
        return fail(QStringLiteral("cannot make the folder"));

    QPdfWriter writer(path);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageOrientation(QPageLayout::Landscape);
    writer.setResolution(kDpi);
    writer.setTitle(QStringLiteral("DGscope report"));
    writer.setCreator(QStringLiteral("DGscope"));

    QPainter painter;
    if (!painter.begin(&writer))
        return fail(QStringLiteral("cannot start the PDF writer"));

    const QRect page = writer.pageLayout().paintRectPixels(writer.resolution());
    const int margin = page.height() / 24;
    const QRect area = page.adjusted(margin, margin, -margin, -margin);
    painter.setPen(Qt::black);

    // Page one: what the scope shows.
    QFont title = painter.font();
    title.setPixelSize(area.height() / 16);
    title.setBold(true);
    painter.setFont(title);
    painter.drawText(QRect(area.left(), area.top(), area.width(), title.pixelSize() * 2),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("DGscope bench report"));

    QFont sub = painter.font();
    sub.setBold(false);
    sub.setPixelSize(area.height() / 36);
    painter.setFont(sub);
    const QString when = report.madeAt.isEmpty()
        ? QString()
        : QLatin1String("   ") + report.madeAt;
    const QString line = QStringLiteral("%1   firmware %2   DGscope %3   %4   %5%6")
                             .arg(report.model.isEmpty() ? QStringLiteral("no meter")
                                                         : report.model,
                                  report.firmware.isEmpty() ? QStringLiteral("?")
                                                            : report.firmware,
                                  report.appVersion, report.mode.isEmpty()
                                                         ? QStringLiteral("--")
                                                         : report.mode,
                                  report.port.isEmpty() ? QStringLiteral("--") : report.port,
                                  when);
    const int subTop = area.top() + title.pixelSize() * 2;
    painter.drawText(QRect(area.left(), subTop, area.width(), sub.pixelSize() * 2),
                     Qt::AlignLeft | Qt::AlignVCenter, line);

    const int shotTop = subTop + sub.pixelSize() * 3;
    const QRect shotArea(area.left(), shotTop, area.width(), area.bottom() - shotTop);
    if (!report.plot.isNull()) {
        const QSize fitted = report.plot.size().scaled(shotArea.size(), Qt::KeepAspectRatio);
        const QRect target(shotArea.left() + (shotArea.width() - fitted.width()) / 2,
                           shotArea.top() + (shotArea.height() - fitted.height()) / 2,
                           fitted.width(), fitted.height());
        painter.drawImage(target, report.plot);
        painter.setPen(QColor(0x60, 0x70, 0x80));
        painter.drawRect(target.adjusted(-1, -1, 1, 1));
        painter.setPen(Qt::black);
    } else {
        painter.drawText(shotArea, Qt::AlignCenter, QStringLiteral("No waveform captured."));
    }

    // Page two: settings and measurements, side by side.
    writer.newPage();
    const int half = area.width() / 2 - margin;
    const QRect left(area.left(), area.top(), half, area.height());
    const QRect right(area.left() + half + margin * 2, area.top(), half, area.height());

    painter.setFont(title);
    painter.drawText(QRect(area.left(), area.top(), area.width(), title.pixelSize() * 2),
                     Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Settings and measurements"));

    int y = area.top() + title.pixelSize() * 3;
    painter.setFont(sub);
    drawBlock(painter, left, y, QStringLiteral("Settings"), report.settings);
    drawBlock(painter, right, y, QStringLiteral("Measurements"), report.measurements);

    QFont foot = painter.font();
    foot.setPixelSize(area.height() / 64);
    painter.setFont(foot);
    painter.drawText(QRect(area.left(), area.bottom() - foot.pixelSize() * 2, area.width(),
                           foot.pixelSize() * 2),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("DGscope %1 - made from the live view")
                         .arg(report.appVersion));

    if (!painter.end())
        return fail(QStringLiteral("cannot finish the PDF"));
    return true;
}
