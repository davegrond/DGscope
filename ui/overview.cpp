#include "overview.h"

#include "theme.h"
#include "waveview.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSettings>
#include <QWheelEvent>

#include <cmath>

namespace {

// Leave room beside the selectable record for the display-mode button.
constexpr int kLeft = 40, kRight = 80;
// (E) Trace area: below the label row, 8 plot divisions tall.
constexpr double kTop = 12.0, kBot = 4.0;

template <typename Sample, typename Map>
void drawSingleTrace(QPainter &p, int count, double x0, double dx, bool glow, Sample sample, Map map)
{
    QPainterPath line;
    bool connected = false;
    for (int i = 0; i < count; ++i) {
        const double value = sample(i);
        if (!std::isfinite(value)) {
            connected = false;
            continue;
        }
        const QPointF point(x0 + i * dx, map(value));
        if (connected) {
            line.lineTo(point);
        } else {
            line.moveTo(point);
            p.drawPoint(point);
            connected = true;
        }
    }
    if (glow) {
        QColor halo = p.pen().color();
        halo.setAlpha(45);
        p.strokePath(line, QPen(halo, 4.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    }
    p.drawPath(line);
}

QString fmtTime(double s)
{
    const double a = std::abs(s);
    if (a >= 1.0)
        return QString::number(s, 'g', 3) + QStringLiteral(" s");
    if (a >= 1e-3)
        return QString::number(s * 1e3, 'g', 3) + QStringLiteral(" ms");
    if (a >= 1e-6)
        return QString::number(s * 1e6, 'g', 3) + QStringLiteral(" us");
    return QString::number(s * 1e9, 'g', 3) + QStringLiteral(" ns");
}

} // namespace

OverviewStrip::OverviewStrip(WaveView *view, QWidget *parent)
    : QWidget(parent)
    , m_view(view)
    , m_modeButton(new QPushButton(this))
    , m_poll(this)
{
    setProperty("scopeBottomPanel", true);
    setAttribute(Qt::WA_StyledBackground, true);
    setFixedHeight(60);
    setMouseTracking(true);
    setToolTip(tr("Opnamebuffer. Het kader geeft aan welk deel op het scherm staat. Sleep het kader of klik "
                  "ernaast om de weergave te verplaatsen."));
    m_modeButton->setObjectName(QStringLiteral("overviewTraceMode"));
    m_modeButton->setProperty("cls", QStringLiteral("seg"));
    m_modeButton->setAccessibleName(tr("Weergave van de overzichtsbalk"));
    m_modeButton->setToolTip(tr("Wissel tussen één lijn en de min/max-band"));
    m_modeButton->setFixedSize(64, 26);
    m_modeButton->setFocusPolicy(Qt::TabFocus);
    m_modeButton->setCheckable(true);
    m_singleLine = QSettings().value(QStringLiteral("trace/overviewLine"), false).toBool();
    m_modeButton->setChecked(m_singleLine);
    m_modeButton->setText(m_singleLine ? tr("Lijn") : tr("Min/max"));
    connect(m_modeButton, &QPushButton::toggled, this, [this](bool singleLine) {
        m_singleLine = singleLine;
        m_modeButton->setText(singleLine ? tr("Lijn") : tr("Min/max"));
        QSettings().setValue(QStringLiteral("trace/overviewLine"), singleLine);
        emit lineModeChanged(singleLine);
        refreshTheme();
    });
    connect(m_view, &WaveView::recordChanged, this, [this] { update(); });
    m_poll.setInterval(16); // 60 f/s: the roll history scrolls with the plot
    connect(&m_poll, &QTimer::timeout, this, &OverviewStrip::poll);
    m_poll.start();
}

void OverviewStrip::refreshTheme()
{
    m_env = QPixmap();
    m_rollEnv = QPixmap();
    update();
}

void OverviewStrip::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    m_modeButton->move(width() - theme::kBottomPanelSideMargin - m_modeButton->width(),
                       (height() - m_modeButton->height()) / 2);
}

void OverviewStrip::poll()
{
    const WaveView::RollHist *h = nullptr;
    double right = 0.0;
    if (m_view->rollHistory(h, right)) {
        update(); // rolling: the strip moves every tick
        return;
    }
    if (!(currentMap() == m_envMap)) {
        update(); // (E) V/div or offset changed: redraw at the new scale
        return;
    }
    double s, w, t;
    if (!m_view->overviewBox(s, w, t))
        return;
    if (s != m_lastStart || w != m_lastWidth || t != m_lastTrig)
        update();
}

bool OverviewStrip::VMap::operator==(const VMap &o) const
{
    for (int c = 0; c < 2; ++c) {
        if (ok[c] != o.ok[c] || (ok[c] && (vdiv[c] != o.vdiv[c] || offs[c] != o.offs[c])))
            return false;
    }
    return true;
}

OverviewStrip::VMap OverviewStrip::currentMap() const
{
    VMap m;
    for (int c = 0; c < 2; ++c)
        m.ok[c] = m_view->channelMap(c, m.vdiv[c], m.offs[c]);
    return m;
}

double OverviewStrip::mapY(const VMap &m, int c, double v) const
{
    // Same formula as the plot: screen divs = (v + offs) / vdiv from the
    // center, 8 divisions over the area height.
    const double top = kTop, bot = height() - kBot;
    const double mid = (top + bot) / 2.0;
    const double y = mid - ((v + m.offs[c]) / m.vdiv[c]) * ((bot - top) / 8.0);
    // Far off-screen values are pulled in just past the edge (clipped
    // there), so huge numbers never reach the painter.
    return qBound(top - 4.0, y, bot + 4.0);
}

double OverviewStrip::fracAt(int x) const
{
    const int gw = width() - kLeft - kRight;
    return gw > 0 ? double(x - kLeft) / gw : 0.0;
}

void OverviewStrip::buildEnvelope()
{
    const qreal dpr = devicePixelRatioF();
    m_env = QPixmap(QSize(qRound(width() * dpr), qRound(height() * dpr)));
    m_env.setDevicePixelRatio(dpr);
    m_env.fill(Qt::transparent);
    m_envSize = size();
    const WaveFrame &rec = m_view->record();
    m_envStamp = m_view->hasRecord() ? rec.stampMs : -1;

    const VMap vm = currentMap();
    m_envMap = vm;
    QPainter e(&m_env);
    e.setRenderHint(QPainter::Antialiasing, true);
    const int gx = kLeft, gw = width() - kLeft - kRight;
    const double top = kTop, bot = height() - kBot;
    if (gw >= 2)
        e.fillRect(QRectF(gx, top, gw, bot - top), theme::color(255, 255, 255, 8));
    // (E) Traces outside the 8 divisions are cut at the area edge, as on
    // the plot.
    e.setClipRect(QRectF(gx, top, gw, bot - top));
    for (int c = 0; c < 2; ++c) {
        const ChannelFrame &cf = rec.ch[c];
        const bool on = m_view->hasRecord() && cf.valid && cf.v.size() > 1 && vm.ok[c];
        if (!on || gw < 2)
            continue;
        e.setOpacity(m_view->traceOpacity(c));
        // Per-column min/max over the record (index space: the strip shows
        // the record edge to edge).
        const int cols = gw;
        const int n = cf.v.size();
        const bool peak = cf.isPeak();
        if (m_singleLine && !peak) {
            const int points = qMin(n, cols + 1);
            const double step = double(n - 1) / (points - 1);
            e.setPen(QPen(theme::channel(c), 1.4));
            drawSingleTrace(e, points, gx, double(gw) / (points - 1), m_view->traceGlow(), [&](int i) {
                const double position = i * step;
                const int a = qMin(int(position), n - 1);
                const double v = cf.v[a] + (cf.v[qMin(a + 1, n - 1)] - cf.v[a]) * (position - a);
                return v;
            }, [&](double v) { return mapY(vm, c, v); });
            continue;
        }
        QVector<double> lo(cols + 1), hi(cols + 1);
        for (int i = 0; i <= cols; ++i) {
            const int a = int(double(i) * (n - 1) / cols);
            const int b = qMax(a, int(double(i + 1) * (n - 1) / cols));
            double l = cf.v[a], h = peak ? cf.vHi[a] : cf.v[a];
            for (int k = a; k <= qMin(b, n - 1); ++k) {
                l = qMin(l, double(cf.v[k]));
                h = qMax(h, double(peak ? cf.vHi[k] : cf.v[k]));
            }
            // Screen y; a flat column still gets 1.5 px so it shows.
            double yh = mapY(vm, c, h), yl = mapY(vm, c, l);
            if (yl - yh < 1.5) {
                const double m = (yh + yl) / 2.0;
                yh = m - 0.75;
                yl = m + 0.75;
            }
            hi[i] = yh;
            lo[i] = yl;
        }
        QPainterPath band;
        band.moveTo(gx, hi[0]);
        for (int i = 1; i <= cols; ++i)
            band.lineTo(gx + i, hi[i]);
        for (int i = cols; i >= 0; --i)
            band.lineTo(gx + i, lo[i]);
        band.closeSubpath();
        if (m_view->traceGlow()) {
            QColor glow = theme::channel(c);
            glow.setAlpha(41);
            e.strokePath(band, QPen(glow, 4.0));
        }
        QColor fill = theme::channel(c);
        fill.setAlpha(77);
        e.fillPath(band, fill);
        e.strokePath(band, QPen(theme::channel(c), 1.4));
    }
}

void OverviewStrip::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter p(this);
    p.setClipRect(rect().adjusted(1, 1, -1, -1));

