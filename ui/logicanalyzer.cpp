#include "core/logicstream.h"
#include <QCheckBox>
#include <QSpinBox>
#include "logicanalyzer.h"

#include "core/logiccapture.h"
#include "pcdecoderpanel.h"
#include "theme.h"
#include "instrumentchrome.h"
#include "paneldetail.h"
#include "scopeicons.h"

#include <QScreen>
#include <QPaintEvent>

#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QProcess>
#include <QPushButton>
#include "backgroundtask.h"
#include <atomic>
#include "core/logiccsv.h"
#include <QSettings>
#include <QSplitter>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

namespace {
class AnalyzerHeader final : public InstrumentHeader {
public:
    explicit AnalyzerHeader(QWidget *parent)
        : InstrumentHeader(parent->windowTitle(), "logic", QString(), parent, true) {}

protected:
    void mouseDoubleClickEvent(QMouseEvent *e) override
    {
        if (e->button() == Qt::LeftButton) {
            window()->isMaximized() ? window()->showNormal() : window()->showMaximized();
            e->accept();
        }
    }
};

QString duration(double s)
{
    if (std::abs(s) >= 1)
        return QString::number(s, 'g', 5) + " s";
    if (std::abs(s) >= .001)
        return QString::number(s * 1e3, 'g', 5) + " ms";
    return QString::number(s * 1e6, 'g', 5) + QStringLiteral(" µs");
}

class TimingView final : public QWidget {
    logic::Capture record;
    int start = 0, span = 1, a = -1, b = -1, origin = 0;
    QPoint press;
    static constexpr int left = 66;
    int pixels() const { return qMax(1, width() - left - 12); }
    int xAt(int index) const { return left + qRound(double(index - start) * pixels() / span); }
    int indexAt(int x) const
    {
        return qBound(0, start + qRound(double(x - left) * span / pixels()), int(record.data.size()) - 1);
    }
    void window(int first, int count)
    {
        span = qBound(1, count, int(record.data.size()));
        start = qBound(0, first, int(record.data.size()) - span);
        update();
    }
public:
    TimingView()
    {
        setObjectName("logicTiming");
        setMinimumSize(580, 242);
        setToolTip(tr("Wiel om te zoomen, sleep om te verschuiven. Klik voor A, rechtsklik voor B. Dubbelklik voor de hele opname."));
    }
    void setCapture(const logic::Capture &capture)
    {
        record = capture;
        fit();
    }
    void fit()
    {
        if (record.valid()) {
            a = b = -1;
            window(0, record.data.size());
        }
    }
    void focusEvent(double t0, double t1)
    {
        if (!record.valid() || !(t1 > t0))
            return;
        a = qBound(0, qRound(t0 * record.rate) + qMax(0, record.trigger), int(record.data.size()) - 1);
        b = qBound(a, qRound(t1 * record.rate) + qMax(0, record.trigger), int(record.data.size()));
        const int pad = qMax(4, (b-a)/2);
        window(a - pad, b - a + 2 * pad);
    }
protected:
    void wheelEvent(QWheelEvent *e) override
    {
        if (!record.valid() || !e->angleDelta().y())
            return;
        const double anchor = qBound(0., (e->position().x() - left) / pixels(), 1.);
        const int next = qBound(qMin(8, int(record.data.size())), e->angleDelta().y() > 0 ? span/2 : span*2, int(record.data.size()));
        window(start + qRound(anchor * (span-next)), next);
    }
    void mouseDoubleClickEvent(QMouseEvent *) override { fit(); }
    void mousePressEvent(QMouseEvent *e) override
    {
        press = e->pos();
        origin = start;
    }
    void mouseMoveEvent(QMouseEvent *e) override
    {
        if (record.valid() && e->buttons().testFlag(Qt::LeftButton))
            window(origin - qRound(double(e->pos().x() - press.x()) * span / pixels()), span);
    }
    void mouseReleaseEvent(QMouseEvent *e) override
    {
        if (!record.valid() || (e->pos() - press).manhattanLength() >= QApplication::startDragDistance())
            return;
        if (e->button() == Qt::LeftButton)
            a = indexAt(e->pos().x());
        else if (e->button() == Qt::RightButton)
            b = indexAt(e->pos().x());
        update();
    }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.fillRect(rect(), theme::color("#0b151e"));
        p.setFont(theme::monoFont());
        const int row = (height()-58)/8;
        const int bottom = 27 + 8*row;
        const QColor muted = theme::color("#b6cbd8");
        const auto grid = theme::color("#2c414e");
        const char *inks[] = {"#ffd45b","#42deff","#82e1a1","#ff9470","#c1a0ff","#e9acda","#9bdcd0","#c9d6ec"};
        if (record.valid() && a >= 0 && b >= 0) {
            const int x0 = qMax(left, xAt(qMin(a,b)));
            const int x1 = qMin(left+pixels(), xAt(qMax(a,b)));
            if (x1 > x0)
                p.fillRect(x0, 27, x1-x0, bottom-27, QColor(67,166,224,40));
        }
        const int ticks = qMax(2, pixels()/125);
        for (int i = 0; i <= ticks; ++i) {
            const int x = left + pixels()*i/ticks;
            p.setPen(grid);
            p.drawLine(x, 25, x, bottom);
            p.setPen(muted);
            if (record.valid() && i < ticks)
                p.drawText(x+3, 18, duration(record.time(start) + double(i)*span/ticks/record.rate));
        }
        for (int c = 0; c < 8; ++c) {
            const int y = 27 + row*c;
            p.setPen(grid);
            p.drawLine(0, y, width(), y);
            p.setPen(theme::color(inks[c]));
            p.drawText(0, y, left, row, Qt::AlignCenter, QStringLiteral("D%1").arg(c));
        }
        if (!record.valid())
            return;
        // A bit which changes twice within a pixel must still draw a full-height edge.
        const auto *bytes = reinterpret_cast<const unsigned char *>(record.data.constData());
        unsigned previous = bytes[start];
        QVector<QLine> strokes[8];
        for (int x = 0; x < pixels(); ++x) {
            const int first = start + int(qint64(x)*span/pixels());
            const int last = start + int(qint64(x+1)*span/pixels());
            unsigned changed = 0;
            for (int i = first; i < last; ++i) {
                changed |= previous ^ bytes[i];
                previous = bytes[i];
            }
            for (int c = 0; c < 8; ++c) {
                const int hi = 27 + row*c + row/5, lo = hi + row*3/5;
                const int y = previous & (1u<<c) ? hi : lo;
                if (changed & (1u<<c))
                    strokes[c].append(QLine(left+x, hi, left+x, lo));
                strokes[c].append(QLine(left+x, y, left+x+1, y));
            }
        }
        for (int c = 0; c < 8; ++c) {
            p.setPen(QPen(theme::color(inks[c]), 1.5));
            p.drawLines(strokes[c]);
        }
        auto marker = [&](int sample, const QString &name, const QColor &color) {
            if (sample < start || sample > start + span)
                return;
            p.setPen(QPen(color, 1, Qt::DashLine));
            p.drawLine(xAt(sample), 24, xAt(sample), bottom);
            p.drawText(xAt(sample)-10, 38, name);
        };
        marker(record.trigger, "T", theme::color("#fc9947"));
        marker(a, "A", theme::color(inks[0]));
        marker(b, "B", theme::color(inks[1]));
        QString info = record.source + "   " + QString::number(record.rate/1e6, 'g', 5)
            + " MS/s   " + QString::number(record.data.size()) + tr(" samples") + "   "
            + duration(double(span)/record.rate);
        if (a >= 0)
            info += "   A " + duration(record.time(a));
        if (b >= 0)
            info += "   B " + duration(record.time(b));
        if (a >= 0 && b >= 0 && a != b)
            info += QStringLiteral("   Δt ") + duration(double(std::abs(a-b))/record.rate)
                + QStringLiteral("   1/Δt ") + QString::number(double(record.rate)/std::abs(a-b), 'g', 5) + " Hz";
        p.setPen(muted);
        p.drawText(12, height()-10, info);
    }
};

