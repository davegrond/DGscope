#include "virtualdialog.h"

#include "theme.h"

#include <QCheckBox>
#include <QCoreApplication>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

namespace {

// The numeric face draws no step buttons of its own, so every field gets the
// same arrow pair the generator uses.
QWidget *stepRow(QWidget *parent, QDoubleSpinBox *spin)
{
    spin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    auto *row = new QWidget(parent);
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(3);
    layout->addWidget(spin, 1);

    auto *down = new QPushButton(QStringLiteral("\u25BC"), row);
    auto *up = new QPushButton(QStringLiteral("\u25B2"), row);
    down->setObjectName(spin->objectName() + QStringLiteral("Down"));
    up->setObjectName(spin->objectName() + QStringLiteral("Up"));
    down->setAccessibleName(QCoreApplication::translate("VirtualDialog", "Verlagen"));
    up->setAccessibleName(QCoreApplication::translate("VirtualDialog", "Verhogen"));
    for (auto *button : {down, up}) {
        button->setProperty("instrumentStep", true);
        button->setFixedSize(24, 26);
        button->setAutoRepeat(true);
        button->setAutoRepeatInterval(80);
        button->setFocusPolicy(Qt::NoFocus);
    }
    QObject::connect(down, &QPushButton::clicked, spin, &QDoubleSpinBox::stepDown);
    QObject::connect(up, &QPushButton::clicked, spin, &QDoubleSpinBox::stepUp);
    layout->addWidget(down);
    layout->addWidget(up);
    return row;
}

} // namespace

VirtualDialog::VirtualDialog(QWidget *parent)
    : InstrumentDialog(tr("Virtuele meter"), QStringLiteral("virtualMeterDialog"), parent)
{
    setMinimumSize(640, 430);
    auto *body = contentLayout();

    auto *intro = new QLabel(
        tr("Simuleer een signaal op kanaal 1 en 2. De scope gebruikt de bestaande "
           "verbindingslaag; er is geen meter nodig."),
        this);
    intro->setWordWrap(true);
    intro->setTextFormat(Qt::PlainText);
    body->addWidget(intro);

    auto *row = new QHBoxLayout;
    row->setSpacing(12);
    for (int c = 0; c < 2; ++c)
        row->addWidget(buildCard(c), 1);
    body->addLayout(row);

    m_note = new QLabel(this);
    m_note->setProperty("cls", QStringLiteral("dim"));
    m_note->setWordWrap(true);
    m_note->setTextFormat(Qt::PlainText);
    body->addWidget(m_note);
    body->addStretch();

    // The header carries the dialog's close button; only the link action is
    // left here.
    auto *actions = new QHBoxLayout;
    m_action = new QPushButton(tr("Start virtuele meter"), this);
    m_action->setObjectName(QStringLiteral("virtualStart"));
    m_action->setProperty("mainAction", true);
    connect(m_action, &QPushButton::clicked, this, [this] {
        if (m_active)
            emit stopRequested();
        else
            emit startRequested();
    });
    actions->addStretch();
    actions->addWidget(m_action);
    body->addLayout(actions);

    setLinkState(false, false);
}

