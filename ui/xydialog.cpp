#include "xydialog.h"

#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

#include "theme.h"

namespace {

constexpr int kMargin = 10;
constexpr int kInfoHeight = 40;
constexpr int kGrid = 8;     // divisions across the whole plot
constexpr int kMaxPoints = 6000;

QString formatHz(double hz)
{
    if (!(hz > 0.0))
        return QStringLiteral("--");
    if (hz >= 1e6)
        return QStringLiteral("%1 MHz").arg(hz / 1e6, 0, 'f', 3);
    if (hz >= 1e3)
        return QStringLiteral("%1 kHz").arg(hz / 1e3, 0, 'f', 3);
    return QStringLiteral("%1 Hz").arg(hz, 0, 'f', 3);
}

QString withSign(double value, int digits)
{
    const double scale = std::pow(10.0, digits);
    const double shown = std::round(value * scale) / scale; // no "-0.0"
    const QString text = QString::number(shown, 'f', digits);
    return shown > 0.0 ? QLatin1Char('+') + text : text;
}

} // namespace

XyDialog::XyDialog(QWidget *parent)
    : QDialog(parent)
{
    setObjectName(QStringLiteral("xyDialog"));
    setWindowTitle(tr("X-Y (Lissajous)"));
    setMinimumSize(480, 520);
    resize(600, 620);
}

void XyDialog::clear()
{
    m_points.clear();
    m_stat = lissajous::Result();
    m_xDiv = m_yDiv = 0.0;
    m_ready = false;
    update();
}

void XyDialog::setFrame(const WaveFrame &frame)
{
    const ChannelFrame &a = frame.ch[0];
    const ChannelFrame &b = frame.ch[1];
    m_xDiv = a.vdiv;
    m_yDiv = b.vdiv;
    if (!a.valid || !b.valid || a.count < 8 || b.count < 8
        || a.v.isEmpty() || b.v.isEmpty()) {
        clear();
        return;
    }
    const int n = std::min({a.count, b.count, int(a.v.size()), int(b.v.size())});
    QVector<float> xs(n);
    QVector<float> ys(n);
    for (int i = 0; i < n; ++i) {
        xs[i] = a.isPeak() ? (a.v[i] + a.vHi[i]) * 0.5f : a.v[i];
        ys[i] = b.isPeak() ? (b.v[i] + b.vHi[i]) * 0.5f : b.v[i];
    }
    const double dt = a.xinc > 0.0 ? a.xinc : 1e-6;
    m_stat = lissajous::measure(xs.constData(), ys.constData(), n, dt);
    const int stride = std::max(1, n / kMaxPoints);
    m_points.clear();
    m_points.reserve(n / stride + 1);
    for (int i = 0; i < n; i += stride)
        m_points.append(QPointF(xs[i], ys[i]));
    m_ready = true;
    update();
}

void XyDialog::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(rect(), theme::color(theme::kScopePlotBackground));

    const QRect outer = rect().adjusted(kMargin, kMargin, -kMargin, -kMargin);
    const QRect plot(outer.left(), outer.top(), outer.width() - 1,
                     std::max(40, outer.height() - kInfoHeight));
    p.setPen(QPen(theme::color(theme::kInstrumentPlotFrame), 1));
    p.drawRect(plot);

    // Each axis uses the full screen of its own channel: 8 divisions.
    const double halfX = (m_xDiv > 0.0 ? 4.0 * m_xDiv : 1.0);
    const double halfY = (m_yDiv > 0.0 ? 4.0 * m_yDiv : 1.0);
    const QPointF centre(plot.left() + plot.width() / 2.0, plot.top() + plot.height() / 2.0);

    p.setPen(QPen(theme::color(theme::kInstrumentPlotGrid), 1));
    for (int i = 1; i < kGrid; ++i) {
        const int x = plot.left() + plot.width() * i / kGrid;
        const int y = plot.top() + plot.height() * i / kGrid;
        p.drawLine(x, plot.top(), x, plot.bottom() - 1);
        p.drawLine(plot.left(), y, plot.right() - 1, y);
    }
    p.setPen(QPen(theme::color(theme::kInstrumentPlotFrame), 1));
    p.drawLine(QPointF(centre.x(), plot.top()), QPointF(centre.x(), plot.bottom() - 1));
    p.drawLine(QPointF(plot.left(), centre.y()), QPointF(plot.right() - 1, centre.y()));

    QFont small = theme::monoFont();
    small.setPixelSize(11);
    p.setFont(small);
    p.setPen(theme::color(0x94, 0xa3, 0xb8));
    p.drawText(plot.adjusted(6, 4, -6, 0), Qt::AlignTop | Qt::AlignLeft, QStringLiteral("Y: CH2"));
    p.drawText(plot.adjusted(6, 0, -6, -4), Qt::AlignBottom | Qt::AlignLeft, QStringLiteral("X: CH1"));

    if (!m_ready) {
        p.setPen(theme::color(0xe2, 0xe8, 0xf0));
        p.drawText(plot, Qt::AlignCenter, tr("Wacht op CH1 en CH2"));
    } else {
        QPainterPath path;
        for (int i = 0; i < m_points.size(); ++i) {
            const QPointF &pt = m_points.at(i);
            double px = centre.x() + pt.x() / halfX * (plot.width() / 2.0);
            double py = centre.y() - pt.y() / halfY * (plot.height() / 2.0);
            px = std::clamp(px, double(plot.left() + 1), double(plot.right() - 2));
            py = std::clamp(py, double(plot.top() + 1), double(plot.bottom() - 2));
            if (i == 0)
                path.moveTo(px, py);
            else
                path.lineTo(px, py);
        }
        p.setPen(QPen(theme::color(0xdf, 0xe7, 0xf3), 1.4));
        p.drawPath(path);
    }

    // Footer: the measurement on the left, the scale on the right.
    QFont footer = theme::monoFont();
    footer.setPixelSize(12);
    p.setFont(footer);
    const QFontMetrics metrics(footer);
    const int width = plot.width();
    const QRect line1(plot.left(), plot.bottom() + 6, width, metrics.height() + 2);
    const QRect line2(plot.left(), line1.bottom() + 2, width, metrics.height() + 2);
    p.setPen(theme::color(0xe2, 0xe8, 0xf0));
    QString measured;
    if (!m_ready)
        measured = tr("Nog geen opname.");
    else if (m_stat.ok)
        measured = tr("Fase %1° · versterking %2 dB · %3")
                       .arg(withSign(m_stat.phaseDeg, 1), withSign(m_stat.gainDb, 1),
                            formatHz(m_stat.freqHz));
    else
        measured = tr("Geen periodiek signaal: alleen de vorm.");
    p.drawText(line1, Qt::AlignLeft | Qt::AlignVCenter,
               metrics.elidedText(measured, Qt::ElideRight, width));
    p.setPen(theme::color(0x94, 0xa3, 0xb8));
    const QString scale = tr("CH1 %1 V/div · CH2 %2 V/div")
                              .arg(m_xDiv > 0.0 ? QString::number(m_xDiv, 'g', 3) : QStringLiteral("--"),
                                   m_yDiv > 0.0 ? QString::number(m_yDiv, 'g', 3) : QStringLiteral("--"));
    p.drawText(line2, Qt::AlignLeft | Qt::AlignVCenter,
               metrics.elidedText(scale, Qt::ElideRight, width));
}
