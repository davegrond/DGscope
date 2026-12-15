#include "theme.h"

#include <QApplication>
#include <QFontDatabase>
#include <QHash>
#include <QIcon>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QPainter>
#include <QPalette>
#include <QRegularExpression>
#include <QSettings>
#include <QStringList>

#include <cmath>

namespace {

theme::Mode activeMode = theme::Mode::Standard;
QHash<QRgb, QColor> colors;
QColor channelColors[2];

struct ColorRule {
    std::initializer_list<QRgb> originals;
    const char *role;
    QRgb variants[int(theme::Mode::DarkMode)];
};

const ColorRule rules[] = {
    // Plot, inputs, surrounding case and control surfaces.
    {{0x0b1120, 0x080d13, 0x060d1b}, "screen", {0x050608, 0xfdfefe, 0x071325, 0x17191d, 0x071710, 0x140b21, 0xfffdf6, 0x000000}},
    {{0x0d1526, 0x0d1726, 0x0e1a2b, 0x131f29, 0x172a39}, "screen", {0x11151b, 0xf5f8fc, 0x0c1c33, 0x22252a, 0x10221a, 0x21142c, 0xfaf6ea, 0x060708}},
    {{0x131d25, 0x222d36, 0x27323c, 0x161f27, 0x17222b}, "panel", {0x181c22, 0xd9e3ed, 0x152846, 0x35383f, 0x18342a, 0x292039, 0xe8dcc5, 0x0a0b0d}},
    {{0x34434e}, "panel", {0x292e36, 0xf4f8fc, 0x274264, 0x4c5059, 0x294a3d, 0x413454, 0xfbf3e5, 0x101216}},
    {{0x202b34, 0x162631, 0x122536, 0x101e28, 0x0c1b27}, "panel", {0x171b21, 0xe7eef6, 0x10213a, 0x292c33, 0x14271f, 0x261b34, 0xeee4d0, 0x07090b}},
    {{0x132034, 0x24313a, 0x101c30}, "button", {0x22272f, 0xf0f4f9, 0x172c48, 0x30343c, 0x1b3329, 0x302341, 0xf7eedc, 0x0e1013}},
    {{0x1a3040, 0x233948, 0x223644, 0x294354, 0x152a36}, "key", {0x262d37, 0xe0e9f3, 0x1a3657, 0x3a404a, 0x1d3d30, 0x3c2a51, 0xece0c8, 0x111418}},
    {{0x314858, 0x293a46, 0x263540}, "key", {0x2d353f, 0xe4edf7, 0x254466, 0x414753, 0x224638, 0x46345b, 0xf1e7d6, 0x15181c}},
    // Button faces, edges, axis and grid lines.
    {{0x536672, 0x637681, 0x647783}, "keyEdge", {0x3a444f, 0xfafbfd, 0x34587a, 0x4b515c, 0x345849, 0x4f3d64, 0xfff9eb, 0x24282e}},
    {{0x394d5a, 0x465863, 0x435463, 0x303f49, 0x374852}, "button", {0x2d363f, 0xeaf0f6, 0x284667, 0x3c414c, 0x284538, 0x3e3052, 0xf5ead7, 0x1a1e23}},
    {{0x2a3a46, 0x2a3943, 0x233642, 0x172a3a, 0x1b2c47}, "key", {0x222a34, 0xd9e5f1, 0x1b3555, 0x313641, 0x1e3a2f, 0x352741, 0xe9dbc0, 0x111419}},
    {{0x4a6374}, "buttonEdge", {0x414c59, 0xcfdfef, 0x3a5e82, 0x515966, 0x3d6050, 0x57426e, 0xecd9b4, 0x292f37}},
    {{0x182630, 0x111b22, 0x111a22, 0x1e3644}, "screen", {0x0b0e13, 0xa2b4c8, 0x0a182a, 0x1d2027, 0x0d1d16, 0x1a1125, 0xb4a387, 0x040507}},
    {{0x1d2c44, 0x1e293b, 0x243449, 0x294454, 0x314958, 0x334651}, "grid", {0x343e4a, 0xc3cfdd, 0x284461, 0x4b515d, 0x355044, 0x473454, 0xd6c7aa, 0x292d33}},
    {{0x495a65, 0x4b5a64, 0x536775, 0x4e6879, 0x3a4b56, 0x566a79, 0x495b68}, "panelEdge", {0x586371, 0x96a8bd, 0x486783, 0x686f7b, 0x507261, 0x705786, 0xa48f6d, 0x3f464f}},
    {{0x708590, 0x7a929f, 0x6b7981, 0x748590, 0xa3b4be}, "textDim", {0x7f8b9b, 0x71869f, 0x6d90ae, 0x858e9d, 0x749780, 0x947ba9, 0x8d7655, 0x626d78}},
    {{0x3b506e, 0x42597e}, "gridAxis", {0x778497, 0x6b819a, 0x678cad, 0x8995a8, 0x719582, 0x8b75a1, 0x887251, 0x464f5d}},
    // Text, including small labels and disabled controls.
    {{0xd3e2ea, 0xeef5fa, 0xc9dde9, 0xe2edf5, 0xc5d8e6, 0xdceaf6, 0xeef8ff, 0xdce8ee,
      0xe2e8f0, 0xdcf7ff, 0xffffff}, "text", {0xf2f5fa, 0x142438, 0xf0f6ff, 0xf3f5f8, 0xf2fbf6, 0xfaf4ff, 0x312518, 0xe8edf4}},
    {{0x94a3b8, 0x9eb6c5, 0xb9c9d6}, "textDim", {0xb9c4d2, 0x3e516b, 0xb9cde3, 0xc5ccd8, 0xbed8ca, 0xd9cbe8, 0x50402f, 0xabb6c4}},
    {{0x64748b, 0x475569, 0x94a5b1, 0x8c9aa8, 0x91a3ae}, "textDim", {0x9ba8ba, 0x4d6078, 0x9db5ce, 0xb4bfce, 0xa3beaf, 0xbdaacb, 0x614e3b, 0x8795a7}},
    // Active controls and status colours keep their meaning.
    {{0x355a6b, 0x245b80, 0x12304a, 0x19485c}, "keyOn", {0x224d73, 0xc4def4, 0x204e7a, 0x345b7a, 0x235478, 0x354d7a, 0xc9def1, 0x163452}},
    {{0x63899c, 0x487da2, 0x334c73, 0x2a6a9e, 0x3b557f, 0x60b4ce, 0x6ccce5}, "keyOnEdge", {0x6498c5, 0x3172a7, 0x71a1ce, 0x83a5c5, 0x76a3bf, 0x9ba8d9, 0x3e6e9a, 0x50749c}},
    {{0x15583f, 0x16634b, 0x155e42, 0x0e2a1a}, "keyOn", {0x164932, 0xc9eadb, 0x16523e, 0x245744, 0x19543b, 0x21513d, 0xcae7d0, 0x103b2a}},
    {{0x1c5c38}, "keyOnEdge", {0x4f8966, 0x50876e, 0x4f9a77, 0x6e9a80, 0x61977a, 0x679879, 0x5e8a68, 0x37684e}},
    {{0xaaf2c9, 0xe7fff0, 0x86efac, 0x4ade80, 0x34d399}, "run", {0x8df5b4, 0x12613e, 0x8bf0b7, 0x9bf2bf, 0x96f0b9, 0x9bedbd, 0x175838, 0x8aefb3}},
    {{0x9c333b, 0x6f222c, 0x512e36, 0x2a0e12}, "keyPressed", {0x672b36, 0xf2c7cf, 0x752e41, 0x71333e, 0x713541, 0x742f4b, 0xf3c9c6, 0x57212a}},
    {{0x5c1c28}, "warning", {0xa95a69, 0xb35367, 0xbd6178, 0xbb7583, 0xbc6e81, 0xc46c94, 0xb45958, 0xa04d5d}},
    {{0xff7581}, "warning", {0xff8891, 0xab1831, 0xff7c88, 0xff8590, 0xff8081, 0xff8493, 0xa72324, 0xff7c91}},
    {{0xfff1f1, 0xbf9ba2, 0xfca5a5, 0xf87171}, "warning", {0xffc7cf, 0x851f36, 0xffc4ce, 0xffcbd3, 0xffccd5, 0xffcadd, 0x8a2c39, 0xffd4db}},
    {{0x2a210e}, "keyPressed", {0x453917, 0xf7ecc8, 0x473b1c, 0x504220, 0x493b19, 0x493620, 0xf5e8b6, 0x2c210e}},
    {{0x6e5a1c}, "keyEdge", {0xa38842, 0x917328, 0xac914f, 0xa58c54, 0xae9152, 0xad8b59, 0x957537, 0x786334}},
    {{0xfacc15, 0xffda57, 0xe6bc42, 0xfde68a, 0xfbbf24}, "channel1", {0xffdc5d, 0x795100, 0xffdc61, 0xffdf70, 0xffe27b, 0xffdc65, 0x745115, 0xffd85b}},
    {{0x38bdf8, 0x56cceb, 0x57c9ed}, "channel2", {0x68d4ff, 0x00608e, 0x69d7ff, 0x7ad8ff, 0x74d9ff, 0x82d7ff, 0x005b83, 0x58cfff}},
    {{0xfb923c}, "trigger", {0xffab68, 0xa33f13, 0xffa969, 0xffb77d, 0xffb474, 0xffaf80, 0x983b12, 0xffa357}},
    // Segment display ink and bezel.
    {{0x72dcff}, "led", {0xe1eff8, 0x005578, 0x84baff, 0xc2e0e5, 0x8af1b7, 0xdbb2ff, 0x874807, 0xa6eafa}},
    {{0x3c7b9f}, "keyEdge", {0x70858f, 0x5b859c, 0x567fc0, 0x718992, 0x498c69, 0x8d66aa, 0xa57946, 0x44637a}},
    {{0xe879c9}, "vdiv", {0xff9fdf, 0x962167, 0xf68fda, 0xffa0e2, 0xfa9bdb, 0xff9adc, 0x8c225f, 0xff95d9}},
    {{0xa78bfa}, "accent", {0xc5adff, 0x6336a0, 0xc4b2ff, 0xcbbaff, 0xc6b0ff, 0xd5bcff, 0x623c8d, 0xbd9dff}},
    {{0x040912}, "screen", {0x050608, 0xe4edf6, 0x081426, 0x191b21, 0x091a11, 0x150d22, 0xf0e2c8, 0x020304}},
};

// Persisted desktop indices predate the Android palettes. Resolve by ID.
constexpr const char *ids[] = {
    "standard", "black", "white", "navy", "darkgray", "forest", "purple", "warmlight", "darkmode",
    "night", "amber", "green", "ocean", "mono", "oled", "plum", "ember"
};
static_assert(sizeof(ids) / sizeof(*ids) == int(theme::Mode::Count));

QJsonObject sharedPalette(theme::Mode mode)
{
    static const auto palettes = [] {
        QHash<QString, QJsonObject> result;
        QFile file(QStringLiteral(":/displays/palettes.json"));
        if (file.open(QIODevice::ReadOnly)) {
            const auto entries = QJsonDocument::fromJson(file.readAll()).array();
            for (const auto &entry : entries) {
                const auto palette = entry.toObject();
                result.insert(palette.value(QStringLiteral("id")).toString(), palette);
            }
        }
        return result;
    }();
    return palettes.value(QLatin1String(ids[int(mode)]));
}

QString channelKey(int index)
{
    return QStringLiteral("appearance/channelColors/%1/%2").arg(int(activeMode)).arg(index);
}

double luminance(const QColor &c)
{
    const auto linear = [](double s) {
        return s <= 0.04045 ? s / 12.92 : std::pow((s + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * linear(c.redF()) + 0.7152 * linear(c.greenF()) + 0.0722 * linear(c.blueF());
}

QColor readableChannelColor(const QColor &choice)
{
    if (!choice.isValid())
        return {};
    const double backgrounds[] = {
        luminance(theme::color("#0b1120")),
        luminance(theme::color("#24313a")),
        luminance(theme::color("#294354"))
    };
    const auto readable = [&backgrounds](const QColor &c) {
        const double ink = luminance(c);
        for (const double background : backgrounds)
            if ((qMax(ink, background) + 0.05) / (qMin(ink, background) + 0.05) < 4.5)
                return false;
        return true;
    };
    if (readable(choice))
        return choice;

    const QColor text = theme::color("#e2e8f0");
    QColor result = text;
    double low = 0, high = 1;
    const auto mix = [](int from, int to, double amount) { return qRound(from + (to - from) * amount); };
    for (int i = 0; i < 12; ++i) {
        const double f = (low + high) / 2;
        const QColor candidate(mix(choice.red(), text.red(), f),
                               mix(choice.green(), text.green(), f),
                               mix(choice.blue(), text.blue(), f));
        if (readable(candidate)) {
            result = candidate;
            high = f;
        } else {
            low = f;
        }
    }
    return result;
}

QString pickFamily(std::initializer_list<QString> candidates)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QStringList families = QFontDatabase::families();
#else
    const QStringList families = QFontDatabase().families();
#endif
    for (const QString &c : candidates)
        if (families.contains(c))
            return c;
    return QString();
}

} // namespace

namespace theme {

void drawInstrumentPlotBackground(QPainter &painter, const QRect &rect)
{
    painter.fillRect(rect, color("#0d1726"));
    painter.setPen(QPen(color(kInstrumentPlotFrame), 1));
    painter.drawRect(rect.adjusted(0, 0, -1, -1));
}

QIcon previewIcon(Mode mode)
{
    const auto palette = sharedPalette(mode);
    QPixmap chip(32, 32);
    chip.fill(Qt::transparent);
    QPainter painter(&chip);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(palette.value("keyEdge").toString()), 2));
    painter.setBrush(QColor(palette.value("screen").toString()));
    painter.drawRoundedRect(QRectF(1, 1, 30, 30), 6, 6);
    painter.setPen(QPen(QColor(palette.value("channel1").toString()), 4, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(7, 11, 25, 11);
    painter.setPen(QPen(QColor(palette.value("channel2").toString()), 4, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(7, 21, 25, 21);
    painter.end();
    return QIcon(chip);
}

Mode fromId(const QString &id, Mode fallback)
{
    for (int i = 0; i < int(Mode::Count); ++i)
        if (id.compare(QLatin1String(ids[i]), Qt::CaseInsensitive) == 0)
            return Mode(i);
    return fallback;
}

Mode selected()
{
    return activeMode;
}

Mode saved()
{
    const int mode = QSettings().value(QStringLiteral("appearance/theme")).toInt();
    return mode >= int(Mode::Standard) && mode < int(Mode::Count) ? Mode(mode) : Mode::Standard;
}

QColor color(const QColor &original)
{
    auto it = colors.constFind(original.rgb());
    if (it == colors.cend())
        return original;
    QColor mapped = *it;
    mapped.setAlpha(original.alpha());
    return mapped;
}

QColor channel(int index, const QColor &original)
{
    return channelColors[index].isValid() ? channelColors[index] : color(original);
}

QColor channel(int index)
{
    return channel(index, index == 0 ? "#facc15" : "#38bdf8");
}

QString channelToken(int index)
{
    return index == 0 ? QStringLiteral("%CH1%") : QStringLiteral("%CH2%");
}

void setChannelColor(int index, const QColor &choice)
{
    if (!choice.isValid())
        return;
    QSettings().setValue(channelKey(index), choice.name());
    channelColors[index] = readableChannelColor(choice);
    qApp->setStyleSheet(stylesheet());
}

void resetChannelColors()
{
    QSettings s;
    for (int index = 0; index < 2; ++index) {
        s.remove(channelKey(index));
        channelColors[index] = QColor();
    }
    qApp->setStyleSheet(stylesheet());
}

QString recolor(const QString &source)
{
    static const QRegularExpression hex(QStringLiteral("#[0-9a-fA-F]{6}(?![0-9a-fA-F])"));
    QString result = source;
    if (source.contains(QLatin1Char('#'))) {
        for (auto matches = hex.globalMatch(source); matches.hasNext();) {
            const auto match = matches.next();
            result.replace(match.capturedStart(), 7, color(QColor(match.captured())).name());
        }
    }
    if (source.contains(QLatin1String("%CH"))) {
        result.replace(channelToken(0), channel(0).name());
        result.replace(channelToken(1), channel(1).name());
        result.replace(QStringLiteral("%CH1_HEADER%"), channel(0, "#ffda57").name());
        result.replace(QStringLiteral("%CH2_HEADER%"), channel(1, "#56cceb").name());
        result.replace(QStringLiteral("%CH2_SUMMARY%"), channel(1, "#57c9ed").name());
    }
    return result;
}

void apply(Mode mode)
{
    activeMode = mode;
    colors.clear();
    const auto palette = sharedPalette(mode);
    for (const auto &rule : rules) {
        if (mode == Mode::Standard)
            break;
        const bool mobile = mode >= Mode::Night;
        QColor mapped = mobile ? QColor(palette.value(QLatin1String(rule.role)).toString()) : QColor();
        if (!mapped.isValid())
            mapped = QColor::fromRgb(rule.variants[mobile ? 0 : int(mode) - 1] | 0xff000000);
        for (const auto original : rule.originals)
            colors.insert(original | 0xff000000, mapped);
    }
    if (mode == Mode::Standard) {
        colors.insert(0xff060d1b, QColor("#010304"));
        colors.insert(0xff0b1120, QColor("#070b0e"));
        colors.insert(0xff0d1726, QColor("#05090b"));
        colors.insert(0xff27323c, QColor("#111619"));
        colors.insert(0xff293a46, QColor("#192125"));
        colors.insert(0xff202b34, QColor("#0f1518"));
        colors.insert(0xff2a3943, QColor("#192329"));
        colors.insert(0xff334651, QColor("#374247"));
        colors.insert(0xff3b506e, QColor("#59666b"));
        colors.insert(0xff72dcff, QColor("#49f6d2"));
        colors.insert(0xff38bdf8, QColor("#24f5dc"));
        colors.insert(0xff56cceb, QColor("#48f5e1"));
        colors.insert(0xfffacc15, QColor("#ffda32"));
    }
    if (mode >= Mode::Night) {
        colors.insert(0xff9c333b, QColor("#89454f"));
        colors.insert(0xfffff1f1, QColor("#fff1f1"));
    }
    // Keep signal, screen and display ink identical on both platforms.
    const auto shared = [&](QRgb token, const char *role) {
        const QColor value(palette.value(QLatin1String(role)).toString());
        if (value.isValid())
            colors.insert(token, value);
    };
    shared(0xff060d1b, "screen");
    shared(0xfffacc15, "channel1");
    shared(0xff38bdf8, "channel2");
    shared(0xff72dcff, "led");
    QSettings s;
    for (int index = 0; index < 2; ++index)
        channelColors[index] = readableChannelColor(QColor(s.value(channelKey(index)).toString()));

    QPalette p;
    p.setColor(QPalette::Window, color("#0b1120"));
    p.setColor(QPalette::WindowText, color("#e2e8f0"));
    p.setColor(QPalette::Base, color("#0d1726"));
    p.setColor(QPalette::AlternateBase, color("#132034"));
    p.setColor(QPalette::Text, color("#e2e8f0"));
    p.setColor(QPalette::Disabled, QPalette::Text, color("#64748b"));
    p.setColor(QPalette::Button, color("#132034"));
    p.setColor(QPalette::ButtonText, color("#e2e8f0"));
    p.setColor(QPalette::Disabled, QPalette::ButtonText, color("#64748b"));
    p.setColor(QPalette::ToolTipBase, color("#0d1726"));
    p.setColor(QPalette::ToolTipText, color("#e2e8f0"));
    p.setColor(QPalette::Link, color("#38bdf8"));
    const bool light = mode == Mode::White || mode == Mode::WarmLight;
    p.setColor(QPalette::Highlight, light ? color("#355a6b") : color("#38bdf8"));
    p.setColor(QPalette::HighlightedText, light ? color("#e2e8f0") : color("#0b1120"));
    p.setColor(QPalette::BrightText, color("#e2e8f0"));
    QApplication::setPalette(p);
    qApp->setStyleSheet(stylesheet());
}

void setRichText(QLabel *label, const QString &text)
{
    label->setProperty("themeText", text);
    const QString themed = recolor(text);
    label->setProperty("themeRenderedText", themed);
    label->setText(themed);
}

void setInlineStyle(QWidget *widget, const QString &style)
{
    widget->setProperty("themeStyle", style);
    widget->setStyleSheet(recolor(style));
}

void refreshInline(QWidget *window)
{
    for (auto *widget : window->findChildren<QWidget *>()) {
        const auto style = widget->property("themeStyle");
        if (style.isValid())
            widget->setStyleSheet(recolor(style.toString()));
        auto *label = qobject_cast<QLabel *>(widget);
        if (label && label->property("themeRenderedText").isValid()
            && label->text() == label->property("themeRenderedText").toString())
            setRichText(label, label->property("themeText").toString());
    }
}

// Picked once. The plot calls monoFamily() on every paint, and
// QFontDatabase::families() builds the whole family list each time.
QString monoFamily()
{
    static const QString family =
        pickFamily({QStringLiteral("IBM Plex Mono"), QStringLiteral("Cascadia Mono"),
                    QStringLiteral("Consolas"), QStringLiteral("Menlo")});
    return family;
}

QFont sansFont()
{
    static const QString family = pickFamily(
        {QStringLiteral("IBM Plex Sans"), QStringLiteral("Segoe UI"),
         QStringLiteral("Helvetica Neue")});
    return QFont(family, 10);
}

QFont monoFont()
{
    return QFont(monoFamily(), 10);
}

QString segmentFamily()
{
    static const QString family = [] {
        const int id = QFontDatabase::addApplicationFont(QStringLiteral(":/displays/zoyi-segments.ttf"));
        return QFontDatabase::applicationFontFamilies(id).value(0, monoFamily());
    }();
    return family;
}

// Compute the stops after palette substitution. This keeps the specular
// highlight visible even in themes that map several greys to the same shade.
static QString keyFace(const char *base, bool lit = false)
{
    const QColor face = color(base);
    const auto shade = [&](int amount) {
        const int tint = amount > 0 ? 255 : 0;
        const auto blend = [&](int value) { return value + (tint - value) * qAbs(amount) / 100; };
        return QColor(blend(face.red()), blend(face.green()), blend(face.blue())).name();
    };
    return QStringLiteral("qlineargradient(x1:0,y1:0,x2:0,y2:1,"
                          "stop:0 %1,stop:0.09 %2,stop:0.48 %3,stop:0.82 %4,stop:0.94 %5,stop:1 %6)")
        .arg(shade(27), shade(14), face.name(), shade(-12), shade(lit ? 12 : -34), shade(lit ? 22 : 14));
}

QString stylesheet()
{
    const QString mono = monoFamily();

    // BISECT-D fixed: full stylesheet restored (crash was missing
    // -DQT_NO_DEBUG/-DQT_*_LIB, not the QSS - see Makefile).
    return recolor(QStringLiteral(R"QSS(
* { outline: none; }

QDialog {
    background: #0b1120;
}
QDialog[instrumentDialog="true"] {
    background: #131d25;
    border: 1px solid #495a65;
}

/* ---------- toolbar (#toolbar: bg, 7px/10px padding, 10px gap) -------- */

QWidget#topbar {
    background: #0b1120;
    border-bottom: 1px solid #1d2c44;
}
QLabel#topbarLabel {
    color: #94a3b8;
    font-size: 11px;
}

QWidget#topbar { background: transparent; border: 0; }
QFrame#toolbarSeparator { background: #4b5a64; border: 0; }
QLabel#scopeBrand {
    background: transparent;
    border: none;
    color: #eef8ff;
    font-weight: bold;
    font-size: 24px;
}
QWidget#topbar QPushButton {
    background: %KEY%;
    border: 1px solid #4b5a64;
    border-top-color: #748590;
    border-bottom-color: #637681;
    border-radius: 7px;
    padding: 2px;
    color: #eef5fa;
    font-size: 11px;
}
QWidget#topbar QPushButton:hover { background: %KEY_HOVER%; border-color: #4e6879; }
QWidget#topbar QPushButton:pressed {
    background: #162631;
    border-color: #4b5a64;
}
QWidget#topbar QPushButton:checked {
    background: %KEY_BLUE%;
    border-color: #60b4ce;
}
QWidget#topbar QPushButton[cls="primary"] { background: %KEY_GREEN%; border-color: %KEY_GREEN_EDGE%; color: #aaf2c9; }
QWidget#topbar QPushButton:disabled {
    background: #293a46;
    border-color: #3a4b56;
    color: #94a5b1;
}
QWidget#scopeDisplay {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #394d5a,stop:0.08 #222d36,stop:0.90 #161f27,stop:1 #334651);
    border: 1px solid #495a65;
    border-top-color: #637681;
    border-bottom-color: #111a22;
    border-radius: 8px;
}
QWidget#scopeDisplayWell {
    background: #080d13;
    border: 2px solid #17222b;
    border-top-color: #060d1b;
    border-left-color: #111a22;
    border-bottom-color: #637681;
    border-radius: 6px;
}
QWidget#scopeScreenHeader {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #152a36,stop:1 #0c1b27);
    border-bottom: 1px solid #334651;
}
QWidget#scopeScreenHeader QLabel { color: #c9dde9; font-size: 11px; }
QWidget#scopeScreenHeader QLabel#scopeScreenChannel { color: %CH1_HEADER%; font-weight: bold; }
QWidget#controlDock[frontPanel="true"] {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #24313a,stop:0.13 #17222b,stop:1 #101e28);
    border: 1px solid #495a65;
    border-top-color: #748590;
    border-bottom-color: #637681;
    border-radius: 6px;
}
QWidget#controlDock[frontPanel="true"] QFrame#scopeAcquisition,
QWidget#controlDock[frontPanel="true"] QWidget#horiz,
QWidget#controlDock[frontPanel="true"] QFrame#frontTriggerCard,
QWidget#controlDock[frontPanel="true"] QFrame#card {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #111a22,stop:0.05 #17222b,stop:0.65 #161f27,stop:0.98 #101e28,stop:1 #24313a);
    border: 1px solid #495a65;
    border-top-color: #111a22;
    border-bottom-color: #637681;
    border-radius: 6px;
}
QWidget#controlDock[frontPanel="true"] QFrame#card[channelNumber="1"] {
    border-top-color: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #334651,stop:0.09 %CH1_HEADER%,stop:0.58 #334651);
}
QWidget#controlDock[frontPanel="true"] QFrame#card[channelNumber="2"] {
    border-top-color: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #334651,stop:0.09 %CH2_HEADER%,stop:0.58 #334651);
}
QWidget#controlDock[frontPanel="true"] QFrame#scopeDetailCard {
    background: #0c1b27;
    border: 1px solid #334651;
    border-top-color: #111a22;
    border-bottom-color: #637681;
    border-radius: 5px;
}
QWidget#controlDock[frontPanel="true"] QStackedWidget#scopeDetails QFrame#card {
    background: #0c1b27;
    border: 0;
}
QWidget#controlDock[frontPanel="true"] QComboBox {
    background: #314858;
    border: 1px solid #4e6879;
    border-radius: 3px;
    padding: 2px 12px 2px 3px;
    font-size: 11px;
}
QWidget#controlDock[frontPanel="true"] QComboBox::drop-down { width: 12px; }
QWidget#controlDock[frontPanel="true"] QFrame#genPanel QPushButton[cls="primary"] {
    background: %KEY_GREEN%; border-color: %KEY_GREEN_EDGE%;
    color: #e7fff0;
}
QSplitter#scopePanelSplitter::handle:vertical {
    background: #334651;
    border-top: 2px solid #162631;
    border-bottom: 2px solid #162631;
}
QSplitter#scopePanelSplitter::handle:vertical:hover { background: #355a6b; }
QWidget[scopeBottomPanel="true"] {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #0c1b27,stop:0.14 #101e28,stop:1 #111a22);
    border: 1px solid #334651;
    border-top-color: #536775;
    border-bottom-color: #182630;
    border-radius: 5px;
}
QWidget#deviceInfoPage { background: #24313a; border: 1px solid #4b5a64; border-radius: 5px; }
QWidget#deviceInfoPage QLineEdit,
QWidget#analysisPanel QSpinBox,
QFrame#genPanel QAbstractSpinBox {
    color: #e2edf5;
    border: 1px solid #314858;
    border-radius: 3px;
    selection-background-color: #355a6b;
}
QFrame#genPanel QAbstractSpinBox QLineEdit {
    color: #e2edf5;
    selection-background-color: #355a6b;
}
QFrame#genPanel QDoubleSpinBox#generatorFrequency QLineEdit { padding: 0; border: 0; }
QWidget#deviceInfoPage QLineEdit { font-size: 11px; padding: 0 3px; }
QWidget#decoderDock QLabel#decoderStatus { color: #b9c9d6; font-size: 11px; }
QWidget#decoderDock QHeaderView::section {
    background: #233948;
    color: #c5d8e6;
    padding: 4px;
    border: 1px solid #294454;
}
QWidget#decoderDock QComboBox { background: #223644; color: #dceaf6; }
QWidget#decoderDock QSpinBox#decoderLinId {
    color: #dceaf6;
    border: 1px solid #495a65;
    border-radius: 3px;
}
QWidget#analysisPanel QPushButton,
QWidget#decoderDock QPushButton,
QPushButton#overviewTraceMode,
QPushButton#measurementBarButton {
    background: %KEY%;
    border: 1px solid #4b5a64;
    border-top-color: #748590;
    border-bottom-color: #637681;
    border-radius: 7px;
    padding: 2px 6px;
    font-size: 11px;
}
QWidget#analysisPanel QPushButton:pressed,
QWidget#decoderDock QPushButton:pressed,
QPushButton#overviewTraceMode:pressed,
QPushButton#measurementBarButton:pressed,
QWidget#controlDock[frontPanel="true"] QPushButton:pressed {
    background: #162631;
    border-color: #4b5a64;
}
QWidget#analysisPanel QPushButton:checked,
QWidget#decoderDock QPushButton:checked,
QPushButton#overviewTraceMode:checked,
QPushButton#measurementBarButton:checked { background: %KEY_GREEN%; border-color: %KEY_GREEN_EDGE%; color: #e7fff0; }
QWidget#controlDock[frontPanel="true"] QPushButton {
    padding: 4px 5px;
    font-size: 11px;
    background: %KEY%;
    border: 1px solid #4b5a64;
    border-top-color: #748590;
    border-bottom-color: #637681;
    border-radius: 7px;
}
QWidget#controlDock[frontPanel="true"] QPushButton:hover {
    background: %KEY_HOVER%;
    border-color: #4e6879;
}
QWidget#controlDock[frontPanel="true"] QPushButton[cls="arrow"],
QWidget#controlDock[frontPanel="true"] QPushButton[cls="iconbtn"] {
    padding: 1px 3px;
    min-height: 19px;
    max-height: 19px;
}
QWidget#controlDock[frontPanel="true"] QPushButton[cls="seg"] {
    padding: 1px 3px;
    min-height: 16px;
    max-height: 16px;
}
QWidget#controlDock[frontPanel="true"] QLabel[cls="val"] {
    padding: 1px 4px;
    min-height: 19px;
}
QWidget#controlDock[frontPanel="true"] QLabel[cls="val"][big="true"] { font-size: 12px; min-height: 19px; }
QWidget#controlDock[frontPanel="true"] QLabel { font-size: 11px; }
QWidget#controlDock[frontPanel="true"] QWidget[functionSettings="true"] QPushButton {
    padding: 2px 8px;
}
QWidget#controlDock[frontPanel="true"] QWidget[systemSettings="true"] QPushButton {
    padding: 2px 6px;
}
QWidget#controlDock[frontPanel="true"] QWidget[functionSettings="true"] QPushButton[cls="arrow"] {
    padding: 1px 3px;
    max-height: 26px;
}
QWidget#controlDock[frontPanel="true"] QWidget[functionSettings="true"] QPushButton[cls="seg"] {
    padding: 2px 5px;
    max-height: 26px;
}
QWidget#controlDock[frontPanel="true"] QWidget[functionSettings="true"] QComboBox {
    padding: 2px 14px 2px 6px;
}
QWidget#controlDock[frontPanel="true"] QLabel#activeScopeFunction {
    padding: 0 10px;
    color: #e2edf5;
    font-size: 13px;
    font-weight: 700;
}
QWidget#controlDock[frontPanel="true"] QLabel#activeScopeFunction[hasSelection="true"] {
    padding-left: 8px;
    background: #1a3040;
    border-left: 2px solid #487da2;
    border-bottom: 1px solid #334651;
}
QWidget#controlDock[frontPanel="true"] QLabel[triggerCaption="true"] { color: #c9dde9; }
QSlider#spectrumPeakSpan::groove:horizontal,
QWidget#scopeBrightnessPage QSlider::groove:horizontal {
    height: 4px;
    background: #0b1120;
    border-radius: 2px;
}
QSlider#spectrumPeakSpan::sub-page:horizontal,
QWidget#scopeBrightnessPage QSlider::sub-page:horizontal {
    background: #487da2;
    border-radius: 2px;
}
QSlider#spectrumPeakSpan::handle:horizontal,
QWidget#scopeBrightnessPage QSlider::handle:horizontal {
    margin: -4px 0;
    width: 10px;
    background: #94a3b8;
    border: 1px solid #495a65;
    border-radius: 3px;
}
QSlider#spectrumPeakSpan:focus::handle:horizontal,
QWidget#scopeBrightnessPage QSlider:focus::handle:horizontal { border-color: #6ccce5; }
QWidget#controlDock[frontPanel="true"] QFrame[channelCard="true"] QPushButton[cls="arrow"] {
    padding: 0;
    min-width: 20px;
    max-width: 20px;
    min-height: 18px;
    max-height: 18px;
}
QWidget#controlDock[frontPanel="true"] QFrame[channelCard="true"] QPushButton[cls="iconbtn"] { padding: 0; }
QWidget#topbar QPushButton#smoothButton:checked,
QWidget#topbar QPushButton#stabilizeButton:checked,
QWidget#topbar QPushButton#audioButton:checked,
QWidget#topbar QPushButton#eyeButton:checked,
QWidget#topbar QPushButton#traceGlowButton:checked,
QWidget#topbar QPushButton#logicLevelsButton:checked,
QWidget#topbar QPushButton#rippleButton:checked {
    background: %KEY_GREEN%; border-color: %KEY_GREEN_EDGE%;
    color: #e7fff0;
}
QWidget#controlDock[frontPanel="true"] QFrame[channelCard="true"] QLabel[cls="val"] {
    font-size: 11px;
    padding: 1px 2px;
}
QWidget#controlDock[frontPanel="true"] QLabel[dialValue="true"],
QWidget#controlDock[frontPanel="true"] QFrame[channelCard="true"] QLabel[dialValue="true"] {
    font-family: "%SEGMENT%";
    font-size: 15px;
    font-weight: normal;
}
QWidget#controlDock[frontPanel="true"] QPushButton[functionIcon="true"] { padding: 0; }
QWidget#controlDock[frontPanel="true"] QPushButton[functionIcon="true"]:hover,
QWidget#controlDock[frontPanel="true"] QPushButton[functionIcon="true"]:focus { border-color: #487da2; }
QWidget#controlDock[frontPanel="true"] QPushButton:checked { background: %KEY_GREEN%; border-color: %KEY_GREEN_EDGE%; }
QWidget#controlDock[frontPanel="true"] QPushButton[pageSelector="true"]:checked {
    background: %KEY_BLUE%;
    color: #eef8ff;
    border-color: #6ccce5;
}
QWidget#controlDock[frontPanel="true"] QPushButton:disabled { color: #8c9aa8; }
QWidget#controlDock[frontPanel="true"] QPushButton[cls="switch"] {
    border-radius: 7px;
    min-width: 31px;
    padding: 2px 3px;
    color: #dce8ee;
}
QWidget#controlDock[frontPanel="true"] QPushButton[cls="switch"]:checked {
    background: %KEY_GREEN%; border-color: %KEY_GREEN_EDGE%;
    color: #e7fff0;
}
QFrame#scopeAcquisition QPushButton#scopeAutoscale {
    border: 1px solid #ff7581;
    border-radius: 7px;
    background: %KEY_RED%;
    color: #fff1f1;
    font-size: 10px;
    font-weight: bold;
    padding: 0;
}
QFrame#scopeAcquisition QPushButton#scopeAutoscale:hover { border-color: #fff1f1; }
QFrame#scopeAcquisition QPushButton#scopeAutoscale:pressed { background: #6f222c; }
QFrame#scopeAcquisition QPushButton#scopeAutoscale:disabled {
    background: #512e36;
    border-color: #5c1c28;
    color: #bf9ba2;
}

