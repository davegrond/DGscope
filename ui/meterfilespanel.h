#pragma once

#include "imageconverterdialog.h"
#include "metercontrols.h"
#include "core/savedcapture.h"
#include "waveview.h"

#include <QBuffer>
#include "instrumentchrome.h"
#include <QFileDialog>
#include <QFileInfo>
#include <QImageReader>
#include <QPlainTextEdit>
#include <QHeaderView>
#include <QMessageBox>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTableWidget>
#include <QVBoxLayout>

class MeterFilesPanel : public QWidget {
public:
    using Request = std::function<void(int, const QString &, bool)>;
    using UseAsMask = std::function<void(const WaveFrame &)>;

    void setUseAsMask(UseAsMask use) { m_useAsMask = std::move(use); }

    MeterFilesPanel(Request request, MeterControls::Write write, QWidget *parent)
        : QWidget(parent), m_request(std::move(request)), m_write(std::move(write))
    {
        auto *layout = new QVBoxLayout(this);
        auto *row = new QHBoxLayout;
        m_folder = new QComboBox(this);
        m_folder->setObjectName(QStringLiteral("meterFileFolder"));
        m_folder->addItem(label("Opnames"), QStringLiteral("CAPTURES"));
        m_folder->addItem(label("Schermopnamen"), QStringLiteral("SCREENSHOTS"));
        m_folder->addItem(label("Logbestanden"), QStringLiteral("LOGS"));
        m_folder->addItem(label("Decoderbestanden"), QStringLiteral("DECODE"));
        m_folder->addItem(QStringLiteral("Bode"), QStringLiteral("FRA"));
        m_refresh = new QPushButton(label("Vernieuwen"), this);
        m_open = new QPushButton(label("Openen"), this);
        m_open->setObjectName(QStringLiteral("meterFileOpen"));
        auto *local = new QPushButton(label("Bestand van pc openen"), this);
        m_download = new QPushButton(label("Downloaden"), this);
        m_remove = new QPushButton(label("Verwijderen"), this);
        m_csv = new QPushButton(label("CSV.gz op meter"), this);
        m_raw = new QPushButton(label("RAW.gz op meter"), this);
        row->addWidget(m_folder, 1);
        for (auto *button : {m_refresh, m_open, m_download, m_remove, m_csv, m_raw})
            row->addWidget(button);
        layout->addLayout(row);
        auto *localRow = new QHBoxLayout;
        localRow->addWidget(local);
        auto *convert = new QPushButton(label("Afbeeldingen converteren"), this);
        convert->setObjectName(QStringLiteral("meterImageConverter"));
        localRow->addWidget(convert);
        connect(convert, &QPushButton::clicked, this, [this] {
            auto *dialog = new ImageConverterDialog(this);
            dialog->setAttribute(Qt::WA_DeleteOnClose);
            dialog->setWindowModality(Qt::WindowModal);
            dialog->show();
        });
        localRow->addStretch();
        layout->addLayout(localRow);
        connect(local, &QPushButton::clicked, this, [this] { openLocal(); });
        connect(m_open, &QPushButton::clicked, this, [this] { openMeterFile(); });
        m_files = new QTableWidget(0, 2, this);
        m_files->setObjectName(QStringLiteral("meterFileList"));
        m_files->setHorizontalHeaderLabels({label("Bestand"), label("Bytes")});
        m_files->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        m_files->verticalHeader()->hide();
        m_files->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_files->setSelectionMode(QAbstractItemView::SingleSelection);
        m_files->setEditTriggers(QAbstractItemView::NoEditTriggers);
        layout->addWidget(m_files, 1);
        m_status = new QLabel(this);
        m_status->setTextFormat(Qt::PlainText);
        layout->addWidget(m_status);
        connect(m_folder, QOverload<int>::of(&QComboBox::activated), this, [this] { reload(); });
        connect(m_refresh, &QPushButton::clicked, this, [this] { reload(); });
        connect(m_files, &QTableWidget::itemSelectionChanged, this, [this] { updateButtons(); });
        connect(m_download, &QPushButton::clicked, this, [this] { download(); });
        connect(m_remove, &QPushButton::clicked, this, [this] { removeFile(); });
        connect(m_csv, &QPushButton::clicked, this, [this] { capture(QStringLiteral("SAVECSV")); });
        connect(m_raw, &QPushButton::clicked, this, [this] { capture(QStringLiteral("SAVERAW")); });
        m_timeout.setSingleShot(true);
        connect(&m_timeout, &QTimer::timeout, this, [this] { finish(label("Geen antwoord van de meter.")); });
        updateButtons();
    }

