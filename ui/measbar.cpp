#include "measbar.h"

#include "language.h"
#include "theme.h"

#include "core/framepump.h"

#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPolygonF>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QToolTip>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <limits>

// Rolling trend of one readout: the window oldest-first, scaled to its own
// range. A flat window sits on the middle line, an empty one stays empty.
// At file scope: MeasBar's header forward declares it.
class Sparkline : public QWidget {
public:
    explicit Sparkline(QWidget *parent = nullptr)
        : QWidget(parent)
        , m_color(0x4a, 0xde, 0x80)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
    }
    void setValues(const QVector<double> &values)
    {
        m_values = values;
        update();
    }
    void setColor(const QColor &color)
    {
        m_color = color;
        update();
    }
    QSize sizeHint() const override { return QSize(76, 14); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(QPen(QColor(0x1d, 0x2c, 0x44), 1));
        painter.drawLine(0, height() / 2, width() - 1, height() / 2);
        if (m_values.size() < 2)
            return;
        const auto range = std::minmax_element(m_values.cbegin(), m_values.cend());
        const double span = *range.second - *range.first;
        QPolygonF line;
        line.reserve(m_values.size());
        for (int i = 0; i < m_values.size(); ++i) {
            const double x = double(width() - 1) * i / (m_values.size() - 1);
            const double y = span > 0
                                 ? 1.0 + (height() - 2) * (1.0 - (m_values.at(i) - *range.first) / span)
                                 : height() / 2.0;
            line << QPointF(x, y);
        }
        painter.setPen(QPen(m_color, 1.4f));
        painter.drawPolyline(line);
    }

private:
    QVector<double> m_values;
    QColor m_color;
};

namespace {

QString measurementKey(int channel)
{
    return QStringLiteral("measurements/channel%1").arg(channel + 1);
}


// Every raw point of the meter's 10-division screen, as signed ADC codes.
// Empty when the frame cannot give it (decimated, roll, missing points).
bool screenCodes(const WaveFrame &f, const ChannelFrame &c, QVector<int8_t> &out,
                 QString &why)
{
    out.clear();
    if (!c.valid || c.count < 2 || c.yinc <= 0.0 || !(c.xinc > 0.0) || f.scal <= 0.0) {
        why = QObject::tr("Geen gegevens voor dit kanaal");
        return false;
    }
    if (f.roll) {
        why = QObject::tr("Geen meetwaarden in rolmodus");
        return false;
    }
    if (c.stride != 1) {
        why = QObject::tr("Deze berekening werkt bij 2 µs/div of sneller. Bij een langzamere tijdbasis "
                          "geeft de meter de meetwaarden door.");
        return false;
    }
    // The meter's own time base: xorig without the PC-side sub-sample shift.
    const double x0 = c.xorig - c.tshift;
    const double t0 = -(qBound(0.0, f.pos, 100.0) / 100.0) * 10.0 * f.scal;
    const double t1 = t0 + 10.0 * f.scal;
    const int i0 = qMax(0, int(std::ceil((t0 - x0) / c.xinc - 1e-6)));
    const int i1 = qMin(c.count - 1, int(std::floor((t1 - x0) / c.xinc + 1e-6)));
    const int want = int(std::lround(10.0 * f.scal / c.xinc)) + 1;
    if (i1 - i0 + 1 < want * 9 / 10) {
        why = QObject::tr("De opgehaalde data dekken niet het hele scherm");
        return false;
    }
    out.resize(i1 - i0 + 1);
    const double k = 1.0 / c.yinc, add = c.yorg + c.yref - 128.0;
    for (int i = i0; i <= i1; ++i) {
        const long q = std::lround(double(c.v[i]) * k + add);
        out[i - i0] = int8_t(qBound(-128L, q, 127L));
    }
    return true;
}

} // namespace

