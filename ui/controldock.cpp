#include <QStackedWidget>

#include "theme.h"
#include "paneldetail.h"
#include <QComboBox>
#include "controldock.h"
#include "scopeicons.h"
#include "scopedial.h"
#include "core/measure.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QMenu>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QStyle>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace {

constexpr meas::Kind kScopeReadoutKinds[] = {meas::Vpp, meas::Fc, meas::Rms};
void panelButton(QPushButton *button, const QString &caption)
{
    button->setIcon(QIcon());
    button->setText(caption);
    button->setMinimumWidth(0);
    button->setMaximumWidth(QWIDGETSIZE_MAX);
    button->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
}

// Glyphs as escapes: source files stay ASCII.
const QChar kMicro(0x00B5);

// V/div steps of the firmware at 1x (VoltageRanges::Values, mV).
const int kMv[] = {20, 40, 50, 100, 200, 500, 1000, 2000, 2500, 5000, 10000};
constexpr int kMvCount = int(sizeof kMv / sizeof kMv[0]);
int scaleIndex(const ChannelState &state)
{
    const double millivolts = state.scal * 1000.0 / state.prob;
    int nearest = 0;
    for (int i = 1; i < kMvCount; ++i) {
        if (std::abs(kMv[i] - millivolts) < std::abs(kMv[nearest] - millivolts))
            nearest = i;
    }
    return nearest;
}

const int kProbes[3] = {1, 10, 100};

void repolish(QWidget *w)
{
    w->style()->unpolish(w);
    w->style()->polish(w);
}

// SetChecked(false) does nothing on the checked button of an exclusive
// QButtonGroup, so an unknown or offline state kept the old segment lit.
void setSegChecked(QPushButton *b, bool on)
{
    QButtonGroup *g = b->group();
    if (!on && b->isChecked() && g && g->exclusive()) {
        g->setExclusive(false);
        b->setChecked(false);
        g->setExclusive(true);
        return;
    }
    b->setChecked(on);
}

QHBoxLayout *triggerGroup(QWidget *parent, const QString &caption,
                          std::initializer_list<QPushButton **> buttons)
{
    auto *row = new QHBoxLayout;
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(theme::kScopeButtonGroupGap);
    auto *label = new QLabel(caption, parent);
    label->setProperty("triggerCaption", true);
    label->setFixedWidth(theme::kScopeControlLabelWidth);
    row->addWidget(label);
    auto *group = new QButtonGroup(parent);
    for (auto **target : buttons) {
        auto *button = new panel::Key(parent);
        button->setCheckable(true);
        button->setProperty("pageSelector", true);
        button->setFocusPolicy(Qt::TabFocus);
        group->addButton(button);
        row->addWidget(button);
        *target = button;
    }
    return row;
}

QLabel *value(QWidget *parent)
{
    auto *l = new panel::Display(parent);
    l->setProperty("cls", QStringLiteral("val"));
    l->setAlignment(Qt::AlignCenter);
    return l;
}

} // namespace

namespace fmt {

QString volts(double v)
{
    const double a = std::abs(v);
    if (a > 0.0 && a < 1.0)
        return QStringLiteral("%1 mV").arg(v * 1000.0, 0, 'f', a < 0.1 ? 1 : 0);
    return QStringLiteral("%1 V").arg(v, 0, 'f', 2);
}

QString seconds(double s)
{
    const double a = std::abs(s);
    if (a == 0.0)
        return QStringLiteral("0 s");
    struct U {
        double f;
        QString n;
    };
    const U units[] = {{1.0, QStringLiteral("s")},
                       {1e-3, QStringLiteral("ms")},
                       {1e-6, QString(kMicro) + QLatin1Char('s')},
                       {1e-9, QStringLiteral("ns")}};
    for (const U &u : units) {
        if (a >= u.f * 0.9995 || u.f == 1e-9) {
            const double x = s / u.f;
            const int dec = std::abs(x) >= 100 ? 0 : std::abs(x) >= 10 ? 1 : 2;
            return QStringLiteral("%1 %2").arg(x, 0, 'f', dec).arg(u.n);
        }
    }
    return QString();
}

} // namespace fmt

// ---------------------------------------------------------------- ControlDock

