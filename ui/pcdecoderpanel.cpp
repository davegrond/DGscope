#include "core/autobaud.h"
#include "pcdecoderpanel.h"
#include "backgroundtask.h"
#include <functional>

#include <QAbstractTableModel>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QCoreApplication>
#include <QSaveFile>
#include <QFileDialog>
#include "terminal.h"
#include <QMenu>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStandardItemModel>
#include <QStackedWidget>
#include <QTableView>
#include <QTableWidget>
#include <QDialog>
#include <QDialogButtonBox>
#include "core/thresholdcheck.h"
#include <QTextStream>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <type_traits>
#include <vector>

#include "core/decoders.h"
#include "theme.h"

// ---- table model ----

// The events of one result, all of them or those the search and the
// errors-only switch keep. The filter lives here, as a list of event indices
// rebuilt in one pass and shown with one model reset: a proxy model moves its
// rows in runs, which took seconds on 150K events for every key typed.
class DecodeModel : public QAbstractTableModel {
public:
    enum Col { CIndex, CTime, CDur, CType, CData, CFlags, ColCount };
    using QAbstractTableModel::QAbstractTableModel;

    void setResult(std::shared_ptr<const dec::Result> r)
    {
        beginResetModel();
        m_r = std::move(r);
        // One unit for the whole time column, from the record's span.
        m_scale = 1e3;
        m_unit = QStringLiteral("ms");
        if (m_r && !m_r->events.empty()) {
            const double span = std::fabs(m_r->timeOf(m_r->events.back().end)) +
                                std::fabs(m_r->timeOf(m_r->events.front().start));
            if (span < 2e-3) {
                m_scale = 1e6;
                m_unit = QStringLiteral("µs");
            } else if (span >= 2.0) {
                m_scale = 1.0;
                m_unit = QStringLiteral("s");
            }
        }
        rebuild();
        endResetModel();
    }
    void setFilter(const QString &text, bool errorsOnly)
    {
        beginResetModel();
        m_text = text.trimmed();
        m_errors = errorsOnly;
        rebuild();
        endResetModel();
    }
    const dec::Result *result() const { return m_r.get(); }
    bool filtered() const { return m_errors || !m_text.isEmpty(); }
    // The event shown in a row (-1: none), and the row of an event (-1: filtered out).
    int eventAt(int row) const
    {
        if (!m_r || row < 0 || row >= rowCount())
            return -1;
        return filtered() ? m_rows[size_t(row)] : row;
    }
    int rowOf(int event) const
    {
        if (!m_r || event < 0 || event >= int(m_r->events.size()))
            return -1;
        if (!filtered())
            return event;
        const auto it = std::lower_bound(m_rows.begin(), m_rows.end(), event);
        return it != m_rows.end() && *it == event ? int(it - m_rows.begin()) : -1;
    }

    int rowCount(const QModelIndex &parent = {}) const override
    {
        if (parent.isValid() || !m_r)
            return 0;
        return filtered() ? int(m_rows.size()) : int(m_r->events.size());
    }
    int columnCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : ColCount; }

    QVariant headerData(int section, Qt::Orientation o, int role) const override
    {
        if (o != Qt::Horizontal || role != Qt::DisplayRole)
            return {};
        switch (section) {
        case CIndex: return QStringLiteral("#");
        case CTime: return QCoreApplication::translate("PcDecoderPanel", "Tijd (%1)").arg(m_unit);
        case CDur: return QCoreApplication::translate("PcDecoderPanel", "Duur");
        case CType: return QStringLiteral("Type");
        case CData: return QCoreApplication::translate("PcDecoderPanel", "Gegevens");
        case CFlags: return QCoreApplication::translate("PcDecoderPanel", "Status");
        }
        return {};
    }

    QVariant data(const QModelIndex &index, int role) const override
    {
        const int at = index.isValid() ? eventAt(index.row()) : -1;
        if (at < 0)
            return {};
        const dec::Event &e = m_r->events[size_t(at)];
        if (role == Qt::ForegroundRole) {
            if (e.flags & dec::ErrorFlags)
                return theme::color("#f87171");
            if (e.flags & (dec::Partial | dec::Ambiguous | dec::Note | dec::NotChecked))
                return theme::color("#facc15");
            return {};
        }
        if (role == Qt::TextAlignmentRole)
            return index.column() <= CDur ? QVariant(Qt::AlignRight | Qt::AlignVCenter) : QVariant();
        if (role != Qt::DisplayRole && role != Qt::UserRole)
            return {};
        switch (index.column()) {
        case CIndex: return at + 1; // the event's own number, whatever the filter
        case CTime: return QString::number(m_r->timeOf(e.start) * m_scale, 'f', m_scale == 1.0 ? 6 : 3);
        case CDur: return duration(double(e.end - e.start) * m_r->dt);
        case CType: return QString::fromStdString(m_r->textOf(e).type);
        case CData: return QString::fromStdString(m_r->textOf(e).data);
        case CFlags: return QString::fromStdString(dec::flagText(e.flags));
        }
        return {};
    }

    static QString duration(double s)
    {
        const double a = std::fabs(s);
        if (a >= 1.0)
            return QString::number(s, 'f', 3) + QStringLiteral(" s");
        if (a >= 1e-3)
            return QString::number(s * 1e3, 'f', 3) + QStringLiteral(" ms");
        if (a >= 1e-6)
            return QString::number(s * 1e6, 'f', 2) + QStringLiteral(" µs");
        return QString::number(s * 1e9, 'f', 0) + QStringLiteral(" ns");
    }

private:
    // Text search over Type, Data and Flags; errors only: the events the
    // status line counts as errors (dec::ErrorFlags, shown in the error colour).
    void rebuild()
    {
        m_rows.clear();
        if (!m_r || !filtered())
            return;
        const auto &ev = m_r->events;
        for (size_t i = 0; i < ev.size(); ++i) {
            const dec::Event &e = ev[i];
            if (m_errors && !(e.flags & dec::ErrorFlags))
                continue;
            if (!m_text.isEmpty()) {
                const dec::Text t = m_r->textOf(e);
                const QString hay =
                    QString::fromStdString(t.type + " " + t.data + " " + dec::flagText(e.flags));
                if (!hay.contains(m_text, Qt::CaseInsensitive))
                    continue;
            }
            m_rows.push_back(int(i));
        }
    }

    std::shared_ptr<const dec::Result> m_r;
    std::vector<int> m_rows; // event indices, ascending; used when filtered()
    QString m_text;
    bool m_errors = false;
    double m_scale = 1e3;
    QString m_unit = QStringLiteral("ms");
};

// ---- panel ----

