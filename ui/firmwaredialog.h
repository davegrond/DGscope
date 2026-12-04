#pragma once

#include "core/savedcapture.h"
#include "core/firmwarerelease.h"
#include "core/firmwaredrive.h"
#include "instrumentchrome.h"
#include "metercontrols.h"

#include <QCheckBox>
#include <QDir>
#include <QPointer>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QProgressBar>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QVBoxLayout>

class FirmwareDialog : public InstrumentDialog {
public:
    using Send = std::function<void(const QString &, const QByteArray &)>;
    using Query = std::function<void(const QString &)>;
    static constexpr int ReplyTag = 7;

    FirmwareDialog(Send send, Query query, std::function<void(bool)> pause, QWidget *parent)
        : InstrumentDialog(label("Firmwareonderhoud"), QStringLiteral("firmwareMaintenance"), parent),
          m_send(std::move(send)), m_query(std::move(query)), m_pause(std::move(pause))
    {
        setMinimumWidth(660);
        auto *body = contentLayout();
        m_meter = new QLabel(this);
        m_message = new QLabel(this);
        m_downloaded = new QLabel(label("Gedownloade versie · —"), this);
        m_meter->setObjectName(QStringLiteral("currentMeterFirmwareVersion"));
        m_downloaded->setObjectName(QStringLiteral("downloadedFirmwareVersion"));
        for (auto *text : {m_meter, m_message, m_downloaded}) {
            text->setTextFormat(Qt::PlainText);
            text->setWordWrap(true);
            text->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
        }
        auto *versions = new QHBoxLayout;
        auto *versionLabels = new QVBoxLayout;
        versionLabels->addWidget(m_meter);
        versionLabels->addWidget(m_downloaded);
        versions->addLayout(versionLabels, 1);
        m_fetch = new QPushButton(label("Nieuwste ZT703S-release ophalen"), this);
        m_fetch->setObjectName(QStringLiteral("fetchZt703sRelease"));
        versions->addWidget(m_fetch, 0, Qt::AlignTop);
        body->addLayout(versions);
        auto *files = new QGridLayout;
        m_chooseRecovery = new QPushButton(label("Recovery (.ZTK) kiezen"), this);
        m_choose = new QPushButton(label("Firmwarebestand kiezen"), this);
        m_recoveryInfo = new QLabel(this);
        m_firmwareInfo = new QLabel(this);
        m_copy = new QPushButton(label("Apparaat bijwerken"), this);
        m_copy->setObjectName(QStringLiteral("guidedFirmwareUpdate"));
        m_resumeF2 = new QPushButton(label("Verder vanaf F2"), this);
        m_stopGuide = new QPushButton(label("Begeleiding stoppen"), this);
        m_stopGuide->setObjectName(QStringLiteral("stopGuidedFirmwareUpdate"));
        for (auto *text : {m_recoveryInfo, m_firmwareInfo}) {
            text->setTextFormat(Qt::PlainText);
            text->setWordWrap(true);
        }
        files->addWidget(m_chooseRecovery, 0, 0);
        files->addWidget(m_recoveryInfo, 0, 1);
        files->addWidget(m_choose, 1, 0);
        files->addWidget(m_firmwareInfo, 1, 1);
        files->setColumnStretch(1, 1);
        body->addLayout(files);
        auto *guideActions = new QHBoxLayout;
        guideActions->addWidget(m_copy);
        guideActions->addWidget(m_resumeF2);
        guideActions->addWidget(m_stopGuide);
        guideActions->addStretch();
        body->addLayout(guideActions);
        m_instructions = new QLabel(this);
        m_instructions->setObjectName(QStringLiteral("firmwareInstructions"));
        m_instructions->setTextFormat(Qt::PlainText);
        m_instructions->setWordWrap(true);
        m_instructions->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
        body->addWidget(m_instructions);
        m_comOptions = new QCheckBox(label("Alternatief · update via COM"), this);
        body->addWidget(m_comOptions);
        m_recoveryInstalled = new QCheckBox(label("Recovery van deze release is op de meter geïnstalleerd"), this);
        m_recoveryInstalled->setObjectName(QStringLiteral("matchingRecoveryInstalled"));
        body->addWidget(m_recoveryInstalled);
        body->addWidget(m_message);
        m_progress = new QProgressBar(this);
        m_progress->setRange(0, 100);
        body->addWidget(m_progress);
        auto *row = new QHBoxLayout;
        m_upload = new QPushButton(label("Controleren en uploaden"), this);
        m_install = new QPushButton(label("Installeren"), this);
        m_close = closeButton();
        for (auto *button : {m_upload, m_install})
            row->addWidget(button);
        row->addStretch();
        body->addLayout(row);
        connect(m_fetch, &QPushButton::clicked, this, [this] { fetchLatest(); });
        connect(m_copy, &QPushButton::clicked, this, [this] { openUpdateWizard(); });
        connect(m_resumeF2, &QPushButton::clicked, this, [this] { startRecoveryCopy(); });
        connect(m_stopGuide, &QPushButton::clicked, this, [this] {
            finishGuidedUpdate(label("Begeleiding gestopt. Bestanden die al zijn gekopieerd blijven op de meter."));
        });
        connect(m_comOptions, &QCheckBox::toggled, this, [this] { updateButtons(); });
        m_driveTimer.setInterval(800);
        connect(&m_driveTimer, &QTimer::timeout, this, [this] { checkGuidedDrives(); });
        connect(m_choose, &QPushButton::clicked, this, [this] { choose(); });
        connect(m_chooseRecovery, &QPushButton::clicked, this, [this] { chooseRecovery(); });
        connect(m_recoveryInstalled, &QCheckBox::toggled, this, [this](bool on) {
            if (!on)
                m_staged = false;
            updateButtons();
        });
        connect(m_upload, &QPushButton::clicked, this, [this] { startUpload(); });
        connect(m_install, &QPushButton::clicked, this, [this] { install(); });
        m_timer.setSingleShot(true);
        connect(&m_timer, &QTimer::timeout, this, [this] {
            finish(restarting() ? label("Installatie niet bevestigd. Controleer het scherm van de meter.")
                                : label("Geen antwoord van de meter."));
        });
        setupWizard();
        setMeter(false, {}, {});
        showPair();
    }

