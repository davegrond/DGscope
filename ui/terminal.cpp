#include "terminal.h"
#include "core/autobaud.h"
#include "core/framepump.h"
#include <QCheckBox>
#include <QComboBox>
#include <QFontDatabase>
#include <QLabel>
#include <QPlainTextEdit>
#include <QVBoxLayout>
#include <cmath>

Terminal::Terminal(QWidget *parent) : QDialog(parent)
{
    setObjectName("uartTerminal");
    setAttribute(Qt::WA_DontShowOnScreen, parent->window()->testAttribute(Qt::WA_DontShowOnScreen));
    setWindowTitle(tr("Terminal"));
    resize(760, 420);
    auto *layout = new QVBoxLayout(this);
    auto *bar = new QHBoxLayout;
    layout->addLayout(bar);
    auto *heading = new QLabel(QStringLiteral("Terminal  ·  RX"));
    heading->setStyleSheet(QStringLiteral("font-weight: bold;"));
    bar->addWidget(heading);
    source = new QComboBox;
    source->setObjectName("terminalProbe");
    source->addItems({"CH1", "CH2"});
    bar->addWidget(source);
    bar->addWidget(new QLabel(tr("Baud")));
    baud = new QComboBox;
    baud->setObjectName("terminalBaud");
    baud->setEditable(true);
    baud->addItem("Auto");
    for (int n : {300,600,1200,2400,4800,9600,14400,19200,28800,31250,38400,57600,115200,
                  230400,250000,460800,500000,921600,1000000,2000000})
        baud->addItem(QString::number(n));
    baud->setCurrentText("115200");
    bar->addWidget(baud);
    bar->addWidget(new QLabel("8N1"));
    invert = new QCheckBox(tr("Omkeren"));
    bar->addWidget(invert);
    connect(baud, &QComboBox::currentTextChanged, invert, [this] {
        invert->setEnabled(baud->currentText() != "Auto");
    });
    bar->addStretch();
    format = new QComboBox;
    format->setObjectName("terminalFormat");
    format->addItems({"ASCII", "HEX"});
    bar->addWidget(format);
    output = new QPlainTextEdit;
    output->setObjectName("terminalRx");
    output->setReadOnly(true);
    auto font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setPixelSize(16);
    output->setFont(font);
    layout->addWidget(output);
    status = new QLabel;
    status->setWordWrap(true);
    layout->addWidget(status);
}

void Terminal::display(const WaveFrame &rec, bool simulated)
{
    output->clear();
    const auto &ch = rec.ch[source->currentIndex()];
    if (!rec.full || rec.running || !ch.valid || ch.v.isEmpty()) {
        status->setText(tr("Schakel de gekozen probe in en druk op STOP of EENMALIG."));
        return;
    }
    dec::UartOptions options;
    options.baud = baud->currentText().toInt();
    const bool automatic = baud->currentText() == "Auto";
    if ((!automatic && options.baud <= 0) || !std::isfinite(ch.xinc) || ch.xinc <= 0 || ch.isPeak()
        || ch.stride != 1 || ch.xinc * options.baud > 0.25000001) {
        status->setText(tr("Controleer de baudrate. Gebruik ruwe data met minstens vier samples per bit."));
        return;
    }
    float lo = 0, hi = 0;
    dec::levels(ch.v.constData(), ch.v.size(), lo, hi);
    const float threshold = (hi + lo) / 2;
    auto rx = dec::digitize(ch.v.constData(), ch.v.size(), threshold,
                                  std::max(0.02f, (hi - lo) * 0.1f), !automatic && invert->isChecked());
    QString info;
    if (automatic) {
        const auto guess = dec::detectBaud(rx, ch.xinc);
        if (!guess.baud) {
            output->clear();
            status->setText(tr("Baudrate onzeker. Kies handmatig of meet meer bytes."));
            return;
        }
        options.baud = guess.baud;
        if (guess.invert) dec::reverseLine(rx);
        info = QString(" · %1 baud · ").arg(guess.baud) + (guess.invert ? tr("Omgekeerd") : tr("Normaal"));
    }
    dec::Result result;
    dec::decodeUart(rx, ch.xinc, options, result);
    QString text;
    int count = 0, errors = 0;
    for (const auto &event : result.events) {
        if (event.flags & dec::ErrorFlags) ++errors;
        if (event.kind != dec::uart::Data) continue;
        const int c = int(event.value);
        if (format->currentIndex()) {
            if (count) text += count % 16 ? ' ' : '\n';
            text += QString::number(c, 16).rightJustified(2, '0').toUpper();
        } else if (c == 10 || c == 13 || c == 9 || (c >= 32 && c < 127)) {
            text += QChar(c);
        } else {
            text += QStringLiteral("<%1>").arg(c, 2, 16, QChar('0'));
        }
        ++count;
    }
    text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    output->setPlainText(text);
    status->setText((simulated ? tr("SIMULATIE") : tr("Opname")) +
        tr(" · %1 bytes · %2 fouten · RX-drempel %3 V").arg(count).arg(errors).arg(threshold, 0, 'f', 3) + info);
}