QString executable()
{
    const QString selected = QSettings().value("logic/cli").toString();
    if (!selected.isEmpty() && QFileInfo(selected).isExecutable())
        return selected;
#ifdef Q_OS_WIN
    for (const auto &path : {qEnvironmentVariable("LOCALAPPDATA") + "/DGscope/sigrok-cli/sigrok-cli.exe",
                             qEnvironmentVariable("ProgramFiles") + "/sigrok/sigrok-cli/sigrok-cli.exe",
                             qEnvironmentVariable("ProgramFiles(x86)") + "/sigrok/sigrok-cli/sigrok-cli.exe"}) {
        if (QFileInfo(path).isExecutable())
            return path;
    }
#endif
    return QStandardPaths::findExecutable("sigrok-cli");
}

QByteArray demo(int rate, int count)
{
    // D0 is asynchronous 8N1. D1/D2 carry a synchronous copy, MSB first.
    const QByteArray text("DGscope 115200\r\n");
    QByteArray data(count, 0);
    for (int i = 0; i < count; ++i) {
        const qint64 half = qint64(i)*230400/rate;
        const int bit = (half/2)%12;
        const unsigned byte = quint8(text[(half/24)%text.size()]);
        const bool rx = bit == 0 || bit >= 10 || (bit >= 2 && (byte & (1u << (bit-2))));
        const bool active = bit >= 2 && bit < 10;
        const bool clk = active && (half & 1);
        const bool tx = active && (byte & (1u << (9-bit)));
        data[i] = char((rx ? 1 : 0) | (clk ? 2 : 0) | (tx ? 4 : 0) | ((half/8 << 3) & 0xf8));
    }
    return data;
}

