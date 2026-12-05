#include "decoderpanel.h"

#include "displaycombo.h"
#include "theme.h"

#include "waveview.h"
#include "controldock.h" // fmt::seconds

#include <QAbstractItemView>
#include <QComboBox>
#include <QHash>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QEvent>
#include <QPainter>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QSettings>

#include <cmath>
#include <utility>

namespace {

// OpenOSC escapes embedded line breaks and uses CSV double quotes in the
// ASCII field. Split one record without treating its quoted commas as separators.
QStringList csvFields(const QByteArray &line)
{
    QStringList fields;
    QByteArray field;
    bool quoted = false;
    for (int i = 0; i < line.size(); ++i) {
        const char c = line.at(i);
        if (c == '"') {
            if (quoted && i + 1 < line.size() && line.at(i + 1) == '"') {
                field.append('"');
                ++i;
            } else {
                quoted = !quoted;
            }
        } else if (c == ',' && !quoted) {
            fields.append(QString::fromUtf8(field));
            field.clear();
        } else {
            field.append(c);
        }
    }
    if (quoted)
        return {};
    fields.append(QString::fromUtf8(field));
    return fields;
}

QString decoderFieldKey(const QVariant &protocol)
{
    return QStringLiteral("decoder/field/%1").arg(protocol.toString());
}

QString protocolName(const QString &code)
{
    const QString name = code.trimmed().toUpper();
    if (name == QLatin1String("RS232"))
        return QStringLiteral("RS-232");
    if (name == QLatin1String("RS485"))
        return QStringLiteral("RS-485");
    if (name == QLatin1String("I2C"))
        return QStringLiteral("I²C");
    if (name == QLatin1String("ONEWIRE"))
        return QStringLiteral("1-Wire");
    if (name == QLatin1String("MODBUS"))
        return QStringLiteral("Modbus RTU");
    if (name == QLatin1String("IR"))
        return QStringLiteral("NEC IR");
    return name;
}

} // namespace

class DecodeTimeline : public QWidget {
public:
    struct Event {
        double start, end;
        QString label;
    };

    DecodeTimeline(WaveView *view, QWidget *parent) : QWidget(parent), m_view(view)
    {
        setFixedHeight(27);
        setObjectName(QStringLiteral("decodeTimeline"));
        view->installEventFilter(this);
    }

    void setEvents(QVector<Event> events = {}, int sequence = -1, bool fromStart = false)
    {
        m_events = std::move(events);
        m_sequence = sequence;
        m_fromStart = fromStart;
        update();
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == m_view && event->type() == QEvent::Paint && isVisible())
            update();
        return QWidget::eventFilter(watched, event);
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.fillRect(rect(), theme::color("#122536"));
        const WaveFrame &frame = m_view->frame();
        const QRectF plot = m_view->timeRect();
        if (m_events.isEmpty() || frame.seq != m_sequence || m_sequence < 0 || frame.roll || plot.isEmpty()) {
            p.setPen(theme::color("#9eb6c5"));
            p.drawText(rect().adjusted(9, 0, -9, 0), Qt::AlignVCenter,
                       m_events.isEmpty() ? tr("Geen decodeerresultaat")
                                          : tr("Tijdlijn beschikbaar bij de gedecodeerde opname"));
            return;
        }

        const QPoint origin = m_view->mapToGlobal(QPoint()) - mapToGlobal(QPoint());
        const QRectF lane = plot.translated(origin.x(), 0);
        p.setClipRect(QRectF(lane.left(), 0, lane.width(), height()));
        const double offset = m_fromStart ? frame.recT0 : 0.0;
        for (const Event &event : m_events) {
            const double x = origin.x() + m_view->timeToX(event.start + offset);
            const double end = origin.x() + m_view->timeToX(event.end + offset);
            if (end < lane.left() || x > lane.right())
                continue;
            const QRectF box(x, 4, qMax(3.0, end - x), height() - 8);
            p.fillRect(box, theme::color("#19485c"));
            p.setPen(theme::color("#60b4ce"));
            p.drawRect(box);
            p.setPen(theme::color("#dcf7ff"));
            if (box.width() >= p.fontMetrics().horizontalAdvance(event.label) + 6)
                p.drawText(box, Qt::AlignCenter, event.label);
        }
    }