MeasBar::MeasBar(QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("measCard"));
    setAttribute(Qt::WA_StyledBackground, true);
    m_clock.start();
    for (auto &channel : m_slots)
        channel = {{meas::Vpp, Log}, {meas::Rms, Log}, {meas::Freq, Log}};
    const QSettings preferences;
    for (int channel = 0; channel < 2; ++channel) {
        const QString key = measurementKey(channel);
        if (!preferences.contains(key))
            continue;
        QList<Slot> stored;
        for (const QVariant &entry : preferences.value(key).toList()) {
            bool valid = false;
            const int index = entry.toInt(&valid);
            if (!valid || index < 0)
                continue;
            const auto kind = meas::Kind(index & 0xff);
            if (kind >= meas::Count || kind == meas::Off || kind == meas::Fc)
                continue;
            bool seen = false;
            for (const Slot &slot : stored)
                seen = seen || slot.kind == kind;
            if (seen)
                continue;
            Slot slot;
            slot.kind = kind;
            // Older entries hold only the kind: no options yet, so log.
            const unsigned flags = unsigned(index >> 8);
            slot.options = flags ? flags - 1 : unsigned(Log);
            stored.append(slot);
        }
        m_slots[channel] = stored;
    }
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    m_line = new QHBoxLayout;
    m_line->setContentsMargins(15, 8, 15, 8);
    m_line->setSpacing(10);
    root->addLayout(m_line);
    m_stats = new QWidget(this);
    m_stats->setObjectName(QStringLiteral("measStats"));
    auto *statsLayout = new QVBoxLayout(m_stats);
    statsLayout->setContentsMargins(8, 0, 8, 4);
    statsLayout->setSpacing(2);
    m_statsGrid = new QGridLayout;
    m_statsGrid->setHorizontalSpacing(14);
    m_statsGrid->setVerticalSpacing(1);
    m_statsGrid->setColumnStretch(1, 1);
    statsLayout->addLayout(m_statsGrid);
    root->addWidget(m_stats);
    rebuild();
}

unsigned MeasBar::options(int channel, meas::Kind kind) const
{
    if (channel < 0 || channel > 1)
        return 0;
    for (const Slot &slot : m_slots[channel])
        if (slot.kind == kind)
            return slot.options;
    return 0;
}

bool MeasBar::has(int channel, meas::Kind kind) const
{
    for (const Slot &slot : m_slots[channel])
        if (slot.kind == kind)
            return true;
    return false;
}

void MeasBar::setOptions(int channel, meas::Kind kind, unsigned flags)
{
    if (channel < 0 || channel > 1)
        return;
    for (Slot &slot : m_slots[channel]) {
        if (slot.kind != kind || slot.options == flags)
            continue;
        const bool relog = (slot.options ^ flags) & Log;
        slot.options = flags;
        saveSelection(channel);
        // A running log has one column per logged measurement: changing
        // which ones are logged would move the columns under its header.
        if (relog && m_log.isOpen())
            stopLog();
        if (m_menu)
            m_rebuild = true;
        else
            rebuild();
        return;
    }
}

void MeasBar::setOnline(bool on)
{
    if (on)
        return;
    for (int c = 0; c < 2; ++c) {
        m_age[c].invalidate();
        m_res[c] = meas::Result();
        m_fwRes[c] = meas::Result();
        m_fwHas[c] = false;
        m_decimated[c] = false;
        m_on[c] = false;
        for (Slot &slot : m_slots[c])
            slot.series.clear();
    }
    stopLog();
    rebuild();
    setCounter(false, 0.0, -1, 1);
}