ControlDock::ControlDock(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("controlDock"));
    setProperty("frontPanel", true);
    setAttribute(Qt::WA_StyledBackground, true);
    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(13, 11, 13, 11);
    lay->setSpacing(theme::kScopePanelGap);

    m_toggleBtn = new QPushButton(QStringLiteral("\u00AB ") + tr("Bediening"), this);
    m_toggleBtn->setProperty("cls", QStringLiteral("collapseTab"));
    m_toggleBtn->setFlat(true);
    m_toggleBtn->setFocusPolicy(Qt::NoFocus);
    m_toggleBtn->setCursor(Qt::PointingHandCursor);
    m_toggleBtn->setToolTip(tr("Klap de kanaal- en triggerbediening in of uit"));
    connect(m_toggleBtn, &QPushButton::clicked, this,
            [this] { setCollapsed(!m_collapsed); });
    lay->addWidget(m_toggleBtn, 0, Qt::AlignLeft);

    m_fullBox = new QWidget(this);
    m_frontLayout = new QVBoxLayout(m_fullBox);
    m_frontLayout->setContentsMargins(0, 0, 0, 0);
    m_frontLayout->setSpacing(theme::kScopePanelGap);
    m_channelBox = new QWidget(m_fullBox);
    auto *channels = new QHBoxLayout(m_channelBox);
    channels->setContentsMargins(0, 0, 0, 0);
    channels->setSpacing(8);
    channels->addWidget(buildCard(0), 1);
    channels->addWidget(buildCard(1), 1);
    m_frontLayout->addWidget(m_channelBox, 16);
    m_triggerFrame = new QFrame(m_fullBox);
    m_triggerFrame->setObjectName(QStringLiteral("frontTriggerCard"));
    auto *triggerLayout = new QVBoxLayout(m_triggerFrame);
    triggerLayout->setContentsMargins(theme::kScopeCardMargins);
    triggerLayout->setSpacing(theme::kScopeCardSpacing);
    auto *name = new QLabel(m_triggerFrame);
    name->setFixedHeight(20);
    theme::setRichText(name, QStringLiteral("<span style='color:#fb923c'>TRIGGER</span>"));
    name->setProperty("cls", QStringLiteral("cardTitle"));
    name->setAlignment(Qt::AlignCenter);
    triggerLayout->addWidget(name);

    m_triggerHeader = new QStackedWidget(m_fullBox);
    m_triggerHeader->setFixedHeight(theme::kScopeButtonHeight);
    auto *modes = new QWidget(m_triggerHeader);
    modes->setLayout(triggerGroup(modes, tr("Modus"),
                                  {&m_trig.swe[0], &m_trig.swe[1], &m_trig.swe[2]}));
    modes->layout()->setSpacing(theme::kScopeCardSpacing);
    m_triggerHeader->addWidget(modes);
    const QString captions[] = {tr("Auto"), tr("Normaal"), tr("Eenmalig")};
    const QString sweepNames[] = {tr("Automatische trigger"), tr("Normale trigger"), tr("Eenmalige trigger")};
    const QString sweTips[3] = {
        tr("Auto: wacht op een trigger en meet vrij door als die uitblijft"),
        tr("Normaal: werkt de grafiek alleen bij na een trigger"),
        tr("Eenmalig: legt na een trigger één opname vast en stopt"),
    };
    for (int i = 0; i < 3; ++i) {
        auto *key = m_trig.swe[i];
        key->setProperty("triggerKey", true);
        key->setAccessibleName(sweepNames[i]);
        key->setToolTip(sweTips[i]);
        key->setFixedHeight(theme::kScopeButtonHeight);
        panelButton(key, captions[i]);
        connect(m_trig.swe[i], &QPushButton::clicked, this,
                [this, i] { emit triggerValue(DeviceState::TSwe, i); });
    }

    m_triggerZero = new panel::Key(tr("0 V"), m_triggerFrame);
    m_triggerZero->setToolTip(tr("Zet het triggerniveau op 0 V"));
    m_triggerZero->setFixedHeight(theme::kScopeButtonHeight);
    connect(m_triggerZero, &QPushButton::clicked, this,
            [this] { emit triggerValue(DeviceState::TLev, 0.0); });
    m_triggerZero->setObjectName(QStringLiteral("triggerZeroButton"));
    m_triggerType = new panel::Key(tr("Type"), m_triggerFrame);
    m_triggerType->setObjectName(QStringLiteral("triggerTypeButton"));
    m_triggerType->setFixedHeight(theme::kScopeButtonHeight);
    m_triggerPage = buildTrigCard();
    m_triggerPage->setFixedHeight(2 * theme::kScopeButtonHeight + theme::kScopeCardSpacing);
    triggerLayout->addWidget(m_triggerPage);
    auto *reset = new QHBoxLayout;
    reset->setSpacing(theme::kScopeCardSpacing);
    reset->addWidget(m_triggerZero, 1);
    reset->addWidget(m_triggerType, 1);
    triggerLayout->addLayout(reset);
    m_triggerCard = new QStackedWidget(m_fullBox);
    m_triggerCard->setFixedHeight(theme::kScopeButtonHeight);
    connect(m_triggerCard, &QStackedWidget::currentChanged, m_triggerHeader, &QStackedWidget::setCurrentIndex);
    m_triggerCard->addWidget(new QWidget);
    showTriggerSettings(false);
    // The readout card now sits in the MATH popover. Build it here so the
    // state updates keep filling its check boxes.
    m_readoutCard = buildScopeReadoutCard();
    m_readoutCard->hide();
    lay->addWidget(m_fullBox, 1);

    m_sumBox = buildSummaryBox();
    m_sumBox->hide();
    lay->addWidget(m_sumBox);


    m_hold.setSingleShot(true);
    connect(&m_hold, &QTimer::timeout, this, [this] {
        if (m_havePending) {
            m_havePending = false;
            applyState(m_pending);
        }
    });
    setOnline(false);
}

void ControlDock::setFrontSections(QWidget *acquisition, QWidget *horizontal, QWidget *instruments)
{
    m_toggleBtn->hide();
    m_frontLayout->insertWidget(0, acquisition, 5);
    auto *timing = new QHBoxLayout;
    timing->setSpacing(8);
    timing->addWidget(horizontal, 1);
    timing->addWidget(m_triggerFrame, 1);
    m_frontLayout->addLayout(timing, 16);
    auto *triggerRows = new QVBoxLayout;
    triggerRows->setSpacing(7);
    triggerRows->addWidget(m_triggerHeader);
    triggerRows->addWidget(m_triggerCard);
    m_frontLayout->addLayout(triggerRows);
    m_frontLayout->addWidget(instruments, 8);
    // Flexible gaps keep the minimum height independent of the last window size.
    m_frontLayout->setSpacing(0);
    for (int i = m_frontLayout->count() - 1; i > 0; --i) {
        auto *gap = new QWidget(m_fullBox);
        gap->setMinimumHeight(5);
        gap->setMaximumHeight(12);
        m_frontLayout->insertWidget(i, gap, 1);
    }
    m_fullBox->setMaximumHeight(970);
    m_channelBox->installEventFilter(this);
    m_triggerFrame->installEventFilter(this);
}

void ControlDock::addTriggerControls(ScopeDial *dial, QLabel *value, QPushButton *force, QPushButton *stable)
{
    auto *layout = qobject_cast<QVBoxLayout *>(m_triggerFrame->layout());
    auto *level = new QLabel(tr("Niveau").toUpper(), m_triggerFrame);
    level->setObjectName(QStringLiteral("scopeLevelDialLabel"));
    level->setAlignment(Qt::AlignCenter);
    level->setFixedHeight(16);
    layout->insertWidget(1, dial, 1, Qt::AlignCenter);
    layout->insertWidget(2, level);
    layout->insertWidget(3, value);
    auto *actions = new QHBoxLayout(m_triggerCard->widget(0));
    actions->setContentsMargins(0, 0, 0, 0);
    actions->setSpacing(8);
    panelButton(force, tr("Forceer"));
    panelButton(stable, tr("S-Trigger"));
    panelButton(m_trig.noiseFilter, tr("Ruisfilter"));
    panelButton(m_triggerAlign, tr("Uitlijnen"));
    for (auto *button : {force, stable, m_trig.noiseFilter, m_triggerAlign})
        actions->addWidget(button, 1);
}

void ControlDock::addTriggerSettings(QComboBox *field, QWidget *page)
{
    m_triggerHeader->addWidget(field);
    m_triggerCard->addWidget(page);
}

void ControlDock::showTriggerSettings(bool advanced)
{
    m_triggerCard->setCurrentIndex(advanced ? 1 : 0);
    m_triggerType->setText(advanced ? tr("Terug") : tr("Type") + QStringLiteral(" ▾"));
    m_triggerType->setToolTip(advanced ? tr("Terug naar de standaard triggerinstellingen")
                                     : tr("Kies flank, pulsbreedte, runt, stijg-/daaltijd of video"));
    m_triggerType->setEnabled(m_online || advanced);
}