private:
    WaveView *m_view;
    QVector<Event> m_events;
    int m_sequence = -1;
    bool m_fromStart = false;
};

DecoderPanel::DecoderPanel(Request request, Command command, WaveView *view, QWidget *parent)
    : QWidget(parent), m_request(std::move(request)), m_command(std::move(command)), m_timeout(this), m_resultRetry(this)
{
    setObjectName(QStringLiteral("decoderDock"));
    setProperty("scopeBottomPanel", true);
    setAttribute(Qt::WA_StyledBackground, true);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(theme::kBottomPanelSideMargin, theme::kBottomPanelVerticalMargin,
                               theme::kBottomPanelSideMargin, theme::kBottomPanelVerticalMargin);
    layout->setSpacing(theme::kBottomPanelSpacing);
    m_status = new QLabel(this);
    m_status->setTextFormat(Qt::PlainText);
    m_status->setWordWrap(false);
    m_status->setFixedHeight(19);
    m_status->setObjectName(QStringLiteral("decoderStatus"));
    m_status->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    auto *heading = new QHBoxLayout;
    heading->setSpacing(theme::kBottomPanelSpacing);
    auto *title = new QLabel(tr("Decoder"), this);
    title->setProperty("cls", QStringLiteral("cardTitle"));
    heading->addWidget(title);
    heading->addWidget(m_status, 1);
    layout->addLayout(heading);
    auto *toolbar = new QHBoxLayout;
    toolbar->setSpacing(theme::kBottomPanelSpacing);
    auto *protocolLabel = new QLabel(tr("Protocol"), this);
    toolbar->addWidget(protocolLabel);
    m_protocolChoice = new QComboBox(this);
    m_protocolChoice->setObjectName(QStringLiteral("decoderProtocol"));
    m_protocolChoice->setPlaceholderText(tr("Kies een protocol"));
    protocolLabel->setBuddy(m_protocolChoice);
    m_protocolChoice->addItem(tr("Uit"), QStringLiteral("OFF"));
    for (const char *code : {"UART", "RS232", "RS485", "DMX512", "I2C", "SPI", "LIN", "CAN"}) {
        const QString name = QString::fromLatin1(code);
        m_protocolChoice->addItem(name == QLatin1String("CAN") ? QStringLiteral("CAN / CAN FD")
                                                                : protocolName(name), name);
    }
    toolbar->addWidget(m_protocolChoice);
    m_apply = new QPushButton(tr("Toepassen"), this);
    m_apply->setObjectName(QStringLiteral("decoderApply"));
    m_apply->setToolTip(tr("Een protocol inschakelen of de decoder uitzetten"));
    m_field = new QComboBox(this);
    m_field->setMinimumContentsLength(12);
    m_field->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_field->setObjectName(QStringLiteral("decoderField"));
    m_linId = new QSpinBox(this);
    m_linId->setAlignment(Qt::AlignCenter);
    m_linId->setObjectName(QStringLiteral("decoderLinId"));
    m_linId->setRange(0, 63);
    m_linId->setDisplayIntegerBase(16);
    m_linId->setPrefix(QStringLiteral("ID 0x"));
    m_linId->setKeyboardTracking(false);
    m_linId->setValue(QSettings().value(QStringLiteral("decoder/linId"), 0).toInt());
    m_linId->setToolTip(tr("LIN-frame-ID van 0x00 tot 0x3F"));
    m_linId->hide();
    m_value = new DisplayCombo(this);
    m_value->setObjectName(QStringLiteral("decoderFieldValue"));
    m_value->setMinimumContentsLength(6);
    m_value->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_applyField = new QPushButton(tr("Instelling opslaan"), this);
    m_applyField->setObjectName(QStringLiteral("decoderWriteField"));
    m_fieldStatus = new QLabel(this);
    m_fieldStatus->setWordWrap(false);
    m_fieldStatus->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    toolbar->addWidget(m_field, 1);
    toolbar->addWidget(m_linId);
    toolbar->addWidget(m_value, 1);
    toolbar->addWidget(m_applyField);
    toolbar->addWidget(m_apply);
    m_fetch = new QPushButton(tr("Decodering ophalen"), this);
    m_fetch->setObjectName(QStringLiteral("decoderFetch"));
    m_fetch->setProperty("mainAction", true);
    toolbar->addWidget(m_fetch);
    QWidget *controls[] = {m_protocolChoice, m_field, m_linId, m_value, m_applyField, m_apply, m_fetch};
    for (auto *control : controls)
        control->setFixedHeight(theme::kBottomPanelControlHeight);
    layout->addLayout(toolbar);
    layout->addWidget(m_fieldStatus);
    m_fieldStatus->hide();
    m_timeline = new DecodeTimeline(view, this);
    layout->addWidget(m_timeline);

    m_table = new QTableWidget(0, 7, this);
    m_table->setObjectName(QStringLiteral("decoderEvents"));
    m_table->setHorizontalHeaderLabels({tr("Tijd"), tr("Protocol"), tr("Gebeurtenis"),
                                        tr("Adres / ID"), tr("Data (hex)"), tr("ASCII"), tr("Status")});
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setAlternatingRowColors(true);
    m_table->setWordWrap(false);
    m_table->verticalHeader()->hide();
    auto *header = m_table->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_table->verticalHeader()->setMinimumSectionSize(20);
    m_table->verticalHeader()->setDefaultSectionSize(22);
    m_table->setMinimumHeight(header->sizeHint().height() + 3 * m_table->verticalHeader()->defaultSectionSize()
                            + 2 * m_table->frameWidth() + 2);
    header->setStretchLastSection(true);
    layout->addWidget(m_table, 1);

    m_resultRetry.setSingleShot(true);
    m_resultRetry.setInterval(250);
    connect(&m_resultRetry, &QTimer::timeout, this, [this] {
        send(Result, QStringLiteral("DEC:RES?"));
    });
    m_timeout.setSingleShot(true);
    m_timeout.setInterval(15000);
    connect(&m_timeout, &QTimer::timeout, this, [this] {
        finish(m_phase == VerifySettings ? tr("De meter heeft de wijziging niet bevestigd.")
                                        : tr("Geen antwoord van de decoder. Probeer het met een stilgezette opname."));
    });
    connect(m_fetch, &QPushButton::clicked, this, [this] {
        m_table->setRowCount(0);
        m_timeline->setEvents();
        m_retriesLeft = 8;
        m_status->setText(tr("Decoder uitlezen…"));
        send(Protocol, QStringLiteral("DEC:PROT?"));
    });
    connect(m_protocolChoice, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int index) {
        m_apply->setEnabled(m_active && m_canSet && !m_timeout.isActive() && index >= 0);
        selectProtocolFields();
        if (m_active && m_canSet && !m_timeout.isActive())
            readField();
    });
    connect(m_apply, &QPushButton::clicked, this, [this] {
        m_requestedProtocol = m_protocolChoice->currentData().toString();
        if (!m_active || !m_canSet || m_requestedProtocol.isEmpty())
            return;
        m_table->setRowCount(0);
        m_timeline->setEvents();
        m_status->setText(tr("Instelling toepassen…"));
        m_command(QStringLiteral("DEC:PROT %1").arg(m_requestedProtocol));
        send(VerifySettings, QStringLiteral("DEC:PROT?"));
    });
    connect(m_field, QOverload<int>::of(&QComboBox::activated), this, [this](int) {
        QSettings().setValue(decoderFieldKey(m_protocolChoice->currentData()), m_field->currentData());
        readField();
    });
    connect(m_linId, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int id) {
        QSettings().setValue(QStringLiteral("decoder/linId"), id);
        readField();
    });
    connect(m_value, &QComboBox::currentTextChanged, this, [this](const QString &value) {
        m_applyField->setEnabled(m_value->isEnabled() && !value.isEmpty());
    });
    connect(m_applyField, &QPushButton::clicked, this, [this] {
        const QString command = m_field->currentData().toString();
        QString value = m_value->currentText().trimmed();
        value.replace(QLatin1Char(','), QLatin1Char('.'));
        const QStringList choices = m_field->currentData(Qt::UserRole + 1).toStringList();
        bool numeric = false;
        const double number = value.toDouble(&numeric);
        if (command.isEmpty() || (choices.isEmpty() ? (!numeric || !std::isfinite(number))
                                                   : !choices.contains(value))) {
            m_fieldStatus->setText(tr("Kies of voer een geldige waarde in."));
            m_fieldStatus->show();
            return;
        }
        m_requestedValue = value;
        m_table->setRowCount(0);
        m_timeline->setEvents();
        const QString argument = command == QLatin1String("DEC:LIN:LENG")
            ? QString::number(m_linId->value()) + QLatin1Char(',') + value : value;
        m_command(command + QLatin1Char(' ') + argument);
        send(VerifyField, fieldQuery());
    });
    m_protocolChoice->setCurrentIndex(-1);
    finish(tr("Verbind de meter in oscilloscoopmodus om de decoder uit te lezen."));
}