/* .btn ------------------------------------------------------------------ */

QPushButton {
    background: #132034;
    border: 1px solid #243449;
    border-radius: 5px;
    padding: 5px 12px;
    color: #e2e8f0;
    font-size: 13px;
}
QPushButton:hover {
    border-color: #334c73;
}
QPushButton:pressed {
    background: #1b2c47;
}
QPushButton:disabled {
    background: #0d1726;
    border-color: #1d2c44;
    color: #64748b;
}
QPushButton[cls="primary"] {
    background: #0e2a1a;
    border-color: #1c5c38;
    color: #86efac;
}
QPushButton[cls="toggled"], QPushButton#smoothButton:checked,
QPushButton#stabilizeButton:checked, QPushButton#stableTriggerButton:checked {
    background: #12304a;
    border-color: #2a6a9e;
}
/* Same specificity as the cls rules, so it must come after them, or a
   disabled primary button looks live (test pass 1, bug 3). */
QPushButton[cls]:disabled {
    background: #0d1726;
    border-color: #1d2c44;
    color: #64748b;
}

/* port picker (.val / .dropdown look) ----------------------------------- */

/* Same face as the toolbar buttons, so the pickers sit in the bar instead
   of reading as two dark form fields. */
QComboBox#portCombo,
QComboBox#bufferCombo {
    background: #222d36;
    border: 1px solid #334651;
    border-top-color: #4b5a64;
    border-radius: 7px;
    padding: 2px 2px 2px 7px;
    color: #eef5fa;
    font-family: "%MONO%";
    font-size: 12px;
}
QComboBox#portCombo:hover,
QComboBox#bufferCombo:hover {
    background: #2a3943;
    border-color: #4e6879;
}
QComboBox#portCombo:focus,
QComboBox#bufferCombo:focus {
    border-color: #8fc4e8;
}
QComboBox#portCombo::drop-down,
QComboBox#bufferCombo::drop-down {
    border: none;
    width: 18px;
}
QComboBox#portCombo::down-arrow,
QComboBox#bufferCombo::down-arrow {
    width: 7px;
    height: 4px;
    background: #cfdce8;
    border: none;
    border-radius: 1px;
}
QComboBox QAbstractItemView {
    background: #101c30;
    border: 1px solid #243449;
    border-radius: 6px;
    padding: 4px;
    color: #e2e8f0;
    selection-background-color: #1b2c47;
    selection-color: #e2e8f0;
    outline: none;
}