    bool busy() const { return m_phase != Idle || m_fetching || m_guide != Guide::Inactive; }
    bool restarting() const { return m_phase == Install || m_phase == Restart || m_phase == Verify; }

    bool waitingForFirmwareVersion() const { return m_wizardStep == WizardStep::Verify; }
    void openUpdateWizard();
    void onMeterIdentity(const QString &id, const QString &version);
    void setWizardReconnect(std::function<void(const QString &)> reconnect) { m_wizardReconnect = std::move(reconnect); }

    void setMeter(bool ready, const QString &model, const QString &version)
    {
        m_ready = ready;
        m_model = model;
        if (!model.isEmpty() && !version.isEmpty()) {
            m_lastMeterModel = model;
            m_lastMeterVersion = version;
        }
        m_meter->setText(!model.isEmpty() && !version.isEmpty()
            ? label("Versie op meter · %1 · OpenOSC %2").arg(model, version)
            : m_lastMeterVersion.isEmpty() ? label("Versie op meter · —")
            : label("Laatst uitgelezen · %1 · OpenOSC %2 (offline)").arg(m_lastMeterModel, m_lastMeterVersion));
        updateButtons();
    }

    void onDisconnect()
    {
        m_ready = false;
        m_staged = false;
        m_onlineSerial.clear();
        m_identifiedVersion.clear();
        if (m_wizardStep != WizardStep::Inactive)
            m_wizardSawDisconnect = true;
        if (restarting()) {
            m_phase = Restart;
            m_timer.start(150000);
            setStatus(label("Wachten tot de meter opnieuw is verbonden…"));
        } else if (m_phase != Idle) {
            finish(label("Verbinding verbroken tijdens de upload."));
        }
        updateButtons();
    }

    void onConnect()
    {
        if (m_phase == Restart)
            ask(Verify, QStringLiteral("*IDN?"), 15000);
    }