    void setActive(bool active, bool canCapture)
    {
        m_canCapture = canCapture;
        if (m_active != active) {
            m_active = active;
            if (active) {
                reload();
            } else {
                finish(QString());
                m_files->setRowCount(0);
            }
        }
        updateButtons();
    }

    void onReply(int tag, const QString &answer, const QByteArray &raw)
    {
        if (!m_active || tag != m_tag)
            return;
        if (m_operation == Download || m_operation == Preview) {
            if (!answer.isEmpty() || raw.size() != m_size) {
                finish(label("Download is onvolledig."));
                return;
            }
            if (m_operation == Preview) {
                const auto filename = m_destination;
                finish(QString());
                preview(filename, raw);
                return;
            }
            QSaveFile file(m_destination);
            const bool saved = file.open(QIODevice::WriteOnly) && file.write(raw) == raw.size() && file.commit();
            finish(saved ? label("Bestand opgeslagen.") : file.errorString());
        } else {
            readList(answer);
        }
    }

private:
    enum Operation { List, Download, Preview };
    static QString label(const char *text) { return QCoreApplication::translate("MeterFilesPanel", text); }
    QString folder() const { return m_folder->currentData().toString(); }
    QString selectedName() const
    {
        const auto *item = m_files->item(m_files->currentRow(), 0);
        return item ? item->text() : QString();
    }

    void updateButtons()
    {
        const bool ready = m_active && m_tag < 0;
        const bool selected = ready && !selectedName().isEmpty();
        m_refresh->setEnabled(ready);
        m_folder->setEnabled(ready);
        m_open->setEnabled(selected && supported(selectedName()));
        m_download->setEnabled(selected);
        m_remove->setEnabled(selected);
        const bool capture = ready && m_canCapture && folder() == QLatin1String("CAPTURES");
        m_csv->setEnabled(capture);
        m_raw->setEnabled(capture);
    }

    void reload()
    {
        m_offset = 0;
        m_files->setRowCount(0);
        m_status->setText(label("Bestanden ophalen…"));
        nextPage();
    }

    void nextPage()
    {
        send(List, QStringLiteral("MMEM:CAT? \"%1\",%2").arg(folder()).arg(m_offset));
    }

    void readList(const QString &answer)
    {
        const auto fields = MeterControls::split(answer);
        bool totalOk = false, countOk = false;
        const int total = fields.value(0).toInt(&totalOk);
        const int count = fields.value(1).toInt(&countOk);
        if (!totalOk || !countOk || total < 0 || count < 0 || count != (fields.size() - 2) / 2
            || fields.size() != 2 + count * 2 || count > total - m_offset) {
            m_files->setRowCount(0);
            finish(label("Bestandslijst niet beschikbaar."));
            return;
        }
        static const QRegularExpression name(QStringLiteral("^[^/\\\\:\";\\x00-\\x1f]+$"));
        for (int i = 0; i < count; ++i) {
            const QString filename = fields.at(2 + i * 2);
            bool sizeOk = false;
            const qint64 size = fields.at(3 + i * 2).toLongLong(&sizeOk);
            if (!sizeOk || size < 0 || filename == QLatin1String(".") || filename == QLatin1String("..")
                || !name.match(filename).hasMatch())
                continue;
            const int row = m_files->rowCount();
            m_files->insertRow(row);
            m_files->setItem(row, 0, new QTableWidgetItem(filename));
            auto *bytes = new QTableWidgetItem(QString::number(size));
            bytes->setData(Qt::UserRole, size);
            bytes->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            m_files->setItem(row, 1, bytes);
        }
        m_offset += count ? count : 1;
        if (m_offset < total) {
            nextPage();
        } else if (m_removing.isEmpty()) {
            finish(label("Bestanden op de meter: %1").arg(m_files->rowCount()));
        } else {
            const bool stillListed = !m_files->findItems(m_removing, Qt::MatchExactly).isEmpty();
            finish(stillListed ? label("Bestand staat nog op de meter.") : label("Bestand verwijderd."));
        }
    }