/* chips (.chip / .chip.state) ------------------------------------------- */

QLabel[cls="chip"] {
    background: #0d1726;
    border: 1px solid #1d2c44;
    border-radius: 5px;
    padding: 4px 10px;
    color: #94a3b8;
    font-family: "%MONO%";
    font-size: 11px;
}
QLabel#stateChip {
    background: #0d1726;
    border: 1px solid #1d2c44;
    border-radius: 5px;
    padding: 4px 10px;
    color: #94a3b8;
    font-family: "%MONO%";
    font-size: 11px;
    font-weight: 700;
    min-width: 92px;
}
/* Preserve the green acquisition status across palettes, including Night. */
QLabel#stateChip[cls="ok"] {
    background: rgb(14,42,26);
    border-color: rgb(28,92,56);
    color: rgb(134,239,172);
}
QLabel#stateChip[cls="stop"] {
    background: #2a0e12;
    border-color: #5c1c28;
    color: #fca5a5;
}
QLabel#stateChip[cls="wait"] {
    background: #2a210e;
    border-color: #6e5a1c;
    color: #fde68a;
}

/* placeholder + console -------------------------------------------------- */

QDockWidget {
    color: #94a3b8;
    titlebar-close-icon: none;
    titlebar-normal-icon: none;
}
QDockWidget::title {
    background: #0d1726;
    border-top: 1px solid #1d2c44;
    padding: 4px 10px 4px 10px;
    font-size: 11px;
}
QPlainTextEdit#console {
    background: #0e1a2b;
    border: 1px solid #1d2c44;
    border-radius: 7px;
    padding: 6px;
    color: #e2e8f0;
    font-family: "%MONO%";
    font-size: 12px;
    selection-background-color: #1b2c47;
}
QLineEdit#cmdInput {
    background: #0b1120;
    border: 1px solid #1d2c44;
    border-radius: 4px;
    padding: 3px 8px;
    color: #e2e8f0;
    font-family: "%MONO%";
    font-size: 12px;
}
QLineEdit#cmdInput:focus {
    border-color: #2a6a9e;
}