    void onReply(const QString &answer)
    {
        switch (m_phase) {
        case Probe: {
            const auto part = answer.simplified().remove(QLatin1Char(' '));
            if (part != QLatin1String("1,1")) {
                finish(part == QLatin1String("1,0")
                    ? label("De Recovery op de meter ondersteunt automatisch installeren nog niet.")
                    : label("Firmwareonderhoud is niet beschikbaar via deze verbinding."));
                return;
            }
            ask(Identity, QStringLiteral("*IDN?"));
            break;
        }
        case Identity:
            m_serial = serial(answer);
            if (m_serial.isEmpty()) {
                finish(label("De meter kon niet worden geïdentificeerd."));
                return;
            }
            m_send(QStringLiteral("*CLS"), {});
            uploadBlock();
            break;
        case Chunk:
            if (!accepted(answer)) {
                finish(label("De meter weigerde de upload: %1").arg(answer));
                return;
            }
            m_offset += m_chunk;
            m_progress->setValue(int(100 * m_offset / m_data.size()));
            uploadBlock();
            break;
        case Receipt: {
            const auto expected = QStringLiteral("%1,%2").arg(m_data.size()).arg(savedCapture::checksum(m_data));
            if (answer.trimmed() != expected) {
                finish(label("De meter kon het firmwarebestand niet verifiëren."));
                return;
            }
            m_staged = true;
            finish(label("Upload gecontroleerd. Kies Installeren om de meter te herstarten."));
            break;
        }
        case Install:
            if (!accepted(answer)) {
                finish(label("De meter weigerde de installatie: %1").arg(answer));
                return;
            }
            setStatus(label("Installatie gestart. Wachten op de herstart van de meter…"));
            m_timer.start(150000);
            break;
        case Verify: {
            const auto fields = answer.split(QLatin1Char(','));
            const bool installed = serial(answer) == m_serial && fields.value(3).trimmed() == m_version;
            finish(installed ? label("Firmware %1 is geïnstalleerd en bevestigd.").arg(m_version)
                             : label("Installatie niet bevestigd. Controleer het scherm van de meter."));
            break;
        }
        case Idle:
        case Restart:
            break;
        }
    }

    void reject() override
    {
        if (!busy())
            QDialog::reject();
    }

private:
    enum Phase { Idle, Probe, Identity, Chunk, Receipt, Install, Restart, Verify };
    enum class Guide { Inactive, WaitF1, AfterF1, WaitF2 };
    enum class WizardStep { Inactive, Download, Factory, Recovery, Verify, Complete };
    static QString label(const char *text) { return QCoreApplication::translate("FirmwareDialog", text); }

    static bool accepted(const QString &answer)
    {
        return answer.trimmed().startsWith(QStringLiteral("0,"));
    }

    static QString serial(const QString &answer)
    {
        const auto fields = answer.split(QLatin1Char(','));
        return fields.size() == 4 && fields.first() == QLatin1String("OpenOSC") ? fields.at(2).trimmed() : QString();
    }

    bool matchingPair() const
    {
        return !m_version.isEmpty() && m_version == m_recoveryVersion && m_imageModel == m_recoveryModel
            && (m_model.isEmpty() || m_imageModel == m_model);
    }

    void resetPair()
    {
        m_verifiedRecovery.clear();
        m_staged = false;
        m_recoveryInstalled->setChecked(false);
        m_progress->setValue(0);
    }

    void showPair()
    {
        m_recoveryInfo->setText(m_recoveryName.isEmpty() ? label("Selecteer het officiële Recovery-bestand.") : m_recoveryName);
        m_firmwareInfo->setText(m_version.isEmpty() ? label("Selecteer het firmwarebestand (.OSC).")
                                                   : QStringLiteral("%1 · %2 · %3").arg(m_filename, m_imageModel, m_version));
        finish(!m_version.isEmpty() && !m_recoveryVersion.isEmpty() && !matchingPair()
            ? label("Recovery en firmware moeten voor hetzelfde model en dezelfde release zijn.") : QString());
    }

    using HttpResult = std::function<void(const QByteArray &, const QString &)>;
    void requestDownload(const QUrl &url, int limit, HttpResult result);
    void fetchLatest();
    void acceptDownload(const firmwareRelease::Release &release, const QByteArray &recovery,
                        const QByteArray &firmware, const QString &base);
    void finishFetch(const QString &message);
    void setupWizard();
    void refreshWizard();
    void advanceWizard();
    void endWizard();
    void setStatus(const QString &text);
    void startGuidedUpdate();
    void startRecoveryCopy();
    void checkGuidedDrives();
    void finishGuidedUpdate(const QString &message);