bool ControlDock::triggerSettingsShown() const
{
    return m_triggerCard->currentIndex() == 1;
}

void ControlDock::setTriggerCardVisible(bool visible)
{
    m_triggerFrame->setVisible(visible);
    m_triggerHeader->setVisible(visible);
    m_triggerCard->setVisible(visible);
}

QWidget *ControlDock::buildScopeReadoutCard()
{
    auto *card = new panel::Card(this);
    card->setObjectName(QStringLiteral("card"));
    auto *column = new QVBoxLayout(card);
    column->setContentsMargins(9, 5, 9, 5);
    column->setSpacing(3);
    auto *layout = new QGridLayout;
    layout->setHorizontalSpacing(12);
    layout->setVerticalSpacing(8);
    layout->addWidget(new QLabel(tr("Kanaal"), card), 0, 0);
    column->addLayout(layout);
    column->addStretch();

    constexpr unsigned defaults = (1u << meas::Vpp) | (1u << meas::Fc) | (1u << meas::Rms);
    for (int c = 0; c < 2; ++c) {
        const QString channel = QStringLiteral("CH%1").arg(c + 1);
        auto *heading = new QLabel(channel, card);
        theme::setInlineStyle(heading, QStringLiteral("color: %1").arg(theme::channelToken(c)));
        layout->addWidget(heading, c + 1, 0);
        const QString key = QStringLiteral("trace/readouts/%1").arg(channel);
        m_scopeReadoutMask[c] = QSettings().value(key, defaults).toUInt() & defaults;
        // Visibility remains keyed by the original slots for existing settings.
        const auto saved = QSettings().value(key + QStringLiteral("/kinds")).toList();
        unsigned used = 0;
        for (const QVariant &entry : saved) {
            bool ok = false;
            const int k = entry.toInt(&ok);
            if (!ok || k < 0 || k >= meas::Count || k == meas::Off || (used & (1u << k))) {
                used = 0;
                break;
            }
            used |= 1u << k;
        }
        int row = 0;
        for (const auto kind : kScopeReadoutKinds) {
            m_readoutKinds[c][row] = saved.size() == 3 && used ? meas::Kind(saved[row].toInt()) : kind;
            const QString label = tr(meas::tag(kind));
            auto *check = new QCheckBox(card);
            m_scopeReadoutChecks[c][row] = check;
            check->setObjectName(QStringLiteral("scopeReadout_%1_%2").arg(channel, label));
            check->setText(tr(meas::tag(m_readoutKinds[c][row])));
            const unsigned bit = 1u << kind;
            connect(check, &QCheckBox::toggled, this, [this, c, bit, key](bool on) {
                m_scopeReadoutMask[c] = on ? m_scopeReadoutMask[c] | bit : m_scopeReadoutMask[c] & ~bit;
                QSettings().setValue(key, m_scopeReadoutMask[c]);
                refreshScopeReadouts(c);
            });
            layout->addWidget(check, c + 1, row + 1, Qt::AlignCenter);
            ++row;
        }
    }
    for (int i = 0; i < 4; ++i)
        layout->setColumnStretch(i, 1);
    return card;
}

void ControlDock::chooseReadout(int c, meas::Kind current, QPoint global)
{
    if (!(m_visibleScopeReadoutMask[c] & (1u << current)))
        return;
    auto *menu = new QMenu(this);
    menu->setObjectName(QStringLiteral("scopeReadoutMenu"));
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->addSection(QStringLiteral("CH%1 · %2").arg(c + 1).arg(tr(meas::name(current))));
    for (int i = 0; i < meas::Count; ++i) {
        const auto kind = meas::Kind(i);
        if (kind == meas::Off)
            continue;
        auto *action = menu->addAction(tr(meas::name(kind)));
        action->setData(i);
        action->setCheckable(true);
        action->setChecked(kind == current);
        action->setEnabled(kind == current || !(m_visibleScopeReadoutMask[c] & (1u << kind)));
        connect(action, &QAction::triggered, this, [this, c, current, kind] {
            auto &rows = m_readoutKinds[c];
            const auto row = std::find(rows.begin(), rows.end(), current);
            if (row == rows.end() || current == kind)
                return;
            const auto other = std::find(rows.begin(), rows.end(), kind);
            if (other != rows.end())
                *other = current;
            *row = kind;
            QVariantList saved;
            for (auto k : rows)
                saved.append(int(k));
            QSettings().setValue(QStringLiteral("trace/readouts/CH%1/kinds").arg(c + 1), saved);
            refreshScopeReadouts(c);
        });
    }
    menu->popup(global);
}

void ControlDock::refreshScopeReadouts(int c)
{
    const ChannelState &channel = m_state.ch[c];
    const bool on = m_online && (channel.known & (1 << DeviceState::Disp)) && channel.disp;
    unsigned shown = 0;
    for (int row = 0; row < 3; ++row) {
        const auto kind = m_readoutKinds[c][row];
        const bool checked = on && (m_scopeReadoutMask[c] & (1u << kScopeReadoutKinds[row]));
        if (checked)
            shown |= 1u << kind;
        auto *check = m_scopeReadoutChecks[c][row];
        const QSignalBlocker block(check);
        check->setText(tr(meas::tag(kind)));
        check->setAccessibleName(QStringLiteral("CH%1 %2").arg(c + 1).arg(tr(meas::name(kind))));
        check->setToolTip(kind == meas::Fc
            ? tr("De frequentieteller van de meter is beschikbaar op het triggerkanaal.") : tr(meas::name(kind)));
        check->setEnabled(on);
        check->setChecked(checked);
    }
    if (m_visibleScopeReadoutMask[c] != shown) {
        m_visibleScopeReadoutMask[c] = shown;
        emit scopeReadoutMaskChanged(c, shown);
    }
}

