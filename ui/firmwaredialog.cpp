#include "firmwaredialog.h"

#include <QSerialPortInfo>
#include <algorithm>
#include <memory>

namespace {

bool saveVerified(const QString &path, const firmwareRelease::Asset &asset, const QByteArray &data)
{
    if (QFileInfo::exists(path)) {
        QFile existing(path);
        return existing.open(QIODevice::ReadOnly) && existing.size() == asset.size && asset.matches(existing.readAll());
    }
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.commit();
}


}

void FirmwareDialog::requestDownload(const QUrl &url, int limit, HttpResult result)
{
    QNetworkRequest request(url);
    request.setRawHeader("User-Agent", "zoyi_gui/OpenOSC-updater");
    request.setRawHeader("Accept", url.host() == QLatin1String("api.github.com")
        ? "application/vnd.github+json" : "application/octet-stream");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::UserVerifiedRedirectPolicy);
    request.setTransferTimeout(30000);
    auto *reply = m_network.get(request);
    m_activeDownload = reply;
    const auto body = std::make_shared<QByteArray>();
    const auto append = [reply, body, limit] {
        if (reply->bytesAvailable() > limit - body->size()) {
            reply->setProperty("downloadTooLarge", true);
            reply->abort();
        } else {
            body->append(reply->readAll());
        }
    };
    connect(reply, &QNetworkReply::readyRead, this, append);
    connect(reply, &QNetworkReply::redirected, this, [reply](const QUrl &target) {
        if (firmwareRelease::allowedHost(reply->url().resolved(target)))
            emit reply->redirectAllowed();
        else
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, body, append, result] {
        if (reply->isOpen() && !reply->property("downloadTooLarge").toBool())
            append();
        const auto code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        QString error;
        if (reply->property("downloadTooLarge").toBool())
            error = label("De download is groter dan verwacht.");
        else if (reply->error() != QNetworkReply::NoError || code != 200)
            error = label("Download mislukt · %1").arg(reply->errorString());
        if (m_activeDownload == reply)
            m_activeDownload.clear();
        reply->deleteLater();
        result(*body, error);
    });
}

void FirmwareDialog::fetchLatest()
{
    if (busy() || (!m_model.isEmpty() && m_model != QLatin1String("ZT703S")))
        return;
    m_fetching = true;
    m_progress->setValue(0);
    updateButtons();
    setStatus(label("OpenOSC-releases controleren…"));
    const QUrl endpoint(QStringLiteral("https://api.github.com/repos/bve/OpenOSC/releases?per_page=20"));
    requestDownload(endpoint, 4 * 1024 * 1024, [this](const QByteArray &list, const QString &error) {
        if (!error.isEmpty()) {
            finishFetch(error);
            return;
        }
        const auto release = firmwareRelease::latestPair(list, QStringLiteral("ZT703S"));
        if (release.version.isEmpty()) {
            finishFetch(label("Geen complete ZT703S-release met SHA-256 gevonden."));
            return;
        }
        setStatus(label("Recovery %1 downloaden…").arg(release.version));
        requestDownload(release.recovery.url, release.recovery.size, [this, release](const QByteArray &recovery, const QString &why) {
            if (!why.isEmpty() || !release.recovery.matches(recovery)) {
                finishFetch(why.isEmpty() ? label("SHA-256-controle van Recovery mislukt.") : why);
                return;
            }
            m_progress->setValue(35);
            setStatus(label("Firmware %1 downloaden…").arg(release.version));
            requestDownload(release.firmware.url, release.firmware.size,
                [this, release, recovery](const QByteArray &firmware, const QString &failure) {
                    if (!failure.isEmpty() || !release.firmware.matches(firmware)
                        || savedCapture::firmwareVersion(firmware, QStringLiteral("ZT703S")) != release.version) {
                        finishFetch(failure.isEmpty() ? label("Controle van de firmware mislukt.") : failure);
                        return;
                    }
                    acceptDownload(release, recovery, firmware,
                            QStandardPaths::writableLocation(QStandardPaths::DownloadLocation));
                });
        });
    });
}