namespace {
const char *const kProtoNames[] = {"UART", "RS-232", "RS-485", "I2C", "SPI", "CAN / CAN FD", "LIN", "DMX512", "Modbus RTU", "1-Wire", "MDIO", "WS2812", "IR"};

struct LineDefault {
    const char *name;
    int source;   // 0 CH1, 1 CH2, 2 CH1 - CH2
    bool autoThr; // else thr
    double thr;
    bool invert;
};
struct ProtoDefault {
    int lines;
    LineDefault line[2];
};
// RS-232: mark (idle, logic 1) is the negative voltage: inverted at 0 V.
// RS-485: Data+ on CH1, Data- on CH2, a receiver's 0 V decision.
// CAN: a transceiver's RXD (recessive high); for CANH on CH1 and CANL on
// CH2 pick CH1 - CH2, a threshold of about 0.9 V, and Invert.
// LIN: the bus wire (auto threshold: about VBAT/2) or a transceiver's RXD.
// DMX512 and Modbus RTU: an RS-485 pair, as RS-485 (or CH1 on a receiver's RO).
const ProtoDefault kDefaults[] = {
    {1, {{"RX", 0, true, 1.65, false}, {}}},
    {1, {{"RX", 0, false, 0.0, true}, {}}},
    {1, {{"A-B", 2, false, 0.0, false}, {}}},
    {2, {{"SCL", 0, true, 1.65, false}, {"SDA", 1, true, 1.65, false}}},
    {2, {{"CLK", 0, true, 1.65, false}, {"DATA", 1, true, 1.65, false}}},
    {1, {{"RXD", 0, true, 1.65, false}, {}}},
    {1, {{"LIN", 0, true, 6.0, false}, {}}},
    {1, {{"A-B", 2, false, 0.0, false}, {}}},
    {1, {{"A-B", 2, false, 0.0, false}, {}}},
    {1, {{"DQ", 0, true, 1.65, false}, {}}},
    {2, {{"MDC", 0, true, 1.65, false}, {"MDIO", 1, true, 1.65, false}}},
    {1, {{"DIN", 0, true, 2.5, false}, {}}},
    {1, {{"OUT", 0, true, 1.65, false}, {}}},
};

QString pointsText(int n)
{
    return n >= 1024 && n % 1024 == 0 ? QStringLiteral("%1K").arg(n / 1024) : QString::number(n);
}
} // namespace

PcDecoderPanel::PcDecoderPanel(QWidget *parent, bool digital) : QWidget(parent), m_digital(digital)
{
    static_assert(ProtoCount == sizeof kDefaults / sizeof kDefaults[0], "kDefaults follows Proto");
    static_assert(ProtoCount == sizeof kProtoNames / sizeof kProtoNames[0], "kProtoNames follows Proto");
    // Settings in a column on the left, the table beside it: stacked, the
    // settings alone filled a bottom dock and the table had no room.
    setObjectName("pcDecoderPanel");
    auto *outer = new QHBoxLayout(this);
    outer->setContentsMargins(6, 6, 6, 6);
    outer->setSpacing(8);
    auto *side = new QWidget;
    auto *root = new QVBoxLayout(side);
    root->setContentsMargins(0, 0, 4, 0);
    root->setSpacing(6);
    auto *right = new QVBoxLayout;
    right->setSpacing(6);

    auto *top = new QFormLayout;
    top->setLabelAlignment(Qt::AlignRight);
    m_proto = new QComboBox;
    m_proto->setObjectName("pcProtocol");
    for (const char *n : kProtoNames)
        m_proto->addItem(QString::fromLatin1(n));
    top->addRow(tr("Protocol"), m_proto);

    for (auto &row : m_lines) {
        auto *w = new QWidget;
        auto *h = new QHBoxLayout(w);
        h->setContentsMargins(0, 0, 0, 0);
        row.source = new QComboBox;
        const QString n1 = QStringLiteral("CH%1").arg(0 + 1);
        const QString n2 = QStringLiteral("CH%1").arg(1 + 1);
        if (digital) {
            row.source->setObjectName(QStringLiteral("logicInput%1").arg(&row - m_lines));
            for (int i = 0; i < 8; ++i)
                row.source->addItem(QStringLiteral("D%1").arg(i));
        } else {
            row.source->addItems({n1, n2, QStringLiteral("%1 - %2").arg(n1, n2)});
        }
        row.autoThr = new QCheckBox(tr("Auto"));
        row.autoThr->setToolTip(tr("Drempel halverwege het lage en hoge niveau van de opname"));
        row.thr = new QDoubleSpinBox;
        row.thr->setRange(-400.0, 400.0);
        row.thr->setDecimals(3);
        row.thr->setSingleStep(0.1);
        row.thr->setSuffix(QStringLiteral(" V"));
        row.invert = new QCheckBox(tr("Omkeren"));
        row.invert->setToolTip(tr("Wissel de logische niveaus voor een lijn die laag is in rust"));
        h->addWidget(row.source);
        h->addWidget(row.autoThr);
        h->addWidget(row.thr, 1);
        h->addWidget(row.invert);
        if (digital) {
            row.autoThr->hide();
            row.thr->hide();
            h->addStretch();
        }
        row.name = new QLabel;
        top->addRow(row.name, w);
        connect(row.autoThr, &QCheckBox::toggled, row.thr, [t = row.thr](bool on) { t->setEnabled(!on); });
    }
    root->addLayout(top);

    m_pages = new QStackedWidget;
    buildPages();
    root->addWidget(m_pages);

    auto *capture = new QHBoxLayout;
    m_depth = new QComboBox;
    m_depth->setEnabled(false);
    m_depth->setToolTip(tr("Opnamediepte per kanaal. Met één kanaal 64K tot 512K punten, met twee kanalen elk 32K tot 256K."));
    for (int n : {32768, 65536, 131072, 262144, 524288})
        m_depth->addItem(pointsText(n), n);
    if (!digital)
        capture->addWidget(new QLabel(tr("Diepte")));
    capture->addWidget(m_depth);
    m_auto = new QCheckBox(tr("Elke opname"));
    m_auto->setObjectName("pcAuto");
    m_auto->setChecked(true);
    m_auto->setToolTip(tr("Decodeer na STOP of EENMALIG automatisch de volledige opname"));
    capture->addWidget(m_auto, 1);
    m_decode = new QPushButton(tr("Decoderen"));
    m_decode->setObjectName("pcDecode");
    auto *scan = new QPushButton(tr("Drempeltest"));
    scan->setObjectName("pcThresholdCheck");
    scan->setToolTip(tr("Vergelijk dezelfde opname bij vijf spanningsdrempels per lijn"));
    capture->addWidget(scan);
    if (digital) {
        scan->hide();
        m_depth->hide();
        m_auto->setToolTip(tr("Decodeer elke digitale opname automatisch"));
    }
    connect(scan, &QPushButton::clicked, this, [this] { decodeNow(true); });
    capture->addWidget(m_decode);


    m_status = new QLabel(tr("Druk op STOP of EENMALIG om de volledige opname te decoderen."));
    if (digital)
        m_status->setText(tr("Maak eerst een digitale opname."));
    m_status->setObjectName("pcStatus");
    m_status->setWordWrap(true);
    right->addWidget(m_status);
    m_notes = new QLabel;
    m_notes->setWordWrap(true);
    m_notes->setStyleSheet(QStringLiteral("color: %1;").arg(theme::color("#facc15").name()));
    m_notes->hide();
    right->addWidget(m_notes);
    root->addStretch(1);

    auto *find = new QHBoxLayout;
    m_search = new QLineEdit;
    m_search->setObjectName("pcSearch");
    m_search->setPlaceholderText(tr("Zoeken…"));
    m_search->setToolTip(tr("Zoek op type, gegevens of status"));
    m_search->setClearButtonEnabled(true);
    m_errorsOnly = new QCheckBox(tr("Alleen fouten"));
    m_errorsOnly->setObjectName("pcErrors");
    m_errorsOnly->setToolTip(tr("Toon alleen gebeurtenissen die als fout meetellen"));
    m_export = new QPushButton(tr("CSV opslaan…"));
    m_export->setEnabled(false);
    find->addWidget(m_search, 1);
    find->addWidget(m_errorsOnly);
    auto *counter = new QLabel;
    counter->setObjectName("pcCount");
    find->addWidget(counter);
    for (int step : {-1, 1}) {
        auto *jump = new QPushButton(step < 0 ? QStringLiteral("←") : QStringLiteral("→"));
        jump->setFixedWidth(32);
        jump->setToolTip(step < 0 ? tr("Vorige fout") : tr("Volgende fout"));
        jump->setAccessibleName(jump->toolTip());
        find->addWidget(jump);
        connect(jump, &QPushButton::clicked, this, [this, step] {
            if (!m_result) return;
            const int n = m_model->rowCount();
            int row = m_table->currentIndex().row();
            if (row < 0 && step < 0) row = 0;
            for (int i = 0; i < n; ++i) {
                row = (row + step + n) % n;
                if (m_result->events[size_t(m_model->eventAt(row))].flags & dec::ErrorFlags) {
                    m_table->selectRow(row);
                    return;
                }
            }
        });
    }
    find->addWidget(m_export);
    right->addLayout(find);

    m_model = new DecodeModel(this);
    m_table = new QTableView;
    m_table->setObjectName("pcEvents");
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setWordWrap(false);
    m_table->setAlternatingRowColors(true);
    m_table->setMinimumHeight(50);
    m_table->setColumnWidth(DecodeModel::CIndex, 58);
    m_table->setColumnWidth(DecodeModel::CType, 95);
    m_table->setColumnWidth(DecodeModel::CTime, 110);
    m_table->setColumnWidth(DecodeModel::CDur, 110);
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setMinimumSectionSize(20);
    m_table->verticalHeader()->setDefaultSectionSize(20);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(DecodeModel::CData, QHeaderView::Stretch);
    QFont tableFont = theme::monoFont();
    tableFont.setPixelSize(13);
    m_table->setFont(tableFont);
    right->addWidget(m_table, 1);
    auto *settings = new QVBoxLayout;
    if (digital) {
        // Keep the entire form in the splitter minimum, even on a shorter protocol page.
        side->setObjectName("logicSettings");
        side->setMinimumWidth(340);
        root->setSpacing(4);
        top->setVerticalSpacing(4);
        for (auto *form : m_pages->findChildren<QFormLayout *>())
            form->setVerticalSpacing(4);
        settings->addWidget(side, 1);
    } else {
        auto *scroll = new QScrollArea;
        scroll->setWidget(side);
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setFixedWidth(524);
        settings->addWidget(scroll, 1);
    }
    settings->addLayout(capture);
    outer->addLayout(settings);
    outer->addLayout(right, 1);

    connect(m_proto, qOverload<int>(&QComboBox::currentIndexChanged), this, &PcDecoderPanel::protocolChanged);
    connect(m_decode, &QPushButton::clicked, this, [this] {
        if (m_job) {
            cancelDecode();
            updateStatus(tr("Decoderen afgebroken."));
        } else {
            decodeNow();
        }
    });
    connect(m_model, &QAbstractItemModel::modelReset, this, [this, counter] {
        counter->setText(m_result ? QStringLiteral("%1/%2").arg(m_model->rowCount()).arg(m_result->events.size()) : QString());
    });
    auto *csv = new QMenu(m_export);
    m_export->setMenu(csv);
    csv->addAction(tr("Alle gebeurtenissen"), this, [this] { exportCsv(false); });
    csv->addAction(tr("Zichtbare gebeurtenissen"), this, [this] { exportCsv(true); });
    // The search filters once the typing pauses; an edited option decodes
    // the held record again the same way.
    m_searchTimer = new QTimer(this);
    m_searchTimer->setSingleShot(true);
    m_searchTimer->setInterval(150);
    connect(m_searchTimer, &QTimer::timeout, this, &PcDecoderPanel::applyFilter);
    connect(m_search, &QLineEdit::textChanged, m_searchTimer, qOverload<>(&QTimer::start));
    connect(m_errorsOnly, &QCheckBox::toggled, this, &PcDecoderPanel::applyFilter);
    m_depthTimer = new QTimer(this);
    m_depthTimer->setSingleShot(true);
    m_depthTimer->setInterval(3000);
    connect(m_depthTimer, &QTimer::timeout, this, [this] {
        m_depthWant = 0;
        updateDepth();
    });
    m_optionTimer = new QTimer(this);
    m_optionTimer->setSingleShot(true);
    m_optionTimer->setInterval(250);
    connect(m_optionTimer, &QTimer::timeout, this, &PcDecoderPanel::optionsChanged);
    for (auto &row : m_lines) {
        watch(row.source);
        watch(row.autoThr);
        watch(row.thr);
        watch(row.invert);
    }
    for (QComboBox *b : {m_baud, m_parity, m_stop, m_order, m_spiMode, m_spiOrder, m_canRate, m_canDataRate,
                         m_linBaud, m_linChecksum, m_mbBaud, m_mbParity, m_mbStop, m_wsTiming})
        watch(b);
    for (QSpinBox *b : {m_dataBits, m_spiBits, m_mdioWindow})
        watch(b);
    for (QDoubleSpinBox *b : {m_spiGap, m_canSp, m_canDataSp, m_mbTol})
        watch(b);
    watch(m_dmxTiming);
    connect(m_auto, &QCheckBox::toggled, this, [this](bool on) {
        if (on && m_haveRec && !m_result && isVisible())
            decodeNow(); // a record was waiting for the Decode button
    });
    // A row zooms the waveform to its event when it becomes the current row
    // (keys too) and on every click, also on the row that already is: the
    // way back to an event after panning away from it.
    connect(m_table->selectionModel(), &QItemSelectionModel::currentRowChanged, this,
            [this](const QModelIndex &row) { showRow(row); });
    connect(m_table, &QTableView::clicked, this, &PcDecoderPanel::showRow);
    connect(m_depth, qOverload<int>(&QComboBox::activated), this, [this](int i) {
        // Shown until the meter's ACQ:MDEP? agrees or the wait runs out: then the box shows the meter's depth.
        m_depthWant = m_depth->itemData(i).toInt();
        m_depthTimer->start();
        emit depthRequested(m_depthWant);
    });
    protocolChanged();
    updateDepth();
}