    const int gx = kLeft, gw = width() - kLeft - kRight;
    double s, w, t;
    const bool haveBox = m_dragging || m_view->overviewBox(s, w, t);
    if (m_dragging) {
        s = m_dragStart;
        w = m_dragWidth;
        t = m_dragTrigger;
    }
    const bool box = haveBox && gw >= 2;
    QFont f(theme::monoFamily());
    f.setPixelSize(9);
    p.setFont(f);
    const QPointF labelPosition(theme::kBottomPanelSideMargin, 10);
    const WaveView::RollHist *h = nullptr;
    double right = 0.0;
    if (m_view->rollHistory(h, right)) {
        paintRoll(p, *h, right);
        p.setPen(theme::color("#94a3b8"));
        p.drawText(labelPosition, fmtTime(h->bucketS * h->n));
    } else {
        const qint64 stamp = m_view->hasRecord() ? m_view->record().stampMs : -1;
        if (m_env.isNull() || m_envSize != size() || m_envStamp != stamp
            || !(currentMap() == m_envMap))
            buildEnvelope();
        // The record picture is fixed: only the box moves.
        p.drawPixmap(0, 0, m_env);
        if (m_view->hasRecord()) {
            const WaveFrame &r = m_view->record();
            const QString n = r.recN >= 1024
                                  ? QString::number(r.recN / 1024) + QLatin1Char('K')
                                  : QString::number(r.recN);
            p.setPen(theme::color("#94a3b8"));
            p.drawText(labelPosition,
                       QStringLiteral("%1 - %2").arg(n, fmtTime(r.recT1 - r.recT0)));
        }
    }