void DecoderPanel::setExtendedProtocols(bool supported)
{
    for (const char *id : {"ONEWIRE", "MODBUS", "WS2812", "IR", "MDIO"}) {
        const QString code = QString::fromLatin1(id);
        const int index = m_protocolChoice->findData(code);
        if (supported && index < 0)
            m_protocolChoice->addItem(protocolName(code), code);
        else if (!supported && index >= 0)
            m_protocolChoice->removeItem(index);
    }
}

void DecoderPanel::setActive(bool on)
{
    if (m_active == on)
        return;
    m_active = on;
    m_settingsProbed = m_canSet = false;
    m_table->setRowCount(0);
    m_timeline->setEvents();
    m_fieldStatus->hide();
    m_protocolChoice->setCurrentIndex(-1);
    finish(on ? tr("Haal de decodering van de meter op.")
              : tr("Verbind de meter in oscilloscoopmodus om de decoder uit te lezen."));
    if (on && isVisible())
        probeSettings();
}

void DecoderPanel::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (m_active && !m_settingsProbed && !m_timeout.isActive())
        probeSettings();
}

void DecoderPanel::probeSettings()
{
    m_status->setText(tr("Decoderbediening controleren…"));
    // The settings query is available even with the decoder off. Older
    // firmware only implements the result and protocol queries.
    send(Probe, QStringLiteral("DEC:UART:BAUD?"));
}