/* control dock + horizontal bar ------------------------------------------ */

QWidget#controlDock {
    background: #0b1120;
    border-right: 1px solid #1d2c44;
}
QFrame#card, QFrame#sumCard {
    background: #132034;
    border: 1px solid #1d2c44;
    border-radius: 7px;
}
QFrame#sumCard:hover {
    border-color: #3b557f;
}
QPushButton[cls="collapseTab"] {
    background: transparent;
    border: 0;
    padding: 0 2px;
    color: #94a3b8;
    font-size: 10px;
    letter-spacing: 1px;
    text-transform: uppercase;
}
QPushButton[cls="collapseTab"]:hover {
    color: #e2e8f0;
}
QLabel[cls="sumBig"] {
    color: #e2e8f0;
    font-family: "%MONO%";
    font-size: 14px;
}
QLabel[cls="sumSm"] {
    color: #94a3b8;
    font-family: "%MONO%";
    font-size: 10px;
}
QLabel[cls="sumHint"] {
    color: #475569;
    font-size: 9px;
    margin-top: 3px;
}
QLabel[cls="cardTitle"] {
    color: #94a3b8;
    font-size: 11px;
    font-weight: 700;
    letter-spacing: 1px;
}
QLabel[cls="dim"] {
    color: #64748b;
    font-size: 10px;
}
QLabel[cls="rowLabel"], QLabel[cls="barLabel"] {
    color: #94a3b8;
    font-size: 10px;
}
QLabel[cls="barLabel"] {
    font-size: 11px;
    letter-spacing: 1px;
}
QLabel[cls="val"],
QLabel[valueSurface="true"],
QWidget#deviceInfoPage QLineEdit,
QWidget#analysisPanel QSpinBox,
QWidget#analysisPanel QSpinBox QLineEdit,
QWidget#decoderDock QSpinBox#decoderLinId,
QWidget#decoderDock QSpinBox#decoderLinId QLineEdit,
QFrame#genPanel QAbstractSpinBox,
QFrame#genPanel QAbstractSpinBox QLineEdit,
QWidget#controlDock[frontPanel="true"] QFrame#genPanel QComboBox {
    background: #0b1120;
}
QLabel[valueSurface="true"] { padding: 0 6px; }
QLabel[cls="val"] {
    padding: 3px 6px;
    font-size: 13px;
}
QLabel[cls="val"][big="true"] {
    font-size: %SCOPE_READOUT_PX%px;
    padding: 7px 6px;
}
QPushButton[cls="arrow"] {
    min-width: 24px;
    max-width: 24px;
    min-height: 24px;
    padding: 0;
    font-size: 10px;
    color: #94a3b8;
}
QPushButton[cls="iconbtn"] {
    background: transparent;
    border: 1px solid #1d2c44;
    border-radius: 4px;
    padding: 2px 6px;
    color: #94a3b8;
}
QPushButton[cls="iconbtn"]:hover {
    color: #e2e8f0;
    border-color: #3b557f;
}
QPushButton[cls="seg"] {
    background: #0d1726;
    border: 1px solid #243449;
    border-radius: 0;
    padding: 4px 6px;
    color: #94a3b8;
    font-size: 11px;
}
QPushButton[cls="seg"]:checked {
    background: #12304a;
    color: #e2e8f0;
}
QPushButton[cls="switch"] {
    background: #1b2c47;
    border: 1px solid #243449;
    border-radius: 9px;
    padding: 1px 8px;
    color: #94a3b8;
    font-size: 10px;
    font-weight: 700;
}
QPushButton[cls="switch"]:checked {
    background: #155e42;
    border-color: #1c5c38;
    color: #86efac;
}
QWidget#horiz {
    background: #0b1120;
    border-bottom: 1px solid #1d2c44;
}
QFrame#instrumentScreenHeader, QFrame[instrumentCard="true"] {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #202b34,stop:0.12 #24313a,stop:1 #222d36);
    border: 1px solid #4b5a64;
    border-top-color: #111a22;
    border-bottom-color: #637681;
    border-radius: 6px;
}
QFrame[instrumentCard="true"] QFrame#card {
    background: #24313a;
    border: 0;
}
QFrame#generatorDivider { background: #334651; }
QFrame#scopeSettingGroup {
    background: #24313a;
    border: 1px solid #334651;
    border-radius: 4px;
}
QLabel#scopeSettingLabel { font-size: 12px; }
QLabel#toolTitle {
    color: #eef5fa;
    font-size: 17px;
    font-weight: 700;
}
QFrame[toolBlock="true"] {
    background: #162631;
    border: 1px solid #334651;
    border-radius: 9px;
}
QLabel[blockTitle="true"] {
    color: #56cceb;
    font-size: 13px;
    font-weight: 700;
    border-left: 3px solid #6ccce5;
    padding-left: 7px;
}
QLabel[resultTitle="true"] { color: #86efac; border-left-color: #34d399; }
QLabel[toolField="true"] {
    color: #b9c9d6;
    font-size: 12px;
    font-weight: 600;
}
QLabel[toolField="true"][toolCompact="true"] { font-size: 10px; }
QLabel[toolFormula="true"] {
    background: #0d1726;
    color: #facc15;
    border: 1px solid #334651;
    border-radius: 5px;
    padding: 8px 10px;
    font-size: 14px;
}
QLabel[toolTable="true"] {
    background: #0d1726;
    border: 1px solid #334651;
    border-radius: 5px;
    color: #e2edf5;
    padding: 8px;
    font-size: 13px;
}
QLabel[toolNote="true"] {
    color: #b9c9d6;
    font-size: 12px;
    padding: 2px 1px;
}
QLabel[toolNote="true"][toolHelp="true"] { color: #9eb6c5; }
QWidget#toolsetPage QLineEdit, QLabel[toolDisplay="true"] {
    background: #0d1726;
    color: #e2edf5;
    border: 1px solid #4e6879;
    border-radius: 6px;
    padding: 6px;
    font-size: 18px;
}
QWidget#toolsetPage QLineEdit:focus { border-color: #6ccce5; }
QLabel[toolDisplay="true"] {
    background: #080d13;
    color: #86efac;
    border-color: #1c5c38;
    font-size: 23px;
    font-weight: bold;
}
QLabel[toolDisplay="true"][toolCompact="true"] {
    font-size: 17px;
    padding: 3px 5px;
}
QFrame#scopeSettingGroup QLineEdit {
    background: #0d1726;
    border: 1px solid #4e6879;
    border-radius: 3px;
    padding: 1px 3px;
    font-size: 11px;
}
QFrame#scopeSettingGroup QLineEdit:disabled { color: #8c9aa8; }
QFrame[instrumentCard="true"] QComboBox {
    background: #314858;
    border: 1px solid #4e6879;
    border-radius: 3px;
    padding: 2px 6px;
    color: #e2edf5;
    min-height: 20px;
}
QFrame[instrumentCard="true"] QComboBox:disabled { color: #8c9aa8; }
QFrame[instrumentCard="true"] QPushButton,
QFrame#instrumentScreenHeader QPushButton {
    background: %KEY%;
    border: 1px solid #4b5a64;
    border-top-color: #748590;
    border-bottom-color: #637681;
    border-radius: 7px;
    padding: 3px 8px;
    color: #eef5fa;
    font-size: 12px;
}
QFrame[instrumentCard="true"] QPushButton:hover,
QFrame#instrumentScreenHeader QPushButton:hover { background: %KEY_HOVER%; border-color: #4e6879; }
QFrame[instrumentCard="true"] QPushButton:checked {
    background: %KEY_GREEN%; border-color: %KEY_GREEN_EDGE%;
    color: #e7fff0;
}
QFrame[instrumentCard="true"] QPushButton[pageSelector="true"]:checked {
    background: %KEY_BLUE%;
    border-color: #6ccce5;
    color: #eef8ff;
}
QFrame[instrumentCard="true"] QPushButton[cls="primary"] {
    background: %KEY_GREEN%; border-color: %KEY_GREEN_EDGE%;
    color: #e7fff0;
}
QFrame[instrumentCard="true"] QPushButton:pressed,
QFrame#instrumentScreenHeader QPushButton:pressed {
    background: #162631;
    border-color: #4b5a64;
}
QFrame[instrumentCard="true"] QPushButton:disabled,
QFrame#instrumentScreenHeader QPushButton:disabled {
    background: #293a46;
    border-color: #3a4b56;
    color: #94a5b1;
}
QFrame[instrumentCard="true"] QPushButton[instrumentStep="true"] { padding: 1px; }
QFrame#instrumentScreenHeader QLabel[cls="cardTitle"] {
    font-size: 15px;
}
QLabel#scopeNotice {
    background: #132034;
    color: #e2e8f0;
    padding: 8px 12px;
}
QScrollArea, QScrollArea > QWidget > QWidget#controlDock, QWidget#generatorSurface {
    background: #0b1120;
}