PcDecoderPanel::~PcDecoderPanel() = default;

template <class W> void PcDecoderPanel::watch(W *w)
{
    auto edited = [this] {
        cancelDecode();
        m_optionTimer->start();
    };
    if constexpr (std::is_same_v<W, QComboBox>)
        connect(w, &QComboBox::currentTextChanged, this, edited); // an editable box's typed text too
    else if constexpr (std::is_same_v<W, QCheckBox>)
        connect(w, &QCheckBox::toggled, this, edited);
    else
        connect(w, qOverload<decltype(w->value())>(&W::valueChanged), this, edited);
}

void PcDecoderPanel::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (event->spontaneous())
        return; // the window came back from the task bar: nothing changed
    if (m_result)
        emit decoded(m_result, m_resultCh);
    else if (m_haveRec && m_auto->isChecked())
        decodeNow(); // a record came while the panel was away
}

void PcDecoderPanel::hideEvent(QHideEvent *event)
{
    QWidget::hideEvent(event);
    if (!event->spontaneous()) {
        if (m_job) {
            cancelDecode();
            updateStatus(tr("Decoderen afgebroken."));
        }
        emit decoded(nullptr, 0); // off the waveform; the table keeps its result
    }
}

void PcDecoderPanel::buildPages()
{
    // UART, RS-232 and RS-485 share one page: the same character format.
    auto *uart = new QWidget;
    auto *f = new QFormLayout(uart);
    f->setContentsMargins(0, 0, 0, 0);
    f->setLabelAlignment(Qt::AlignRight);
    m_baud = new QComboBox;
    m_baud->setEditable(true);
    m_baud->addItem("Auto");
    for (int b : {1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200, 230400, 250000, 460800, 921600, 1000000})
        m_baud->addItem(QString::number(b));
    m_baud->setCurrentText(QStringLiteral("115200"));
    f->addRow(tr("Baud"), m_baud);
    m_dataBits = new QSpinBox;
    m_dataBits->setRange(5, 9);
    m_dataBits->setValue(8);
    f->addRow(tr("Databits"), m_dataBits);
    m_parity = new QComboBox;
    m_parity->addItems({tr("Geen"), tr("Even"), tr("Oneven"), tr("Mark"), tr("Space")});
    f->addRow(tr("Pariteit"), m_parity);
    m_stop = new QComboBox;
    m_stop->addItems({QStringLiteral("1"), QStringLiteral("1.5"), QStringLiteral("2")});
    f->addRow(tr("Stopbits"), m_stop);
    m_order = new QComboBox;
    m_order->addItems({tr("LSB eerst"), tr("MSB eerst")});
    f->addRow(tr("Bitvolgorde"), m_order);
    m_pages->addWidget(uart);
    m_pageOf[PUart] = m_pageOf[PRs232] = m_pageOf[PRs485] = uart;

    auto *i2c = new QLabel(tr("START, adres met R/W, gegevens met ACK/NACK, STOP. Klokpulsen vóór de eerste START worden overgeslagen."));
    i2c->setWordWrap(true);
    m_pages->addWidget(i2c);
    m_pageOf[PI2c] = i2c;

    auto *spi = new QWidget;
    auto *g = new QFormLayout(spi);
    g->setContentsMargins(0, 0, 0, 0);
    g->setLabelAlignment(Qt::AlignRight);
    m_spiMode = new QComboBox;
    m_spiMode->addItems({tr("0 (CPOL 0, CPHA 0)"), tr("1 (CPOL 0, CPHA 1)"), tr("2 (CPOL 1, CPHA 0)"),
                         tr("3 (CPOL 1, CPHA 1)")});
    g->addRow(tr("Modus"), m_spiMode);
    m_spiBits = new QSpinBox;
    m_spiBits->setRange(4, 32);
    m_spiBits->setValue(8);
    g->addRow(tr("Bits per woord"), m_spiBits);
    m_spiOrder = new QComboBox;
    m_spiOrder->addItems({tr("MSB eerst"), tr("LSB eerst")});
    g->addRow(tr("Bitvolgorde"), m_spiOrder);
    m_spiGap = new QDoubleSpinBox;
    m_spiGap->setRange(0.0, 100000.0);
    m_spiGap->setDecimals(3);
    m_spiGap->setSpecialValueText(tr("Auto"));
    m_spiGap->setValue(0.0);
    m_spiGap->setSuffix(QStringLiteral(" µs"));
    m_spiGap->setToolTip(tr("Zonder chipselect begint na deze klokpauze een nieuw woord. Auto gebruikt 1,5 klokperioden."));
    g->addRow(tr("Woordpauze"), m_spiGap);
    m_pages->addWidget(spi);
    m_pageOf[PSpi] = spi;

    auto *can = new QWidget;
    auto *cl = new QFormLayout(can);
    cl->setContentsMargins(0, 0, 0, 0);
    cl->setLabelAlignment(Qt::AlignRight);
    auto rateBox = [](std::initializer_list<int> rates, int def) {
        auto *b = new QComboBox;
        b->setEditable(true);
        for (int r : rates)
            b->addItem(QString::number(r));
        b->setCurrentText(QString::number(def));
        return b;
    };
    auto spBox = [](double def) {
        auto *s = new QDoubleSpinBox;
        s->setRange(50.0, 95.0);
        s->setDecimals(1);
        s->setValue(def);
        s->setSuffix(QStringLiteral(" %"));
        s->setToolTip(tr("Gebruik het werkelijke samplepunt van de bus voor een juiste CAN FD-decodering"));
        return s;
    };
    m_canRate = rateBox({10000, 20000, 50000, 83333, 100000, 125000, 250000, 500000, 800000, 1000000},
                        500000);
    cl->addRow(tr("Bitsnelheid"), m_canRate);
    m_canSp = spBox(87.5);
    cl->addRow(tr("Samplepunt"), m_canSp);
    m_canDataRate = rateBox({1000000, 2000000, 4000000, 5000000, 8000000}, 2000000);
    m_canDataRate->setToolTip(tr("CAN FD-datafase na een BRS-bit"));
    cl->addRow(tr("FD-bitsnelheid"), m_canDataRate);
    m_canDataSp = spBox(75.0);
    cl->addRow(tr("FD-samplepunt"), m_canDataSp);
    m_pages->addWidget(can);
    m_pageOf[PCan] = can;

    auto *lin = new QWidget;
    auto *l = new QFormLayout(lin);
    l->setContentsMargins(0, 0, 0, 0);
    l->setLabelAlignment(Qt::AlignRight);
    m_linBaud = new QComboBox;
    m_linBaud->setEditable(true);
    for (int b : {2400, 9600, 10417, 19200, 20000})
        m_linBaud->addItem(QString::number(b));
    m_linBaud->setCurrentText(QStringLiteral("19200"));
    m_linBaud->setToolTip(tr("De decoder bepaalt de snelheid per frame uit de synchronisatiebyte"));
    l->addRow(tr("Baud"), m_linBaud);
    m_linChecksum = new QComboBox;
    m_linChecksum->addItems({tr("Auto"), tr("Klassiek (LIN 1.x)"), tr("Uitgebreid (LIN 2.x)")});
    l->addRow(tr("Controlesom"), m_linChecksum);
    m_pages->addWidget(lin);
    m_pageOf[PLin] = lin;

    auto *dmx = new QWidget;
    auto *dl = new QFormLayout(dmx);
    dl->setContentsMargins(0, 0, 0, 0);
    m_dmxTiming = new QCheckBox(tr("DMX-timing controleren"));
    m_dmxTiming->setToolTip(tr("Markeer een break korter dan 88 µs of een mark na de break korter dan 8 µs"));
    m_dmxTiming->setChecked(true);
    dl->addRow(m_dmxTiming);
    m_pages->addWidget(dmx);
    m_pageOf[PDmx] = dmx;

    auto *mb = new QWidget;
    auto *ml = new QFormLayout(mb);
    ml->setContentsMargins(0, 0, 0, 0);
    ml->setLabelAlignment(Qt::AlignRight);
    m_mbBaud = new QComboBox;
    m_mbBaud->setEditable(true);
    for (int b : {1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200})
        m_mbBaud->addItem(QString::number(b));
    m_mbBaud->setCurrentText(QStringLiteral("19200"));
    ml->addRow(tr("Baud"), m_mbBaud);
    m_mbParity = new QComboBox;
    m_mbParity->addItems({tr("Geen"), tr("Even"), tr("Oneven"), tr("Mark"), tr("Space")});
    m_mbParity->setCurrentIndex(1); // the specification's default
    ml->addRow(tr("Pariteit"), m_mbParity);
    m_mbStop = new QComboBox;
    m_mbStop->addItems({QStringLiteral("1"), QStringLiteral("1.5"), QStringLiteral("2")});
    m_mbStop->setToolTip(tr("Zonder pariteit schrijft de specificatie twee stopbits voor"));
    ml->addRow(tr("Stopbits"), m_mbStop);
    m_mbTol = new QDoubleSpinBox;
    m_mbTol->setRange(0.0, dec::modbus::ClockToleranceMax * 100.0);
    m_mbTol->setDecimals(1);
    m_mbTol->setSingleStep(0.5);
    m_mbTol->setValue(2.0);
    m_mbTol->setSuffix(QStringLiteral(" %"));
    m_mbTol->setToolTip(tr("Toegestane klokafwijking bij de pauzes t1,5 en t3,5. De ontvanger mag 2% accepteren."));
    ml->addRow(tr("Kloktolerantie"), m_mbTol);
    m_pages->addWidget(mb);
    m_pageOf[PModbus] = mb;

    auto *ow = new QLabel(tr("Reset, aanwezigheidspuls, ROM-opdracht en databytes per transactie, met ROM-CRC-controle. Minimaal 133 kS/s."));
    ow->setWordWrap(true);
    m_pages->addWidget(ow);
    m_pageOf[POneWire] = ow;

    auto *md = new QWidget;
    auto *mdl = new QFormLayout(md);
    mdl->setContentsMargins(0, 0, 0, 0);
    mdl->setLabelAlignment(Qt::AlignRight);
    m_mdioWindow = new QSpinBox;
    m_mdioWindow->setRange(0, 1000);
    m_mdioWindow->setSuffix(tr(" samples"));
    m_mdioWindow->setToolTip(tr("Een MDIO-flank binnen dit venster rond de stijgende MDC-flank geeft een onzeker bit"));
    mdl->addRow(tr("Tijdvenster"), m_mdioWindow);
    m_pages->addWidget(md);
    m_pageOf[PMdio] = md;

    auto *ws = new QWidget;
    auto *wl = new QFormLayout(ws);
    wl->setContentsMargins(0, 0, 0, 0);
    wl->setLabelAlignment(Qt::AlignRight);
    m_wsTiming = new QComboBox;
    m_wsTiming->addItems({tr("WS2812 / WS2812B (reset 50 µs)"), tr("WS2812B-V5 (reset 280 µs)")});
    wl->addRow(tr("Timing"), m_wsTiming);
    auto *wsInfo = new QLabel(tr("Eén gebeurtenis per led in de verzonden volgorde G R B, genummerd vanaf elke reset. Minimaal 12,5 MS/s."));
    wsInfo->setWordWrap(true);
    wl->addRow(wsInfo);
    m_pages->addWidget(ws);
    m_pageOf[PWs2812] = ws;

    auto *ir = new QLabel(tr("NEC met herhalingen en RC-5 worden herkend aan de timing. Meet aan de ontvangeruitgang. Keer het signaal om als het in rust laag is."));
    ir->setWordWrap(true);
    m_pages->addWidget(ir);
    m_pageOf[PIr] = ir;
}