void FirmwareDialog::acceptDownload(const firmwareRelease::Release &release, const QByteArray &recovery,
                                    const QByteArray &firmware, const QString &base)
{
    const QDir folder(QDir(base).filePath(QStringLiteral("OpenOSC/ZT703S/%1").arg(release.version)));
    if (base.isEmpty() || !QDir().mkpath(folder.absolutePath())
        || !saveVerified(folder.filePath(release.recovery.name), release.recovery, recovery)
        || !saveVerified(folder.filePath(release.firmware.name), release.firmware, firmware)) {
        finishFetch(label("Opslaan mislukt. Controleer de downloadmap op eerder opgeslagen bestanden."));
        return;
    }
    resetPair();
    m_recoveryName = release.recovery.name;
    m_recoveryVersion = release.version;
    m_recoveryModel = QStringLiteral("ZT703S");
    m_verifiedRecovery = recovery;
    m_filename = release.firmware.name;
    m_version = release.version;
    m_imageModel = m_recoveryModel;
    m_data = firmware;
    m_downloaded->setText(release.prerelease ? label("Gedownloade versie · %1 (pre-release)").arg(release.version)
                                              : label("Gedownloade versie · %1").arg(release.version));
    m_downloaded->setToolTip(QDir::toNativeSeparators(folder.absolutePath()));
    m_progress->setValue(100);
    if (m_wizardStep == WizardStep::Download)
        m_wizardDownloaded = true;
    showPair();
    finishFetch(label("Beide bestanden zijn gecontroleerd en opgeslagen in %1.").arg(QDir::toNativeSeparators(folder.absolutePath())));
}

void FirmwareDialog::finishFetch(const QString &message)
{
    m_fetching = false;
    setStatus(message);
    updateButtons();
}


void FirmwareDialog::startGuidedUpdate()
{
    if (!matchingPair() || m_verifiedRecovery.isEmpty())
        return;

    m_recoveryInstalled->setChecked(false);
    m_existingRecovery.clear();
    m_factoryDrive.clear();
    m_guide = Guide::WaitF1;
    setStatus(label("Wachten op F1. Zet de meter uit en start met F1 ingedrukt. Sluit de USB-kabel aan."));
    m_progress->setValue(0);
    updateButtons();
    m_driveTimer.start();
    checkGuidedDrives();
}

void FirmwareDialog::startRecoveryCopy()
{
    if (busy() || !matchingPair() || m_verifiedRecovery.isEmpty())
        return;
    m_wizardSerial = m_onlineSerial;
    m_wizardSawDisconnect = m_model.isEmpty();
    m_wizardOscReady = false;
    m_wizardStep = WizardStep::Recovery;
    m_existingRecovery.clear();
    m_factoryDrive.clear();
    m_guide = Guide::WaitF2;
    setStatus(label("Wachten op F2. Wacht tot Recovery klaar is. Start zo nodig met F2 ingedrukt en verbind de USB-kabel."));
    m_progress->setValue(50);
    updateButtons();
    m_wizard->show();
    m_driveTimer.start();
    checkGuidedDrives();
    refreshWizard();
}

void FirmwareDialog::checkGuidedDrives()
{
    if (m_guide != Guide::WaitF1 && m_guide != Guide::WaitF2)
        return;

    using firmwareDrive::Mode;
    const auto drives = m_scanDrives();
    QList<firmwareDrive::Volume> candidates;
    if (m_guide == Guide::WaitF1) {
        m_existingRecovery.clear();
        for (const auto &drive : drives) {
            if (drive.mode == Mode::Factory)
                candidates.append(drive);
            else
                m_existingRecovery.insert(drive.identity);
        }
        if (candidates.isEmpty()) {
            setStatus(label("Wachten op F1. Zet de meter uit en start met F1 ingedrukt. Sluit de USB-kabel aan."));
            return;
        }
    } else {
        QSet<QString> mountedRecovery;
        for (const auto &drive : drives) {
            if (drive.mode == Mode::Factory && drive.identity == m_factoryDrive)
                return;
            if (drive.mode == Mode::Recovery) {
                mountedRecovery.insert(drive.identity);
                if (!m_existingRecovery.contains(drive.identity))
                    candidates.append(drive);
            }
        }
        m_existingRecovery.intersect(mountedRecovery);
        if (candidates.isEmpty()) {
            setStatus(label("Wachten op F2. Wacht tot Recovery klaar is. Start zo nodig met F2 ingedrukt en verbind de USB-kabel."));
            return;
        }
    }

    if (candidates.size() != 1) {
        setStatus(label("Meerdere geschikte USB-schijven gevonden. Laat alleen de te updaten ZT703S aangesloten."));
        return;
    }

    const auto drive = candidates.first();
    const auto checked = m_scanDrives();
    const auto stillMounted = std::any_of(checked.cbegin(), checked.cend(), [&drive](const auto &item) {
        return item.identity == drive.identity && item.root == drive.root && item.mode == drive.mode && item.folder == drive.folder;
    });
    if (!stillMounted)
        return;

    const bool factory = drive.mode == Mode::Factory;
    // The documented stock-bootloader filename also works on older ZT703S units.
    const auto name = factory ? QStringLiteral("ZOYI-703S-FW-V143.ZTK") : m_filename;
    const auto result = firmwareDrive::copy(drive, name, factory ? m_verifiedRecovery : m_data);
    if (result == firmwareDrive::CopyResult::Conflict) {
        finishGuidedUpdate(label("Er staat al een ander updatebestand in %1. Controleer de schijf voordat je opnieuw begint.")
            .arg(QDir::toNativeSeparators(drive.folder)));
    } else if (result == firmwareDrive::CopyResult::Failed) {
        finishGuidedUpdate(label("Kopiëren naar %1 mislukt. Controleer de verbinding en begin de begeleiding opnieuw.")
            .arg(QDir::toNativeSeparators(drive.folder)));
    } else if (factory) {
        m_factoryDrive = drive.identity;
        m_guide = Guide::AfterF1;
        m_driveTimer.stop();
        m_progress->setValue(50);
        setStatus(label(".ZTK klaargezet op %1. Wacht tot de meter klaar is met de automatische Recovery-installatie en klik dan op Volgende.")
            .arg(QDir::toNativeSeparators(drive.root)));
    } else {
        m_progress->setValue(100);
        m_wizardOscReady = true;
        finishGuidedUpdate(label(".OSC gekopieerd naar %1. Klik op Volgende voor de installatie op de meter.")
            .arg(QDir::toNativeSeparators(drive.root)));
    }
    refreshWizard();
}