QWidget *ControlDock::buildSummaryBox()
{
    auto *box = new QWidget(this);
    auto *lay = new QVBoxLayout(box);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(8);

    auto makeSumCard = [&](const QString &colorHex, const QString &title) {
        auto *card = new QFrame(box);
        card->setObjectName(QStringLiteral("sumCard"));
        card->setCursor(Qt::PointingHandCursor);
        card->setToolTip(tr("Klik om de bediening uit te klappen"));
        card->installEventFilter(this);
        auto *v = new QVBoxLayout(card);
        v->setContentsMargins(10, 8, 10, 8);
        v->setSpacing(2);
        auto *name = new QLabel(card);
        theme::setRichText(name, QStringLiteral("<span style=\"color:%1\">%2</span>")
                                 .arg(colorHex, title));
        name->setProperty("cls", QStringLiteral("cardTitle"));
        v->addWidget(name);
        return std::pair<QFrame *, QVBoxLayout *>{card, v};
    };

    for (int c = 0; c < 2; ++c) {
        auto [card, v] = makeSumCard(theme::channelToken(c), QStringLiteral("CH%1").arg(c + 1));
        m_sumCh[c].scale = new QLabel(QStringLiteral("--"), card);
        m_sumCh[c].scale->setProperty("cls", QStringLiteral("sumBig"));
        m_sumCh[c].meta = new QLabel(QStringLiteral("--"), card);
        m_sumCh[c].meta->setProperty("cls", QStringLiteral("sumSm"));
        m_sumCh[c].pos = new QLabel(QStringLiteral("--"), card);
        m_sumCh[c].pos->setProperty("cls", QStringLiteral("sumSm"));
        auto *hint = new QLabel(tr("klik om aan te passen"), card);
        hint->setProperty("cls", QStringLiteral("sumHint"));
        v->addWidget(m_sumCh[c].scale);
        v->addWidget(m_sumCh[c].meta);
        v->addWidget(m_sumCh[c].pos);
        v->addWidget(hint);
        lay->addWidget(card);
    }

    auto [tcard, tv] = makeSumCard(QStringLiteral("#fb923c"), tr("Trigger"));
    m_sumTrig.main = new QLabel(QStringLiteral("--"), tcard);
    m_sumTrig.main->setProperty("cls", QStringLiteral("sumBig"));
    m_sumTrig.level = new QLabel(QStringLiteral("--"), tcard);
    m_sumTrig.level->setProperty("cls", QStringLiteral("sumSm"));
    m_sumTrig.sweep = new QLabel(QStringLiteral("--"), tcard);
    m_sumTrig.sweep->setProperty("cls", QStringLiteral("sumSm"));
    auto *thint = new QLabel(tr("klik om aan te passen"), tcard);
    thint->setProperty("cls", QStringLiteral("sumHint"));
    tv->addWidget(m_sumTrig.main);
    tv->addWidget(m_sumTrig.level);
    tv->addWidget(m_sumTrig.sweep);
    tv->addWidget(thint);
    lay->addWidget(tcard);

    auto [ccard, cv] = makeSumCard(QStringLiteral("#a78bfa"), tr("Cursors"));
    m_sumCur = new QLabel(QStringLiteral("--"), ccard);
    m_sumCur->setProperty("cls", QStringLiteral("sumSm"));
    m_sumCur->setTextFormat(Qt::RichText);
    m_sumCur->setWordWrap(true);
    auto *chint = new QLabel(tr("klik om aan te passen"), ccard);
    chint->setProperty("cls", QStringLiteral("sumHint"));
    cv->addWidget(m_sumCur);
    cv->addWidget(chint);
    lay->addWidget(ccard);

    return box;
}

void ControlDock::setCollapsed(bool collapsed)
{
    if (m_collapsed == collapsed)
        return;
    m_collapsed = collapsed;
    m_fullBox->setVisible(!collapsed);
    m_sumBox->setVisible(collapsed);

    m_toggleBtn->setText(collapsed ? QStringLiteral("\u00BB ") + tr("Bediening")
                                   : QStringLiteral("\u00AB ") + tr("Bediening"));
    emit collapsedChanged(collapsed);
}

void ControlDock::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF face = QRectF(rect()).adjusted(3.5, 2.5, -3.5, -2.5);
    QLinearGradient finish(0, 0, 0, 80);
    finish.setColorAt(0, theme::color("#293a46"));
    finish.setColorAt(1, theme::color("#202b34"));
    painter.setBrush(finish);
    painter.setPen(QPen(theme::color("#495b68"), 1));
    painter.drawRoundedRect(face, 9, 9);
    painter.setBrush(panel::caseGrain());
    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(face, 9, 9);
    if (!m_fullBox->isVisible())
        return;

    painter.translate(m_fullBox->pos());
    for (int i = 0; i < m_frontLayout->count(); ++i) {
        const QRect area = m_frontLayout->itemAt(i)->geometry();
        if (i == m_frontLayout->count() - 2 && m_triggerFrame->isVisible()) {
            painter.setPen(theme::color("#495a65"));
            painter.drawLine(area.left(), area.center().y(), area.right(), area.center().y());
        }
        if (area != m_channelBox->geometry() && !area.contains(m_triggerFrame->geometry()))
            continue;
        QLinearGradient well(area.topLeft(), area.bottomLeft());
        well.setColorAt(0, theme::color("#101e28").darker(116));
        well.setColorAt(1, theme::color("#101e28").darker(136));
        painter.setBrush(well);
        painter.setPen(QPen(theme::color("#536775"), 1));
        painter.drawRoundedRect(QRectF(area).adjusted(0.5, 0.5, -0.5, -0.5), 9, 9);
        painter.setPen(theme::color("#334651"));
        painter.drawLine(area.center().x(), area.top() + 10, area.center().x(), area.bottom() - 10);
    }
}

bool ControlDock::eventFilter(QObject *o, QEvent *e)
{
    if ((o == m_channelBox || o == m_triggerFrame) && e->type() == QEvent::Resize) {
        // Both rows must leave room for their own captions and controls.
        const int room = qMin(m_channelBox->height() - m_channelBox->minimumSizeHint().height(),
                              m_triggerFrame->height() - m_triggerFrame->minimumSizeHint().height());
        const int minimum = m_card[0].scaleDial->minimumHeight();
        const int diameter = qBound(minimum, minimum + room, 104);
        for (auto *dial : m_fullBox->findChildren<QDial *>())
            dial->setMaximumSize(diameter, diameter);
    }
    if (e->type() == QEvent::MouseButtonRelease) {
        auto *me = static_cast<QMouseEvent *>(e);
        if (me->button() == Qt::LeftButton && o->objectName() == QLatin1String("sumCard")) {
            setCollapsed(false);
            return true;
        }
    }
    return QWidget::eventFilter(o, e);
}