    static bool supported(const QString &name)
    {
        const auto lower = name.toLower();
        for (const auto *suffix : {".png", ".bmp", ".csv", ".raw", ".csv.gz", ".raw.gz", ".txt"})
            if (lower.endsWith(QLatin1String(suffix)))
                return true;
        return false;
    }

    void openLocal()
    {
        const auto path = QFileDialog::getOpenFileName(this, label("Bestand van pc openen"),
            QStandardPaths::writableLocation(QStandardPaths::DownloadLocation),
            label("Meterbestanden (*.csv *.raw *.gz *.png *.bmp *.txt)"));
        if (path.isEmpty())
            return;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly) || file.size() > savedCapture::MaxBytes) {
            m_status->setText(label("Bestand kan niet worden geopend."));
            return;
        }
        const auto data = file.read(savedCapture::MaxBytes + 1);
        if (file.error() != QFileDevice::NoError || data.size() > savedCapture::MaxBytes) {
            m_status->setText(label("Bestand kan niet worden geopend."));
            return;
        }
        preview(QFileInfo(file).fileName(), data);
    }

    void openMeterFile()
    {
        const auto filename = selectedName();
        if (!m_active || m_tag >= 0 || !supported(filename))
            return;
        m_size = m_files->item(m_files->currentRow(), 1)->data(Qt::UserRole).toLongLong();
        if (m_size > savedCapture::MaxBytes) {
            m_status->setText(label("Bestand is te groot voor downloaden via de app."));
            return;
        }
        m_destination = filename;
        m_status->setText(label("Bestand ophalen…"));
        send(Preview, QStringLiteral("MMEM:DATA? \"%1/%2\"").arg(folder(), filename));
    }

    void preview(const QString &name, const QByteArray &bytes)
    {
        QByteArray data;
        if (!savedCapture::unpack(bytes, data)) {
            m_status->setText(label("Bestand kan niet worden geopend."));
            return;
        }
        auto *dialog = new InstrumentDialog(name, QStringLiteral("meterFilePreview"), this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->resize(860, 550);
        auto *body = dialog->contentLayout();
        WaveFrame frame;
        const auto lower = name.toLower();
        const bool capture = lower.endsWith(QStringLiteral(".raw")) || lower.endsWith(QStringLiteral(".raw.gz"))
                          || lower.endsWith(QStringLiteral(".csv")) || lower.endsWith(QStringLiteral(".csv.gz"));
        if (capture && savedCapture::waveform(data, frame)) {
            auto *view = new WaveView(dialog);
            view->setObjectName(QStringLiteral("savedWaveformView"));
            view->setRecord(frame);
            body->addWidget(view, 1);
            auto *zoomIn = new QPushButton(label("Inzoomen"), dialog);
            auto *zoomOut = new QPushButton(label("Uitzoomen"), dialog);
            connect(zoomIn, &QPushButton::clicked, dialog, [view] { view->zoomStep(-1); });
            connect(zoomOut, &QPushButton::clicked, dialog, [view] { view->zoomStep(1); });
            auto *actions = new QHBoxLayout;
            actions->addWidget(zoomIn);
            actions->addWidget(zoomOut);
            if (m_useAsMask) {
                auto *useMask = new QPushButton(label("Als masker gebruiken"), dialog);
                useMask->setObjectName(QStringLiteral("useAsMaskButton"));
                const WaveFrame reference = frame;
                connect(useMask, &QPushButton::clicked, dialog, [this, dialog, reference] {
                    if (m_useAsMask)
                        m_useAsMask(reference);
                    dialog->close();
                });
                actions->addWidget(useMask);
            }
            actions->addStretch();
            body->addLayout(actions);
        } else if (lower.endsWith(QStringLiteral(".png")) || lower.endsWith(QStringLiteral(".bmp"))) {
            QBuffer source(&data);
            source.open(QIODevice::ReadOnly);
            QImageReader reader(&source);
            const QSize size = reader.size();
            if (size.isValid() && size.width() <= 4096 && size.height() <= 4096) {
                const auto image = reader.read();
                if (!image.isNull()) {
                    auto *screen = new QLabel(dialog);
                    screen->setAlignment(Qt::AlignCenter);
                    screen->setPixmap(QPixmap::fromImage(image).scaled(780, 470, Qt::KeepAspectRatio, Qt::FastTransformation));
                    body->addWidget(screen, 1);
                }
            }
        } else if (!lower.endsWith(QStringLiteral(".raw")) && !lower.endsWith(QStringLiteral(".raw.gz"))) {
            auto *text = new QPlainTextEdit(dialog);
            text->setReadOnly(true);
            constexpr int previewBytes = 512 * 1024;
            if (data.size() > previewBytes)
                body->addWidget(new QLabel(label("Voorvertoning van de eerste 512 KiB."), dialog));
            text->setPlainText(QString::fromUtf8(data.left(previewBytes)));
            body->addWidget(text, 1);
        }
        if (!body->count()) {
            delete dialog;
            m_status->setText(label("Bestand kan niet worden geopend."));
            return;
        }
        dialog->show();
    }

    void download()
    {
        const auto filename = selectedName();
        if (!m_active || m_tag >= 0 || filename.isEmpty())
            return;
        const qint64 size = m_files->item(m_files->currentRow(), 1)->data(Qt::UserRole).toLongLong();
        if (size > 128 * 1024 * 1024) {
            m_status->setText(label("Bestand is te groot voor downloaden via de app."));
            return;
        }
        const auto path = QFileDialog::getSaveFileName(this, label("Bestand opslaan"),
            QStandardPaths::writableLocation(QStandardPaths::DownloadLocation) + QLatin1Char('/') + filename);
        if (path.isEmpty() || !m_active || m_tag >= 0 || selectedName() != filename)
            return;
        m_size = size;
        m_destination = path;
        m_status->setText(label("Downloaden…"));
        send(Download, QStringLiteral("MMEM:DATA? \"%1/%2\"").arg(folder(), filename));
    }

    void removeFile()
    {
        const auto filename = selectedName();
        if (!m_active || m_tag >= 0 || filename.isEmpty())
            return;
        const QString location = folder();
        if (QMessageBox::question(this, label("Bestand verwijderen"),
                label("%1 definitief van de meter verwijderen?").arg(filename),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes
            || !m_active || m_tag >= 0 || folder() != location || selectedName() != filename)
            return;
        m_removing = filename;
        m_write(QStringLiteral("MMEM:DEL \"%1/%2\"").arg(location, filename));
        reload();
    }

    void capture(const QString &action)
    {
        if (!m_active || !m_canCapture || m_tag >= 0)
            return;
        m_write(QStringLiteral("ANAL:ACT ") + action);
        m_status->setText(label("Opslagopdracht verstuurd. Vernieuw de lijst zodra de meter klaar is."));
    }

    void send(Operation operation, const QString &command)
    {
        m_operation = operation;
        m_tag = m_nextTag;
        m_nextTag = m_nextTag == 19 ? 8 : m_nextTag + 1;
        // The serial client already monitors progress on binary reads.
        if (operation == List)
            m_timeout.start(5000);
        updateButtons();
        m_request(m_tag, command, operation != List);
    }

    void finish(const QString &message)
    {
        m_timeout.stop();
        m_removing.clear();
        m_tag = -1;
        m_status->setText(message);
        updateButtons();
    }

    Request m_request;
    UseAsMask m_useAsMask;
    MeterControls::Write m_write;
    QComboBox *m_folder;
    QPushButton *m_refresh, *m_open, *m_download, *m_remove, *m_csv, *m_raw;
    QTableWidget *m_files;
    QLabel *m_status;
    QTimer m_timeout;
    QString m_destination, m_removing;
    qint64 m_size = 0;
    int m_offset = 0, m_tag = -1, m_nextTag = 8;
    Operation m_operation = List;
    bool m_active = false, m_canCapture = false;
};