void PcDecoderPanel::protocolChanged()
{
    const int p = m_proto->currentIndex();
    if (p < 0 || p >= ProtoCount)
        return;
    // A stack is as tall as its tallest page: let only the shown page
    // count, so a short page leaves no gap above the controls below it.
    if (!m_digital) {
        for (int i = 0; i < m_pages->count(); ++i)
            m_pages->widget(i)->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    }
    m_pageOf[p]->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    m_pages->setCurrentWidget(m_pageOf[p]);
    m_pages->adjustSize();
    const ProtoDefault &d = kDefaults[p];
    for (int i = 0; i < kMaxLines; ++i) {
        LineRow &row = m_lines[i];
        const bool on = i < d.lines;
        row.name->setVisible(on);
        row.source->parentWidget()->setVisible(on);
        if (!on)
            continue;
        row.name->setText(QString::fromLatin1(d.line[i].name));
        if (m_digital && d.line[i].source == SDiff)
            row.name->setText(QStringLiteral("RX"));
        row.source->setCurrentIndex(m_digital ? i : d.line[i].source);
        row.autoThr->setChecked(d.line[i].autoThr);
        row.thr->setValue(d.line[i].thr);
        row.thr->setEnabled(!d.line[i].autoThr);
        row.invert->setChecked(d.line[i].invert);
    }
    if (p == PRs485 || p == PRs232) {
        // The usual formats on those buses; still editable.
        m_parity->setCurrentIndex(0);
    }
    // The last result belongs to the old protocol: decode the held record
    // again, or clear it.
    if (m_haveRec && isVisible() && m_auto->isChecked())
        decodeNow();
    else {
        clearResult();
        if (m_haveRec)
            updateStatus(tr("Instellingen gewijzigd. Druk op Decoderen."));
    }
    m_optionTimer->stop(); // the defaults set above are not edits
}