class Session final : public QObject {
    QTemporaryDir directory;
    QProcess process;
    QTimer timeout;
    std::shared_ptr<std::atomic_bool> stopExport;
    bool scanning = false, streaming = false, stopped = false;
    logic::Stream stream;
    QTimer preview;
    QWidget *extra;
    QCheckBox *continuous;
    QSpinBox *history, *pattern, *width;
    QString cancelled;
    logic::Capture &capture, &liveBlock;
    TimingView *view;
    PcDecoderPanel *decoder;
    QComboBox *rate, *depth, *channel, *edge;
    QPushButton *stop, *save;
    QWidget *controls;
    QLabel *status;

    void message(const QString &text)
    {
        status->setText(status->fontMetrics().elidedText(text, Qt::ElideRight, qMax(300, status->width()-8)));
        status->setToolTip(text);
    }
    void busy(bool running)
    {
        controls->setEnabled(!running);
        extra->setEnabled(!running);
        decoder->setEnabled(!running || !streaming);
        if (!running) { preview.stop(); liveBlock = {}; }
        stop->setEnabled(running);
        save->setEnabled(!running && capture.valid());
        if (!running)
            timeout.stop();
    }
    void configure(int percent)
    {
        stream.mode = edge->currentIndex();
        stream.channel = channel->currentIndex();
        stream.value = pattern->value();
        stream.width = width->value();
        stream.start(depth->currentData().toInt(), percent);
    }
    void consume()
    {
        const auto data = process.readAllStandardOutput();
        if (data.isEmpty() || stream.done || stopped) return;
        timeout.start(15000);
        stream.feed(data);
        if (stream.done) process.kill();
    }
    void accept(QByteArray bytes, const QString &source, bool live = false)
    {
        logic::Capture next{bytes, rate->currentData().toInt(), -1, source};
        if (!next.valid() || (!live && next.data.size() != depth->currentData().toInt())) {
            message(tr("Onvolledige opname. De vorige opname blijft staan."));
            return;
        }
        if (live) {
            if (stream.done) next.trigger = stream.pre;
        } else if (edge->currentIndex()) {
            configure(0);
            stream.feed(bytes);
            next.trigger = int(stream.match);
            if (next.trigger < 0) {
                message(tr("Geen trigger in dit blok. De vorige opname blijft staan."));
                return;
            }
        }
        capture = next;
        view->setCapture(capture);
        decoder->setDigitalCapture(capture);
        save->setEnabled(true);
        message((capture.trigger < 0 ? tr("Vrije opname") : tr("Trigger op %1 · %2")
                 .arg(channel->currentText(), edge->currentText()))
                 + tr("   ·   Wiel om te zoomen, sleep om te verschuiven. Klik voor A, rechtsklik voor B."));
    }
    void cancel(const QString &reason)
    {
        if (stopExport) {
            // Keep the worker's result if the atomic file commit has already started.
            stopExport->store(true);
            return;
        }
        if (process.state() == QProcess::NotRunning)
            return;
        cancelled = reason;
        process.kill();
    }
    void launch(bool scan)
    {
        const auto exe = executable();
        if (exe.isEmpty()) {
            message(tr("sigrok-cli ontbreekt. Kies het programma via ‘sigrok-cli…’."));
            return;
        }
        scanning = scan;
        streaming = !scan && continuous->isChecked();
        stopped = false;
        cancelled.clear();
        QStringList args{"--driver", "fx2lafw"};
        if (scan) {
            args << "--scan";
        } else if (streaming) {
            configure(history->value());
            args << "--config" << "samplerate=" + rate->currentData().toString()
                 << "--continuous" << "--output-format" << "binary";
            preview.start(150);
        } else {
            if (!directory.isValid()) {
                message(tr("Geen tijdelijke map beschikbaar."));
                return;
            }
            const auto path = directory.filePath("capture.bin");
            if (QFile::exists(path) && !QFile::remove(path)) {
                message(tr("Tijdelijk opnamebestand is bezet."));
                return;
            }
            args << "--config" << "samplerate=" + rate->currentData().toString()
                 << "--samples" << depth->currentData().toString()
                 << "--output-format" << "binary" << "--output-file" << path;
        }
        busy(true);
        message(scan ? tr("Zoeken naar FX2-apparaten…") : tr("USB-opname bezig…"));
        timeout.start(15000 + (scan ? 0 : int(1000.*depth->currentData().toInt()/rate->currentData().toInt())));
        process.start(exe, args);
    }
    void finished(int code, QProcess::ExitStatus exit)
    {
        if (streaming) consume();
        busy(false);
        const auto error = QString::fromLocal8Bit(process.readAllStandardError()).simplified();
        if (streaming) {
            streaming = false;
            view->setCapture(capture);
            if (error.contains("overflow", Qt::CaseInsensitive))
                message(tr("USB-overloop. Verlaag de samplefrequentie. ") + error);
            else if (!cancelled.isEmpty()) message(cancelled);
            else if ((stream.done || stopped) && stream.count)
                accept(stream.snapshot(), "USB · FX2", true);
            else message(tr("USB-stream beëindigd zonder opname. ") + error);
            return;
        }
        const auto output = QString::fromLocal8Bit(process.readAllStandardOutput()).trimmed();
        if (error.contains("overflow", Qt::CaseInsensitive) && cancelled.isEmpty()) {
            message(tr("USB-overloop. Verlaag de samplefrequentie. ") + error);
        } else if (!cancelled.isEmpty()) {
            message(cancelled);
        } else if (exit != QProcess::NormalExit || code != 0) {
            message(tr("USB-fout. Controleer FX2, driver en PulseView. ") + error + " " + output);
        } else if (scanning) {
            message(output.contains("fx2lafw", Qt::CaseInsensitive) ? output.simplified()
                : tr("Geen FX2 gevonden. Controleer USB en WinUSB. Sluit PulseView. ") + error);
        } else {
            QFile file(directory.filePath("capture.bin"));
            if (!file.open(QIODevice::ReadOnly) || file.size() != depth->currentData().toInt()) {
                message(tr("Geen volledig USB-blok. Controleer de analyzer en de driver. ") + error);
                return;
            }
            accept(file.readAll(), "USB · FX2");
        }
    }
    void exportData()
    {
        const auto held = capture;
        if (!held.valid())
            return;
        const auto path = QFileDialog::getSaveFileName(view, tr("Digitale samples opslaan"),
            QStringLiteral("DGscope-%1-%2Hz.csv").arg(held.source.startsWith("USB") ? "FX2" : "DEMO")
                                                  .arg(held.rate), "CSV (*.csv)");
        if (path.isEmpty())
            return;
        busy(true);
        message(tr("Digitale samples opslaan… %1%").arg(0));
        stopExport = std::make_shared<std::atomic_bool>(false);
        auto *exportJob = runBackgroundTask<bool>(this, [path, held, stop = stopExport](QPromise<bool> &task) {
            task.setProgressRange(0, 100);
            return logic::writeCsv(path, held, [&](int percent) {
                task.setProgressValue(percent);
                return !stop->load() && !task.isCanceled();
            });
        }, [this](QFutureWatcher<bool> *job) {
            const bool stopped = stopExport->load();
            stopExport.reset();
            busy(false);
            message(job->result() ? tr("Digitale samples opgeslagen.")
                    : stopped ? tr("Export afgebroken.") : tr("Opslaan mislukt."));
        });
        connect(exportJob, &QFutureWatcher<bool>::progressValueChanged, this, [this](int percent) {
            message(tr("Digitale samples opslaan… %1%").arg(percent));
        });
    }
public:
    Session(QDialog *dialog, QVBoxLayout *root, QHBoxLayout *title, logic::Capture &held, logic::Capture &live)
        : QObject(dialog), capture(held), liveBlock(live)
    {
        auto *bar = new QHBoxLayout;
        root->addLayout(bar);
        controls = new QWidget;
        auto *row = new QHBoxLayout(controls);
        row->setContentsMargins(0,0,0,0);
        bar->addWidget(controls, 1);
        auto *scan = new QPushButton(tr("Zoek USB"));
        scan->setObjectName("logicScan");
        row->addWidget(scan);
        rate = new QComboBox;
        rate->setObjectName("logicRate");
        for (int khz : {100,200,250,500})
            rate->addItem(QString::number(khz) + " kS/s", khz*1000);
        for (int mhz : {1,2,3,4,6,8,12,16,24})
            rate->addItem(QString::number(mhz) + " MS/s", mhz*1000000);
        rate->setCurrentIndex(rate->findData(8000000));
        row->addWidget(rate);
        depth = new QComboBox;
        depth->setObjectName("logicDepth");
        for (int k : {16,64,256,512,1024})
            depth->addItem(QString::number(k) + " Ki", k*1024);
        depth->setCurrentIndex(1);
        row->addWidget(depth);
        auto *length = new QLabel;
        row->addWidget(length);
        auto updateDuration = [this, length] {
            length->setText(duration(depth->currentData().toDouble()/rate->currentData().toDouble()));
        };
        connect(depth, &QComboBox::currentIndexChanged, this, updateDuration);
        connect(rate, &QComboBox::currentIndexChanged, this, updateDuration);
        updateDuration();
        row->addStretch(1);
        row->addWidget(new QLabel(tr("Trigger")));
        channel = new QComboBox;
        channel->setObjectName("logicChannel");
        for (int c = 0; c < 8; ++c)
            channel->addItem(QStringLiteral("D%1").arg(c));
        row->addWidget(channel);
        edge = new QComboBox;
        edge->setObjectName("logicEdge");
        edge->addItems({tr("Vrij"), tr("Stijgend"), tr("Dalend"), tr("Patroon"), tr("Korte puls"), tr("Flank ontbreekt"), tr("UART-start")});
        edge->setToolTip(tr("Softwaretrigger. Bij continu meten stopt de opname na de trigger en de ingestelde naloop."));
        row->addWidget(edge);
        auto *start = new QPushButton(tr("Opnemen"));
        start->setObjectName("logicAcquire");
        row->addStretch(1);
        auto *demoButton = new QPushButton(tr("Demo"));
        demoButton->setObjectName("logicDemo");
        demoButton->setToolTip(tr("D0 UART 115200 8N1 · D1 SPI CLK · D2 SPI DATA · modus 0"));
        row->addWidget(demoButton);
        row->addWidget(start);
        auto *choose = new QPushButton("sigrok-cli…");
        title->insertWidget(1, choose);
        stop = new QPushButton(tr("Stop"));
        for (auto *key : {demoButton, start, stop})
            key->setFixedWidth(88);
        bar->addWidget(stop);
        auto *fit = new QPushButton(tr("Alles"));
        title->insertWidget(2, fit);
        save = new QPushButton(tr("Samples CSV"));
        save->setObjectName("logicSave");
        title->insertWidget(3, save);
        title->insertSpacing(4, 12);
        extra = new QWidget;
        auto *options = new QHBoxLayout(extra);
        options->setContentsMargins(0,0,0,0);
        root->addWidget(extra);
        continuous = new QCheckBox(tr("Continu via USB"));
        options->addWidget(continuous);
        history = new QSpinBox;
        history->setRange(0,95);
        history->setSuffix("%");
        history->setPrefix("Pretrigger  ");
        history->setValue(50);
        options->addWidget(history);
        pattern = new QSpinBox;
        pattern->setRange(0,255);
        pattern->setDisplayIntegerBase(16);
        pattern->setPrefix("D7…D0  0x");
        options->addWidget(pattern);
        width = new QSpinBox;
        width->setRange(1,100000000);
        width->setValue(70);
        width->setSuffix(" samples");
        options->addWidget(width);
        auto *hint = new QLabel;
        options->addWidget(hint);
        options->addStretch();
        auto updateTrigger = [this,hint] {
            const int mode = edge->currentIndex();
            pattern->setVisible(mode == 3);
            width->setVisible(mode >= 4);
            channel->setEnabled(mode != 3 && mode != 0);
            history->setEnabled(continuous->isChecked() && mode != 0);
            hint->setText(mode == 4 ? tr("Hoge puls korter dan de ingestelde duur") :
                          mode == 5 ? tr("Geen nieuwe stijgende flank binnen deze duur") :
                          mode == 6 ? tr("Dalende flank na minstens deze tijd hoog") :
                          mode == 3 ? tr("Alle acht ingangen gelijk aan de hexwaarde") :
                          tr("Continu zonder trigger? Druk op Stop om het laatste blok te bewaren."));
        };
        connect(edge, &QComboBox::currentIndexChanged, this, updateTrigger);
        connect(continuous, &QCheckBox::toggled, this, updateTrigger);
        updateTrigger();
        connect(&preview, &QTimer::timeout, this, [this] {
            if (stream.count && !stream.done) {
                liveBlock = {stream.snapshot(), rate->currentData().toInt(), -1, "LIVE"};
                view->setCapture(liveBlock);
            }
        });
        connect(&process, &QProcess::readyReadStandardOutput, this, [this] {
            if (streaming) consume();
        });
        status = new QLabel;
        status->setObjectName("logicStatus");
        status->setTextFormat(Qt::PlainText);
        status->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        root->addWidget(status);
        auto *split = new QSplitter(Qt::Vertical);
        root->addWidget(split, 1);
        view = new TimingView;
        decoder = new PcDecoderPanel(nullptr, true);
        split->addWidget(view);
        split->addWidget(decoder);
        split->setChildrenCollapsible(false);
        split->setStretchFactor(0, 1);
        split->setStretchFactor(1, 0);
        split->setSizes({440, 310});
        connect(decoder, &PcDecoderPanel::showSpan, view, &TimingView::focusEvent);
        connect(fit, &QPushButton::clicked, view, &TimingView::fit);
        connect(scan, &QPushButton::clicked, this, [this] { launch(true); });
        connect(start, &QPushButton::clicked, this, [this] { launch(false); });
        connect(demoButton, &QPushButton::clicked, this, [this] {
            if (rate->currentData().toInt() < 1000000) {
                message(tr("Kies voor de 115200-baud demo minimaal 1 MS/s."));
                return;
            }
            accept(demo(rate->currentData().toInt(), depth->currentData().toInt()), "DEMO");
        });
        connect(save, &QPushButton::clicked, this, [this] { exportData(); });
        connect(choose, &QPushButton::clicked, this, [this] {
            const QString file = QFileDialog::getOpenFileName(view, tr("Kies sigrok-cli"), executable(),
#ifdef Q_OS_WIN
                "sigrok-cli (sigrok-cli.exe)"
#else
                "sigrok-cli (sigrok-cli)"
#endif
            );
            if (!file.isEmpty()) {
                QSettings().setValue("logic/cli", file);
                message(file);
            }
        });
        timeout.setSingleShot(true);
        connect(&timeout, &QTimer::timeout, this, [this] { cancel(tr("USB-opname reageert niet.")); });
        connect(stop, &QPushButton::clicked, this, [this] {
            if (streaming) {
                consume();
                stopped = true;
                process.kill();
            } else cancel(tr("Opname afgebroken."));
        });
        connect(dialog, &QDialog::finished, this, [this] { cancel(tr("Opname afgebroken.")); });
        connect(&process, &QProcess::finished, this, &Session::finished);
        connect(&process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
            if (e == QProcess::FailedToStart) {
                streaming = false;
                busy(false);
                message(process.errorString());
            }
        });
        busy(false);
        status->setText(tr("FX2 · 8 digitale ingangen   |   Zoek USB of kies Demo voor UART op D0 en SPI op D1/D2."));
    }
    ~Session() override
    {
        process.disconnect(this);
        if (process.state() != QProcess::NotRunning) {
            process.kill();
            process.waitForFinished(2000);
        }
    }
};
} // namespace