void FirmwareDialog::finishGuidedUpdate(const QString &message)
{
    m_driveTimer.stop();
    m_guide = Guide::Inactive;
    setStatus(message);
    updateButtons();
}

void FirmwareDialog::setupWizard()
{
    auto *wizard = new InstrumentDialog(label("Apparaat bijwerken"), QStringLiteral("deviceUpdateWizard"), this);
    m_wizard = wizard;
    m_wizard->setWindowModality(Qt::ApplicationModal);
    m_wizard->setMinimumWidth(525);
    auto *body = wizard->contentLayout();
    m_wizardStepTitle = new QLabel(m_wizard);
    m_wizardStepTitle->setObjectName(QStringLiteral("deviceUpdateStepTitle"));
    QFont heading = m_wizardStepTitle->font();
    heading.setBold(true);
    heading.setPointSizeF(heading.pointSizeF() + 2.0);
    m_wizardStepTitle->setFont(heading);
    body->addWidget(m_wizardStepTitle);
    m_wizardVersions = new QLabel(m_wizard);
    m_wizardVersions->setObjectName(QStringLiteral("deviceUpdateVersions"));
    m_wizardText = new QLabel(m_wizard);
    m_wizardText->setObjectName(QStringLiteral("deviceUpdateStepText"));
    m_wizardStatus = new QLabel(m_wizard);
    m_wizardStatus->setObjectName(QStringLiteral("deviceUpdateStatus"));
    for (auto *caption : {m_wizardVersions, m_wizardText, m_wizardStatus}) {
        caption->setTextFormat(Qt::PlainText);
        caption->setWordWrap(true);
        caption->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
        body->addWidget(caption);
    }
    m_wizardProgress = new QProgressBar(m_wizard);
    m_wizardProgress->setRange(0, 100);
    body->addWidget(m_wizardProgress);
    connect(m_progress, &QProgressBar::valueChanged, m_wizardProgress, &QProgressBar::setValue);
    auto *ports = new QHBoxLayout;
    m_wizardPorts = new QComboBox(m_wizard);
    m_wizardPorts->setAccessibleName(label("COM-poort"));
    m_wizardConnect = new QPushButton(label("Verbinden"), m_wizard);
    ports->addWidget(m_wizardPorts, 1);
    ports->addWidget(m_wizardConnect);
    body->addLayout(ports);
    auto *actions = new QHBoxLayout;
    actions->addStretch();
    m_wizardCancel = new QPushButton(label("Annuleren"), m_wizard);
    m_wizardNext = new QPushButton(label("Volgende"), m_wizard);
    m_wizardNext->setObjectName(QStringLiteral("deviceUpdateNext"));
    m_wizardNext->setProperty("mainAction", true);
    actions->addWidget(m_wizardCancel);
    actions->addWidget(m_wizardNext);
    body->addLayout(actions);
    connect(m_wizardNext, &QPushButton::clicked, this, [this] { advanceWizard(); });
    connect(m_wizardCancel, &QPushButton::clicked, m_wizard, &QDialog::reject);
    connect(m_wizard, &QDialog::finished, this, [this] { endWizard(); });
    connect(m_wizardConnect, &QPushButton::clicked, this, [this] {
        if (m_wizardReconnect && m_wizardPorts->currentIndex() >= 0)
            m_wizardReconnect(m_wizardPorts->currentText());
    });
}

