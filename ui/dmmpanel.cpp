#include "dmmpanel.h"

#include "displaycombo.h"
#include "theme.h"
#include "paneldetail.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QTimer>
#include <QtMath>
#include <QVBoxLayout>

#include <cmath>
#include <limits>

namespace {

// dmm::Function order (include/openosc/measurement/dmm/function.hpp).
struct Fn {
    const char *label;
    const char *cmd;
    const char *unit;
    const char *display = nullptr;
};
constexpr Fn kFns[] = {
    {"V DC", "CONF:VOLT:DC", "V"},       {"V AC", "CONF:VOLT:AC", "V"},
    {"Ohm", "CONF:RES", "Ohm"},          {"Cont", "CONF:CONT", "Ohm", "Continuïteit"},
    {"Diode", "CONF:DIOD", "V"},         {"Cap", "CONF:CAP", "F", "Capaciteit"},
    {"A DC", "CONF:CURR:DC", "A"},       {"A AC", "CONF:CURR:AC", "A"},
    {"mV DC", "CONF:MVOL:DC", "V"},      {"mV AC", "CONF:MVOL:AC", "V"},
    {"mA DC", "CONF:MCUR:DC", "A"},      {"mA AC", "CONF:MCUR:AC", "A"},
    {"Temp", "CONF:TEMP", "C"},
};
constexpr int kFnCount = int(sizeof kFns / sizeof *kFns);
constexpr int kContinuityFunction = 3;
constexpr double kContinuityOhms = 30.0;
// OpenOSC's default voltage-warning limits, so the app warns at the same
// points as the meter screen.
constexpr double kVoltageWarnDc = 60.0;
constexpr double kVoltageWarnAc = 30.0;
// dBm reference: 1 mW in 50 ohm, so 0.2236 V RMS is 0 dBm.
constexpr double kDbmReferenceVolts = 0.223607;

// DataStatus order (include/openosc/data/status.hpp).
const char *const kHealth[] = {"OK", "GEEN DATA", "BEZIG", "ONGELDIGE WAARDE",
                               "NIET ONDERSTEUND", "ONGELDIG PAKKET", "OVERBELASTING",
                               "VEROUDERD", "I/O-FOUT"};

QString functionLabel(const Fn &fn)
{
    return QCoreApplication::translate("DmmPanel", fn.display ? fn.display : fn.label);
}

// "12.345 m" style: mantissa 1..999, 5 significant digits.
QString siText(double v, QString *prefix, double *factor = nullptr)
{
    struct P { double f; const char *p; };
    static const P ps[] = {{1e9, "G"}, {1e6, "M"}, {1e3, "k"}, {1.0, ""},
                           {1e-3, "m"}, {1e-6, "u"}, {1e-9, "n"}, {1e-12, "p"}};
    const double a = std::abs(v);
    const P *use = &ps[3];
    if (a > 0.0) {
        for (const P &p : ps)
            if (a >= p.f * 0.9999) {
                use = &p;
                break;
            }
        if (a < 1e-12)
            use = &ps[7];
    }
    if (factor)
        *factor = use->f;
    const double m = v / use->f;
    const double am = std::abs(m);
    const int dec = am >= 100.0 ? 2 : am >= 10.0 ? 3 : 4;
    *prefix = QString::fromLatin1(use->p);
    return QString::number(m, 'f', dec);
}

} // namespace

// Rolling trend of the primary reading, autoscaled, newest on the right.
class DmmTrend : public QWidget {
public:
    explicit DmmTrend(QWidget *parent, bool compact = false) : QWidget(parent), m_compact(compact)
    {
        setMinimumHeight(compact ? 28 : 140);
    }
    void push(double v)
    {
        m_pts.append(v);
        if (m_pts.size() > 600)
            m_pts.remove(0, m_pts.size() - 600);
        update();
    }
    void clear()
    {
        m_pts.clear();
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        theme::drawInstrumentPlotBackground(p, rect());
        const QRectF plot = m_compact ? QRectF(rect()).adjusted(1, 1, -2, -2)
                                     : QRectF(rect()).adjusted(68, 10, -14, -10);
        if (plot.isEmpty())
            return;
        p.setPen(QPen(theme::color(theme::kInstrumentPlotGrid), 1));
        for (int i = 1; i < 4; ++i)
            p.drawLine(QPointF(plot.left(), plot.top() + plot.height() * i / 4),
                       QPointF(plot.right(), plot.top() + plot.height() * i / 4));
        if (!m_compact) {
            for (int i = 1; i < 8; ++i) {
                const double x = plot.left() + plot.width() * i / 8;
                p.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
            }
            p.setPen(QPen(theme::color(theme::kInstrumentPlotFrame), 1));
            p.drawRect(plot);
        }
        double lo = std::numeric_limits<double>::infinity(), hi = -lo;
        for (double v : m_pts)
            if (std::isfinite(v)) {
                lo = std::min(lo, v);
                hi = std::max(hi, v);
            }
        if (!(hi >= lo))
            return;
        if (hi - lo < 1e-12) {
            hi += 0.5 * std::max(std::abs(hi), 1e-6);
            lo -= 0.5 * std::max(std::abs(lo), 1e-6);
        }
        const double pad = (hi - lo) * 0.08;
        lo -= pad;
        hi += pad;
        QPainterPath path;
        bool pen = false;
        const int n = m_pts.size();
        const double timeSpan = m_compact ? 29.0 : qMax(59, n - 1);
        for (int i = 0; i < n; ++i) {
            const double v = m_pts.at(i);
            if (!std::isfinite(v)) {
                pen = false;
                continue;
            }
            const double x = plot.right() - (n - 1 - i) * plot.width() / timeSpan;
            const double y = plot.top() + (hi - v) / (hi - lo) * plot.height();
            if (pen)
                path.lineTo(x, y);
            else
                path.moveTo(x, y);
            pen = true;
        }
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(QPen(theme::color("#facc15"), 1.5));
        p.drawPath(path);
        if (m_compact)
            return;
        p.setPen(theme::color("#94a3b8"));
        QString pre;
        const QString hiT = siText(hi, &pre) + QLatin1Char(' ') + pre;
        const QString loT = siText(lo, &pre) + QLatin1Char(' ') + pre;
        const int lh = p.fontMetrics().height();
        const qreal labelWidth = plot.left() - theme::kPlotLabelGap - 4;
        const auto label = [&](qreal y, const QString &text) {
            p.drawText(QRectF(4, y - lh / 2.0, labelWidth, lh), Qt::AlignRight | Qt::AlignVCenter, text);
        };
        label(plot.top(), hiT);
        label(plot.bottom(), loT);
    }

private:
    QVector<double> m_pts;
    bool m_compact;
};

