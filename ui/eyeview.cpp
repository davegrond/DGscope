#include "eyeview.h"

#include "theme.h"

#include <QFont>
#include <QFontMetrics>
#include <QPainter>

#include <algorithm>

EyeView::EyeView(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("eyeView"));
    setMinimumHeight(100);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_colour = theme::color("#34d399");
    m_grid.reset(480, 280, 64);
}

void EyeView::clear()
{
    m_grid.reset(480, 280, 64);
    update();
}

void EyeView::setTraceColor(const QColor &colour)
{
    m_colour = colour;
    update();
}

void EyeView::setMessage(const QString &message)
{
    m_message = message;
    update();
}

void EyeView::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const QColor background = theme::color(theme::kScopePlotBackground);
    p.fillRect(rect(), background);

    QFont font(theme::monoFamily());
    font.setPixelSize(10);
    p.setFont(font);
    const QFontMetrics metrics(font);

    if (m_grid.frames == 0) {
        p.setPen(theme::color("#64748b"));
        p.drawText(rect().adjusted(12, 12, -12, -12), Qt::AlignCenter,
                   m_message.isEmpty()
                       ? tr("Wacht op een signaal met een stabiele periode…") : m_message);
        return;
    }

    const int histogramWidth = 96;
    const QRect plot = rect().adjusted(0, 0, -histogramWidth, -metrics.height() - 8);
    if (plot.width() < 40 || plot.height() < 30)
        return;
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    p.drawImage(plot, eye::render(m_grid, m_colour, background));

    // Two unit intervals, with the ideal edges at 0, 1 and 2 UI.
    p.setPen(QPen(theme::color("#334155"), 1, Qt::DotLine));
    for (int i = 0; i <= 2; ++i) {
        const int x = plot.left() + plot.width() * i / 2;
        p.drawLine(x, plot.top(), x, plot.bottom());
        const QString label = i == 1 ? tr("1 UI") : tr("%1").arg(i);
        const int width = metrics.horizontalAdvance(label);
        p.drawText(x - width / 2, rect().bottom() - 6, label);
    }
    const int middle = plot.top() + plot.height() / 2;
    p.setPen(QPen(theme::color("#1f2a3a"), 1, Qt::DotLine));
    p.drawLine(plot.left(), middle, plot.right(), middle);

    // Crossing histogram: where the edges land inside a unit interval.
    float peak = 0.0f;
    for (float value : m_grid.hist)
        peak = std::max(peak, value);
    const QRect hist(plot.right() + 8, plot.top() + 4, histogramWidth - 14, plot.height() - 8);
    p.setPen(QPen(theme::color("#334155"), 1));
    p.drawLine(hist.left(), hist.bottom(), hist.right(), hist.bottom());
    if (peak > 0 && hist.width() > 2) {
        const int bars = m_grid.hist.size();
        for (int i = 0; i < bars; ++i) {
            const double level = m_grid.hist.at(i) / peak;
            if (level <= 0.0)
                continue;
            const int x1 = hist.left() + i * hist.width() / bars;
            const int x2 = std::max(x1 + 1, hist.left() + (i + 1) * hist.width() / bars);
            const int height = int(level * hist.height());
            QColor bar = m_colour;
            bar.setAlphaF(0.35f + 0.65f * float(level));
            p.fillRect(QRect(x1, hist.bottom() - height, x2 - x1, height), bar);
        }
    }
    p.setPen(theme::color("#94a3b8"));
    p.fillRect(QRect(hist.left(), hist.top(), metrics.horizontalAdvance(tr("jitter")) + 4,
                     metrics.height()),
               background);
    p.drawText(hist.left() + 2, hist.top() + metrics.ascent(), tr("jitter"));
}