void MeasBar::rebuild()
{
    m_logButton = nullptr;
    while (QLayoutItem *it = m_line->takeAt(0)) {
        delete it->widget();
        delete it;
    }
    while (QLayoutItem *it = m_statsGrid->takeAt(0)) {
        delete it->widget();
        delete it;
    }
    for (int c = 0; c < 2; ++c)
        for (Slot &slot : m_slots[c]) {
            slot.item = slot.mean = slot.min = slot.max = slot.dev = nullptr;
            slot.trend = nullptr;
        }

    for (int c = 0; c < 2; ++c) {
        if (c == 1) {
            auto *sep = new QFrame(this);
            sep->setObjectName(QStringLiteral("measSep"));
            sep->setFixedWidth(1);
            m_line->addWidget(sep);
        }
        auto *ch = new QLabel(QStringLiteral("CH%1").arg(c + 1), this);
        ch->setProperty("cls", QStringLiteral("measCh"));
        theme::setInlineStyle(ch, QStringLiteral("color:%1; border:1px solid %1; border-radius:7px; padding:4px 8px").arg(theme::channelToken(c)));
        m_line->addWidget(ch);
        for (Slot &slot : m_slots[c]) {
            auto *item = new QLabel(this);
            item->setProperty("cls", QStringLiteral("measItem"));
            item->setCursor(Qt::PointingHandCursor);
            item->setToolTip(tr("%1. Klik om te verwijderen, rechtsklik voor statistieken, trend en CSV.")
                                 .arg(tr(meas::name(slot.kind))));
            item->installEventFilter(this);
            item->setProperty("measCh", c);
            item->setProperty("measKind", int(slot.kind));
            slot.item = item;
            item->setAlignment(Qt::AlignCenter);
            m_line->addWidget(item, 1);
        }
        auto *add = new QPushButton(QStringLiteral("+"), this);
        add->setProperty("cls", QStringLiteral("measAdd"));
        const QString label = tr("Voeg een meting toe aan CH%1").arg(c + 1);
        add->setToolTip(label);
        add->setAccessibleName(label);
        connect(add, &QPushButton::clicked, this, [this, c, add] { addMenu(c, add); });
        m_line->addWidget(add);
    }
    auto *sep = new QFrame(this);
    sep->setObjectName(QStringLiteral("measSep"));
    sep->setFixedWidth(1);
    m_line->addWidget(sep);
    m_counter = new QLabel(this);
    m_counter->setProperty("cls", QStringLiteral("measItem"));
    m_counter->setToolTip(tr("Frequentieteller van de meter op het triggerkanaal (MEAS:FCNT?, "
                             "MEAS:FCNT:QUAL?)"));
    m_line->addWidget(m_counter);
    m_logButton = new QPushButton(tr("CSV"), this);
    m_logButton->setObjectName(QStringLiteral("measLogButton"));
    m_logButton->setProperty("cls", QStringLiteral("measAdd"));
    m_logButton->setCheckable(true);
    m_logButton->setChecked(m_log.isOpen());
    m_logButton->setToolTip(tr("Log de meetwaarden naar een CSV-bestand, een regel per verversing"));
    m_logButton->setAccessibleName(m_logButton->toolTip());
    connect(m_logButton, &QPushButton::toggled, this, &MeasBar::askLog);
    m_line->addWidget(m_logButton);

    buildStats();

    if (m_counterText.isEmpty())
        setCounter(false, 0.0, -1, 1);
    else
        theme::setRichText(m_counter, m_counterText);
    paintValues();
}

// The table under the line: one row per measurement that shows statistics,
// a trend line, or both.
void MeasBar::buildStats()
{
    bool any = false;
    for (int c = 0; c < 2 && !any; ++c)
        for (const Slot &slot : m_slots[c])
            any = any || (slot.options & (Stats | Trend));
    m_stats->setVisible(any);
    if (!any)
        return;

    int row = 0;
    const auto head = [this, &row](int column, const QString &text) {
        auto *label = new QLabel(text, m_stats);
        label->setProperty("cls", QStringLiteral("measStatHead"));
        m_statsGrid->addWidget(label, row, column);
    };
    head(2, tr("gem."));
    head(3, tr("min"));
    head(4, tr("max"));
    head(5, tr("σ"));
    ++row;
    for (int c = 0; c < 2; ++c) {
        for (Slot &slot : m_slots[c]) {
            const bool stats = slot.options & Stats;
            if (!stats && !(slot.options & Trend))
                continue;
            auto *ch = new QLabel(QStringLiteral("CH%1").arg(c + 1), m_stats);
            ch->setProperty("cls", QStringLiteral("measCh"));
            theme::setInlineStyle(ch, QStringLiteral("color:%1").arg(theme::channelToken(c)));
            m_statsGrid->addWidget(ch, row, 0);
            auto *tag = new QLabel(tr(meas::tag(slot.kind)), m_stats);
            tag->setProperty("cls", QStringLiteral("measStatTag"));
            m_statsGrid->addWidget(tag, row, 1);
            const auto value = [this, c, &slot, row](int column, const QString &field,
                                                     QLabel **out) {
                auto *label = new QLabel(QStringLiteral("--"), m_stats);
                label->setProperty("cls", QStringLiteral("measStat"));
                label->setObjectName(QStringLiteral("meas%1%2_%3").arg(field).arg(c).arg(int(slot.kind)));
                m_statsGrid->addWidget(label, row, column, Qt::AlignRight);
                *out = label;
            };
            if (stats) {
                value(2, QStringLiteral("Mean"), &slot.mean);
                value(3, QStringLiteral("Min"), &slot.min);
                value(4, QStringLiteral("Max"), &slot.max);
                value(5, QStringLiteral("Dev"), &slot.dev);
            }
            if (slot.options & Trend) {
                auto *spark = new Sparkline(m_stats);
                spark->setObjectName(QStringLiteral("measTrend%1_%2").arg(c).arg(int(slot.kind)));
                spark->setColor(QColor(theme::channelToken(c)));
                spark->setFixedSize(spark->sizeHint());
                m_statsGrid->addWidget(spark, row, 6);
                slot.trend = spark;
            }
            ++row;
        }
    }
}