void DecoderPanel::send(Phase phase, const QString &cmd, bool raw)
{
    m_phase = phase;
    m_tag = m_tag == kTagLast ? kTagFirst : m_tag + 1;
    m_timeout.start();
    m_linId->setEnabled(false);
    m_fetch->setEnabled(false);
    m_protocolChoice->setEnabled(false);
    m_apply->setEnabled(false);
    m_field->setEnabled(false);
    m_value->setEnabled(false);
    m_applyField->setEnabled(false);
    m_request(m_tag, cmd, raw);
}

void DecoderPanel::finish(const QString &status)
{
    m_timeout.stop();
    m_resultRetry.stop();
    m_fetch->setEnabled(m_active);
    m_protocolChoice->setEnabled(m_active && m_canSet);
    m_apply->setEnabled(m_active && m_canSet && m_protocolChoice->currentIndex() >= 0);
    m_status->setText(status);
    m_status->setToolTip(status);
    m_field->setEnabled(m_active && m_canSet && m_field->count() > 0);
    const bool fieldSelected = m_field->isEnabled() && m_field->currentIndex() >= 0;
    m_linId->setEnabled(fieldSelected);
    m_value->setEnabled(fieldSelected);
    m_applyField->setEnabled(fieldSelected && !m_value->currentText().isEmpty());
}

void DecoderPanel::retryResult(const QString &status)
{
    if (m_retriesLeft == 0) {
        finish(status);
        return;
    }
    --m_retriesLeft;
    m_status->setText(tr("%1 · Wachten op het decodeerresultaat…").arg(m_protocol));
    m_resultRetry.start();
}