class DmmReadout : public QLabel {
public:
    DmmReadout(int valuePixels, int unitPixels, QWidget *parent)
        : QLabel(parent), m_digits(theme::segmentFamily()), m_units(theme::monoFont())
    {
        m_digits.setPixelSize(valuePixels);
        m_units.setPixelSize(unitPixels);
        setObjectName(QStringLiteral("dmmReadout"));
        setProperty("valueSurface", true);
    }

    void setReading(const QString &value, const QString &unit)
    {
        m_value = value;
        m_unit = unit;
        setText(unit.isEmpty() ? value : value + QLatin1Char(' ') + unit);
    }

    // Above the meter's warning threshold the digits turn red, like the
    // warning colour on the meter's own DMM screen.
    void setWarning(bool on)
    {
        if (m_warning == on)
            return;
        m_warning = on;
        update();
    }

    QSize sizeHint() const override
    {
        const QRectF digits = QFontMetricsF(m_digits).tightBoundingRect(m_value);
        const QRectF unit = QFontMetricsF(m_units).tightBoundingRect(m_unit);
        return QSize(qCeil(digits.width() + unitGap() + unit.width()) + 24,
                     qCeil(qMax(digits.height(), unit.height())) + 16);
    }

    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        QFrame::paintEvent(event);
        QPainter painter(this);
        panel::glass(painter, rect());
        painter.setPen(theme::color(m_warning ? "#f87171" : "#72dcff"));
        const QRectF digits = QFontMetricsF(m_digits).tightBoundingRect(m_value);
        const QRectF unit = QFontMetricsF(m_units).tightBoundingRect(m_unit);
        const QPointF center = QRectF(contentsRect()).center();
        const double left = center.x() - (digits.width() + unitGap() + unit.width()) / 2.0;
        painter.setFont(m_digits);
        panel::digits(painter, QPointF(left - digits.left(), center.y() - digits.center().y()), m_value);
        if (!m_unit.isEmpty()) {
            painter.setFont(m_units);
            painter.drawText(QPointF(left + digits.width() + unitGap() - unit.left(),
                                     center.y() - unit.center().y()), m_unit);
        }
    }

private:
    double unitGap() const { return m_unit.isEmpty() ? 0.0 : m_units.pixelSize() / 3.0; }
    QFont m_digits;
    QFont m_units;
    QString m_value;
    QString m_unit;
    bool m_warning = false;
};

class DmmBarGraph : public QWidget {
public:
    explicit DmmBarGraph(QWidget *parent) : QWidget(parent)
    {
        setMinimumHeight(56);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setObjectName(QStringLiteral("dmmBarGraph"));
        setAccessibleName(tr("Balkgrafiek actuele meting"));
    }

