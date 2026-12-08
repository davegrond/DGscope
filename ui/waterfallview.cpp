#include "waterfallview.h"

#include "theme.h"

#include <QDateTime>
#include <QFont>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>

#include <algorithm>

namespace {

QString hzText(double hz)
{
    if (hz >= 1e6)
        return QString::number(hz / 1e6, 'f', hz >= 1e7 ? 0 : 1) + QStringLiteral(" MHz");
    if (hz >= 1e3)
        return QString::number(hz / 1e3, 'f', 0) + QStringLiteral(" kHz");
    return QString::number(hz, 'f', 0) + QStringLiteral(" Hz");
}

} // namespace

WaterfallView::WaterfallView(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("waterfallView"));
    setMinimumHeight(60);
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_times.fill(0, m_history.rows());
}

void WaterfallView::push(const QVector<double> &db, double maxHz)
{
    if (db.size() < 2)
        return;
    double strongest = -1e300;
    for (double value : db)
        if (std::isfinite(value))
            strongest = std::max(strongest, value);
    if (!std::isfinite(strongest))
        return;
    m_history.push(db, strongest - 70.0, strongest + 3.0);
    m_times[m_nextTime] = QDateTime::currentMSecsSinceEpoch();
    m_nextTime = (m_nextTime + 1) % m_times.size();
    if (maxHz > 0)
        m_maxHz = maxHz;
    update();
}

void WaterfallView::clear()
{
    m_history.clear();
    m_times.fill(0);
    m_nextTime = 0;
    m_maxHz = 0.0;
    m_hoverX = -1;
    update();
}

void WaterfallView::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const QRect area = rect();
    const QColor background = theme::color("#0b1220");
    const QColor accent = theme::color("#22d3ee");
    p.fillRect(area, background);
    p.setPen(QPen(theme::color("#1f2a3a"), 1));
    p.drawRect(area.adjusted(0, 0, -1, -1));

    QFont font(theme::monoFamily());
    font.setPixelSize(10);
    p.setFont(font);
    const QFontMetrics metrics(font);
    const QRect plot = area.adjusted(0, metrics.height() + 4, 0, -metrics.height() - 4);

    if (m_history.isEmpty()) {
        p.setPen(theme::color("#64748b"));
        p.drawText(plot, Qt::AlignCenter, tr("Wachten op spectrum…"));
        return;
    }

    const QImage picture = m_history.image(background, accent);
    p.drawImage(plot, picture);

    const int newest = (m_nextTime - 1 + m_times.size()) % m_times.size();
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const auto secondsAgo = [&](int age) {
        const qint64 stamp = m_times[(newest - age + m_times.size() * 2) % m_times.size()];
        return stamp > 0 ? double(std::max<qint64>(0, now - stamp)) / 1000.0 : -1.0;
    };

    p.setPen(theme::color("#94a3b8"));
    const double oldest = secondsAgo(m_history.count() - 1);
    if (oldest >= 0)
        p.drawText(area.left() + 4, area.top() + metrics.ascent() + 1,
                   tr("%1 s").arg(QString::number(oldest, 'f', 0)));
    p.drawText(area.left() + 4, area.bottom() - 2, tr("nu"));
    if (m_maxHz > 0) {
        const QString range = tr("0 – %1").arg(hzText(m_maxHz));
        p.drawText(area.right() - metrics.horizontalAdvance(range) - 4, area.bottom() - 2, range);
    }

    p.setPen(QPen(accent, 1, Qt::DotLine));
    p.drawLine(area.left(), area.top(), area.left(), area.bottom());

    if (m_hoverX >= plot.left() && m_hoverX <= plot.right() && plot.width() > 0) {
        p.setPen(QPen(theme::color("#e2e8f0"), 1, Qt::DotLine));
        p.drawLine(m_hoverX, plot.top(), m_hoverX, plot.bottom());
        const double frequency = m_maxHz > 0
            ? (double(m_hoverX - plot.left()) / plot.width()) * m_maxHz : 0.0;
        const int age = std::clamp(int((double(plot.bottom() - m_hoverY) / std::max(1, plot.height()))
                                       * m_history.count()), 0, m_history.count() - 1);
        const double seconds = secondsAgo(age);
        QString text = hzText(frequency);
        if (seconds >= 0)
            text = tr("%1 s · %2").arg(QString::number(seconds, 'f', 1), text);
        const int width = metrics.horizontalAdvance(text) + 8;
        const int x = std::clamp(m_hoverX + 6, area.left() + 1, area.right() - width - 1);
        const int y = std::clamp(m_hoverY - metrics.height() - 3, area.top() + 1,
                                 area.bottom() - metrics.height() - 2);
        p.fillRect(QRect(x, y, width, metrics.height() + 3), background);
        p.setPen(theme::color("#e2e8f0"));
        p.drawText(x + 4, y + metrics.ascent() + 1, text);
    }
}

void WaterfallView::mouseMoveEvent(QMouseEvent *event)
{
    m_hoverX = int(event->position().x());
    m_hoverY = int(event->position().y());
    update();
}

void WaterfallView::leaveEvent(QEvent *)
{
    m_hoverX = -1;
    m_hoverY = -1;
    update();
}