LogicAnalyzer::LogicAnalyzer(QWidget *parent)
    : QDialog(parent, Qt::Window | Qt::FramelessWindowHint | Qt::WindowSystemMenuHint
                        | Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint)
{
    setObjectName("logicAnalyzer");
    setWindowTitle(QStringLiteral("DGscope · Ulegqin Logic Analyzer"));
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(6);
    auto *header = new AnalyzerHeader(this);
    root->addWidget(header);
    auto *title = static_cast<QHBoxLayout *>(header->layout());
    auto *minimize = new QPushButton;
    minimize->setObjectName("logicMinimize");
    minimize->setIcon(scopeIcon({{{3,10},{13,10}}}));
    minimize->setToolTip(tr("Minimaliseren"));
    m_maximize = new QPushButton;
    m_maximize->setObjectName("logicMaximize");
    auto *closeKey = header->closeButton();
    closeKey->setIcon(scopeIcon({{{3,3},{13,13}}, {{13,3},{3,13}}}));
    closeKey->setToolTip(tr("Venster sluiten"));
    title->insertWidget(1, minimize);
    title->insertWidget(2, m_maximize);
    updateWindowButtons();
    for (auto *key : {minimize, m_maximize, closeKey}) {
        key->setFixedSize(38, 28);
        key->setAutoDefault(false);
        key->setAccessibleName(key->toolTip());
    }
    connect(minimize, &QPushButton::clicked, this, &QWidget::showMinimized);
    connect(m_maximize, &QPushButton::clicked, this, [this] {
        isMaximized() ? showNormal() : showMaximized();
    });
    connect(closeKey, &QPushButton::clicked, this, &QWidget::close);
    new Session(this, root, title, m_capture, m_preview);
    const auto *display = parent ? parent->screen() : screen();
    resize(QSize(1190, 825).boundedTo(display->availableGeometry().size()));
}