QWidget *ControlDock::buildCard(int c)
{
    Card &k = m_card[c];
    const int ch = c + 1;
    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("card"));
    card->setProperty("channelCard", true);
    card->setProperty("channelNumber", ch);
    auto *v = new QVBoxLayout(card);
    v->setContentsMargins(theme::kScopeCardMargins);
    v->setSpacing(theme::kScopeCardSpacing);

    auto *header = new QHBoxLayout;
    header->setSpacing(theme::kScopeCardSpacing);
    auto *name = new QLabel(card);
    theme::setRichText(name, QStringLiteral("<span style=\"color:%1\">%2</span>")
                                 .arg(theme::channelToken(c), QStringLiteral("CH %1").arg(ch)));
    name->setProperty("cls", QStringLiteral("cardTitle"));
    name->setFixedHeight(theme::kScopeButtonHeight);
    auto *stripe = new QFrame(card);
    stripe->setFixedSize(34, 2);
    theme::setInlineStyle(stripe, QStringLiteral("background: %1; border: none;").arg(theme::channelToken(c)));
    header->addWidget(stripe);
    header->addStretch();
    header->addWidget(name);
    header->addStretch();

    k.probe = new QComboBox(card);
    k.probe->setObjectName(QStringLiteral("scopeProbe%1").arg(ch));
    k.probe->setFixedSize(78, 26);
    k.probe->setToolTip(tr("Probefactor CH%1").arg(ch));
    k.probe->setAccessibleName(k.probe->toolTip());
    for (int ratio : kProbes)
        k.probe->addItem(tr("Probe") + QStringLiteral(" %1×").arg(ratio), ratio);
    connect(k.probe, QOverload<int>::of(&QComboBox::activated), this,
            [this, ch, combo = k.probe](int i) {
        emit channelValue(ch, DeviceState::Prob, combo->itemData(i).toDouble());
    });
    k.on = new panel::Key(card);
    setScopeIconButton(k.on, tr("Kanaal %1 aan of uit").arg(ch),
        scopeIcon({{{8,2},{8,8}}, {{5,4},{3,6},{3,10},{5,13},{8,14},{11,13},{13,10},{13,6},{11,4}}}));
    k.on->setCheckable(true);
    k.on->setProperty("accentChannel", c);

    connect(k.on, &QPushButton::clicked, this,
            [this, ch](bool on) { emit channelValue(ch, DeviceState::Disp, on ? 1.0 : 0.0); });
    k.on->setFixedSize(34, 26);
    k.on->setIconSize(QSize(16, 16));
    header->addWidget(k.on);
    v->addLayout(header);

    k.scaleDial = new ScopeDial(card);
    k.scaleDial->setObjectName(QStringLiteral("scopeScaleDial%1").arg(ch));
    k.scaleDial->setAccessibleName(tr("V/div CH%1").arg(ch));
    k.scaleDial->setToolTip(tr("V/div CH%1. Klik links of rechts, sleep omhoog of omlaag, of gebruik het scrollwiel.").arg(ch));
    k.scaleDial->setWrapping(false);
    k.scaleDial->setRange(0, kMvCount - 1);
    k.scaleDial->setValue(0);
    k.scaleDial->setChannel(c);
    k.scaleDial->setEnabled(false);
    connect(k.scaleDial, &QDial::valueChanged, this, [this, c](int index) { setScaleIndex(c, index); });
    v->addWidget(k.scaleDial, 1, Qt::AlignCenter);
    auto *scaleLabel = new QLabel(tr("V/div").toUpper(), card);
    scaleLabel->setObjectName(QStringLiteral("scopeScaleLabel%1").arg(ch));
    scaleLabel->setAlignment(Qt::AlignCenter);
    v->addWidget(scaleLabel);
    k.scale = value(card);
    k.scaleDial->linkDisplay(k.scale);
    k.scale->setProperty("dialValue", true);
    k.scale->setObjectName(QStringLiteral("scopeScaleValue%1").arg(ch));
    k.scale->setFixedHeight(30);
    v->addWidget(k.scale);

    auto *coupling = new QHBoxLayout;
    coupling->setSpacing(3);
    for (int i : {1, 0}) {
        auto *key = new panel::Key(i ? QStringLiteral("AC") : QStringLiteral("DC"), card);
        k.coupling[i] = key;
        key->setProperty("accentChannel", c);
        key->setFixedHeight(28);
        key->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        key->setCheckable(true);
        key->setToolTip(tr("Koppeling CH%1").arg(ch) + QStringLiteral(" · ") + key->text());
        coupling->addWidget(key);
        connect(key, &QPushButton::clicked, this, [this, ch, i] {
            auto &keys = m_card[ch - 1].coupling;
            keys[i]->setChecked(true);
            keys[1 - i]->setChecked(false);
            emit channelValue(ch, DeviceState::Coup, i);
        });
    }
    coupling->addWidget(k.probe);
    v->addLayout(coupling);

    auto *pu = new panel::Key(card);
    auto *pd = new panel::Key(card);
    setScopeIconButton(pu, tr("Verplaats de trace van CH%1 omhoog").arg(ch),
        scopeIcon({{{3,9},{8,4},{13,9}}, {{8,4},{8,13}}}));
    setScopeIconButton(pd, tr("Verplaats de trace van CH%1 omlaag").arg(ch),
        scopeIcon({{{3,7},{8,12},{13,7}}, {{8,12},{8,3}}}));
    // Holding an arrow repeats about twice per second, like the meter's own
    // scale keys (OpenOSC 0.23.9); one tap still steps at once.
    for (auto *button : {pu, pd}) {
        button->setAutoRepeat(true);
        button->setAutoRepeatDelay(400);
        button->setAutoRepeatInterval(500);
    }
    k.pos = value(card);
    k.pos->setFixedSize(78, theme::kScopeDisplayHeight);
    auto *pz = new panel::Key(card);
    setScopeIconButton(pz, tr("Zet CH%1 terug op de middenlijn").arg(ch),
        scopeIcon({{{2,8},{14,8}}, {{8,2},{8,14}}, {{6,6},{10,6},{10,10},{6,10},{6,6}}}));
    connect(pu, &QPushButton::clicked, this, [this, c] { stepPos(c, +0.2); });
    connect(pd, &QPushButton::clicked, this, [this, c] { stepPos(c, -0.2); });
    connect(pz, &QPushButton::clicked, this,
            [this, ch] { emit channelValue(ch, DeviceState::Offs, 0.0); });
    auto *position = new QHBoxLayout;
    position->addWidget(new QLabel(tr("Positie"), card));
    position->addStretch();
    position->addWidget(k.pos);
    v->addLayout(position);
    auto *posSteps = new QHBoxLayout;
    for (auto *button : {pd, pu, pz}) {
        button->setMaximumWidth(QWIDGETSIZE_MAX);
        posSteps->addWidget(button, 1);
    }
    v->addLayout(posSteps);
    return card;
}