void DecoderPanel::onReply(int tag, const QString &text, const QByteArray &raw)
{
    if (!m_active || !m_timeout.isActive() || m_tag != tag)
        return;
    const QString answer = text.trimmed();
    switch (m_phase) {
    case Probe: {
        bool numeric = false;
        const int baud = answer.toInt(&numeric);
        m_settingsProbed = true;
        m_canSet = numeric && baud >= 50 && baud <= 20000000;
        if (m_canSet)
            send(ReadSettings, QStringLiteral("DEC:PROT?"));
        else
            finish(tr("Kies op de meter via Analyze → Decoder. Bediening vanuit Windows vereist OpenOSC 0.22.8 of nieuwer."));
        break;
    }
    case ReadSettings:
    case VerifySettings:
        readSettings(answer, m_phase == VerifySettings);
        break;
    case ReadField:
    case VerifyField: {
        const QStringList choices = m_field->currentData(Qt::UserRole + 1).toStringList();
        const bool valid = !answer.isEmpty() && answer != QLatin1String("NAN")
            && (choices.isEmpty() || choices.contains(answer));
        if (choices.isEmpty())
            m_value->setEditText(valid ? answer : QString());
        else
            m_value->setCurrentIndex(choices.indexOf(answer));
        if (m_phase == VerifyField && valid) {
            bool receivedNumeric = false, requestedNumeric = false;
            const double received = answer.toDouble(&receivedNumeric);
            const double requested = m_requestedValue.toDouble(&requestedNumeric);
            const bool matches = answer == m_requestedValue
                || (receivedNumeric && requestedNumeric && received == requested);
            m_fieldStatus->setText(matches ? tr("Instelling bevestigd.") : tr("De meter meldt: %1").arg(answer));
        } else {
            m_fieldStatus->setText(valid ? tr("Waarde uit de meter.") : tr("Instelling niet beschikbaar."));
        }
        m_fieldStatus->show();
        finish(m_status->text());
        break;
    }
    case Protocol:
        if (answer == QLatin1String("OFF"))
            finish(m_canSet ? tr("De decoder staat uit. Kies een protocol en klik op Toepassen.")
                            : tr("De decoder staat uit. Zet hem op de meter aan via Analyze → Decoder."));
        else if (answer.isEmpty() || answer == QLatin1String("NAN") || answer.startsWith(QLatin1Char('-')))
            finish(tr("De meter geeft geen protocol terug. Controleer of de firmware de decoder ondersteunt."));
        else {
            m_protocol = protocolName(answer);
            send(Result, QStringLiteral("DEC:RES?"));
        }
        break;
    case Result: {
        const QString status = answer.section(QLatin1Char(','), 0, 0).toLower();
        if (status == QLatin1String("done"))
            send(Data, QStringLiteral("DEC:DATA?"), true);
        else if (status == QLatin1String("ac_coupled"))
            finish(tr("%1 vereist DC-koppeling op de gebruikte kanalen.").arg(m_protocol));
        else if (status == QLatin1String("channel_off"))
            finish(tr("%1 · Schakel de gebruikte kanalen in.").arg(m_protocol));
        else if (status == QLatin1String("timing") || status == QLatin1String("no_scale")
                 || status == QLatin1String("out_of_range"))
            finish(tr("%1 · Controleer tijdbasis, samplefrequentie en drempel.").arg(m_protocol));
        else if (status.isEmpty() || status == QLatin1String("nan") || status == QLatin1String("idle")
                 || status == QLatin1String("decoding"))
            retryResult(tr("%1 · Nog geen decodeerresultaat. Maak een opname op de meter.").arg(m_protocol));
        else
            finish(tr("%1 · Nog geen voltooide decodering (%2).").arg(m_protocol, status));
        break;
    }
    case Data:
        if (raw.isEmpty() || raw.contains(char(0)))
            retryResult(tr("%1 · Het decodeerresultaat is niet meer beschikbaar.").arg(m_protocol));
        else
            showData(raw);
        break;
    }
}