QWidget *VirtualDialog::buildCard(int channel)
{
    auto *card = new QFrame(this);
    card->setProperty("instrumentCard", true);
    card->setObjectName(QStringLiteral("virtualChannel%1").arg(channel + 1));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(7);

    auto *title = new QLabel(card);
    title->setProperty("cls", QStringLiteral("cardTitle"));
    theme::setRichText(title, QStringLiteral("<span style=\"color:%1\">&#9632;</span>  %2")
                                 .arg(theme::channelToken(channel),
                                      tr("KANAAL %1").arg(channel + 1).toHtmlEscaped()));
    layout->addWidget(title);

    Card &c = m_card[channel];
    c.enabled = new QCheckBox(tr("Signaal aan"), card);
    c.enabled->setObjectName(QStringLiteral("virtualCh%1Enabled").arg(channel + 1));
    layout->addWidget(c.enabled);

    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(6);
    grid->setColumnStretch(1, 1);

    auto *shape = new QWidget(card);
    auto *shapeRow = new QHBoxLayout(shape);
    shapeRow->setContentsMargins(0, 0, 0, 0);
    shapeRow->setSpacing(4);
    c.sine = new QPushButton(tr("Sinus"), shape);
    c.square = new QPushButton(tr("Blokgolf"), shape);
    for (QPushButton *button : {c.sine, c.square}) {
        button->setCheckable(true);
        button->setAutoExclusive(true);
        shapeRow->addWidget(button);
    }
    c.sine->setObjectName(QStringLiteral("virtualCh%1Sine").arg(channel + 1));
    c.square->setObjectName(QStringLiteral("virtualCh%1Square").arg(channel + 1));
    shapeRow->addStretch();
    grid->addWidget(new QLabel(tr("Golfvorm"), card), 0, 0);
    grid->addWidget(shape, 0, 1);

    c.amplitude = new QDoubleSpinBox(card);
    c.amplitude->setObjectName(QStringLiteral("virtualCh%1Amplitude").arg(channel + 1));
    c.amplitude->setDecimals(3);
    c.amplitude->setRange(0.001, 20.0);
    c.amplitude->setSingleStep(0.1);
    c.amplitude->setSuffix(QStringLiteral(" V"));
    c.amplitude->setKeyboardTracking(false);
    grid->addWidget(new QLabel(tr("Amplitude (0-piek)"), card), 1, 0);
    grid->addWidget(stepRow(card, c.amplitude), 1, 1);

    c.frequency = new QDoubleSpinBox(card);
    c.frequency->setObjectName(QStringLiteral("virtualCh%1Frequency").arg(channel + 1));
    c.frequency->setDecimals(3);
    c.frequency->setRange(0.1, 1000000.0);
    c.frequency->setSingleStep(10.0);
    c.frequency->setSuffix(QStringLiteral(" Hz"));
    c.frequency->setKeyboardTracking(false);
    grid->addWidget(new QLabel(tr("Frequentie"), card), 2, 0);
    grid->addWidget(stepRow(card, c.frequency), 2, 1);

    c.dc = new QDoubleSpinBox(card);
    c.dc->setObjectName(QStringLiteral("virtualCh%1Dc").arg(channel + 1));
    c.dc->setDecimals(2);
    c.dc->setRange(-10.0, 10.0);
    c.dc->setSingleStep(0.5);
    c.dc->setSuffix(QStringLiteral(" V"));
    c.dc->setKeyboardTracking(false);
    grid->addWidget(new QLabel(tr("DC-niveau"), card), 3, 0);
    grid->addWidget(stepRow(card, c.dc), 3, 1);

    auto *coupling = new QWidget(card);
    auto *couplingRow = new QHBoxLayout(coupling);
    couplingRow->setContentsMargins(0, 0, 0, 0);
    couplingRow->setSpacing(4);
    c.dcCoupling = new QPushButton(QStringLiteral("DC"), coupling);
    c.acCoupling = new QPushButton(QStringLiteral("AC"), coupling);
    for (QPushButton *button : {c.dcCoupling, c.acCoupling}) {
        button->setCheckable(true);
        button->setAutoExclusive(true);
        couplingRow->addWidget(button);
    }
    c.dcCoupling->setObjectName(QStringLiteral("virtualCh%1DcCoupling").arg(channel + 1));
    c.acCoupling->setObjectName(QStringLiteral("virtualCh%1AcCoupling").arg(channel + 1));
    couplingRow->addStretch();
    grid->addWidget(new QLabel(tr("Koppeling"), card), 4, 0);
    grid->addWidget(coupling, 4, 1);
    layout->addLayout(grid);
    layout->addStretch();

    connect(c.enabled, &QCheckBox::toggled, this, [this, channel] { emitCard(channel); });
    connect(c.sine, &QPushButton::toggled, this, [this, channel] { emitCard(channel); });
    connect(c.square, &QPushButton::toggled, this, [this, channel] { emitCard(channel); });
    connect(c.amplitude, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
            [this, channel] { emitCard(channel); });
    connect(c.frequency, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
            [this, channel] { emitCard(channel); });
    connect(c.dc, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
            [this, channel] { emitCard(channel); });
    connect(c.dcCoupling, &QPushButton::clicked, this, [this, channel] {
        if (!m_updating)
            emit couplingRequested(channel + 1, false);
    });
    connect(c.acCoupling, &QPushButton::clicked, this, [this, channel] {
        if (!m_updating)
            emit couplingRequested(channel + 1, true);
    });
    return card;
}

void VirtualDialog::setSources(const VirtualSource &ch1, const VirtualSource &ch2)
{
    const VirtualSource sources[2] = {ch1, ch2};
    m_updating = true;
    for (int c = 0; c < 2; ++c) {
        const VirtualSource &src = sources[c];
        Card &card = m_card[c];
        card.enabled->setChecked(src.enabled);
        const QSignalBlocker block(card.sine);
        const QSignalBlocker blockSquare(card.square);
        card.sine->setChecked(!src.square);
        card.square->setChecked(src.square);
        const QSignalBlocker ampBlock(card.amplitude);
        const QSignalBlocker freqBlock(card.frequency);
        const QSignalBlocker dcBlock(card.dc);
        card.amplitude->setValue(src.amplitude);
        card.frequency->setValue(src.frequency);
        card.dc->setValue(src.dc);
    }
    m_updating = false;
}

void VirtualDialog::setState(const DeviceState &state)
{
    m_updating = true;
    for (int c = 0; c < 2; ++c) {
        Card &card = m_card[c];
        card.ac = state.ch[c].ac;
        const QSignalBlocker dcBlock(card.dcCoupling);
        const QSignalBlocker acBlock(card.acCoupling);
        card.dcCoupling->setChecked(!card.ac);
        card.acCoupling->setChecked(card.ac);
    }
    m_updating = false;
}

void VirtualDialog::setLinkState(bool active, bool realMeter)
{
    m_active = active;
    m_realMeter = realMeter;
    m_action->setText(active ? tr("Stop virtuele meter") : tr("Start virtuele meter"));
    m_action->setEnabled(active || !realMeter);
    if (active)
        m_note->setText(tr("De virtuele meter is actief. Wijzigingen gelden direct."));
    else if (realMeter)
        m_note->setText(tr("Verbind de meter los voordat je de virtuele meter start."));
    else
        m_note->setText(tr("Wijzigingen gelden direct."));
}

void VirtualDialog::emitCard(int channel)
{
    if (m_updating)
        return;
    Card &card = m_card[channel];
    VirtualSource source;
    source.enabled = card.enabled->isChecked();
    source.square = card.square->isChecked();
    source.amplitude = card.amplitude->value();
    source.frequency = card.frequency->value();
    source.dc = card.dc->value();
    source.ac = card.ac;
    emit sourceChanged(channel + 1, source);
}