void PcDecoderPanel::optionsChanged()
{
    if (!m_haveRec)
        return;
    if (!isVisible()) {
        clearResult();
        return;
    }
    if (m_auto->isChecked()) {
        decodeNow();
    } else {
        // Not this record decoded with these options any more.
        clearResult();
        updateStatus(tr("Instellingen gewijzigd. Druk op Decoderen."));
    }
}

void PcDecoderPanel::cancelDecode()
{
    if (!m_job)
        return;
    m_job->cancel();
    m_job = nullptr;
    m_decode->setText(tr("Decoderen"));
}

void PcDecoderPanel::clearResult()
{
    cancelDecode();
    const bool had = bool(m_result);
    m_result.reset();
    m_resultCh = 0;
    if (had || m_model->result())
        m_model->setResult(nullptr);
    m_export->setEnabled(false);
    m_notes->hide();
    emit decoded(nullptr, 0);
}

// The same samples at the same times: a decode of one is the decode of the other.
static bool sameCapture(const WaveFrame &a, const WaveFrame &b)
{
    for (int c = 0; c < 2; ++c) {
        const ChannelFrame &x = a.ch[c], &y = b.ch[c];
        if (x.valid != y.valid)
            return false;
        if (x.valid && (x.stride != y.stride || x.xinc != y.xinc || x.xorig != y.xorig || x.v != y.v))
            return false;
    }
    return true;
}

void PcDecoderPanel::refreshTerminal()
{
    if (m_terminal && m_terminal->isVisible())
        m_terminal->display(m_rec, simulated);
}

void PcDecoderPanel::openTerminal()
{
    if (!m_terminal) {
        m_terminal = new Terminal(this);
        for (auto *box : m_terminal->findChildren<QComboBox *>())
            connect(box, &QComboBox::currentTextChanged, this, &PcDecoderPanel::refreshTerminal);
        for (auto *box : m_terminal->findChildren<QCheckBox *>())
            connect(box, &QCheckBox::toggled, this, &PcDecoderPanel::refreshTerminal);
    }
    m_terminal->show();
    refreshTerminal();
    m_terminal->raise();
    m_terminal->activateWindow();
}

void PcDecoderPanel::setDigitalCapture(const logic::Capture &capture)
{
    if (!m_digital)
        return;
    m_optionTimer->stop();
    m_logic = capture;
    m_haveRec = capture.valid();
    clearResult();
    if (m_haveRec && m_auto->isChecked() && isVisible())
        decodeNow();
    else
        updateStatus(m_haveRec ? tr("Nieuwe opname beschikbaar. Druk op Decoderen.")
                               : tr("Maak eerst een digitale opname."));
}

void PcDecoderPanel::setRecord(const WaveFrame &rec)
{
    if (rec.running) {
        // The overview while running: the scope acquires again, and the
        // stopped record the result came from is gone from the meter and
        // from the waveform.
        if (m_haveRec) {
            m_haveRec = false;
            m_rec = WaveFrame{};
            refreshTerminal();
            clearResult();
            updateStatus(tr("Druk op STOP of EENMALIG om de volledige opname te decoderen."));
        }
        return;
    }
    if (!rec.full)
        return;
    // The pump fetches the held record again after a setting changes (V/div, offset, trigger
    // level): the same capture, so its result and its place in the table stay.
    const bool same = m_haveRec && sameCapture(m_rec, rec);
    m_rec = rec;
    m_haveRec = true;
    if (same)
        return;
    refreshTerminal();
    QString why;
    if (!usableRecord(&why)) {
        clearResult(); // the last result is of another record
        updateStatus(why);
        return;
    }
    if (m_auto->isChecked() && isVisible()) {
        decodeNow();
    } else {
        clearResult();
        updateStatus(tr("Nieuwe opname beschikbaar. Druk op Decoderen."));
    }
}