void LogicAnalyzer::updateWindowButtons()
{
    m_maximize->setToolTip(isMaximized() ? tr("Venster herstellen") : tr("Maximaliseren"));
    m_maximize->setAccessibleName(m_maximize->toolTip());
    m_maximize->setIcon(isMaximized()
        ? scopeIcon({{{3,6},{10,6},{10,13},{3,13},{3,6}}, {{6,6},{6,3},{13,3},{13,10},{10,10}}})
        : scopeIcon({{{3,3},{13,3},{13,13},{3,13},{3,3}}}));
}

void LogicAnalyzer::paintEvent(QPaintEvent *event)
{
    panel::paintCase(this, event->rect(), !isMaximized());
}

void LogicAnalyzer::changeEvent(QEvent *event)
{
    QDialog::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange && m_maximize) {
        updateWindowButtons();
        update();
    }
}

Qt::Edges LogicAnalyzer::resizeEdges(QPoint pos) const
{
    Qt::Edges edges;
    if (isMaximized())
        return edges;
    if (pos.x() < 11) edges |= Qt::LeftEdge;
    if (pos.x() >= width()-11) edges |= Qt::RightEdge;
    if (pos.y() < 11) edges |= Qt::TopEdge;
    if (pos.y() >= height()-11) edges |= Qt::BottomEdge;
    return edges;
}

void LogicAnalyzer::mousePressEvent(QMouseEvent *event)
{
    const auto edges = resizeEdges(event->pos());
    if (event->button() == Qt::LeftButton && edges && windowHandle()
        && windowHandle()->startSystemResize(edges)) {
        event->accept();
        return;
    }
    QDialog::mousePressEvent(event);
}

void LogicAnalyzer::mouseMoveEvent(QMouseEvent *event)
{
    const auto edges = resizeEdges(event->pos());
    const bool horizontal = edges & (Qt::LeftEdge | Qt::RightEdge);
    const bool vertical = edges & (Qt::TopEdge | Qt::BottomEdge);
    if (horizontal && vertical)
        setCursor(edges.testFlag(Qt::LeftEdge) == edges.testFlag(Qt::TopEdge)
                      ? Qt::SizeFDiagCursor : Qt::SizeBDiagCursor);
    else if (horizontal || vertical)
        setCursor(horizontal ? Qt::SizeHorCursor : Qt::SizeVerCursor);
    else
        unsetCursor();
    QDialog::mouseMoveEvent(event);
}