    void setReading(double value, double range, const QString &unit)
    {
        m_value = value;
        m_range = range;
        m_unit = unit;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        const QColor background = theme::color("#0d1726");
        painter.fillRect(rect(), background);
        const double left = 8.0;
        const double right = width() - 8.0;
        // The readout already shows the sign, so this is a plain level from
        // zero at the left to full scale at the right.
        const double ratio = std::isfinite(m_value) && m_range > 0.0
            ? qBound(0.0, std::abs(m_value) / m_range, 1.0) : 0.0;
        constexpr int segments = 40;
        const double fillEnd = left + (right - left) * ratio;
        const double segment = (right - left) / segments;
        // Four steps of the theme's accent, from a dim tint at the zero line
        // to the full accent at full scale. Mixing into the bar's own
        // background keeps every step readable on the light themes too, and
        // no step fades into the next: the bar reads as four bands.
        constexpr int bands = 4;
        // Empty cells keep the band's tint but sink into the bar. On the light
        // themes the dark themes' wash leaves no visible track at all, so the
        // upper bands would disappear; the tint is mixed in more strongly
        // there.
        const int emptyAlpha = background.lightness() > 128 ? 70 : 38;
        const QColor accent = theme::color("#38bdf8");
        QColor step[bands];
        for (int i = 0; i < bands; ++i) {
            const double amount = 0.42 + 0.19 * i;
            step[i] = QColor::fromRgbF(background.redF() + (accent.redF() - background.redF()) * amount,
                                       background.greenF() + (accent.greenF() - background.greenF()) * amount,
                                       background.blueF() + (accent.blueF() - background.blueF()) * amount);
        }
        for (int i = 0; i < segments; ++i) {
            const double x = left + segment * i;
            // The colour follows the position on the scale: dim at zero, the
            // full accent at full scale.
            const double level = (i + 0.5) / segments;
            const QColor &color = step[qMin(bands - 1, int(level * bands))];
            const QRectF cell(x, 8, qMax(1.0, segment - 2.0), height() - 34);
            QColor dimmed = color;
            dimmed.setAlpha(emptyAlpha);
            painter.fillRect(cell, dimmed);

            const double litEnd = qMin(cell.right(), fillEnd);
            if (cell.left() >= litEnd)
                continue;
            painter.fillRect(QRectF(cell.left(), cell.top(), litEnd - cell.left(), cell.height()), color);
        }

        constexpr int subdivisionsPerLabel = 10;
        const int tickTop = height() - 24;
        QFont labelFont = theme::sansFont();
        labelFont.setPixelSize(13);
        painter.setFont(labelFont);
        const QFontMetrics metrics(labelFont);
        QString prefix;
        double factor = 1.0;
        if (m_range > 0.0)
            siText(m_range, &prefix, &factor);
        const QString unit = prefix + m_unit;
        for (int i = 0; i <= segments; ++i) {
            const bool major = i % subdivisionsPerLabel == 0;
            const double fraction = double(i) / segments;
            const int x = qRound(left + (right - left) * fraction);
            painter.setPen(theme::color(major ? "#94a3b8" : "#64748b"));
            painter.drawLine(x, tickTop, x, tickTop + (major ? 7 : 4));
            if (!major || m_range <= 0.0)
                continue;
            const double value = fraction * m_range / factor;
            QString label = QLocale().toString(value, 'g', 4);
            if (!unit.isEmpty())
                label += QLatin1Char(' ') + unit;
            const int labelWidth = metrics.horizontalAdvance(label) + 4;
            const int labelX = qBound(2, x - labelWidth / 2, qMax(2, width() - labelWidth - 2));
            painter.setPen(theme::color("#e2e8f0"));
            painter.drawText(QRect(labelX, tickTop + 8, labelWidth, height() - tickTop - 8),
                             Qt::AlignHCenter | Qt::AlignVCenter, label);
        }
    }

private:
    double m_value = 0.0;
    double m_range = 0.0;
    QString m_unit;
};