    if (!box) {
        m_lastStart = m_lastWidth = m_lastTrig = -1.0;
        return;
    }
    m_lastStart = s;
    m_lastWidth = w;
    m_lastTrig = t;
    // Box at least 2 px wide so it stays grabbable at deep zoom; the rest
    // of the record is dimmed so the on-screen slice stands out.
    const double bw = qMax(2.0, gw * w);
    const double bx = gx + gw * s;
    const QColor dim = theme::color(4, 9, 18, 140);
    p.fillRect(QRectF(gx, 0, qMax(0.0, bx - gx), height()), dim);
    p.fillRect(QRectF(bx + bw, 0, qMax(0.0, gx + gw - (bx + bw)), height()), dim);
    const QRectF selection(bx + 0.5, 1.5, bw - 1.0, height() - 3.0);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(theme::color("#111b22"), 3.0));
    p.drawRect(selection);
    p.setPen(QPen(theme::color("#e2e8f0"), 1.5));
    p.drawRect(selection);
    if (t >= 0.0 && t <= 1.0) {
        const double tx = gx + gw * t;
        QPolygonF tri;
        tri << QPointF(tx, 7) << QPointF(tx - 5, 0) << QPointF(tx + 5, 0);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(Qt::NoPen);
        p.setBrush(theme::color(0xfb, 0x92, 0x3c));
        p.drawPolygon(tri);
    }
}

