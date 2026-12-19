#include "startupsplash.h"
#include "core/version.h"
#include "paneldetail.h"
#include "theme.h"

#include <QApplication>
#include <QMouseEvent>
#include <QPainterPath>
#include <QScreen>

namespace {
QPixmap canvas(int width, int height, qreal scale)
{
    QPixmap pixmap(qRound(width * scale), qRound(height * scale));
    pixmap.setDevicePixelRatio(scale);
    pixmap.fill(Qt::transparent);
    return pixmap;
}

QFont lettering(int pixels, QFont::Weight weight)
{
    QFont font = QApplication::font();
    font.setPixelSize(pixels);
    font.setWeight(weight);
    return font;
}

QFont brandFont(int pixels)
{
    QFont font = lettering(pixels, QFont::Bold);
    font.setLetterSpacing(QFont::AbsoluteSpacing, -pixels / 36.0);
    return font;
}

void drawWordmark(QPainter &p, QPoint baseline, bool light)
{
    p.setPen(light ? QColor("#304456") : QColor("#d1dce4"));
    p.drawText(baseline, "DG");
    baseline.rx() += p.fontMetrics().horizontalAdvance("DG");
    p.setPen(light ? QColor("#506c80") : QColor("#94b4c9"));
    p.drawText(baseline, "scope");
}

struct LogoPaths {
    QPainterPath bezel, square, sine;
};

const LogoPaths &logoPaths()
{
    static const LogoPaths paths = [] {
        LogoPaths result;
        auto &[bezel, square, sine] = result;
        // A D-shaped scope bezel with the two traces from the launcher icon.
        bezel.moveTo(20, 7);
        bezel.lineTo(67, 7);
        bezel.arcTo(10, 7, 114, 114, 90, -180);
        bezel.lineTo(20, 121);
        bezel.quadTo(6, 121, 6, 107);
        bezel.lineTo(6, 21);
        bezel.quadTo(6, 7, 20, 7);
        bezel.closeSubpath();
        square.moveTo(21, 52);
        square.lineTo(35, 52);
        square.lineTo(35, 30);
        square.lineTo(57, 30);
        square.lineTo(57, 52);
        square.lineTo(79, 52);
        square.lineTo(79, 30);
        square.lineTo(91, 30);
        sine.moveTo(21, 81);
        sine.cubicTo(28, 61, 36, 61, 43, 81);
        sine.cubicTo(50, 101, 58, 101, 65, 81);
        sine.cubicTo(72, 61, 80, 61, 87, 81);
        sine.cubicTo(92, 94, 97, 99, 102, 94);
        return result;
    }();
    return paths;
}

void emboss(QPainter &p, const QPainterPath &path, bool light, const QColor &face)
{
    // Light from the top left catches the raised edge of the mark.
    const QColor edge = light ? QColor(255,255,255,238) : QColor(216,242,255,135);
    const QColor shadow = light ? QColor(21,39,54,130) : QColor(1,7,12,230);
    p.fillPath(path.translated(.45, 1.02), shadow);
    p.fillPath(path.translated(.2, .55), shadow);
    p.fillPath(path.translated(-.35, -.65), edge);
    const auto rect = path.boundingRect();
    QLinearGradient finish(0, rect.top(), 0, rect.bottom());
    finish.setColorAt(0, face.lighter(124));
    finish.setColorAt(.28, face.lighter(110));
    finish.setColorAt(.62, face.lighter(90));
    finish.setColorAt(1, face.lighter(99));
    p.fillPath(path, finish);
    p.save();
    p.setClipPath(path, Qt::IntersectClip);
    for (int pass = 0; pass < 3; ++pass)
        p.fillRect(rect, panel::caseGrain());
    p.fillPath(path.subtracted(path.translated(.1, .48)), QColor(255,255,255,119));
    p.fillPath(path.subtracted(path.translated(-.1, -.38)), QColor(0,0,0,88));
    p.restore();
}

constexpr int logoSize = 32;
// The bezel is the D. Measure the G from its ink edge, excluding the font bearing.
struct ToolbarMark {
    QPainterPath initial, suffix;

    ToolbarMark()
    {
        const QFont font = brandFont(24);
        const QFontMetrics metrics(font);
        const QRect ink = metrics.tightBoundingRect(QStringLiteral("Gscope"));
        const int baseline = (logoSize - ink.height()) / 2 - ink.top() + 3;
        initial.addText(0, baseline, font, "G");
        const qreal start = logoSize + 2 - initial.boundingRect().left();
        initial.translate(start, 0);
        suffix.addText(start + metrics.horizontalAdvance("G"), baseline, font, "scope");
    }
};

const ToolbarMark &toolbarMark()
{
    static const ToolbarMark mark;
    return mark;
}
} // namespace

ScopeBrand::ScopeBrand(QWidget *parent)
    : QLabel(QLatin1String(DGSCOPE_APP_NAME), parent)
{
    setFixedSize(qCeil(toolbarMark().suffix.boundingRect().right()) + 3, logoSize);
}