DmmPanel::DmmPanel(QWidget *parent, bool compact, bool largeDisplay)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("dmmPanel"));
    auto *root = new QVBoxLayout(this);
    const int horizontalMargin = largeDisplay ? 18 : (compact ? 4 : 24);
    const int verticalMargin = largeDisplay ? 14 : (compact ? 3 : 18);
    root->setContentsMargins(horizontalMargin, verticalMargin, horizontalMargin, verticalMargin);
    root->setSpacing(largeDisplay ? 9 : (compact ? 3 : 12));

    // Readout.
    auto *top = new QHBoxLayout;
    m_func = new QLabel(QStringLiteral("--"), this);
    m_func->setProperty("cls", QStringLiteral("cardTitle"));
    if (!compact)
        top->addWidget(m_func);
    else
        m_func->hide();
    if (!largeDisplay)
        top->addStretch(1);
    m_flags = new QLabel(this);
    m_flags->setTextFormat(Qt::RichText);
    top->addWidget(m_flags);
    if (!compact)
        root->addLayout(top);

    auto *big = new QHBoxLayout;
    if (compact && !largeDisplay) {
        m_functions = new QComboBox(this);
        m_functions->setAccessibleName(tr("Meetfunctie"));
        for (const auto &fn : kFns)
            m_functions->addItem(functionLabel(fn));
        connect(m_functions, QOverload<int>::of(&QComboBox::activated), this, [this](int i) {
            set(QString::fromLatin1(kFns[i].cmd));
            m_trend->clear();
        });
        big->addWidget(m_functions, 1);
        big->addSpacing(7);
    } else if (!compact && !largeDisplay) {
        big->addStretch(1);
    }
    m_readout = new DmmReadout(largeDisplay ? 80 : (compact ? 26 : 96),
                               largeDisplay ? 38 : (compact ? 17 : 44), this);
    setReadout(QStringLiteral("-----"));
    if (largeDisplay)
        m_readout->setMinimumHeight(94);
    big->addWidget(m_readout);
    if (largeDisplay) {
        // The bar shares the readout row: without a negative half it only
        // shows the level, so it fits next to the display at the same height.
        m_barGraph = new DmmBarGraph(this);
        m_barGraph->setMinimumHeight(m_readout->minimumHeight());
        big->addSpacing(14);
        big->addWidget(m_barGraph, 1);
    } else if (!compact) {
        big->addStretch(1);
    }
    root->addLayout(big);

    m_second = new QLabel(this);
    m_second->setProperty("valueSurface", true);
    m_second->setAlignment(Qt::AlignCenter);
    QFont f2 = theme::monoFont();
    f2.setPixelSize(compact ? 11 : 22);
    f2.setBold(false);
    m_second->setFont(f2);
    if (compact) {
        top->addWidget(m_second);
        if (largeDisplay)
            top->addStretch(1);
        root->addLayout(top);
        m_flags->setVisible(largeDisplay);
        m_second->hide();
    } else {
        root->addWidget(m_second);
    }

    // Function selection in the instrument screen uses one row.
    auto *functionRow = largeDisplay ? new QHBoxLayout : nullptr;
    auto *functionGrid = !compact && !largeDisplay ? new QGridLayout : nullptr;
    if (functionRow)
        functionRow->setSpacing(5);
    if (functionGrid)
        functionGrid->setSpacing(6);
    for (int i = 0; (functionRow || functionGrid) && i < kFnCount; ++i) {
        const QString label = functionLabel(kFns[i]);
        auto *button = new QPushButton(label, this);
        button->setObjectName(QStringLiteral("dmmFunction%1").arg(i));
        button->setProperty("cls", QStringLiteral("seg"));
        button->setCheckable(true);
        button->setAccessibleName(label);
        button->setToolTip(tr("Meetfunctie %1").arg(label));
        if (largeDisplay) {
            button->ensurePolished();
            button->setMinimumWidth(qMax(54, button->fontMetrics().horizontalAdvance(label) + 18));
        } else {
            button->setMinimumWidth(78);
        }
        connect(button, &QPushButton::clicked, this, [this, i, button, largeDisplay] {
            if (largeDisplay)
                button->setChecked(i == m_fn);
            set(QString::fromLatin1(kFns[i].cmd));
            if (m_trend)
                m_trend->clear();
        });
        if (functionRow)
            functionRow->addWidget(button, 1);
        else
            functionGrid->addWidget(button, i / 7, i % 7);
        m_fnButtons << button;
    }
    if (functionGrid)
        root->addLayout(functionGrid);

    // Range, hold, rel, secondary, temperature unit, stats, log.
    auto *row = new QHBoxLayout;
    row->setSpacing(largeDisplay ? 7 : (compact ? 3 : 8));
    auto *extra = compact ? new QHBoxLayout : row;
    if (compact)
        extra->setSpacing(largeDisplay ? 7 : 3);
    if (largeDisplay)
        row->addWidget(new QLabel(tr("Bereik"), this));
    m_auto = new QPushButton(tr("Auto"), this);
    m_auto->setProperty("cls", QStringLiteral("seg"));
    m_auto->setCheckable(true);
    m_auto->setToolTip(tr("Automatisch meetbereik. Kies een bereik om handmatig te meten."));
    connect(m_auto, &QPushButton::clicked, this,
            [this](bool on) { set(QStringLiteral("AUTO %1").arg(on ? 1 : 0)); });
    row->addWidget(m_auto);
    m_range = new DisplayCombo(this);
    m_range->setToolTip(tr("Handmatig meetbereik"));
    m_range->setMinimumWidth(compact ? 63 : 110);
    connect(m_range, QOverload<int>::of(&QComboBox::activated), this,
            [this](int idx) { set(QStringLiteral("RANG %1").arg(idx + 1)); });
    row->addWidget(m_range);
    if (compact) {
        const auto addStep = [this, row](const QString &text, const QString &label, int step) {
            auto *button = new QPushButton(text, this);
            button->setProperty("instrumentStep", true);
            button->setFixedWidth(24);
            button->setToolTip(label);
            button->setAccessibleName(label);
            row->addWidget(button);
            connect(button, &QPushButton::clicked, this, [this, step] {
                const int next = m_range->currentIndex() + step;
                if (next >= 0 && next < m_range->count())
                    set(QStringLiteral("RANG %1").arg(next + 1));
            });
        };
        addStep(QStringLiteral("−"), tr("Lager meetbereik"), -1);
        addStep(QStringLiteral("+"), tr("Hoger meetbereik"), 1);
    }
    if (largeDisplay)
        row->addSpacing(10);
    m_hold = new QPushButton(compact ? tr("HOLD") : tr("Vasthouden"), this);
    m_rel = new QPushButton(tr("Rel"), this);
    m_freq = new QPushButton(tr("Hz"), this);
    for (QPushButton *b : {m_hold, m_rel, m_freq}) {
        b->setProperty("cls", QStringLiteral("seg"));
        b->setCheckable(true);
        row->addWidget(b);
    }
    m_hold->setToolTip(tr("Houd de huidige meetwaarde vast"));
    m_rel->setToolTip(tr("Relatief meten: gebruik de huidige meetwaarde als nulpunt"));
    m_freq->setToolTip(tr("Toon de frequentie als tweede meetwaarde"));
    connect(m_hold, &QPushButton::clicked, this,
            [this](bool on) { set(QStringLiteral("SYST:DMM:HOLD %1").arg(on ? 1 : 0)); });
    connect(m_rel, &QPushButton::clicked, this,
            [this](bool on) { set(QStringLiteral("SYST:DMM:REL %1").arg(on ? 1 : 0)); });
    connect(m_freq, &QPushButton::clicked, this, [this](bool on) {
        set(on ? QStringLiteral("FUNC2 FREQ") : QStringLiteral("FUNC2 NONE"));
    });
    if (largeDisplay) {
        for (auto *button : {m_auto, m_hold, m_rel, m_freq})
            button->setMinimumWidth(60);
        m_range->setMinimumWidth(108);
        row->addStretch();
    }
    m_tunit = new QComboBox(this);
    m_tunit->addItems({QStringLiteral("°C"), QStringLiteral("°F")});
    m_tunit->setToolTip(tr("Eenheid voor de temperatuurweergave"));
    connect(m_tunit, QOverload<int>::of(&QComboBox::activated), this, [this](int i) {
        set(QStringLiteral("SYST:DMM:TEMP:UNIT %1").arg(i ? QStringLiteral("F") : QStringLiteral("C")));
    });
    auto *temperature = largeDisplay ? row : extra;
    temperature->addWidget(m_tunit);
    m_thermocouple = new QComboBox(this);
    m_thermocouple->setObjectName(QStringLiteral("thermocoupleType"));
    m_thermocouple->setAccessibleName(tr("Thermokoppeltype"));
    m_thermocouple->setToolTip(tr("Thermokoppeltype voor temperatuurmetingen"));
    m_thermocouple->addItems({QStringLiteral("B"), QStringLiteral("E"), QStringLiteral("J"), QStringLiteral("K"),
                             QStringLiteral("N"), QStringLiteral("R"), QStringLiteral("S"), QStringLiteral("T")});
    m_thermocouple->setEnabled(false);
    m_thermocouple->setCurrentIndex(-1);
    m_thermocouple->setPlaceholderText(QStringLiteral("\u2014"));
    if (compact)
        m_thermocouple->setFixedWidth(37);
    connect(m_thermocouple, QOverload<int>::of(&QComboBox::activated), this, [this](int i) {
        set(QStringLiteral("SYST:DMM:TEMP:TYPE %1").arg(m_thermocouple->itemText(i)));
        request(TType, QStringLiteral("SYST:DMM:TEMP:TYPE?"));
    });
    temperature->addWidget(m_thermocouple);
    if (!compact)
        row->addStretch(1);
    auto *reset = new QPushButton(compact ? tr("Wis statistiek") : tr("Statistieken wissen"), this);
    connect(reset, &QPushButton::clicked, this,
            [this] { set(QStringLiteral("SYST:DMM:STAT:RES")); });
    extra->addWidget(reset);
    m_log = new QPushButton(compact ? tr("Log CSV") : tr("Loggen naar CSV"), this);
    m_log->setProperty("mainAction", true);
    m_log->setCheckable(true);
    m_log->setToolTip(tr("Schrijf elke nieuwe meetwaarde naar een CSV-bestand"));
    connect(m_log, &QPushButton::toggled, this, &DmmPanel::toggleLog);
    extra->addWidget(m_log);
    m_filter = new QPushButton(tr("Filter"), this);
    m_filter->setCheckable(true);
    m_filter->setChecked(QSettings().value(QStringLiteral("dmm/filter"), false).toBool());
    m_filter->setToolTip(tr("Toon 0 en pauzeer grafiek en CSV bij ontbrekende data of bij spanning "
                            "onder 50 mV in V-stand en 5 mV in mV-stand."));
    connect(m_filter, &QPushButton::toggled, this, [this](bool on) {
        QSettings().setValue(QStringLiteral("dmm/filter"), on);
        if (m_active && !m_lastResult.isEmpty())
            applyResult(m_lastResult);
        else
            poll();
    });
    extra->addWidget(m_filter);
    if (largeDisplay) {
        root->insertLayout(0, functionRow);
        root->insertLayout(1, row);
    } else {
        if (compact)
            extra->addStretch();
        root->addLayout(row);
        if (compact)
            root->addLayout(extra);
    }

    m_stats = new QLabel(QStringLiteral("--"), this);
    m_stats->setTextFormat(Qt::RichText);
    if (!largeDisplay)
        root->addWidget(m_stats);

    m_trend = new DmmTrend(this, compact && !largeDisplay);
    m_trend->setObjectName(QStringLiteral("dmmTrend"));
    if (largeDisplay)
        m_trend->setMaximumHeight(300);
    root->addWidget(m_trend, 1);
    if (largeDisplay) {
        extra->insertWidget(0, m_stats);
        extra->insertStretch(1);
        root->addLayout(extra);
        root->addStretch(1);
    }

    m_timer = new QTimer(this);
    m_timer->setTimerType(Qt::PreciseTimer);
    m_timer->setInterval(80);
    connect(m_timer, &QTimer::timeout, this, &DmmPanel::poll);
    m_continuityTimeout = new QTimer(this);
    m_continuityTimeout->setSingleShot(true);
    m_continuityTimeout->setInterval(850);
    connect(m_continuityTimeout, &QTimer::timeout, this, [this] { setContinuity(false); });
}