void MeasBar::setCounter(bool known, double hz, int quality, int channel)
{
    static const char *const kQual[5] = {"STABIEL", "GEFILTERD", "ONGECONTROLEERD", "ONZEKER",
                                         "WISSELEND"};
    QString val = QStringLiteral("--");
    if (known && hz > 0.0) {
        const char *pre = "";
        double v = hz;
        if (v >= 1e6) {
            v /= 1e6;
            pre = "M";
        } else if (v >= 1e3) {
            v /= 1e3;
            pre = "k";
        }
        val = QStringLiteral("%1 %2Hz").arg(v, 0, 'f', 6).arg(QLatin1String(pre));
    }
    const QString q = quality >= 0 && quality < 5 ? QLatin1String(kQual[quality]) : QString();
    const QString color = quality == 0 ? QStringLiteral("#4ade80")
                          : quality == 1 ? QStringLiteral("#94a3b8")
                                         : QStringLiteral("#fbbf24");
    m_counterText = QStringLiteral("<span style=\"color:#94a3b8;font-size:11px\">FC%1</span>"
                                   "&nbsp;%2 <span style=\"color:%3;font-size:10px\">%4</span>")
                        .arg(channel)
                        .arg(val.toHtmlEscaped(), color, q);
    if (m_counter)
        theme::setRichText(m_counter, m_counterText);
    for (int c = 0; c < 2; ++c)
        emit scopeReadoutChanged(c, meas::Fc, c + 1 == channel ? val : QStringLiteral("--"));
}

void MeasBar::saveSelection(int channel) const
{
    QVariantList selection;
    for (const Slot &slot : m_slots[channel])
        selection.append(int(slot.kind) | int((slot.options + 1) << 8));
    QSettings().setValue(measurementKey(channel), selection);
}

bool MeasBar::eventFilter(QObject *o, QEvent *e)
{
    const QVariant ch = o->property("measCh"), k = o->property("measKind");
    if (ch.isValid() && k.isValid()) {
        const int channel = ch.toInt();
        const auto kind = meas::Kind(k.toInt());
        if (e->type() == QEvent::MouseButtonRelease
            && static_cast<QMouseEvent *>(e)->button() == Qt::LeftButton) {
            for (int i = 0; i < m_slots[channel].size(); ++i)
                if (m_slots[channel].at(i).kind == kind) {
                    m_slots[channel].removeAt(i);
                    break;
                }
            saveSelection(channel);
            QMetaObject::invokeMethod(this, &MeasBar::rebuild, Qt::QueuedConnection);
            return true;
        }
        if (e->type() == QEvent::ContextMenu) {
            if (auto *widget = qobject_cast<QWidget *>(o))
                itemMenu(channel, kind, widget);
            return true;
        }
    }
    return QFrame::eventFilter(o, e);
}

void MeasBar::addMenu(int ch, QPushButton *anchor)
{
    QMenu menu(this);
    for (int i = 0; i < meas::Count; ++i) {
        const auto k = meas::Kind(i);
        if (k == meas::Off || k == meas::Fc || has(ch, k))
            continue;
        menu.addAction(tr(meas::name(k)), this, [this, ch, k] {
            Slot slot;
            slot.kind = k;
            slot.options = Log;
            m_slots[ch].append(slot);
            saveSelection(ch);
            QMetaObject::invokeMethod(this, &MeasBar::rebuild, Qt::QueuedConnection);
        });
    }
    if (!menu.isEmpty())
        menu.exec(anchor->mapToGlobal(QPoint(0, anchor->height())));
}