void PcDecoderPanel::setState(const DeviceState &s)
{
    m_state = s;
    m_depth->setEnabled(true);
    updateDepth();
}

void PcDecoderPanel::reset()
{
    m_depthTimer->stop();
    m_optionTimer->stop();
    m_depthWant = 0;
    m_state = {};
    m_depth->setEnabled(false);
    m_haveRec = false;
    m_rec = WaveFrame{};
    refreshTerminal();
    clearResult();
    updateStatus(tr("Druk op STOP of EENMALIG om de volledige opname te decoderen."));
}

void PcDecoderPanel::updateDepth()
{
    const int both = (m_state.ch[0].disp ? 1 : 0) + (m_state.ch[1].disp ? 1 : 0);
    // The meter's budget is 64K to 512K points shared by the channels that are on: it
    // refuses more (-222) and rounds less up.
    const int min = both >= 2 ? 32768 : 65536, max = both >= 2 ? 262144 : 524288;
    for (int i = 0; i < m_depth->count(); ++i) {
        auto *model = qobject_cast<QStandardItemModel *>(m_depth->model());
        const int n = m_depth->itemData(i).toInt();
        if (model)
            model->item(i)->setEnabled(n >= min && n <= max);
    }
    const int mdep = m_state.tele.mdep;
    if (m_depthWant) {
        if (mdep != m_depthWant)
            return; // the read-back of the depth just picked is still due
        m_depthWant = 0;
        m_depthTimer->stop();
    }
    const int at = m_depth->findData(mdep);
    if (at >= 0)
        m_depth->setCurrentIndex(at);
}

bool PcDecoderPanel::usableRecord(QString *why) const
{
    if (m_digital) {
        if (m_logic.valid())
            return true;
        *why = tr("Maak eerst een digitale opname.");
        return false;
    }
    if (!m_haveRec) {
        *why = tr("Druk op STOP of EENMALIG om de volledige opname te decoderen.");
        return false;
    }
    for (int c = 0; c < 2; ++c) {
        const ChannelFrame &cf = m_rec.ch[c];
        if (cf.valid && (cf.stride != 1 || cf.isPeak() || !std::isfinite(cf.xorig) || !std::isfinite(cf.xinc) || cf.xinc <= 0)) {
            *why = tr("De opname is uitgedund. Decoderen vereist één punt per sample.");
            return false;
        }
    }
    if (!m_rec.ch[0].valid && !m_rec.ch[1].valid) {
        *why = tr("De opname bevat geen kanaalgegevens.");
        return false;
    }
    return true;
}

bool PcDecoderPanel::sourceVolts(const WaveFrame &record, int source, std::vector<float> &out, QString *why)
{
    auto has = [&](int c) { return record.ch[c].valid && !record.ch[c].v.isEmpty(); };
    const int c1 = 0, c2 = 1;
    if (source == SCh1 || source == SCh2) {
        const int c = source == SCh1 ? c1 : c2;
        if (!has(c)) {
            *why = tr("%1 ontbreekt in de opname. Schakel dit kanaal in en maak een nieuwe opname.").arg(QStringLiteral("CH%1").arg(c + 1));
            return false;
        }
        out.assign(record.ch[c].v.cbegin(), record.ch[c].v.cend());
        return true;
    }
    if (!has(0) || !has(1)) {
        *why = tr("%1 − %2 vereist beide kanalen in de opname.")
                   .arg(QStringLiteral("CH%1").arg(c1 + 1), QStringLiteral("CH%1").arg(c2 + 1));
        return false;
    }
    const auto &a = record.ch[c1].v, &b = record.ch[c2].v;
    const size_t n = size_t(std::min(a.size(), b.size()));
    out = dec::difference(a.constData(), b.constData(), n);
    return true;
}

bool PcDecoderPanel::rateOf(const QComboBox *box, const QString &what, double &out, QString *why) const
{
    bool ok = false;
    out = box->currentText().trimmed().toDouble(&ok);
    if (ok && std::isfinite(out) && out > 0.0)
        return true;
    *why = tr("Gebruik voor %1 een getal groter dan nul in plaats van \"%2\".").arg(what, box->currentText());
    return false;
}

// Everything the worker reads is captured on the GUI thread. Qt containers
// share the record until either side changes it.
struct PcDecoderPanel::DecodeJob {
    struct Input {
        int source;
        bool invert, automatic;
        float threshold, swing = 0, step = 0;
        dec::ThresholdDiff diff[5]{};
    };
    Input input[kMaxLines]{};
    int count = 0;
    bool digital = false, sensitivity = false;
    WaveFrame record;
    logic::Capture capture;
    double dt = 0, t0 = 0;
    std::function<void(const dec::Line *, dec::Result &)> decode;
    std::shared_ptr<dec::Result> result;
    QString why;
    int64_t samples = 0;
    int errors = 0;

    dec::UartOptions uart;
    const char *autoProtocol = nullptr;
    QString baudInfo;

    void run(QPromise<DecodeJob> &task)
    {
        dec::Line lines[kMaxLines];
        std::vector<float> volts[kMaxLines];
        auto digitize = [&](int i, float threshold) {
            const auto &v = volts[i];
            const float hyst = std::max(0.02f, 0.1f * std::fabs(input[i].swing));
            return dec::digitize(v.data(), v.size(), threshold, hyst, input[i].invert);
        };
        for (int i = 0; i < count; ++i) {
            if (task.isCanceled())
                return;
            auto &in = input[i];
            if (digital) {
                lines[i] = capture.line(in.source, in.invert);
            } else {
                auto &v = volts[i];
                if (!sourceVolts(record, in.source, v, &why))
                    return;
                float lo = 0, hi = 0;
                dec::levels(v.data(), v.size(), lo, hi);
                in.swing = hi - lo;
                if (in.automatic)
                    in.threshold = (lo + hi) / 2.0f;
                in.step = std::max(0.01f, std::fabs(in.swing) * 0.1f);
                lines[i] = digitize(i, in.threshold);
            }
            samples = i == 0 ? lines[i].samples : std::min(samples, lines[i].samples);
        }
        if (task.isCanceled())
            return;
        result = std::make_shared<dec::Result>();
        if (autoProtocol) {
            const auto guess = dec::detectBaud(lines[0], dt, uart);
            if (!guess.baud) {
                why = tr("Baudrate onzeker. Kies handmatig of meet meer bytes.");
                result.reset();
                return;
            }
            uart.baud = guess.baud;
            baudInfo = QString("%1 baud · ").arg(guess.baud) + (guess.invert ? tr("Omgekeerd") : tr("Normaal"));
            decode = [guess, options = uart, step = dt, protocol = autoProtocol](const dec::Line *in, dec::Result &r) {
                if (guess.invert) {
                    auto rx = in[0];
                    dec::reverseLine(rx);
                    dec::decodeUart(rx, step, options, r);
                } else dec::decodeUart(in[0], step, options, r);
                r.protocol = protocol;
            };
        }
        decode(lines, *result);
        result->t0 = t0;
        for (const auto &event : result->events)
            errors += (event.flags & dec::ErrorFlags) != 0;
        if (!sensitivity)
            return;
        for (int i = 0; i < count; ++i) {
            auto &in = input[i];
            auto original = std::move(lines[i]);
            for (int j = -2; j <= 2; ++j) {
                if (task.isCanceled())
                    return;
                dec::Result trial;
                if (j) {
                    lines[i] = digitize(i, in.threshold + j * in.step);
                    decode(lines, trial);
                    trial.t0 = t0;
                }
                in.diff[j + 2] = dec::compareThreshold(*result, j ? trial : *result);
            }
            lines[i] = std::move(original);
        }
    }
};