void DmmPanel::setActive(bool on)
{
    setEnabled(on);
    if (m_active == on)
        return;
    setContinuity(false);
    m_active = on;
    m_lastResult.clear();
    if (on) {
        m_fn = -1;
        m_lastSeq = 0;
        m_filtered = false;
        m_trendGap = false;
        m_continuitySeq = 0;
        theme::setRichText(m_stats, QStringLiteral("--"));
        request(TRes, QStringLiteral("SYST:DMM:RES?"));
        request(TUnit, QStringLiteral("SYST:DMM:TEMP:UNIT?"));
        m_thermocouple->setEnabled(false);
        m_thermocouple->setCurrentIndex(-1);
        request(TType, QStringLiteral("SYST:DMM:TEMP:TYPE?"));
        m_statsClock.start();
        m_timer->start();
    } else {
        m_timer->stop();
        setReadout(QStringLiteral("-----"));
        if (m_barGraph)
            m_barGraph->setReading(0.0, 0.0, {});
        m_second->clear();
        m_flags->clear();
        if (m_log->isChecked())
            m_log->setChecked(false);
    }
}

void DmmPanel::request(Tag tag, const QString &cmd)
{
    emit wantRequest(tag, cmd, false, QStringLiteral("dmm-%1").arg(tag));
}