void MeasBar::itemMenu(int ch, meas::Kind kind, QWidget *anchor)
{
    QMenu menu(this);
    const auto toggle = [this, &menu, ch, kind](unsigned bit, const QString &text) {
        QAction *action = menu.addAction(text);
        action->setCheckable(true);
        action->setChecked(options(ch, kind) & bit);
        connect(action, &QAction::toggled, this, [this, ch, kind, bit](bool on) {
            const unsigned current = options(ch, kind);
            setOptions(ch, kind, on ? current | bit : current & ~bit);
        });
    };
    toggle(Stats, tr("Statistieken"));
    toggle(Trend, tr("Trend"));
    toggle(Log, tr("CSV-log"));
    menu.addSeparator();
    menu.addAction(tr("Verwijderen"), this, [this, ch, kind] {
        for (int i = 0; i < m_slots[ch].size(); ++i)
            if (m_slots[ch].at(i).kind == kind) {
                m_slots[ch].removeAt(i);
                break;
            }
        saveSelection(ch);
        QMetaObject::invokeMethod(this, &MeasBar::rebuild, Qt::QueuedConnection);
    });
    m_menu = true;
    menu.exec(anchor->mapToGlobal(QPoint(0, anchor->height())));
    m_menu = false;
    if (m_rebuild) {
        m_rebuild = false;
        rebuild();
    }
}

void MeasBar::paintValues()
{
    for (int c = 0; c < 2; ++c) {
        for (int i = 0; i < meas::Count; ++i) {
            const auto k = meas::Kind(i);
            if (k == meas::Off || k == meas::Fc || !(m_readoutMask[c] & (1u << i)))
                continue;
            QString mark;
            const QString val = m_on[c] ? meas::text(m_res[c], k, &mark) : QStringLiteral("--");
            emit scopeReadoutChanged(c, k, mark + val);
        }
        for (const Slot &slot : m_slots[c]) {
            if (!slot.item)
                continue;
            const auto k = slot.kind;
            QString mark;
            const QString val = m_on[c] ? meas::text(m_res[c], k, &mark) : QStringLiteral("--");
            const QString digits = QStringLiteral("<span style=\"font-family:'%1';font-size:21px;color:%2\">%3</span>")
                .arg(theme::segmentFamily(), theme::channelToken(c), val.toHtmlEscaped());
            theme::setRichText(slot.item, QStringLiteral("<span style=\"color:#c9dde9;font-size:13px\">%1%2</span>&nbsp;%3")
                               .arg(tr(meas::tag(k)), mark.toHtmlEscaped(), digits));
            QString tip = tr("%1. Klik om te verwijderen, rechtsklik voor statistieken, trend en CSV.")
                              .arg(tr(meas::name(k)));
            if (!m_on[c] && !m_why[c].isEmpty())
                tip = m_why[c] + QStringLiteral("\n") + tip;
            const QString explanation = language::measurementMarkHelp(mark.isEmpty() ? QChar() : mark.at(0));
            if (!explanation.isEmpty())
                tip.prepend(explanation + QLatin1Char('\n'));
            slot.item->setToolTip(tip);
        }
    }
    refreshStats();
}

void MeasBar::refreshStats()
{
    for (const QList<Slot> &channel : m_slots) {
        for (const Slot &slot : channel) {
            const auto show = [&slot](QLabel *label, measstats::Stat stat) {
                if (label)
                    label->setText(measstats::text(slot.series.value(stat), slot.kind));
            };
            show(slot.mean, measstats::Average);
            show(slot.min, measstats::Minimum);
            show(slot.max, measstats::Maximum);
            show(slot.dev, measstats::Deviation);
            if (slot.trend)
                slot.trend->setValues(slot.series.values());
        }
    }
}