void FirmwareDialog::openUpdateWizard()
{
#ifndef Q_OS_WIN
    return;
#endif
    if (m_wizardStep != WizardStep::Inactive) {
        m_wizard->raise();
        m_wizard->activateWindow();
        return;
    }
    if (busy() || (!m_model.isEmpty() && m_model != QLatin1String("ZT703S")))
        return;

    m_wizardStep = WizardStep::Download;
    m_wizardDownloaded = false;
    m_wizardOscReady = false;
    m_wizardSerial = m_onlineSerial;
    m_wizardSawDisconnect = m_model.isEmpty();
    refreshWizard();
    m_wizard->show();
    fetchLatest();
}

void FirmwareDialog::onMeterIdentity(const QString &id, const QString &version)
{
    m_onlineSerial = id;
    m_identifiedVersion = version;
    if (m_wizardStep == WizardStep::Download && m_wizardSerial.isEmpty())
        m_wizardSerial = id;
    refreshWizard();
}

void FirmwareDialog::setStatus(const QString &text)
{
    m_message->setText(text);
    if (m_wizardStatus)
        m_wizardStatus->setText(text);
}

void FirmwareDialog::refreshWizard()
{
    if (m_wizardStep == WizardStep::Inactive)
        return;

    if (m_wizardStep == WizardStep::Verify && m_wizardSawDisconnect && m_model == m_imageModel
        && m_identifiedVersion == m_version && !m_onlineSerial.isEmpty()
        && (m_wizardSerial.isEmpty() || m_onlineSerial == m_wizardSerial)) {
        m_wizardStep = WizardStep::Complete;
        m_driveTimer.stop();
        setStatus(label("De meter meldt de verwachte firmwareversie %1.").arg(m_version));
    }

    m_wizardVersions->setText(m_meter->text() + QLatin1Char('\n') + m_downloaded->text());
    bool next = false;
    QString nextLabel = label("Volgende");
    switch (m_wizardStep) {
    case WizardStep::Download:
        m_wizardStepTitle->setText(label("Stap 1 van 4 · Downloaden"));
        m_wizardText->setText(label("De app haalt de nieuwste passende .ZTK en .OSC op. Controleer hierboven de huidige en de nieuwe versie. Met Volgende geef je toestemming om de Recovery automatisch te kopiëren zodra de F1-schijf verschijnt."));
        next = !m_fetching && (!m_wizardDownloaded || matchingPair());
        if (!m_fetching && !m_wizardDownloaded)
            nextLabel = label("Download opnieuw");
        break;
    case WizardStep::Factory:
        m_wizardStepTitle->setText(label("Stap 2 van 4 · Recovery via F1"));
        m_wizardText->setText(label("Zet de meter uit. Houd F1 ingedrukt en zet de meter aan. Laat F1 los zodra USB: Disk Driver verschijnt en sluit de USB-kabel aan.\n\nDe app kopieert de .ZTK naar de map firmware. De meter begint daarna zelf met installeren. Klik op Volgende zodra het Recovery-menu verschijnt."));
        next = m_guide == Guide::AfterF1 || m_guide == Guide::Inactive;
        if (m_guide == Guide::Inactive)
            nextLabel = label("Opnieuw proberen");
        break;
    case WizardStep::Recovery:
        m_wizardStepTitle->setText(label("Stap 3 van 4 · Firmware kopiëren via F2"));
        m_wizardText->setText(label("Staat de meter in het Recovery-menu? Laat hem daar staan. Anders zet je de meter uit en start je hem met F2 ingedrukt.\n\nZodra de Recovery-schijf via USB verschijnt, kopieert de app de .OSC naar openosc/UPDATE."));
        next = m_wizardOscReady || m_guide == Guide::Inactive;
        if (!m_wizardOscReady && m_guide == Guide::Inactive)
            nextLabel = label("Opnieuw proberen");
        break;
    case WizardStep::Verify:
        m_wizardStepTitle->setText(label("Stap 4 van 4 · Installeren en controleren"));
        m_wizardText->setText(label("Werp de USB-schijf veilig uit. Kies op de meter UPDATE FIRMWARE, selecteer %1 en bevestig met F3.\n\nWacht tot de installatie gereed is en start OpenOSC op de meter. De app leest daarna de firmwareversie via COM uit.").arg(m_filename));
        if (!m_onlineSerial.isEmpty() && !m_wizardSerial.isEmpty() && m_onlineSerial != m_wizardSerial)
            setStatus(label("Er is een andere meter verbonden. Verbind de ZT703S waarmee je de update begon."));
        else if (!m_identifiedVersion.isEmpty() && m_wizardSawDisconnect && m_identifiedVersion != m_version)
            setStatus(label("De meter meldt OpenOSC %1. De verwachte versie is %2.").arg(m_identifiedVersion, m_version));
        break;
    case WizardStep::Complete:
        m_wizardStepTitle->setText(label("Stap 4 van 4 · Update voltooid"));
        m_wizardText->setText(label("De bijgewerkte firmwareversie is rechtstreeks op de meter uitgelezen."));
        nextLabel = label("Gereed");
        next = true;
        break;
    case WizardStep::Inactive:
        return;
    }
    const bool showPorts = m_wizardStep == WizardStep::Verify && m_onlineSerial.isEmpty();
    m_wizardPorts->setVisible(showPorts);
    m_wizardConnect->setVisible(showPorts);
    if (showPorts) {
        QStringList names;
        for (const auto &port : QSerialPortInfo::availablePorts())
            names.append(port.portName());
        QStringList previous;
        for (int i = 0; i < m_wizardPorts->count(); ++i)
            previous.append(m_wizardPorts->itemText(i));
        if (names != previous) {
            const auto selected = m_wizardPorts->currentText();
            m_wizardPorts->clear();
            m_wizardPorts->addItems(names);
            if (names.contains(selected))
                m_wizardPorts->setCurrentText(selected);
        }
        m_wizardConnect->setEnabled(m_wizardReconnect && m_wizardPorts->count() > 0);
    }
    const bool verifying = m_wizardStep == WizardStep::Verify;
    m_wizardProgress->setRange(0, verifying ? 0 : 100);
    if (!verifying)
        m_wizardProgress->setValue(m_progress->value());
    m_wizardNext->setVisible(!verifying);
    if (m_wizardStep == WizardStep::Download && m_wizardDownloaded && !m_fetching)
        m_wizardStatus->setText(label("Beide updatebestanden zijn gecontroleerd en staan klaar."));
    m_wizardCancel->setVisible(m_wizardStep != WizardStep::Complete);
    m_wizardNext->setText(nextLabel);
    m_wizardNext->setEnabled(next);
    m_wizard->layout()->activate();
    const int height = m_wizard->layout()->totalHeightForWidth(m_wizard->width());
    if (height > m_wizard->height())
        m_wizard->resize(m_wizard->width(), height);
}