/* status bar ------------------------------------------------------------- */

QStatusBar#status {
    background: #0b1120;
    border-top: 1px solid #1d2c44;
    color: #94a3b8;
    font-size: 11px;
    min-height: 26px;
}
QStatusBar#status::item {
    border: none;
}
QStatusBar#status QLabel {
    color: #94a3b8;
    padding: 0 7px;
}

/* thin scrollbars -------------------------------------------------------- */

QScrollBar:vertical {
    background: transparent;
    width: 8px;
    margin: 0;
}
QScrollBar::handle:vertical {
    background: #243449;
    border-radius: 4px;
    min-height: 24px;
}
QScrollBar::handle:vertical:hover {
    background: #334c73;
}
QScrollBar:horizontal {
    background: transparent;
    height: 8px;
    margin: 0;
}
QScrollBar::handle:horizontal {
    background: #243449;
    border-radius: 4px;
    min-width: 24px;
}
QScrollBar::add-line, QScrollBar::sub-line {
    width: 0;
    height: 0;
}
QScrollBar::add-page, QScrollBar::sub-page {
    background: transparent;
}

/* bottom row + measurement card ------------------------------------------ */

QWidget#bottomRow QLabel[scopeSummary="true"] {
    padding: 3px 7px;
    background: #294354;
    border-radius: 3px;
    color: #c9dde9;
    font-size: 11px;
}
QWidget#bottomRow QLabel#scopeSummaryCh1 { color: %CH1_HEADER%; }
QWidget#bottomRow QLabel#scopeSummaryCh2 { color: %CH2_SUMMARY%; }
QWidget#bottomRow QPushButton { font-size: 11px; padding: 3px 7px; }
/* Marker buttons sit with the measurement values, not in the toolbar. */
QWidget#bottomRow QPushButton[markerButton="true"] {
    background: %KEY%;
    border: 1px solid #4b5a64;
    border-top-color: #748590;
    border-bottom-color: #637681;
    border-radius: 7px;
    padding: 1px;
}
QWidget#bottomRow QPushButton[markerButton="true"]:hover {
    background: %KEY_HOVER%;
    border-color: #4e6879;
}
QWidget#bottomRow QPushButton[markerButton="true"]:checked {
    background: %KEY_BLUE%;
    border-color: #60b4ce;
}
QPushButton[cls="measMath"] {
    background: %KEY%;
    border: 1px solid #4b5a64;
    border-top-color: #748590;
    border-bottom-color: #637681;
    border-radius: 4px;
    color: #e2e8f0;
    font-size: 11px;
    font-weight: 700;
    padding: 2px 7px;
}
QPushButton[cls="measMath"]:hover { color: #e2e8f0; border-color: #3b557f; }
QPushButton[cls="measMath"]:checked {
    color: #eef8ff;
    border-color: #6ccce5;
    background: %KEY_BLUE%;
}
QFrame#measCard {
    background: #132034;
    border: 1px solid #1d2c44;
    border-radius: 7px;
}
QFrame#measSep {
    background: #1d2c44;
}
QLabel[cls="measCh"] {
    font-size: 11px;
    font-weight: 700;
    letter-spacing: 1px;
}
QLabel[cls="measItem"] {
    color: #e2e8f0;
    font-family: "%MONO%";
    font-size: 15px;
}
QLabel[cls="measItem"]:hover {
    color: #f87171;
}
QLabel[cls="measStat"] {
    color: #cbd5e1;
    font-family: "%MONO%";
    font-size: 11px;
}
QLabel[cls="measStatTag"] {
    color: #94a3b8;
    font-family: "%MONO%";
    font-size: 11px;
}
QLabel[cls="measStatHead"] {
    color: #64748b;
    font-size: 10px;
    letter-spacing: 1px;
}
QPushButton[cls="measAdd"] {
    background: transparent;
    border: 1px solid #1d2c44;
    border-radius: 3px;
    color: #64748b;
    font-size: 10px;
    padding: 2px 5px;
    min-width: 0;
}
QPushButton[cls="measAdd"]:hover {
    color: #e2e8f0;
    border-color: #3b557f;
}
QPushButton[cls="measAdd"]:checked {
    color: #4ade80;
    border-color: #2f6f4f;
}