void DmmPanel::setContinuity(bool closed)
{
    if (!closed)
        m_continuityTimeout->stop();
    if (closed != m_continuityClosed) {
        m_continuityClosed = closed;
        emit continuityChanged(closed);
    }
}

void DmmPanel::poll()
{
    if (!m_active)
        return;
    request(TRes, QStringLiteral("SYST:DMM:RES?"));
    if (m_statsClock.elapsed() >= 1000) {
        m_statsClock.restart();
        request(TStat, QStringLiteral("SYST:DMM:STAT?"));
    }
}

void DmmPanel::set(const QString &cmd)
{
    if (!m_active)
        return;
    if (cmd.startsWith(QLatin1String("CONF:")))
        setContinuity(false);
    m_lastResult.clear();
    emit wantSet(m_prefixed && !cmd.startsWith(QLatin1String("SYST:")) ? QStringLiteral("DMM:") + cmd : cmd);
    request(TRes, QStringLiteral("SYST:DMM:RES?"));
}

void DmmPanel::setReadout(const QString &value, const QString &unit)
{
    m_readout->setReading(value, unit);
}

QString DmmPanel::unitFor(int fn) const
{
    if (fn < 0 || fn >= kFnCount)
        return QString();
    if (fn == 12)
        return m_tunit->currentIndex() ? QStringLiteral("deg F") : QStringLiteral("deg C");
    return QString::fromLatin1(kFns[fn].unit);
}

void DmmPanel::onReply(int tag, const QString &text)
{
    if (!m_active)
        return;
    switch (tag) {
    case TRes:
        m_resultAge.start();
        if (text != m_lastResult) {
            m_lastResult = text;
            applyResult(text);
        }
        break;
    case TStat:
        applyStats(text);
        break;
    case TRanges:
        applyRanges(text);
        break;
    case TUnit: {
        const QSignalBlocker b(m_tunit);
        m_tunit->setCurrentIndex(text.contains(QLatin1Char('F')) ? 1 : 0);
        break;
    }
    case TType: {
        const int index = m_thermocouple->findText(text.trimmed().toUpper(), Qt::MatchExactly);
        m_thermocouple->setCurrentIndex(index);
        m_thermocouple->setEnabled(index >= 0);
        break;
    }
    default:
        break;
    }
}

// SYST:DMM:RES? = fn,primary,health,secondary,qty2,rangeIdx,auto,hold,rel,seq,ts
bool DmmPanel::toolReading(QString &unit, double &value, QString &label) const
{
    if (!m_active || !m_resultAge.isValid() || m_resultAge.elapsed() > 2000 || m_filtered)
        return false;
    const auto p = m_lastResult.split(QLatin1Char(','));
    if (p.size() < 10 || p.at(2).trimmed() != "0" || p.at(7).trimmed() != "0"
        || p.at(8).trimmed() != "0")
        return false; // unhealthy, held or relative
    bool ok = false;
    const int fn = p.at(0).toInt(&ok);
    if (!ok || (fn != 14 && (fn < 0 || fn >= kFnCount)))
        return false;
    value = p.at(1).toDouble(&ok);
    if (!ok || !std::isfinite(value))
        return false;
    unit = fn == 14 ? QStringLiteral("A") : unitFor(fn);
    if (unit == "Ohm")
        unit = QStringLiteral("Ω");
    if (unit == "deg C")
        unit = QStringLiteral("°C");
    label = fn == 14 ? tr("Stroomlus") : functionLabel(kFns[fn]);
    return true;
}