void DecoderPanel::selectProtocolFields()
{
    const QString protocol = m_protocolChoice->currentData().toString();
    const QSignalBlocker block(m_field);
    m_field->clear();
    m_linId->hide();
    m_value->clear();
    m_fieldStatus->hide();
    const auto add = [this](const QString &label, const char *command, const char *choices = "") {
        m_field->addItem(label, QString::fromLatin1(command));
        m_field->setItemData(m_field->count() - 1,
                            QString::fromLatin1(choices).split(QLatin1Char(' '), Qt::SkipEmptyParts),
                            Qt::UserRole + 1);
    };
    if (protocol == QLatin1String("UART") || protocol == QLatin1String("RS232")
        || protocol == QLatin1String("RS485")) {
        add(tr("Baudrate"), "DEC:UART:BAUD");
        add(tr("Databits"), "DEC:UART:BITS", "5 6 7 8 9");
        add(tr("Pariteit"), "DEC:UART:PAR", "NONE EVEN ODD MARK SPAC");
        add(tr("Stopbits"), "DEC:UART:STOP", "1 1.5 2");
        add(tr("Bitvolgorde"), "DEC:UART:BITO", "LSBF MSBF");
    }
    if (protocol == QLatin1String("UART") || protocol == QLatin1String("RS232"))
        add(tr("Ingang"), "DEC:UART:SOUR", "CHAN1 CHAN2");
    if (protocol == QLatin1String("UART"))
        add(tr("Polariteit"), "DEC:UART:POL", "NORM INV");
    if (protocol == QLatin1String("RS232"))
        add(tr("Drempel (V)"), "DEC:RS232:THR");
    if (protocol == QLatin1String("MODBUS")) {
        add(tr("Baudrate"), "DEC:UART:BAUD");
        add(tr("Pariteit"), "DEC:UART:PAR", "NONE EVEN ODD MARK SPAC");
        add(tr("Stopbits"), "DEC:UART:STOP", "1 1.5 2");
    }
    if (protocol == QLatin1String("ONEWIRE") || protocol == QLatin1String("WS2812") || protocol == QLatin1String("IR"))
        add(tr("Ingang"), "DEC:UART:SOUR", "CHAN1 CHAN2");
    if (protocol == QLatin1String("MDIO"))
        add(tr("Klokkanaal"), "DEC:UART:SOUR", "CHAN1 CHAN2");
    if (protocol == QLatin1String("RS485") || protocol == QLatin1String("DMX512") || protocol == QLatin1String("MODBUS")) {
        add(tr("Ingang"), "DEC:RS485:SOUR", "DIFF CHAN1 CHAN2");
        add(tr("Polariteit"), "DEC:RS485:POL", "NORM INV");
        add(tr("Differentiële drempel (V)"), "DEC:RS485:THR");
    }
    if (protocol == QLatin1String("I2C"))
        add(tr("SDA-kanaal"), "DEC:I2C:SDA", "CHAN1 CHAN2");
    if (protocol == QLatin1String("SPI")) {
        add(tr("Klokkanaal"), "DEC:SPI:SCLK", "CHAN1 CHAN2");
        add(tr("SPI-modus"), "DEC:SPI:MODE", "0 1 2 3");
        add(tr("Bits per woord"), "DEC:SPI:BITS", "4 5 6 7 8 9 10 11 12 13 14 15 16");
        add(tr("Bitvolgorde"), "DEC:SPI:BITO", "LSBF MSBF");
        add(tr("Woordbegin"), "DEC:SPI:WORD", "PAUS MAN");
        add(tr("Pauze (s)"), "DEC:SPI:PAUS");
        add(tr("Eerste sample"), "DEC:SPI:POIN");
    }
    if (protocol == QLatin1String("LIN")) {
        add(tr("Ingang"), "DEC:LIN:SOUR", "CHAN1 CHAN2");
        add(tr("Baudrate"), "DEC:LIN:BAUD");
        add(tr("Controlesom"), "DEC:LIN:CHEC", "CLAS ENH");
        add(tr("Databytes per ID"), "DEC:LIN:LENG", "0 1 2 3 4 5 6 7 8");
    }
    if (protocol == QLatin1String("CAN")) {
        add(tr("Ingang"), "DEC:CAN:SOUR", "CHAN1 CHAN2 DIFF");
        add(tr("Nominale bitrate (bit/s)"), "DEC:CAN:BITR");
        add(tr("Nominaal samplepunt (%)"), "DEC:CAN:SAMP");
        add(tr("FD-bitrate (bit/s)"), "DEC:CAN:FD:BITR");
        add(tr("FD-samplepunt (%)"), "DEC:CAN:FD:SAMP");
        add(tr("Differentiële drempel (V)"), "DEC:CAN:THR");
    }
    if (!protocol.isEmpty() && protocol != QLatin1String("OFF")) {
        if (protocol != QLatin1String("RS232")) {
            add(tr("Drempel CH1 (V)"), "DEC:THR:CHAN1");
            add(tr("Drempel CH2 (V)"), "DEC:THR:CHAN2");
        }
        add(tr("Hysterese kiezen"), "DEC:HYST:MODE", "AUTO MAN");
        add(tr("Hysteresebreedte (V)"), "DEC:HYST");
    }
    m_field->setPlaceholderText(tr("Kies instelling"));
    m_field->setCurrentIndex(m_field->findData(QSettings().value(decoderFieldKey(protocol))));
    m_field->setEnabled(m_active && m_canSet && !m_timeout.isActive() && m_field->count() > 0);
    m_value->setEnabled(false);
    m_applyField->setEnabled(false);
}

