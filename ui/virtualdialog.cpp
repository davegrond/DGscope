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
    setMinimumSize(660, 540);
    auto *body = contentLayout();

    auto *intro = new QLabel(
        tr("Simuleer een signaal op kanaal 1 en 2. Scope, multimeter en generator "
           "gebruiken de bestaande verbindingslaag; er is geen meter nodig."),
        this);
    intro->setWordWrap(true);
    intro->setTextFormat(Qt::PlainText);
    body->addWidget(intro);

    auto *generatorCard = new QFrame(this);
    generatorCard->setProperty("instrumentCard", true);
    generatorCard->setObjectName(QStringLiteral("virtualGeneratorCoupling"));
    auto *generatorLayout = new QVBoxLayout(generatorCard);
    generatorLayout->setContentsMargins(12, 10, 12, 10);
    generatorLayout->setSpacing(6);
    auto *generatorTitle = new QLabel(tr("GENERATOR-KOPPELING"), generatorCard);
    generatorTitle->setProperty("cls", QStringLiteral("cardTitle"));
    generatorLayout->addWidget(generatorTitle);
    auto *generatorRow = new QHBoxLayout;
    generatorRow->setSpacing(18);
    m_generatorCh[0] = new QCheckBox(tr("Koppel kanaal 1"), generatorCard);
    m_generatorCh[1] = new QCheckBox(tr("Koppel kanaal 2"), generatorCard);
    m_generatorCh[0]->setObjectName(QStringLiteral("virtualGeneratorCh1"));
    m_generatorCh[1]->setObjectName(QStringLiteral("virtualGeneratorCh2"));
    generatorRow->addWidget(m_generatorCh[0]);
    generatorRow->addWidget(m_generatorCh[1]);
    generatorRow->addStretch(1);
    generatorLayout->addLayout(generatorRow);
    m_generatorNote = new QLabel(
        tr("De gekozen probe volgt de generatoruitgang. Golfvorm, frequentie, niveau en "
           "uit/aan stel je in op de generatorpagina."),
        generatorCard);
    m_generatorNote->setProperty("cls", QStringLiteral("dim"));
    m_generatorNote->setWordWrap(true);
    m_generatorNote->setTextFormat(Qt::PlainText);
    generatorLayout->addWidget(m_generatorNote);
    body->addWidget(generatorCard);

    auto *row = new QHBoxLayout;
    row->setSpacing(12);
    for (int c = 0; c < 2; ++c)
        row->addWidget(buildCard(c), 1);
    body->addLayout(row);

    for (int c = 0; c < 2; ++c) {
        connect(m_generatorCh[c], &QCheckBox::toggled, this, [this, c] {
            updateCardEnabled(c);
            emitCard(c);
        });
    }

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
    auto *shapeGrid = new QGridLayout(shape);
    shapeGrid->setContentsMargins(0, 0, 0, 0);
    shapeGrid->setHorizontalSpacing(4);
    shapeGrid->setVerticalSpacing(4);
    c.sine = new QPushButton(tr("Sinus"), shape);
    c.square = new QPushButton(tr("Blokgolf"), shape);
    c.triangle = new QPushButton(tr("Driehoek"), shape);
    c.sawtooth = new QPushButton(tr("Zaagtand"), shape);
    c.sine->setObjectName(QStringLiteral("virtualCh%1Sine").arg(channel + 1));
    c.square->setObjectName(QStringLiteral("virtualCh%1Square").arg(channel + 1));
    c.triangle->setObjectName(QStringLiteral("virtualCh%1Triangle").arg(channel + 1));
    c.sawtooth->setObjectName(QStringLiteral("virtualCh%1Sawtooth").arg(channel + 1));
    c.pal = new QPushButton(QStringLiteral("Video PAL"), shape);
    c.ntsc = new QPushButton(QStringLiteral("Video NTSC"), shape);
    c.pal->setObjectName(QStringLiteral("virtualCh%1Pal").arg(channel + 1));
    c.ntsc->setObjectName(QStringLiteral("virtualCh%1Ntsc").arg(channel + 1));
    c.pal->setToolTip(QStringLiteral("Philips PM5544 · PAL 576i · 15.625 kHz"));
    c.ntsc->setToolTip(QStringLiteral("Philips PM5544 · NTSC 480i · 15.734 kHz"));
    QPushButton *shapeButtons[] = {c.sine, c.square, c.triangle, c.sawtooth, c.pal, c.ntsc};
    for (int i = 0; i < 6; ++i) {
        shapeButtons[i]->setCheckable(true);
        shapeButtons[i]->setAutoExclusive(true);
        shapeGrid->addWidget(shapeButtons[i], i / 2, i % 2);
    }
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

    c.phase = new QDoubleSpinBox(card);
    c.phase->setObjectName(QStringLiteral("virtualCh%1Phase").arg(channel + 1));
    c.phase->setDecimals(0);
    c.phase->setRange(0.0, 360.0);
    c.phase->setSingleStep(15.0);
    c.phase->setWrapping(true);
    c.phase->setSuffix(QStringLiteral("°"));
    c.phase->setKeyboardTracking(false);
    grid->addWidget(new QLabel(tr("Fase"), card), 4, 0);
    grid->addWidget(stepRow(card, c.phase), 4, 1);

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
    grid->addWidget(new QLabel(tr("Koppeling"), card), 5, 0);
    grid->addWidget(coupling, 5, 1);
    layout->addLayout(grid);

    c.generatorStatus = new QLabel(tr("Volgt de generatoruitgang."), card);
    c.generatorStatus->setObjectName(QStringLiteral("virtualCh%1GeneratorStatus").arg(channel + 1));
    c.generatorStatus->setProperty("cls", QStringLiteral("dim"));
    c.generatorStatus->setWordWrap(true);
    c.generatorStatus->setTextFormat(Qt::PlainText);
    c.generatorStatus->hide();
    layout->addWidget(c.generatorStatus);
    layout->addStretch();

    connect(c.enabled, &QCheckBox::toggled, this, [this, channel] { emitCard(channel); });
    for (QPushButton *button : shapeButtons)
        connect(button, &QPushButton::toggled, this, [this, channel](bool checked) {
            if (!checked) return;
            updateCardEnabled(channel);
            emitCard(channel);
        });
    connect(c.amplitude, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
            [this, channel] { emitCard(channel); });
    connect(c.frequency, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
            [this, channel] { emitCard(channel); });
    connect(c.dc, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
            [this, channel] { emitCard(channel); });
    connect(c.phase, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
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
        const QSignalBlocker generatorBlock(m_generatorCh[c]);
        m_generatorCh[c]->setChecked(src.generatorCoupled);
        card.enabled->setChecked(src.enabled);
        QPushButton *shapes[] = {card.sine, card.square, card.triangle, card.sawtooth, card.pal, card.ntsc};
        for (QPushButton *button : shapes)
            button->blockSignals(true);
        card.sine->setChecked(src.waveform == VirtualSource::Sine);
        card.square->setChecked(src.waveform == VirtualSource::Square);
        card.triangle->setChecked(src.waveform == VirtualSource::Triangle);
        card.pal->setChecked(src.waveform == VirtualSource::VideoPal);
        card.ntsc->setChecked(src.waveform == VirtualSource::VideoNtsc);
        card.sawtooth->setChecked(src.waveform == VirtualSource::Sawtooth);
        for (QPushButton *button : shapes)
            button->blockSignals(false);
        const QSignalBlocker ampBlock(card.amplitude);
        const QSignalBlocker freqBlock(card.frequency);
        const QSignalBlocker dcBlock(card.dc);
        const QSignalBlocker phaseBlock(card.phase);
        card.amplitude->setValue(src.amplitude);
        card.frequency->setValue(src.frequency);
        card.dc->setValue(src.dc);
        card.phase->setValue(src.phase);
        updateCardEnabled(c);
    }
    m_updating = false;
}