void DmmPanel::applyResult(const QString &text)
{
    const QStringList p = text.split(QLatin1Char(','));
    if (p.size() < 10)
        return;
    bool ok = false;
    const int fn = p.at(0).toInt(&ok);
    if (!ok)
        return;
    if (fn != m_fn) {
        m_fn = fn;
        m_ranges.clear();
        m_range->clear();
        request(TRanges, QStringLiteral("SYST:DMM:RANG:LIST?"));
        if (m_trend)
            m_trend->clear();
    }
    for (int i = 0; i < m_fnButtons.size(); ++i)
        m_fnButtons.at(i)->setChecked(i == fn);
    if (m_functions)
        m_functions->setCurrentIndex(fn >= 0 && fn < kFnCount ? fn : -1);
    m_func->setText(fn >= 0 && fn < kFnCount ? functionLabel(kFns[fn]).toUpper()
                                             : tr("ONBEKENDE FUNCTIE"));

    const double v = p.at(1).toDouble(&ok);
    const bool valueOk = ok;
    const int health = p.at(2).toInt();
    const QString unit = unitFor(fn);
    const double noiseLimit = fn == 0 || fn == 1 ? 0.050 : fn == 8 || fn == 9 ? 0.005 : 0.0;
    const bool filtered = m_filter->isChecked() && (health == 1 || health == 7
        || (health == 0 && ok && std::isfinite(v) && std::abs(v) < noiseLimit));
    m_filtered = filtered;
    double logged = std::numeric_limits<double>::quiet_NaN();
    if (filtered) {
        setReadout(QStringLiteral("0"), unit);
    } else if (health == 6) {
        setReadout(QStringLiteral("OL"), unit);
    } else if (ok && std::isfinite(v)) {
        if (fn == 12) { // temperature: no SI prefix
            setReadout(QString::number(v, 'f', 1), unit);
        } else {
            QString prefix;
            const QString value = siText(v, &prefix);
            setReadout(value, prefix + unit);
        }
        logged = v;
    } else {
        setReadout(QStringLiteral("-----"), unit);
    }

    // AC voltage also shows its level in dBm at 50 ohm, beside the
    // frequency when the meter reports one.
    const bool acVoltage = fn == 1 || fn == 9;
    QString second;
    const double v2 = p.at(3).toDouble(&ok);
    if (!filtered && ok && std::isfinite(v2) && p.at(4).toInt() == 5) {
        QString pre;
        second = siText(v2, &pre) + QLatin1Char(' ') + pre + QStringLiteral("Hz");
    }
    if (acVoltage && !filtered && health == 0 && valueOk && std::isfinite(v) && v > 0.0) {
        const double dbm = 20.0 * std::log10(v / kDbmReferenceVolts);
        if (std::isfinite(dbm)) {
            const QString level = tr("%1 dBm").arg(QString::number(dbm, 'f', 2));
            second = second.isEmpty() ? level + tr(" bij 50 ohm") : second + QStringLiteral("  ·  ") + level;
        }
    }
    if (!second.isEmpty()) {
        m_second->setText(second);
        m_second->show();
    } else {
        m_second->clear();
        if (m_functions || m_barGraph)
            m_second->hide();
    }

    const int rIdx = p.at(5).toInt();
    if (m_barGraph) {
        const double value = filtered ? 0.0 : logged;
        const double reported = m_ranges.value(rIdx - 1);
        double range = std::isfinite(reported) && reported > 0.0 ? reported : 0.0;
        if (range == 0.0 && std::isfinite(value) && value != 0.0)
            range = std::pow(10.0, std::ceil(std::log10(std::abs(value))));
        m_barGraph->setReading(value, range, unit);
    }
    const int autoR = p.at(6).toInt();
    const bool hold = p.at(7).toInt() != 0;
    const bool rel = p.at(8).toInt() != 0;
    const unsigned long seq = p.at(9).toULong();
    const bool closed = fn == kContinuityFunction && health == 0 && !hold
        && std::isfinite(logged) && logged >= 0.0 && logged < kContinuityOhms;
    if (!closed) {
        setContinuity(false);
    } else if (seq != m_continuitySeq) {
        m_continuitySeq = seq;
        setContinuity(true);
        m_continuityTimeout->start();
    }
    {
        const QSignalBlocker b1(m_auto), b2(m_hold), b3(m_rel), b4(m_range);
        m_auto->setChecked(autoR == 1);
        m_hold->setChecked(hold);
        m_rel->setChecked(rel);
        if (rIdx >= 1 && rIdx <= m_range->count())
            m_range->setCurrentIndex(rIdx - 1);
    }
    {
        const QSignalBlocker b(m_freq);
        m_freq->setChecked(p.at(4).toInt() == 5);
    }
    QStringList flags;
    const QString chip = QStringLiteral("<span style=\"color:%1\"><b>%2</b></span>");
    if (autoR == 1)
        flags << chip.arg(QStringLiteral("#4ade80"), tr("AUTO"));
    else if (autoR == 0)
        flags << chip.arg(QStringLiteral("#fbbf24"), tr("HANDMATIG"));
    if (hold)
        flags << chip.arg(QStringLiteral("#f87171"), tr("VAST"));
    if (rel)
        flags << chip.arg(QStringLiteral("#38bdf8"), tr("REL"));
    if (filtered)
        flags << chip.arg(QStringLiteral("#94a3b8"), tr("GEFILTERD"));
    const bool overVoltage = !filtered && health == 0 && valueOk && std::isfinite(v)
        && (acVoltage ? std::abs(v) >= kVoltageWarnAc : std::abs(v) >= kVoltageWarnDc)
        && (fn == 0 || fn == 1 || fn == 8 || fn == 9);
    if (overVoltage)
        flags << chip.arg(QStringLiteral("#f87171"),
                          acVoltage ? tr("! > 30 V AC") : tr("! > 60 V DC"));
    if (m_readout)
        m_readout->setWarning(overVoltage);
    if (health != 0 && health != 6 && health >= 0 && health < 9)
        flags << chip.arg(QStringLiteral("#94a3b8"), tr(kHealth[health]));
    theme::setRichText(m_flags, flags.join(QStringLiteral("&nbsp;&nbsp;")));

    // Trend and log once per new meter reading (sequence).
    if (seq != m_lastSeq) {
        m_lastSeq = seq;
        if (filtered) {
            m_trendGap = true;
            return;
        }
        if (m_trendGap) {
            m_trend->push(qQNaN());
            m_trendGap = false;
        }
        m_trend->push(logged);
        if (m_logFile.isOpen()) {
            m_logOut << QDateTime::currentDateTime().toString(Qt::ISODateWithMs) << ','
                     << (fn >= 0 && fn < kFnCount ? kFns[fn].label : "?") << ','
                     << (health == 6 ? QStringLiteral("OL")
                         : std::isfinite(logged) ? QString::number(logged, 'g', 10)
                                                 : QString())
                     << ',' << unit << '\n';
            flushLog();
        }
    }
}