void DecoderPanel::readField()
{
    const QString command = m_field->currentData().toString();
    if (command.isEmpty())
        return;
    m_linId->setVisible(command == QLatin1String("DEC:LIN:LENG"));
    const QStringList choices = m_field->currentData(Qt::UserRole + 1).toStringList();
    m_value->clear();
    m_value->setEditable(choices.isEmpty());
    m_value->addItems(choices);
    m_value->setCurrentIndex(-1);
    m_fieldStatus->hide();
    send(ReadField, fieldQuery());
}

QString DecoderPanel::fieldQuery() const
{
    const QString command = m_field->currentData().toString();
    if (command == QLatin1String("DEC:LIN:LENG"))
        return QStringLiteral("DEC:LIN:LENG? %1").arg(m_linId->value());
    return command + QLatin1Char('?');
}

void DecoderPanel::readSettings(const QString &reply, bool verifying)
{
    const QString protocol = reply.toUpper();
    const int index = m_protocolChoice->findData(protocol);
    m_protocolChoice->setCurrentIndex(index);
    if (index < 0) {
        finish(tr("De meter gaf geen geldige decoderinstelling terug."));
    } else if (verifying && protocol != m_requestedProtocol) {
        finish(tr("De wijziging is niet bevestigd. De meter meldt: %1.").arg(m_protocolChoice->currentText()));
    } else if (protocol == QLatin1String("OFF")) {
        finish(tr("Decoder uit. Kies een protocol en klik op Toepassen om hem aan te zetten."));
    } else {
        finish(tr("Decoder actief · %1").arg(m_protocolChoice->currentText()));
    }
    readField();
}