void PcDecoderPanel::decodeNow(bool sensitivity)
{
    cancelDecode();
    if (!sensitivity || m_optionTimer->isActive())
        clearResult();
    m_optionTimer->stop();
    // Any way out without a result leaves none: the last one is of another
    // record, protocol or set of options.
    QString why;
    auto fail = [&] {
        clearResult();
        updateStatus(why);
    };
    if (!usableRecord(&why)) {
        fail();
        return;
    }
    const int p = m_proto->currentIndex();
    if (p < 0 || p >= ProtoCount) {
        clearResult();
        return;
    }
    const ProtoDefault &d = kDefaults[p];
    DecodeJob job;
    job.digital = m_digital;
    job.sensitivity = sensitivity && !m_digital;
    job.record = m_rec;
    job.capture = m_logic;
    job.count = d.lines;
    for (int i = 0; i < job.count; ++i) {
        const LineRow &row = m_lines[i];
        auto &in = job.input[i];
        in.source = row.source->currentIndex();
        in.invert = row.invert->isChecked();
        in.automatic = row.autoThr->isChecked();
        in.threshold = float(row.thr->value());
        if (m_digital && i && in.source == job.input[0].source) {
            why = tr("Kies twee verschillende digitale ingangen.");
            fail();
            return;
        }
    }
    const int ch0 = job.input[0].source == SCh2 ? 1 : 0;
    const double dt = m_digital ? 1.0 / m_logic.rate : m_rec.ch[ch0].xinc;
    job.dt = dt;
    job.t0 = m_digital ? m_logic.time(0) : m_rec.ch[ch0].xorig;
    switch (p) {
    case PUart:
    case PRs232:
    case PRs485: {
        dec::UartOptions o;
        if (m_baud->currentText() != "Auto" && !rateOf(m_baud, tr("Baud"), o.baud, &why)) {
            fail();
            return;
        }
        o.dataBits = m_dataBits->value();
        o.parity = dec::Parity(m_parity->currentIndex());
        o.stopBits = m_stop->currentIndex() == 0 ? 1.0 : m_stop->currentIndex() == 1 ? 1.5 : 2.0;
        o.msbFirst = m_order->currentIndex() == 1;
        if (m_baud->currentText() == "Auto") {
            job.autoProtocol = kProtoNames[p];
            job.input[0].invert = false;
            job.uart = o;
        }
        job.decode = [=](const dec::Line *lines, dec::Result &r) {
            dec::decodeUart(lines[0], dt, o, r);
            r.protocol = kProtoNames[p];
        };
        break;
    }
    case PI2c:
        job.decode = [=](const dec::Line *lines, dec::Result &r) {
            dec::decodeI2c(lines[0], lines[1], dt, r);
        };
        break;
    case PSpi: {
        dec::SpiOptions o;
        o.mode = m_spiMode->currentIndex();
        o.bits = m_spiBits->value();
        o.msbFirst = m_spiOrder->currentIndex() == 0;
        o.gap = m_spiGap->value() * 1e-6;
        job.decode = [=](const dec::Line *lines, dec::Result &r) {
            dec::decodeSpi(lines[0], lines[1], dt, o, r);
        };
        break;
    }
    case PCan: {
        dec::CanOptions o;
        if (!rateOf(m_canRate, tr("Bitsnelheid"), o.bitrate, &why) ||
            !rateOf(m_canDataRate, tr("FD-bitsnelheid"), o.dataBitrate, &why)) {
            fail();
            return;
        }
        o.samplePoint = int(std::lround(m_canSp->value() * 10.0));
        o.dataSamplePoint = int(std::lround(m_canDataSp->value() * 10.0));
        job.decode = [=](const dec::Line *lines, dec::Result &r) {
            dec::decodeCan(lines[0], dt, o, r);
        };
        break;
    }
    case PLin: {
        dec::LinOptions o;
        if (!rateOf(m_linBaud, tr("Baud"), o.baud, &why)) {
            fail();
            return;
        }
        o.checksum = m_linChecksum->currentIndex() == 1   ? dec::LinChecksum::Classic
                     : m_linChecksum->currentIndex() == 2 ? dec::LinChecksum::Enhanced
                                                          : dec::LinChecksum::Auto;
        job.decode = [=](const dec::Line *lines, dec::Result &r) {
            dec::decodeLin(lines[0], dt, o, r);
        };
        break;
    }
    case PDmx: {
        dec::DmxOptions o;
        o.checkTiming = m_dmxTiming->isChecked();
        job.decode = [=](const dec::Line *lines, dec::Result &r) {
            dec::decodeDmx(lines[0], dt, o, r);
        };
        break;
    }
    case PModbus: {
        dec::ModbusOptions o;
        if (!rateOf(m_mbBaud, tr("Baud"), o.baud, &why)) {
            fail();
            return;
        }
        o.parity = dec::Parity(m_mbParity->currentIndex());
        o.stopBits = m_mbStop->currentIndex() == 0 ? 1.0 : m_mbStop->currentIndex() == 1 ? 1.5 : 2.0;
        o.clockTolerance = m_mbTol->value() / 100.0;
        job.decode = [=](const dec::Line *lines, dec::Result &r) {
            dec::decodeModbus(lines[0], dt, o, r);
        };
        break;
    }
    case POneWire:
        job.decode = [=](const dec::Line *lines, dec::Result &r) {
            dec::decodeOneWire(lines[0], dt, r);
        };
        break;
    case PMdio: {
        dec::MdioOptions o;
        o.window = m_mdioWindow->value();
        job.decode = [=](const dec::Line *lines, dec::Result &r) {
            dec::decodeMdio(lines[0], lines[1], dt, o, r);
        };
        break;
    }
    case PWs2812: {
        dec::Ws2812Options w;
        w.timing = m_wsTiming->currentIndex() == 1 ? dec::ws2812::Timing::Ws2812bV5 : dec::ws2812::Timing::Ws2812b;
        job.decode = [=](const dec::Line *lines, dec::Result &r) {
            dec::decodeWs2812(lines[0], dt, w, r);
        };
        break;
    }
    case PIr:
        job.decode = [=](const dec::Line *lines, dec::Result &r) {
            dec::decodeIr(lines[0], dt, r);
        };
        break;
    default:
        fail();
        return;
    }
    m_decode->setText(tr("Stop"));
    updateStatus(tr("Bezig met decoderen…"));
    m_job = runBackgroundTask<DecodeJob>(this, [job = std::move(job)](QPromise<DecodeJob> &task) mutable {
        job.run(task);
        return std::move(job);
    }, [this](QFutureWatcher<DecodeJob> *finished) {
        if (finished != m_job)
            return; // replaced by a newer request or invalidated by RUN
        m_job = nullptr;
        m_decode->setText(tr("Decoderen"));
        present(finished->result());
    });
}