    void chooseRecovery()
    {
        const auto path = QFileDialog::getOpenFileName(this, label("Recovery (.ZTK) kiezen"), {},
            label("OpenOSC Recovery (*.ztk)"));
        if (path.isEmpty())
            return;
        const QFileInfo file(path);
        static const QRegularExpression officialName(
            QStringLiteral("^OpenOSC-Recovery-(ZT703S|ZT706S)-v([0-9][A-Za-z0-9._+-]*)\\.ZTK$"),
            QRegularExpression::CaseInsensitiveOption);
        const auto match = officialName.match(file.fileName());
        resetPair();
        m_recoveryName.clear();
        m_recoveryModel.clear();
        m_recoveryVersion.clear();
        if (match.hasMatch() && file.isFile() && file.isReadable() && file.size() > 0) {
            m_recoveryName = file.fileName();
            m_recoveryModel = match.captured(1).toUpper();
            m_recoveryVersion = match.captured(2);
        }
        showPair();
        if (m_recoveryVersion.isEmpty())
            finish(label("Kies het officiële .ZTK-bestand met model en versienummer in de bestandsnaam."));
    }

    void choose()
    {
        const auto path = QFileDialog::getOpenFileName(this, label("Firmwarebestand kiezen"), {},
            label("OpenOSC-firmware (*.osc *.bin)"));
        if (path.isEmpty())
            return;
        QFile file(path);
        const auto name = QFileInfo(file).fileName();
        static const QRegularExpression supportedName(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9._-]{0,42}\\.(?:osc|bin)$"),
                                                       QRegularExpression::CaseInsensitiveOption);
        resetPair();
        m_data.clear();
        m_version.clear();
        m_imageModel.clear();
        if (!supportedName.match(name).hasMatch() || !file.open(QIODevice::ReadOnly)
            || file.size() > 8 * 1024 * 1024) {
            showPair();
            finish(label("Dit firmwarebestand kan niet worden geopend."));
            return;
        }
        m_filename = name;
        m_data = file.readAll();
        for (const auto *candidate : {"ZT703S", "ZT706S"}) {
            m_version = savedCapture::firmwareVersion(m_data, QLatin1String(candidate));
            if (!m_version.isEmpty()) {
                m_imageModel = QLatin1String(candidate);
                break;
            }
        }
        if (m_version.isEmpty()) {
            m_data.clear();
            showPair();
            finish(label("Ongeldig firmwarebestand of verkeerd metermodel."));
            return;
        }
        showPair();
    }

    void startUpload()
    {
        if (!m_ready || busy() || !matchingPair() || !m_recoveryInstalled->isChecked())
            return;
        m_staged = false;
        m_offset = 0;
        m_progress->setValue(0);
        setStatus(label("USB, Recovery en meter controleren…"));
        m_pause(true);
        ask(Probe, QStringLiteral("SYST:REC:INST?"));
    }

    void uploadBlock()
    {
        if (m_offset == m_data.size()) {
            setStatus(label("De meter controleert het firmwarebestand…"));
            ask(Receipt, QStringLiteral("MMEM:UPL:END?"), 35000);
            return;
        }
        const auto block = m_data.mid(m_offset, 512);
        m_chunk = block.size();
        setStatus(label("Firmware uploaden…"));
        m_send(QStringLiteral("MMEM:UPL:DATA \"%1\",%2,").arg(m_filename).arg(m_offset), block);
        ask(Chunk, QStringLiteral("SYST:ERR?"));
    }

    void install()
    {
        if (!m_ready || !m_staged || busy())
            return;
        if (QMessageBox::question(this, label("Firmware installeren"),
                label("OpenOSC %1 op de meter installeren? Laat de USB-kabel aangesloten tijdens de herstart.").arg(m_version),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes
            || !m_ready || !m_staged)
            return;
        m_staged = false;
        setStatus(label("Installatie starten…"));
        m_pause(true);
        m_send(QStringLiteral("SYST:REC:INST \"%1\"").arg(m_filename), {});
        ask(Install, QStringLiteral("SYST:ERR?"), 35000);
    }

    void ask(Phase phase, const QString &command, int timeout = 12000)
    {
        m_phase = phase;
        updateButtons();
        m_timer.start(timeout);
        m_query(command);
    }

    void finish(const QString &message)
    {
        const bool wasBusy = m_phase != Idle;
        m_phase = Idle;
        m_timer.stop();
        setStatus(message);
        updateButtons();
        if (wasBusy)
            m_pause(false);
    }

    void updateButtons()
    {
        const bool idle = !busy();
        const bool ready = idle && m_ready && matchingPair() && m_recoveryInstalled->isChecked();
        m_choose->setEnabled(idle);
        m_chooseRecovery->setEnabled(idle);
        m_fetch->setEnabled(idle && (m_model.isEmpty() || m_model == QLatin1String("ZT703S")));
        const bool guided = m_guide != Guide::Inactive;
#ifdef Q_OS_WIN
        m_copy->setEnabled(idle && (m_model.isEmpty() || m_model == QLatin1String("ZT703S")));
#else
        m_copy->setEnabled(false);
        m_copy->setToolTip(label("Automatische herkenning van de F1- en F2-schijf is beschikbaar op Windows."));
#endif
        m_resumeF2->setEnabled(m_copy->isEnabled() && matchingPair() && !m_verifiedRecovery.isEmpty());
        m_stopGuide->setVisible(guided);
        m_comOptions->setEnabled(idle);
        const bool useCom = m_comOptions->isChecked() && !guided;
        m_recoveryInstalled->setVisible(useCom);
        m_upload->setVisible(useCom);
        m_install->setVisible(useCom);
        m_recoveryInstalled->setEnabled(idle && matchingPair());
        m_upload->setEnabled(ready && !m_staged);
        m_install->setEnabled(ready && m_staged);
        m_instructions->setText(label(
            "1. Haal de ZT703S-release op en kies Apparaat bijwerken. Start de meter met F1 ingedrukt. De app kopieert de .ZTK zodra de F1-schijf verschijnt. De meter installeert Recovery daarna automatisch.\n\n"
            "2. Wacht tot Recovery klaar is. Als het Recovery-menu niet vanzelf verschijnt, start je de meter met F2 ingedrukt. De app kopieert de .OSC zodra de Recovery-schijf verschijnt.\n\n"
            "3. Werp de schijf veilig uit. Kies op de meter UPDATE FIRMWARE en bevestig de .OSC met F3."));
        m_close->setEnabled(!busy());
        layout()->activate();
        const int requiredHeight = layout()->totalHeightForWidth(width());
        if (height() < requiredHeight)
            resize(width(), requiredHeight);
        refreshWizard();
    }

    Send m_send;
    Query m_query;
    std::function<void(bool)> m_pause;
    QLabel *m_meter, *m_message, *m_recoveryInfo, *m_firmwareInfo, *m_downloaded, *m_instructions;
    QCheckBox *m_recoveryInstalled, *m_comOptions;
    QPushButton *m_choose, *m_chooseRecovery, *m_upload, *m_install, *m_close, *m_fetch, *m_copy, *m_resumeF2, *m_stopGuide;
    QProgressBar *m_progress;
    QTimer m_timer, m_driveTimer;
    QDialog *m_wizard = nullptr;
    QLabel *m_wizardStepTitle = nullptr, *m_wizardText = nullptr, *m_wizardVersions = nullptr, *m_wizardStatus = nullptr;
    QPushButton *m_wizardNext = nullptr, *m_wizardCancel = nullptr, *m_wizardConnect = nullptr;
    QComboBox *m_wizardPorts = nullptr;
    QProgressBar *m_wizardProgress = nullptr;
    QPointer<QNetworkReply> m_activeDownload;
    std::function<void(const QString &)> m_wizardReconnect;
    QString m_onlineSerial, m_identifiedVersion, m_wizardSerial;
    WizardStep m_wizardStep = WizardStep::Inactive;
    bool m_wizardSawDisconnect = false, m_wizardDownloaded = false, m_wizardOscReady = false;
    std::function<QList<firmwareDrive::Volume>()> m_scanDrives = firmwareDrive::mountedVolumes;
    QSet<QString> m_existingRecovery;
    QString m_factoryDrive;
    Guide m_guide = Guide::Inactive;
    QNetworkAccessManager m_network;
    QByteArray m_data, m_verifiedRecovery;
    QString m_lastMeterModel, m_lastMeterVersion;
    QString m_model, m_serial, m_filename, m_version, m_imageModel;
    QString m_recoveryName, m_recoveryModel, m_recoveryVersion;
    qsizetype m_offset = 0, m_chunk = 0;
    Phase m_phase = Idle;
    bool m_ready = false, m_staged = false, m_fetching = false;
};