void FirmwareDialog::advanceWizard()
{
    switch (m_wizardStep) {
    case WizardStep::Download:
        if (m_fetching)
            return;
        if (!m_wizardDownloaded) {
            fetchLatest();
            return;
        }
        m_wizardStep = WizardStep::Factory;
        startGuidedUpdate();
        break;
    case WizardStep::Factory:
        if (m_guide == Guide::Inactive) {
            startGuidedUpdate();
            return;
        }
        if (m_guide != Guide::AfterF1)
            return;
        m_wizardStep = WizardStep::Recovery;
        m_guide = Guide::WaitF2;
        setStatus(label("Wachten op F2. Wacht tot Recovery klaar is. Start zo nodig met F2 ingedrukt en verbind de USB-kabel."));
        m_driveTimer.start();
        checkGuidedDrives();
        break;
    case WizardStep::Recovery:
        if (!m_wizardOscReady) {
            if (m_guide == Guide::Inactive) {
                m_guide = Guide::WaitF2;
                m_driveTimer.start();
                checkGuidedDrives();
            }
            return;
        }
        m_wizardStep = WizardStep::Verify;
        setStatus(label("Wachten totdat de meter na de installatie weer via COM is verbonden."));
        m_driveTimer.start();
        if (m_wizardReconnect)
            m_wizardReconnect({});
        break;
    case WizardStep::Complete:
        m_wizard->accept();
        return;
    case WizardStep::Inactive:
    case WizardStep::Verify:
        return;
    }
    refreshWizard();
}

void FirmwareDialog::endWizard()
{
    const bool completed = m_wizardStep == WizardStep::Complete;
    m_wizardStep = WizardStep::Inactive;
    m_driveTimer.stop();
    m_guide = Guide::Inactive;
    if (m_fetching && m_activeDownload)
        m_activeDownload->abort();
    if (!completed)
        setStatus(label("Begeleiding gestopt. Bestanden die al zijn gekopieerd blijven op de meter."));
    updateButtons();
}