QWidget *ControlDock::buildTrigCard()
{
    TrigCard &k = m_trig;
    auto *card = new QWidget(this);
    auto *selectors = new QVBoxLayout(card);
    selectors->setContentsMargins(0, 0, 0, 0);
    selectors->setSpacing(theme::kScopeCardSpacing);
    selectors->addLayout(triggerGroup(card, tr("Bron"), {&k.src[0], &k.src[1]}));
    selectors->addLayout(triggerGroup(card, tr("Flank"), {&k.rise, &k.fall}));
    for (int i = 0; i < 2; ++i) {
        k.src[i]->setProperty("accentChannel", i);
        k.src[i]->setFixedHeight(theme::kScopeButtonHeight);
        k.src[i]->setToolTip(tr("Trigger op CH%1 (het kanaal moet aan staan)").arg(i + 1));
        panelButton(k.src[i], QStringLiteral("CH%1").arg(i + 1));
        connect(k.src[i], &QPushButton::clicked, this,
                [this, i] { emit triggerValue(DeviceState::TSour, i + 1); });
    }
    setScopeIconButton(k.rise, tr("Stijgende flank"),
        scopeIcon({{{2,12},{7,12},{7,4},{14,4}}, {{10,7},{14,4},{10,1}}}));
    setScopeIconButton(k.fall, tr("Dalende flank"),
        scopeIcon({{{2,4},{7,4},{7,12},{14,12}}, {{10,9},{14,12},{10,15}}}));
    for (auto *key : {k.rise, k.fall}) {
        key->setMaximumWidth(QWIDGETSIZE_MAX);
        key->setProperty("triggerKey", true);
    }
    connect(k.rise, &QPushButton::clicked, this,
            [this] { emit triggerValue(DeviceState::TSlop, 1.0); });
    connect(k.fall, &QPushButton::clicked, this,
            [this] { emit triggerValue(DeviceState::TSlop, 0.0); });

    k.noiseFilter = new panel::Key(card);
    k.noiseFilter->setObjectName(QStringLiteral("triggerNoiseFilter"));
    k.noiseFilter->setCheckable(true);
    setScopeIconButton(k.noiseFilter, tr("Ruisfilter"),
        scopeIcon({{{2,3},{14,3},{10,8},{10,12},{6,14},{6,8},{2,3}}}),
        tr("Onderdruk valse triggers door ruis"));
    connect(k.noiseFilter, &QPushButton::clicked, this,
            [this](bool on) { emit triggerValue(DeviceState::TNrej, on ? 1.0 : 0.0); });

    m_triggerAlign = new panel::Key(card);
    m_triggerAlign->setObjectName(QStringLiteral("triggerAlignTrace"));
    m_triggerAlign->setCheckable(true);
    setScopeIconButton(m_triggerAlign, tr("Trace uitlijnen"),
        scopeIcon({{{8,2},{8,14}}, {{2,11},{5,11},{11,5},{14,5}}, {{2,8},{5,8}}, {{11,8},{14,8}}}),
        tr("Verschuif de opname met een fractie van een sample zodat het signaal de triggerdrempel op t = 0 kruist."));
    m_triggerAlign->setChecked(QSettings().value(QStringLiteral("trace/align"), true).toBool());
    connect(m_triggerAlign, &QPushButton::clicked, this, [this](bool on) {
        QSettings().setValue(QStringLiteral("trace/align"), on);
        emit trigAlignChanged(on);
    });
    return card;
}

void ControlDock::setCursorReadout(int mode, double tA, double tB, double vA, double vB, int)
{
    QStringList parts, lparts;
    const QString tag = QStringLiteral("<span style=\"color:#64748b\">%1</span>&nbsp;");
    if (mode & 1) {
        const double dt = tB - tA;
        parts << tag.arg(QStringLiteral("dt")) + fmt::seconds(dt);
        if (std::abs(dt) > 0.0) {
            const double f = 1.0 / std::abs(dt);
            parts << tag.arg(QStringLiteral("1/dt"))
                         + (f >= 1e6   ? QStringLiteral("%1 MHz").arg(f / 1e6, 0, 'g', 4)
                            : f >= 1e3 ? QStringLiteral("%1 kHz").arg(f / 1e3, 0, 'g', 4)
                                       : QStringLiteral("%1 Hz").arg(f, 0, 'g', 4));
        }
    }
    if (mode & 2) {
        lparts << tag.arg(QStringLiteral("A")) + fmt::volts(vA);
        lparts << tag.arg(QStringLiteral("B")) + fmt::volts(vB);
        lparts << tag.arg(QStringLiteral("dV")) + fmt::volts(vB - vA);
    }
    const QString sep = QStringLiteral("&nbsp;&nbsp;");
    QStringList lines;
    if (!parts.isEmpty())
        lines << parts.join(sep);
    if (!lparts.isEmpty())
        lines << lparts.join(sep);
    const QString text = lines.isEmpty() ? QStringLiteral("--")
                                         : lines.join(QStringLiteral("<br>"));
    if (m_sumCur)
        theme::setRichText(m_sumCur, text);
}

void ControlDock::refreshTrig()
{
    const TriggerState &t = m_state.trig;
    TrigCard &k = m_trig;
    const bool sourKnown = t.known & (1 << DeviceState::TSour);
    for (int i = 0; i < 2; ++i) {
        setSegChecked(k.src[i], sourKnown && t.source == i + 1);
        // The meter refuses (-221) a source that is not displayed.
        const ChannelState &cs = m_state.ch[i];
        const bool on = (cs.known & (1 << DeviceState::Disp)) && cs.disp;
        k.src[i]->setEnabled(m_online && on);
    }
    const bool slopKnown = t.known & (1 << DeviceState::TSlop);
    setSegChecked(k.rise, slopKnown && t.rising);
    setSegChecked(k.fall, slopKnown && !t.rising);
    const QString level = (t.known & (1 << DeviceState::TLev)) && std::isfinite(t.level)
        ? (t.level >= 0.0 ? QStringLiteral("+") : QString()) + fmt::volts(t.level)
        : QStringLiteral("--");
    const bool sweKnown = t.known & (1 << DeviceState::TSwe);
    for (int i = 0; i < 3; ++i)
        setSegChecked(k.swe[i], sweKnown && t.sweep == i);
    const bool nrKnown = t.known & (1 << DeviceState::TNrej);
    k.noiseFilter->setChecked(nrKnown && t.nrej);
    const QString noiseState = !nrKnown ? QStringLiteral("\u2014") : t.nrej ? tr("Aan") : tr("Uit");
    k.noiseFilter->setToolTip(tr("Ruisfilter · %1").arg(noiseState) + QLatin1Char('\n')
                              + tr("Onderdruk valse triggers door ruis"));

    const QString dash = QStringLiteral("--");
    if (sourKnown || slopKnown) {
        const QString src = sourKnown ? QStringLiteral("CH%1").arg(t.source) : dash;
        const QString slp = slopKnown ? (t.rising ? QStringLiteral("\u2197") : QStringLiteral("\u2198")) : QString();
        m_sumTrig.main->setText(src + (slp.isEmpty() ? QString() : QLatin1Char(' ') + slp));
    } else {
        m_sumTrig.main->setText(dash);
    }
    emit triggerLevelTextChanged(level);
    m_sumTrig.level->setText(tr("niveau %1").arg(level));
    static const char *const kSweNames[3] = {"Auto", "Normaal", "Eenmalig"};
    m_sumTrig.sweep->setText(sweKnown && t.sweep >= 0 && t.sweep < 3
                                 ? tr(kSweNames[t.sweep])
                                 : dash);
}