/* menus + tooltips (.dropdown) ------------------------------------------- */

QMenu {
    background: #101c30;
    border: 1px solid #243449;
    border-radius: 6px;
    padding: 5px;
    color: #e2e8f0;
}
QMenu::item {
    padding: 6px 24px;
    border-radius: 4px;
}
QMenu#appearanceThemeMenu::item { padding: 3px 14px 3px 26px; }
QMenu#appearanceThemeMenu::item:checked { font-weight: bold; background: #355a6b; }
QMenu::item:selected {
    background: #1b2c47;
}
QTabBar#meterSettingsTabs::tab {
    background: #0d1726;
    border: 1px solid #243449;
    border-radius: 4px;
    color: #e2e8f0;
    padding: 6px 12px;
}
QTabBar#meterSettingsTabs::tab:selected {
    background: #12304a;
    border-color: #3a85ba;
}
QTableWidget#decoderEvents {
    background: #0d1726;
    alternate-background-color: #101c30;
    border: 1px solid #243449;
    gridline-color: #243449;
    color: #e2e8f0;
    selection-background-color: #12304a;
    selection-color: #e2e8f0;
}
QTableWidget#decoderEvents QHeaderView::section {
    background: #132034;
    color: #e2e8f0;
    border: none;
    border-right: 1px solid #243449;
    border-bottom: 1px solid #243449;
    padding: 4px 7px;
}
/* Numeric display faces share an inset bezel and remain editable. */
QLabel[cls="val"], QLabel[valueSurface="true"],
QWidget#deviceInfoPage QLineEdit[numericDisplay="true"],
QAbstractSpinBox, QFrame#genPanel QAbstractSpinBox,
QWidget#analysisPanel QSpinBox, QWidget#decoderDock QSpinBox#decoderLinId,
QComboBox[numericDisplay="true"],
QWidget#controlDock[frontPanel="true"] QComboBox[numericDisplay="true"],
QFrame[instrumentCard="true"] QComboBox[numericDisplay="true"],
QWidget#decoderDock QComboBox[numericDisplay="true"] {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #060d1b,stop:0.14 #17222b,stop:0.46 #0b1120,stop:1 #101e28);
    border: 1px solid #3c7b9f;
    border-top-color: %DISPLAY_BORDER_TOP%;
    border-radius: 4px;
    color: #72dcff;
    font-family: "%SEGMENT%";
    font-weight: normal;
}
QAbstractSpinBox QLineEdit, QFrame#genPanel QAbstractSpinBox QLineEdit,
QWidget#analysisPanel QSpinBox QLineEdit, QWidget#decoderDock QSpinBox#decoderLinId QLineEdit {
    background: #0b1120;
    color: #72dcff;
    font-family: "%SEGMENT%";
}
QAbstractSpinBox:focus, QFrame#genPanel QAbstractSpinBox:focus,
QWidget#analysisPanel QSpinBox:focus, QWidget#decoderDock QSpinBox#decoderLinId:focus {
    border-color: #6ccce5;
}
QWidget#controlDock[frontPanel="true"] QPushButton[mainAction="true"]:enabled,
QWidget#decoderDock QPushButton[mainAction="true"]:enabled,
QWidget#analysisPanel QPushButton[mainAction="true"]:enabled,
QFrame[instrumentCard="true"] QPushButton[mainAction="true"]:enabled {
    border-left-color: #487da2;
    border-right-color: #487da2;
}
QPushButton#generatorSet:enabled { background: %KEY_BLUE%; border-color: #487da2; }
QPushButton#generatorSet:enabled:hover { background: #355a6b; border-color: #7a929f; }
QPushButton#generatorSet:enabled:pressed { background: #172a39; }
QWidget#controlDock[frontPanel="true"] QPushButton[functionIcon="true"]:disabled,
QWidget#controlDock[frontPanel="true"] QPushButton[pageSelector="true"]:disabled {
    background: #293a46;
    color: #94a5b1;
    border-color: #3a4b56;
}
QWidget#controlDock[frontPanel="true"] QPushButton[pageSelector="true"]:pressed,
QWidget#decoderDock QPushButton[mainAction="true"]:pressed,
QWidget#analysisPanel QPushButton[mainAction="true"]:pressed {
    background: #162631;
    border-color: #4b5a64;
}
QFrame[instrumentCard="true"] QPushButton[pageSelector="true"]:pressed,
QFrame[instrumentCard="true"] QPushButton[mainAction="true"]:pressed {
    background: #162631;
    border-color: #4b5a64;
}
QWidget#controlDock[frontPanel="true"] { background: #0b1120; border: none; }
QWidget#controlDock[frontPanel="true"] QFrame#scopeAcquisition,
QWidget#controlDock[frontPanel="true"] QWidget#horiz,
QWidget#controlDock[frontPanel="true"] QFrame#frontTriggerCard,
QWidget#controlDock[frontPanel="true"] QFrame#instrumentKeys,
QWidget#controlDock[frontPanel="true"] QFrame#card[channelCard="true"] {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #202b34,stop:1 #0b1120);
    border: 1px solid #495a65; border-radius: 10px;
}
QWidget#controlDock[frontPanel="true"] QFrame#card[channelNumber="1"] { border-top-color: %CH1_HEADER%; }
QWidget#controlDock[frontPanel="true"] QFrame#card[channelNumber="2"] { border-top-color: %CH2_HEADER%; }
QWidget#controlDock[frontPanel="true"] QFrame#card[channelCard="true"] QLabel[cls="cardTitle"],
QWidget#controlDock[frontPanel="true"] QFrame#scopeAcquisition QLabel[cls="cardTitle"] {
    font-size: 15px; font-weight: bold;
}
QWidget#controlDock[frontPanel="true"] QFrame#card[channelCard="true"] QLabel { font-size: 13px; }
QWidget#controlDock[frontPanel="true"] QFrame#card[channelCard="true"] QPushButton {
    font-size: 13px; font-weight: bold; border-radius: 6px;
}
QWidget#controlDock[frontPanel="true"] QFrame#card[channelCard="true"] QLabel[dialValue="true"] {
    font-size: 21px; border-color: #495a65;
}
QWidget#controlDock[frontPanel="true"] QFrame#card[channelCard="true"] QLabel[cls="val"] {
    color: #72dcff; background: #060d1b;
}
QWidget#controlDock[frontPanel="true"] QPushButton[panelKey="true"] {
    border-radius: 8px; border: 1px solid #637681;
    font-size: 13px; font-weight: bold; padding: 0;
}
QWidget#controlDock[frontPanel="true"] QPushButton[panelKey="true"]:checked {
    background: %KEY%; border-color: #38bdf8;
}
QWidget#controlDock[frontPanel="true"] QPushButton#panelRun:checked { background: %KEY%; border-color: #34d399; }
QWidget#controlDock[frontPanel="true"] QPushButton#scopeAutoscale:enabled {
    background: %KEY_RED%; border: 2px solid #ff7581;
}
QWidget#controlDock[frontPanel="true"] QFrame#card[channelNumber="1"] QPushButton:checked {
    color: %CH1%; border: 2px solid %CH1%; background: #293a46;
}
QWidget#controlDock[frontPanel="true"] QFrame#card[channelNumber="2"] QPushButton:checked {
    color: %CH2%; border: 2px solid %CH2%; background: #293a46;
}
QFrame#measCard { background: #060d1b; border: 1px solid #495a65; border-radius: 9px; }
QLabel[cls="measCh"] { font-size: 14px; }
QFrame#measSep { background: #495a65; }
QToolTip {
    background: #0d1726;
    border: 1px solid #243449;
    border-radius: 4px;
    color: #e2e8f0;
    padding: 4px 8px;
}
)QSS")
        .replace(QStringLiteral("%MONO%"), mono)
        .replace(QStringLiteral("%SEGMENT%"), segmentFamily())
        .replace(QStringLiteral("%SCOPE_READOUT_PX%"), QString::number(kScopeReadoutPixels)))
        .replace(QStringLiteral("%KEY%"), keyFace("#2a3943"))
        .replace(QStringLiteral("%KEY_HOVER%"), keyFace("#394d5a"))
        .replace(QStringLiteral("%KEY_BLUE%"), keyFace("#245b80", true))
        .replace(QStringLiteral("%KEY_GREEN%"), keyFace("#16634b", true))
        .replace(QStringLiteral("%KEY_RED%"), keyFace("#9c333b", true))
        .replace(QStringLiteral("%KEY_GREEN_EDGE%"), color("#34d399").name())
        .replace(QStringLiteral("%DISPLAY_BORDER_TOP%"), selected() == Mode::Standard
            ? QStringLiteral("#487da2") : color("#3c7b9f").lighter(120).name());
}

} // namespace theme