void PcDecoderPanel::present(const DecodeJob &job)
{
    const auto &r = job.result;
    if (!r) {
        clearResult();
        updateStatus(job.why);
        return;
    }
    const double dt = job.dt;
    QStringList thrText;
    if (!job.baudInfo.isEmpty()) thrText << job.baudInfo;
    for (int i = 0; i < job.count; ++i) {
        const auto &row = m_lines[i];
        const auto &in = job.input[i];
        if (m_digital) {
            thrText << row.name->text() + " " + row.source->currentText();
            continue;
        }
        if (in.automatic) {
            const QSignalBlocker quiet(row.thr);
            row.thr->setValue(in.threshold);
        }
        thrText << QStringLiteral("%1 %2 V").arg(row.name->text()).arg(double(in.threshold), 0, 'f', 3);
        if (std::fabs(in.swing) < 0.1f)
            thrText << tr("(%1 heeft minder dan 0,1 V signaalzwaai)").arg(row.name->text());
    }
    if (job.sensitivity) {
        auto *dialog = new QDialog(this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowTitle(tr("Drempelgevoeligheid · %1").arg(m_proto->currentText()));
        auto *layout = new QVBoxLayout(dialog);
        auto *help = new QLabel(tr("Per lijn varieert alleen de drempel met ±10% en ±20% van de "
                                   "signaalzwaai (minimaal 10 mV per stap). De vetgedrukte rij is de "
                                   "huidige instelling. Gelijke gegevens bewijzen geen foutloze ontvangst."));
        help->setWordWrap(true);
        layout->addWidget(help);
        auto *table = new QTableWidget(job.count * 5, 8);
        table->setObjectName("pcThresholdTable");
        table->setHorizontalHeaderLabels({tr("Lijn"), tr("Drempel"), tr("Gelijk"), tr("Gewijzigd"),
                                          tr("Weg"), tr("Extra"), tr("Fouten"), tr("Eerste verschil")});
        table->verticalHeader()->hide();
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        layout->addWidget(table);
        for (int i = 0; i < job.count; ++i) {
            for (int j = -2; j <= 2; ++j) {
                const float level = job.input[i].threshold + j * job.input[i].step;
                const auto &diff = job.input[i].diff[j + 2];
                const QStringList cells = {m_lines[i].name->text(), QString::number(level, 'f', 3) + " V",
                    QString::number(diff.same), QString::number(diff.changed), QString::number(diff.lost),
                    QString::number(diff.extra), QString::number(diff.errors),
                    diff.first >= 0 ? QString::number(r->t0 + diff.first * dt, 'g', 6) + " s"
                                    : r->events.empty() ? tr("Geen referentie") : QStringLiteral("—")};
                for (int k = 0; k < cells.size(); ++k) {
                    auto *item = new QTableWidgetItem(cells[k]);
                    if (j == 0) {
                        auto font = item->font();
                        font.setBold(true);
                        item->setFont(font);
                    }
                    item->setTextAlignment(Qt::AlignCenter);
                    table->setItem(i * 5 + j + 2, k, item);
                }
            }
        }
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        auto *close = new QDialogButtonBox(QDialogButtonBox::Close);
        connect(close, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
        layout->addWidget(close);
        dialog->resize(870, job.count * 170 + 160);
        dialog->open();
    }
    const int ch0 = job.input[0].source == SCh2 ? 1 : 0;
    if (!job.sensitivity || !m_result) {
        m_result = r;
        m_resultCh = m_digital ? job.input[0].source : ch0;
        m_model->setResult(r);
        m_export->setEnabled(!r->events.empty());
    }
    const double rate = dt > 0.0 ? 1.0 / dt : 0.0;
    updateStatus(tr("%1 · %2 gebeurtenissen · %3 met fouten · %4 punten op %5 · %6")
                     .arg(QString::fromStdString(r->protocol))
                     .arg(r->events.size())
                     .arg(job.errors)
                     .arg(pointsText(int(job.samples)))
                     .arg(rate >= 1e6 ? QStringLiteral("%1 MS/s").arg(rate / 1e6, 0, 'g', 4)
                                      : QStringLiteral("%1 kS/s").arg(rate / 1e3, 0, 'g', 4))
                     .arg(thrText.join(QStringLiteral(", "))));
    QStringList notes;
    for (const auto &n : r->notes) {
        QString t = QString::fromStdString(n);
        if (!t.isEmpty())
            t[0] = t[0].toUpper(); // decoders write notes as sentence fragments
        notes << t;
    }
    m_notes->setText(notes.join(QStringLiteral("\n")));
    m_notes->setVisible(!notes.isEmpty());
    if (isVisible())
        emit decoded(m_result, m_resultCh);
}

void PcDecoderPanel::updateStatus(const QString &text) { m_status->setText(text); }

void PcDecoderPanel::showRow(const QModelIndex &row)
{
    if (m_quietSelect)
        return;
    const dec::Result *r = m_model->result();
    const int at = row.isValid() ? m_model->eventAt(row.row()) : -1;
    if (!r || at < 0)
        return;
    const dec::Event &e = r->events[size_t(at)];
    emit showSpan(r->timeOf(e.start), r->timeOf(e.end));
}

void PcDecoderPanel::applyFilter()
{
    m_searchTimer->stop();
    // The filter resets the model: put the current row back on its event
    // when the filter keeps it, without zooming the waveform again (typing
    // in the search box must not move the view).
    const int event = m_model->eventAt(m_table->currentIndex().row());
    m_model->setFilter(m_search->text(), m_errorsOnly->isChecked());
    const int row = m_model->rowOf(event);
    if (row >= 0) {
        m_quietSelect = true;
        m_table->setCurrentIndex(m_model->index(row, 0));
        m_quietSelect = false;
        m_table->scrollTo(m_model->index(row, 0), QAbstractItemView::PositionAtCenter);
    }
}

void PcDecoderPanel::exportCsv(bool visible)
{
    // Held here: the dialog runs an event loop, and a new record or a closed link drops the panel's.
    const std::shared_ptr<const dec::Result> held = m_result;
    const dec::Result *r = held.get();
    if (!r)
        return;
    QVector<int> rows;
    if (visible) {
        applyFilter();
        for (int i = 0; i < m_model->rowCount(); ++i)
            rows.append(m_model->eventAt(i));
    }
    const int count = visible ? int(rows.size()) : int(r->events.size());
    const QString path = QFileDialog::getSaveFileName(this, tr("Gedecodeerde gebeurtenissen opslaan"),
                                                      QStringLiteral("decode.csv"), tr("CSV (*.csv)"));
    if (path.isEmpty())
        return;
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        updateStatus(tr("Kan %1 niet schrijven").arg(path));
        return;
    }
    QTextStream out(&f);
    out << "# " << QString::fromStdString(r->protocol) << ", " << count << " events, "
        << QString::number(1.0 / r->dt, 'g', 6) << " samples/s\n";
    out << "index,start_s,end_s,type,data,flags,value,aux,check,check_calc,payload\n";
    auto quote = [](QString s) { return QStringLiteral("\"%1\"").arg(s.replace(QLatin1Char('"'), QStringLiteral("\"\""))); };
    for (int row = 0; row < count; ++row) {
        const int i = visible ? rows[row] : row;
        const dec::Event &e = r->events[i];
        const dec::Text t = r->textOf(e);
        out << (i + 1) << ',' << QString::number(r->timeOf(e.start), 'g', 12) << ','
            << QString::number(r->timeOf(e.end), 'g', 12) << ',' << quote(QString::fromStdString(t.type)) << ','
            << quote(QString::fromStdString(t.data)) << ',' << quote(QString::fromStdString(dec::flagText(e.flags)))
            << ',' << e.value << ',' << e.aux << ',' << e.check << ',' << e.checkCalc << ','
            << QString::fromStdString(dec::hexBytes(r->payload(e), e.count, e.count)) << '\n';
    }
    out.flush();
    if (out.status() != QTextStream::Ok || !f.commit()) {
        updateStatus(tr("Kan %1 niet schrijven").arg(path));
        return;
    }
    updateStatus(tr("%1 gebeurtenissen opgeslagen in %2").arg(count).arg(path));
}