void ControlDock::stepLevel(int dir)
{
    TriggerState &t = m_state.trig;
    const ChannelState &cs = m_state.ch[qBound(1, t.source, 2) - 1];
    if (!m_online || !(t.known & (1 << DeviceState::TLev)) || !std::isfinite(t.level) || cs.scal <= 0.0)
        return;
    // Optimistic like stepPos: auto-repeat steps from the new value.
    t.level += dir * cs.scal / 25.0;
    refreshTrig();
    localStep();
    emit triggerValue(DeviceState::TLev, t.level);
}

void ControlDock::setOnline(bool online)
{
    m_online = online;
    emit onlineChanged(online);
    for (auto *mode : m_trig.swe)
        mode->setEnabled(online);
    m_triggerZero->setEnabled(online);
    m_trig.noiseFilter->setEnabled(online);
    m_triggerAlign->setEnabled(online);
    m_triggerType->setEnabled(online || triggerSettingsShown());
    for (auto *group : {m_channelBox, m_triggerPage})
        for (auto *button : group->findChildren<QPushButton *>())
            button->setEnabled(online);
    for (auto &card : m_card) {
        card.probe->setEnabled(online);
    }
    if (!online) {
        m_hold.stop();
        m_lastStep.invalidate();
        m_havePending = false;
        m_state = DeviceState{};
    }
    for (int c = 0; c < 2; ++c)
        refresh(c);
    refreshTrig();
}

void ControlDock::setState(const DeviceState &s)
{
    if (m_lastStep.isValid()) {
        const qint64 elapsed = m_lastStep.elapsed();
        if (elapsed < kHoldMs) {
            m_pending = s;
            m_havePending = true;
            m_hold.start(qMax(1, int(kHoldMs - elapsed)));
            return;
        }
    }
    applyState(s);
}

void ControlDock::localStep()
{
    m_lastStep.restart();
}

void ControlDock::applyState(const DeviceState &s)
{
    m_state = s;
    refresh(0);
    refresh(1);
    refreshTrig();
}

void ControlDock::refresh(int c)
{
    refreshScopeReadouts(c);
    const ChannelState &cs = m_state.ch[c];
    Card &k = m_card[c];
    const QString dash = QStringLiteral("--");
    k.on->setChecked(cs.disp);

    repolish(k.on);
    const bool dispKnown = cs.known & (1 << DeviceState::Disp);
    // A channel that is switched off carries no signal, so its V/div and
    // position displays stay dark until the probe is on again.
    const bool on = dispKnown && cs.disp;
    const bool scaleKnown = (cs.known & (1 << DeviceState::Scal)) && cs.scal > 0.0;
    k.scale->setText(!on ? QString() : scaleKnown ? fmt::volts(cs.scal) : dash);
    k.scaleDial->setEnabled(m_online && scaleKnown && cs.prob > 0.0);
    {
        const QSignalBlocker block(k.scaleDial);
        k.scaleDial->setValue(scaleKnown && cs.prob > 0.0 ? scaleIndex(cs) : 0);
    }
    if (!on) {
        k.pos->clear();
        k.pos->setToolTip(QString());
    } else if ((cs.known & (1 << DeviceState::Offs)) && cs.scal > 0.0) {
        const double d = cs.offs / cs.scal;
        k.pos->setText(QStringLiteral("%1%2").arg(d >= 0 ? "+" : "").arg(d, 0, 'f', 2));
        k.pos->setToolTip(fmt::volts(cs.offs));
    } else {
        k.pos->setText(dash);
    }
    const bool coupKnown = cs.known & (1 << DeviceState::Coup);
    k.coupling[0]->setChecked(coupKnown && !cs.ac);
    k.coupling[1]->setChecked(coupKnown && cs.ac);
    k.probe->setCurrentIndex(-1);
    if (cs.known & (1 << DeviceState::Prob)) {
        const int ratio = qRound(cs.prob);
        int index = k.probe->findData(ratio);
        if (index < 0) {
            k.probe->addItem(tr("Probe") + QStringLiteral(" %1×").arg(ratio), ratio);
            index = k.probe->count() - 1;
        }
        k.probe->setCurrentIndex(index);
    }

    m_sumCh[c].scale->setText(dispKnown && !cs.disp ? tr("UIT")
                              : scaleKnown ? k.scale->text() + tr("/div") : dash);
    emit channelSummaryChanged(c + 1, m_sumCh[c].scale->text());
    const QString coupStr = coupKnown ? (cs.ac ? QStringLiteral("AC") : QStringLiteral("DC")) : dash;
    m_sumCh[c].meta->setText(QStringLiteral("%1 \u00B7 %2").arg(coupStr, k.probe->currentText()));
    const QString posText = k.pos->text().isEmpty() ? dash : k.pos->text();
    m_sumCh[c].pos->setText(tr("positie %1").arg(posText));
    const int active = m_state.ch[0].disp ? 0 : m_state.ch[1].disp ? 1 : -1;
    emit displayChannelChanged(active + 1, active >= 0 ? m_sumCh[active].scale->text() : dash);
}

void ControlDock::setScaleIndex(int c, int idx)
{
    ChannelState &cs = m_state.ch[c];
    if (!m_online || !(cs.known & (1 << DeviceState::Scal)) || cs.scal <= 0.0 || cs.prob <= 0.0)
        return;
    const double v = kMv[idx] / 1000.0 * cs.prob;
    if (std::abs(v - cs.scal) < 1e-12)
        return;
    // Optimistic: auto-repeat steps from the new value; the read-back
    // corrects it if the meter refused. The offset in volts is not
    // touched here: the read-back cycle picks up what the meter did.
    cs.scal = v;
    refresh(c);
    localStep();
    emit channelValue(c + 1, DeviceState::Scal, v);
}