void OverviewStrip::paintRoll(QPainter &p, const WaveView::RollHist &h, double right)
{
    // The bands are cached at bucket positions (bucket j ends at x = gx +
    // gw x (j+1)/n, the newest bucket at the right edge) and drawn shifted by
    // the time between the newest bucket and the plot's right edge now.
    const int gx = kLeft, gw = width() - kLeft - kRight;
    const double top = kTop, bot = height() - kBot;
    if (gw < 2 || h.n < 2)
        return;
    const VMap vm = currentMap();
    if (m_rollEnv.isNull() || m_envSize != size() || m_rollGen != h.gen
        || !(vm == m_rollMap)) {
        m_rollMap = vm;
        const qreal dpr = devicePixelRatioF();
        m_rollEnv = QPixmap(QSize(qRound(width() * dpr), qRound(height() * dpr)));
        m_rollEnv.setDevicePixelRatio(dpr);
        m_rollEnv.fill(Qt::transparent);
        m_envSize = size();
        m_env = QPixmap(); // the record cache is stale now
        m_rollGen = h.gen;
        QPainter e(&m_rollEnv);
        e.setRenderHint(QPainter::Antialiasing, true);
        e.setClipRect(QRectF(gx, top, gw, bot - top)); // (E) cut at the area
        const double dx = double(gw) / h.n;
        for (int c = 0; c < 2; ++c) {
            const float *lo = h.lo[c].constData(), *hi = h.hi[c].constData();
            m_rollOn[c] = false;
            for (int j = 0; j < h.n && !m_rollOn[c]; ++j)
                m_rollOn[c] = !std::isnan(lo[j]);
            // (E) Drawn at the plot's V/div and offset, so a channel the
            // plot has turned off (no mapping) is not drawn either.
            if (!m_rollOn[c] || !vm.ok[c])
                continue;
            e.setOpacity(m_view->traceOpacity(c));
            auto map = [&](double v) { return mapY(vm, c, v); };
            if (m_singleLine) {
                e.setPen(QPen(theme::channel(c), 1.0));
                drawSingleTrace(e, h.n, gx + dx / 2.0, dx, m_view->traceGlow(),
                                [&](int j) { return h.line[c][j]; }, map);
                continue;
            }
            // Rebuilt on every roll frame (about 16 f/s), so no wide AA
            // strokes: those took the whole GUI thread down to 10.6 f/s
            // (measured). One plain column per bucket, then the
            // top and bottom edges as thin lines. Gaps (no data) stay empty.
            e.setRenderHint(QPainter::Antialiasing, false);
            const double flat = 0.5; // a flat trace still shows as a line
            QVector<QLineF> cols;
            QVector<QLineF> edges;
            cols.reserve(h.n);
            edges.reserve(2 * h.n);
            for (int j = 0; j < h.n; ++j) {
                if (std::isnan(lo[j]))
                    continue;
                const double x = gx + dx * (j + 0.5);
                const double yh = map(hi[j]) - flat, yl = map(lo[j]) + flat;
                cols.append(QLineF(x, yh, x, yl));
                if (j + 1 < h.n && !std::isnan(lo[j + 1])) {
                    const double x2 = x + dx;
                    edges.append(QLineF(x, yh, x2, map(hi[j + 1]) - flat));
                    edges.append(QLineF(x, yl, x2, map(lo[j + 1]) + flat));
                }
            }
            QColor fill = theme::channel(c);
            fill.setAlpha(77);
            e.setPen(QPen(fill, qMax(1.0, dx)));
            e.drawLines(cols);
            e.setPen(QPen(theme::channel(c), 1.0));
            e.drawLines(edges);
        }
    }
    p.fillRect(QRectF(gx, top, gw, bot - top), theme::color(255, 255, 255, 8));
    const double shift = gw * (h.headS - right) / (h.bucketS * h.n);
    p.save();
    p.setClipRect(QRectF(gx, 0, gw, height()));
    p.drawPixmap(QPointF(shift, 0), m_rollEnv);
    p.restore();
}

void OverviewStrip::mousePressEvent(QMouseEvent *event)
{
    const WaveView::RollHist *h = nullptr;
    double right = 0.0;
    if (m_view->rollHistory(h, right))
        return; // roll: the box stays snapped to the right
    double s, w, t;
    if (event->button() != Qt::LeftButton || event->pos().x() < kLeft
        || event->pos().x() >= width() - kRight || !m_view->overviewBox(s, w, t))
        return;
    const double f = fracAt(event->pos().x());
    const int gw = width() - kLeft - kRight;
    const double halfPx = gw > 0 ? qMax(6.0 / gw, w / 2.0) : w / 2.0;
    m_dragging = true;
    m_dragStart = s;
    m_dragWidth = w;
    m_dragTrigger = t;
    if (std::abs(f - (s + w / 2.0)) > halfPx) {
        // Beside the box: center the view there, then drag from the middle.
        m_grab = w / 2.0;
        m_dragStart = qBound(0.0, f - m_grab, 1.0 - w);
        m_view->overviewMoveTo(m_dragStart, false);
        update();
    } else {
        m_grab = f - s;
    }
    setCursor(Qt::ClosedHandCursor);
    event->accept();
}

void OverviewStrip::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging) {
        m_dragStart = qBound(0.0, fracAt(event->pos().x()) - m_grab, 1.0 - m_dragWidth);
        m_view->overviewMoveTo(m_dragStart, false);
        update();
    } else {
        double s, w, t;
        if (m_view->overviewBox(s, w, t)) {
            const double f = fracAt(event->pos().x());
            const int gw = width() - kLeft - kRight;
            const double halfPx = gw > 0 ? qMax(6.0 / gw, w / 2.0) : w / 2.0;
            setCursor(std::abs(f - (s + w / 2.0)) <= halfPx ? Qt::OpenHandCursor
                                                             : Qt::PointingHandCursor);
        }
    }
    event->accept();
}

void OverviewStrip::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_dragging) {
        m_dragging = false;
        m_view->overviewMoveTo(fracAt(event->pos().x()) - m_grab, true);
        update();
        setCursor(Qt::OpenHandCursor);
        event->accept();
    }
}

void OverviewStrip::wheelEvent(QWheelEvent *event)
{
    // Same pacing and direction as the plot (trackpad fix, 2026-11-20).
    m_view->wheelZoom(event, 0.5);
}