// SYST:DMM:STAT? = count,min,max,avg,qty,seq
void DmmPanel::applyStats(const QString &text)
{
    if (m_filtered)
        return;
    const QStringList p = text.split(QLatin1Char(','));
    if (p.size() < 4)
        return;
    const QString unit = unitFor(m_fn);
    auto val = [&](const QString &s) {
        bool ok = false;
        const double v = s.toDouble(&ok);
        if (!ok || !std::isfinite(v))
            return QStringLiteral("--");
        if (m_fn == 12)
            return QString::number(v, 'f', 1) + QLatin1Char(' ') + unit;
        QString pre;
        return siText(v, &pre) + QLatin1Char(' ') + pre + unit;
    };
    const QString tag = QStringLiteral("<span style=\"color:#94a3b8\">%1</span> %2");
    theme::setRichText(m_stats, QStringList{tag.arg(tr("n"), p.at(0)), tag.arg(tr("min"), val(p.at(1))),
                                 tag.arg(tr("max"), val(p.at(2))), tag.arg(tr("gem."), val(p.at(3)))}
                         .join((m_functions || m_barGraph) ? QStringLiteral("&nbsp; ") : QStringLiteral("&nbsp;&nbsp;&nbsp;&nbsp;")));
}

// SYST:DMM:RANG:LIST? = count,max1,max2...
void DmmPanel::applyRanges(const QString &text)
{
    const QStringList p = text.split(QLatin1Char(','));
    const QSignalBlocker b(m_range);
    m_range->clear();
    m_ranges.clear();
    const QString unit = unitFor(m_fn);
    for (int i = 1; i < p.size(); ++i) {
        bool ok = false;
        const double v = p.at(i).toDouble(&ok);
        if (!ok)
            continue;
        m_ranges << v;
        QString pre;
        QString t = siText(v, &pre);
        while (t.contains(QLatin1Char('.')) && (t.endsWith(QLatin1Char('0')) || t.endsWith(QLatin1Char('.'))))
            t.chop(1);
        m_range->addItem(t + QLatin1Char(' ') + pre + unit);
    }
    m_range->setEnabled(m_range->count() > 0);
}

void DmmPanel::flushLog()
{
    m_logOut.flush();
    if (m_logOut.status() != QTextStream::Ok || !m_logFile.flush()) {
        m_log->setChecked(false);
        emit logError(tr("DMM-log gestopt. Kan %1 niet schrijven.").arg(m_logFile.fileName()));
    }
}

void DmmPanel::toggleLog(bool on)
{
    if (!on) {
        if (m_logFile.isOpen()) {
            m_logOut.flush();
            m_logFile.close();
        }
        return;
    }
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString def = QDir(dir).filePath(
        QStringLiteral("zoyi_dmm_%1.csv")
            .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"))));
    const QString path =
        QFileDialog::getSaveFileName(this, tr("Multimeterwaarden opslaan"), def, tr("CSV (*.csv)"));
    if (path.isEmpty()) {
        const QSignalBlocker b(m_log);
        m_log->setChecked(false);
        return;
    }
    m_logFile.setFileName(path);
    if (!m_logFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        emit logError(tr("DMM-log gestopt. Kan %1 niet schrijven.").arg(path));
        const QSignalBlocker b(m_log);
        m_log->setChecked(false);
        return;
    }
    m_logOut.setDevice(&m_logFile);
    m_logOut.resetStatus();
    m_logOut << "time,function,value,unit\n";
    flushLog();
}