void ScopeBrand::paintEvent(QPaintEvent *)
{
    const bool light = theme::color("#293a46").lightness() > 140;
    const qreal scale = devicePixelRatioF();
    if (m_embossed.isNull() || m_light != light || m_embossed.devicePixelRatio() != scale) {
        m_light = light;
        m_embossed = canvas(width(), height(), scale);
        QPainter p(&m_embossed);
        p.setRenderHint(QPainter::Antialiasing);
        const auto &mark = logoPaths();
        const QColor silver(light ? "#4c6372" : "#adbdc5");
        const QColor blue(light ? "#376984" : "#75a1b5");
        auto outline = [&](const QPainterPath &path, qreal weight, const QColor &face) {
            QPainterPathStroker pen;
            pen.setWidth(weight);
            pen.setJoinStyle(Qt::RoundJoin);
            pen.setCapStyle(Qt::RoundCap);
            const auto transform = QTransform::fromScale(logoSize / 128., logoSize / 128.);
            emboss(p, transform.map(pen.createStroke(path)), light, face);
        };
        outline(mark.bezel, 8, silver);
        outline(mark.square, 6.6, blue);
        outline(mark.sine, 6.6, silver);

        const auto &word = toolbarMark();
        emboss(p, word.initial, light, silver);
        emboss(p, word.suffix, light, blue);
    }
    QPainter painter(this);
    painter.drawPixmap(0, 0, m_embossed);
}

QPixmap StartupSplash::logo(qreal scale)
{
    auto image = canvas(128, 128, scale);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    const auto &mark = logoPaths();
    QLinearGradient metal(0, 0, 0, 128);
    metal.setColorAt(0, QColor("#e6f4ff"));
    metal.setColorAt(.5, QColor("#7495ac"));
    metal.setColorAt(1, QColor("#c1d9e7"));
    p.setPen(QPen(QBrush(metal), 6));
    p.setBrush(QColor("#091722"));
    p.drawPath(mark.bezel);
    p.setClipPath(mark.bezel);
    p.setPen(QPen(QColor(84, 134, 160, 68), 1));
    for (int i = 16; i < 128; i += 16) {
        p.drawLine(i, 11, i, 117);
        p.drawLine(10, i, 120, i);
    }
    p.setBrush(Qt::NoBrush);
    auto trace = [&](const QPainterPath &path, QColor color) {
        QColor glow = color;
        glow.setAlpha(30);
        p.setPen(QPen(glow, 11, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(path);
        p.setPen(QPen(color, 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(path);
    };
    trace(mark.square, QColor("#49dcf5"));
    trace(mark.sine, QColor("#ffcf4d"));
    p.end();
    return image;
}

QPixmap StartupSplash::artwork(bool english, qreal scale)
{
    auto image = canvas(560, 250, scale);
    QPainter p(&image);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    const QRectF frame(1, 1, 558, 248);
    QLinearGradient finish(0, 0, 0, 250);
    finish.setColorAt(0, QColor("#354b5b"));
    finish.setColorAt(.35, QColor("#203440"));
    finish.setColorAt(1, QColor("#111e2a"));
    p.setBrush(finish);
    p.setPen(QPen(QColor("#70899b"), 1.5));
    p.drawRoundedRect(frame, 22, 22);
    p.setPen(Qt::NoPen);
    p.setBrush(panel::caseGrain());
    p.drawRoundedRect(frame, 22, 22);

    const QRectF screen(11, 11, 538, 177);
    QRadialGradient light(105, 78, 410);
    light.setColorAt(0, QColor("#17384c"));
    light.setColorAt(1, QColor("#08141e"));
    p.setPen(QPen(QColor("#506777"), 1));
    p.setBrush(light);
    p.drawRoundedRect(screen, 14, 14);
    p.setPen(QPen(QColor(88, 151, 181, 24), 1));
    for (int x = 28; x < 549; x += 28)
        p.drawLine(x, 14, x, 185);
    for (int y = 28; y < 188; y += 28)
        p.drawLine(13, y, 547, y);
    p.drawPixmap(37, 35, logo(scale));

    p.setFont(brandFont(72));
    drawWordmark(p, QPoint(188, 109), false);
    auto small = lettering(13, QFont::DemiBold);
    small.setLetterSpacing(QFont::AbsoluteSpacing, 1.4);
    p.setFont(small);
    p.setPen(QColor("#aec8d7"));
    p.drawText(193, 144, english ? "OSCILLOSCOPE   /   GENERATOR   /   DMM"
                                 : "OSCILLOSCOOP   /   GENERATOR   /   DMM");

    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#ffcf4d"));
    p.drawEllipse(QPointF(33, 217), 4, 4);
    p.setFont(lettering(15, QFont::Medium));
    p.setPen(QColor("#e2eff5"));
    p.drawText(QRect(48, 197, 290, 40), Qt::AlignVCenter,
               english ? QStringLiteral("Loading instruments…") : QStringLiteral("Instrumenten laden…"));
    p.setPen(QColor("#b2ccda"));
    p.drawText(QRect(342, 197, 188, 40), Qt::AlignRight | Qt::AlignVCenter,
               QStringLiteral("v%1   ·   build %2").arg(QLatin1String(DGSCOPE_VERSION)).arg(DGSCOPE_BUILD));
    p.end();
    return image;
}

StartupSplash::StartupSplash(bool english)
    : QSplashScreen(artwork(english, QApplication::primaryScreen()->devicePixelRatio()))
{
    setObjectName("startupSplash");
    setAttribute(Qt::WA_QuitOnClose, false);
    setAttribute(Qt::WA_TranslucentBackground);
}

void StartupSplash::mousePressEvent(QMouseEvent *event)
{
    event->accept();
}