void DecoderPanel::showData(const QByteArray &raw)
{
    QString reference, sequence, protocol, lost, dropped;
    QStringList names;
    const auto lines = raw.split('\n');
    int row = 0;
    QVector<DecodeTimeline::Event> events;
    // The column name -> field index map is built once: names.indexOf() inside
    // the row loop made this O(rows x fields x columns) on long captures.
    QHash<QString, int> columnOf;
    // One layout pass at the end instead of one per inserted cell.
    struct UpdatesGuard {
        explicit UpdatesGuard(QTableWidget *table) : table(table) { table->setUpdatesEnabled(false); }
        ~UpdatesGuard() { table->setUpdatesEnabled(true); }
        QTableWidget *table;
    } updatesGuard(m_table);
    for (QByteArray line : lines) {
        if (line.endsWith('\r'))
            line.chop(1);
        if (line.isEmpty())
            continue;
        if (line.startsWith('#')) {
            if (line.startsWith("# time_reference="))
                reference = QString::fromLatin1(line.mid(17));
            else if (line.startsWith("# record_sequence="))
                sequence = QString::fromLatin1(line.mid(18));
            else if (line.startsWith("# protocol="))
                protocol = protocolName(QString::fromLatin1(line.mid(11)));
            else if (line.startsWith("# lost_descriptors="))
                lost = QString::fromLatin1(line.mid(19));
            else if (line.startsWith("# dropped_units="))
                dropped = QString::fromLatin1(line.mid(16));
            continue;
        }
        if (names.isEmpty()) {
            names = csvFields(line);
            if (!names.contains(QStringLiteral("start_s")) || !names.contains(QStringLiteral("kind")))
                break;
            for (int i = 0; i < names.size(); ++i)
                columnOf.insert(names.at(i), i);
            continue;
        }
        const auto fields = csvFields(line);
        if (fields.size() != names.size()) {
            m_table->setRowCount(0);
            finish(tr("Het decoderresultaat is onvolledig of onleesbaar."));
            return;
        }
        const auto get = [&](const char *key) {
            return fields.value(columnOf.value(QLatin1String(key), -1));
        };
        bool timeKnown = false;
        const double seconds = get("start_s").toDouble(&timeKnown);
        const QString time = timeKnown && std::isfinite(seconds) ? fmt::seconds(seconds) : QStringLiteral("--");
        QString rowProtocol = protocolName(get("protocol"));
        if (get("can_fd") == QLatin1String("1"))
            rowProtocol = QStringLiteral("CAN FD");
        QString id = get("id_hex");
        if (!get("rw").isEmpty())
            id += QLatin1Char(' ') + get("rw");
        if (!get("dmx_first_slot").isEmpty())
            id = tr("Slot %1 · %2").arg(get("dmx_first_slot"), get("dmx_slots"));
        QStringList status;
        for (const char *key : {"status", "flags", "ack", "rw", "crc_status"}) {
            const QString value = get(key);
            if (!value.isEmpty() && !status.contains(value))
                status.append(value);
        }
        const QStringList columns = {time, rowProtocol, get("kind"), id,
                                     get("data_hex"), get("data_ascii"), status.join(QStringLiteral(" · "))};
        if (timeKnown && std::isfinite(seconds)) {
            bool endKnown = false;
            const double end = get("end_s").toDouble(&endKnown);
            const QString label = get("data_hex").isEmpty() ? id : get("data_hex");
            events.append({seconds, endKnown && std::isfinite(end) ? qMax(seconds, end) : seconds,
                           label.isEmpty() ? get("kind") : label});
        }
        m_table->insertRow(row);
        for (int col = 0; col < columns.size(); ++col) {
            auto *item = new QTableWidgetItem(columns.at(col));
            item->setToolTip(columns.at(col).toHtmlEscaped());
            m_table->setItem(row, col, item);
        }
        ++row;
    }
    if (!names.contains(QStringLiteral("start_s")) || !names.contains(QStringLiteral("kind"))) {
        finish(tr("De meter stuurde geen herkenbare decodertabel."));
        return;
    }
    bool sequenceKnown = false;
    const int seq = sequence.toInt(&sequenceKnown);
    if (sequenceKnown && (reference == QLatin1String("start") || reference == QLatin1String("trigger")))
        m_timeline->setEvents(std::move(events), seq, reference == QLatin1String("start"));
    QStringList summary = {protocol.isEmpty() ? m_protocol : protocol, tr("Aantal regels: %1").arg(row)};
    if (!sequence.isEmpty())
        summary.append(tr("Opname %1").arg(sequence));
    if (lost.toUInt() > 0 || dropped.toUInt() > 0)
        summary.append(tr("Onvolledig · %1 events / %2 data-eenheden verloren").arg(lost.toUInt()).arg(dropped.toUInt()));
    if (reference == QLatin1String("trigger"))
        summary.append(tr("Tijd vanaf de trigger"));
    else if (reference == QLatin1String("start"))
        summary.append(tr("Tijd vanaf het begin van de opname"));
    finish(summary.join(QStringLiteral(" · ")));
}