bool MeasBar::startLog(const QString &path, QString *error)
{
    QVector<measlog::Column> columns;
    for (int c = 0; c < 2; ++c)
        for (const Slot &slot : m_slots[c])
            if (slot.options & Log)
                columns.append({c, slot.kind});
    if (columns.isEmpty()) {
        if (error)
            *error = tr("Zet bij een meting de optie CSV-log aan.");
        return false;
    }
    QString detail;
    if (!m_log.open(path, columns, &detail, m_source)) {
        if (error)
            *error = tr("Kan %1 niet schrijven: %2").arg(path, detail);
        return false;
    }
    logRow();
    return m_log.isOpen();
}

void MeasBar::stopLog()
{
    m_log.close();
    if (m_logButton && m_logButton->isChecked()) {
        const QSignalBlocker blocker(m_logButton);
        m_logButton->setChecked(false);
    }
}

void MeasBar::askLog(bool on)
{
    if (!on) {
        stopLog();
        return;
    }
    if (m_log.isOpen())
        return;
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString def = QDir(dir).filePath(
        QStringLiteral("zoyi_metingen_%1.csv")
            .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"))));
    const QString path = QFileDialog::getSaveFileName(this, tr("Meetwaarden loggen"), def,
                                                      tr("CSV (*.csv)"));
    QString error;
    if (!path.isEmpty() && startLog(path, &error))
        return;
    if (m_logButton) {
        const QSignalBlocker blocker(m_logButton);
        m_logButton->setChecked(false);
    }
    if (!path.isEmpty())
        QToolTip::showText(m_logButton->mapToGlobal(QPoint(0, m_logButton->height())), error,
                           m_logButton);
}

void MeasBar::logRow()
{
    if (!m_log.isOpen())
        return;
    const double none = std::numeric_limits<double>::quiet_NaN();
    QVector<double> values;
    for (int c = 0; c < 2; ++c)
        for (const Slot &slot : m_slots[c])
            if (slot.options & Log)
                values.append(m_on[c] && m_res[c].has(slot.kind) ? m_res[c].v[slot.kind] : none);
    if (!m_log.write(QDateTime::currentDateTime().toString(Qt::ISODateWithMs), values)) {
        stopLog();
        emit logFailed(tr("CSV gestopt na %1 rijen. Schrijven mislukt naar %2. Kies een ander bestand.")
                           .arg(m_log.rows()).arg(m_log.path()));
    }
}

void MeasBar::setFirmwareMeas(int ch, const meas::Result &res)
{
    if (ch < 0 || ch > 1)
        return;
    m_age[ch].start();
    m_fwRes[ch] = res;
    m_fwHas[ch] = res.valid;
    if (m_decimated[ch]) {
        m_res[ch] = res;
        m_on[ch] = res.valid;
        m_why[ch].clear();
        paintValues();
    }
}

void MeasBar::setFrame(const WaveFrame &f)
{
    // 250 ms like the meter's ReadoutScheduler. A stopped scope keeps the
    // last values (no new frames).
    if (m_last.isValid() && m_last.elapsed() < 250)
        return;
    if (!f.settled || f.full)
        return;
    m_last.start();
    QVector<int8_t> codes;
    for (int c = 0; c < 2; ++c) {
        const ChannelFrame &cf = f.ch[c];
        m_decimated[c] = cf.valid && !f.roll && cf.stride != 1;
        if (m_decimated[c] && m_fwHas[c]) {
            m_res[c] = m_fwRes[c];
            m_on[c] = m_fwRes[c].valid;
            m_why[c].clear();
            continue;
        }
        if (!screenCodes(f, cf, codes, m_why[c])) {
            m_on[c] = false;
            continue;
        }
        const double rate = 1.0 / cf.xinc;
        const double zero = cf.yorg + cf.yref - 128.0;
        m_age[c].start();
        m_res[c] = meas::screenBasis(codes.constData(), codes.size(), rate, zero, cf.yinc);
        m_on[c] = m_res[c].valid;
        m_why[c].clear();
    }
    // The statistics and the trend follow the same updates as the readouts.
    const double seconds = m_clock.elapsed() / 1000.0;
    for (int c = 0; c < 2; ++c) {
        if (!m_on[c])
            continue;
        for (Slot &slot : m_slots[c])
            if (m_res[c].has(slot.kind))
                slot.series.add(seconds, m_res[c].v[slot.kind]);
    }
    paintValues();
    logRow();
}