void ControlDock::stepPos(int c, double divs)
{
    ChannelState &cs = m_state.ch[c];
    if (!(cs.known & (1 << DeviceState::Scal)) || cs.scal <= 0.0)
        return;
    double d = std::round((cs.offs / cs.scal + divs) * 20.0) / 20.0;
    d = qBound(-4.0, d, 4.0);
    cs.offs = d * cs.scal;
    refresh(c);
    localStep();
    emit channelValue(c + 1, DeviceState::Offs, cs.offs);
}

// ---------------------------------------------------------- RecordDepthBox

RecordDepthBox::RecordDepthBox(QWidget *parent)
    : QComboBox(parent)
{
    setAccessibleName(tr("Opnamediepte per kanaal"));
    setToolTip(tr("Geheugendiepte per kanaal. De meter kiest een passend opnamegeheugen."));
    setPlaceholderText(QStringLiteral("--"));
    setEnabled(false); // enabled by setOnline() once the meter reports a depth
    connect(this, QOverload<int>::of(&QComboBox::activated), this, [this](int index) {
        if (index >= 0 && index < m_depthPresets)
            emit depthChosen(itemData(index).toInt());
    });
}

void RecordDepthBox::setOnline(bool online)
{
    m_online = online;
    if (!online)
        setDepth(0);
    else
        setEnabled(currentIndex() >= 0);
}

void RecordDepthBox::setDepth(int points, int channels)
{
    if (channels != m_depthChannels) {
        m_depthChannels = channels;
        clear();
        // The firmware budgets 64K–512K total, divided among active channels.
        for (int kib : {32, 64, 128, 256, 512})
            if ((kib != 32 || channels != 1) && (kib != 512 || channels != 2))
                addItem(tr("%1K").arg(kib), kib * 1024);
        m_depthPresets = count();
    }
    const int reportedIndex = findData(points);
    if (count() > m_depthPresets && reportedIndex != m_depthPresets)
        removeItem(m_depthPresets);
    int index = reportedIndex;
    if (points > 0 && index < 0) {
        const QString label = points % 1024 == 0 ? tr("%1K").arg(points / 1024)
                                                 : tr("%1").arg(points);
        addItem(label, points);
        index = m_depthPresets;
    }
    setCurrentIndex(index);
    setEnabled(m_online && index >= 0);
}

// ------------------------------------------------------------------ HorizBar

HorizBar::HorizBar(ScopeDial *timeDial, QPushButton *center, QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("horiz"));
    setAttribute(Qt::WA_StyledBackground, true);
    auto *column = new QVBoxLayout(this);
    column->setContentsMargins(theme::kScopeCardMargins);
    column->setSpacing(theme::kScopeCardSpacing);
    auto *heading = new QLabel(tr("Tijdbasis").toUpper(), this);
    heading->setFixedHeight(20);
    heading->setProperty("cls", QStringLiteral("cardTitle"));
    heading->setAlignment(Qt::AlignCenter);
    column->addWidget(heading);
    m_roll = new panel::Key(this);
    m_roll->setObjectName(QStringLiteral("scopeRoll"));
    m_roll->setCheckable(true);
    setScopeIconButton(m_roll, tr("Rolmodus"),
        scopeIcon({{{2,8},{4,8},{6,4},{8,12},{10,8},{14,8}}, {{11,5},{14,8},{11,11}}}),
        tr("Bij 200 ms/div of langzamer rolt de trace van rechts het scherm in."));
    m_recordDepth = new RecordDepthBox(this);
    m_recordDepth->setObjectName(QStringLiteral("recordDepth"));
    connect(m_recordDepth, &RecordDepthBox::depthChosen, this, &HorizBar::recordDepthChanged);
    column->addWidget(timeDial, 1, Qt::AlignCenter);
    auto *timeLabel = new QLabel(tr("Tijd/div").toUpper(), this);
    timeLabel->setObjectName(QStringLiteral("scopeTimeDialLabel"));
    timeLabel->setAlignment(Qt::AlignCenter);
    timeLabel->setFixedHeight(16);
    column->addWidget(timeLabel);
    m_tb = value(this);
    timeDial->linkDisplay(m_tb);
    m_tb->setObjectName(QStringLiteral("scopeTimeDialValue"));
    m_tb->setProperty("dialValue", true);
    m_tb->setFixedHeight(30);
    column->addWidget(m_tb);
    m_pos = value(this);
    m_pos->setObjectName(QStringLiteral("scopeTimePosition"));
    m_pos->setFixedHeight(theme::kScopeButtonHeight);
    auto *rows = new QWidget(this);
    rows->setFixedHeight(2 * theme::kScopeButtonHeight + theme::kScopeCardSpacing);
    auto *settings = new QGridLayout(rows);
    settings->setContentsMargins(0, 0, 0, 0);
    settings->setSpacing(theme::kScopeCardSpacing);
    settings->addWidget(new QLabel(tr("Positie"), this), 0, 0);
    settings->addWidget(m_pos, 0, 1);
    settings->addWidget(new QLabel(tr("Buffer"), this), 1, 0);
    m_recordDepth->setFixedSize(theme::kScopeDisplayWidth, theme::kScopeButtonHeight);
    settings->addWidget(m_recordDepth, 1, 1);
    column->addWidget(rows);
    auto *buttons = new QHBoxLayout;
    center->setObjectName(QStringLiteral("scopeTimeCenter"));
    panelButton(m_roll, tr("Rol"));
    panelButton(center, tr("Centreren"));
    buttons->addWidget(m_roll, 1);
    buttons->addWidget(center, 1);
    column->addLayout(buttons);
    connect(m_roll, &QPushButton::clicked, this, &HorizBar::rollChanged);

    setOnline(false);
}

void HorizBar::setOnline(bool online)
{
    m_online = online;
    m_recordDepth->setOnline(online);
    m_roll->setEnabled(online);
    if (!online) {
        m_tb->setText(QStringLiteral("--"));
        emit timebaseTextChanged(QStringLiteral("--"));
        m_pos->setText(QStringLiteral("--"));
        setRoll(false, false);
        setRecordDepth(0);
    }
}

void HorizBar::setRecordDepth(int points, int channels)
{
    m_recordDepth->setDepth(points, channels);
}

void HorizBar::setRoll(bool known, bool on)
{
    m_roll->setChecked(known && on);
}

void HorizBar::setHoriz(double scal, double pos)
{
    if (scal <= 0.0)
        return;
    const QString time = fmt::seconds(scal);
    m_tb->setText(time);
    emit timebaseTextChanged(time);
    // TIM:OFFS from TRIG:POS (same knob, meter probe).
    const double offs = (0.5 - pos / 100.0) * 10.0 * scal;
    const QString s = fmt::seconds(offs);
    m_pos->setText(offs > 0.0 ? QStringLiteral("+") + s : s);
}