void VirtualDialog::updateCardEnabled(int channel)
{
    Card &card = m_card[channel];
    const bool coupled = m_generatorCh[channel] && m_generatorCh[channel]->isChecked();
    for (QWidget *widget : {static_cast<QWidget *>(card.enabled),
                            static_cast<QWidget *>(card.sine),
                            static_cast<QWidget *>(card.square),
                            static_cast<QWidget *>(card.triangle),
                            static_cast<QWidget *>(card.pal),
                            static_cast<QWidget *>(card.ntsc),
                            static_cast<QWidget *>(card.sawtooth),
                            static_cast<QWidget *>(card.amplitude),
                            static_cast<QWidget *>(card.frequency),
                            static_cast<QWidget *>(card.dc),
                            static_cast<QWidget *>(card.phase)}) {
        if (widget)
            widget->setEnabled(!coupled);
    }
    const bool manual = !coupled && !card.pal->isChecked() && !card.ntsc->isChecked();
    for (QDoubleSpinBox *spin : {card.amplitude, card.frequency, card.dc, card.phase}) {
        if (!spin)
            continue;
        spin->setEnabled(manual);
        if (auto *down = card.enabled->parentWidget()->findChild<QPushButton *>(
                spin->objectName() + QStringLiteral("Down")))
            down->setEnabled(manual);
        if (auto *up = card.enabled->parentWidget()->findChild<QPushButton *>(
                spin->objectName() + QStringLiteral("Up")))
            up->setEnabled(manual);
    }
    card.generatorStatus->setText(coupled ? tr("Volgt de generatoruitgang.")
        : card.pal->isChecked() ? QStringLiteral("Philips PM5544 · PAL 576i · 15.625 kHz")
                                : QStringLiteral("Philips PM5544 · NTSC 480i · 15.734 kHz"));
    card.generatorStatus->setVisible(!manual);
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
    for (QCheckBox *box : m_generatorCh)
        box->setEnabled(!realMeter);
    if (realMeter) {
        m_generatorNote->setText(
            tr("Alleen beschikbaar in de virtuele meter. Een aangesloten meter heeft voorrang."));
    } else {
        m_generatorNote->setText(
            tr("De gekozen probe volgt de generatoruitgang. Golfvorm, frequentie, niveau en "
               "uit/aan stel je in op de generatorpagina."));
    }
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
    if (card.pal->isChecked())
        source.waveform = VirtualSource::VideoPal;
    else if (card.ntsc->isChecked())
        source.waveform = VirtualSource::VideoNtsc;
    else if (card.square->isChecked())
        source.waveform = VirtualSource::Square;
    else if (card.triangle->isChecked())
        source.waveform = VirtualSource::Triangle;
    else if (card.sawtooth->isChecked())
        source.waveform = VirtualSource::Sawtooth;
    else
        source.waveform = VirtualSource::Sine;
    source.amplitude = card.amplitude->value();
    source.frequency = card.frequency->value();
    source.dc = card.dc->value();
    source.phase = card.phase->value();
    source.duty = 50.0;
    source.ac = card.ac;
    source.generatorCoupled = m_generatorCh[channel] && m_generatorCh[channel]->isChecked();
    emit sourceChanged(channel + 1, source);
}
