#include "mainwindow.h"

#include "backgroundtask.h"
#include "connectioncheckdialog.h"
#include "core/linkdiagnostics.h"
#include "firmwaredialog.h"
#include "language.h"
#include <QAction>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QSerialPortInfo>
#include <QTimer>

void MainWindow::setupConnectionTimers()
{
    m_reTimer = new QTimer(this);
    m_reTimer->setInterval(1500);
    connect(m_reTimer, &QTimer::timeout, this, [this] {
        if (!m_modeWant.isEmpty() && m_modeWantClock.elapsed() >= 10000) {
            m_modeWant.clear();
            m_scopeNotice->hide();
            showInstrumentPanel();
            updateLowerPanels();
        }
        if (!shouldRetry()) {
            m_reTimer->stop();
            return;
        }
        scanPorts(false);
    });

    // A port that stays silent is not the meter. The link would otherwise sit on
    // it for minutes (kSilentMs), so the first contact tries the next port.
    m_probeTimer = new QTimer(this);
    m_probeTimer->setSingleShot(true);
    connect(m_autoReAct, &QAction::toggled, this, [this](bool on) {
        if (on && !m_goodPort.isEmpty() && shouldRetry())
            m_reTimer->start();
    });
    connect(m_probeTimer, &QTimer::timeout, this, [this] {
        if (!m_online || m_linkAnswered || m_port.isEmpty() || m_connectionSession
            || m_firmwareDialog->restarting() || m_firmwareDialog->waitingForFirmwareVersion())
            return;
        m_deadPorts.insert(m_port);
        m_openPort.clear();
        emit wantClose();
    });

    m_connectionFrameTimer = new QTimer(this);
    m_connectionFrameTimer->setSingleShot(true);
    m_connectionFrameTimer->setInterval(5000);
    connect(m_connectionFrameTimer, &QTimer::timeout, this, [this] {
        if (m_connectionSession && m_connectionSession->waitingForFrames()) {
            m_connectionSession->onFrameTimeout();
            updateConnectionCheck();
        }
    });
    m_connectionQueryTimer = new QTimer(this);
    m_connectionQueryTimer->setSingleShot(true);
    m_connectionQueryTimer->setInterval(10000);
    connect(m_connectionQueryTimer, &QTimer::timeout, this, [this] {
        if (m_connectionSession && !m_connectionSession->done()) {
            m_connectionSession->onLinkLost(tr("Geen antwoord op de diagnosevragen."));
            updateConnectionCheck();
        }
    });
}

bool MainWindow::shouldRetry() const
{
    return !m_online && !m_virtualPending && !m_userClose && !m_quitting
        && (!m_modeWant.isEmpty() || m_autoReAct->isChecked() || m_firmwareDialog->restarting()
            || m_firmwareDialog->waitingForFirmwareVersion());
}

void MainWindow::scanPorts(bool startup, const QString &requested)
{
    if (m_portScan || m_connectionOpening || !m_openPort.isEmpty())
        return;
    m_portScan = runBackgroundTask<scopeports::List>(this, [](QPromise<scopeports::List> &) {
        return scopeports::enumerate();
    }, [this, startup, requested](QFutureWatcher<scopeports::List> *scan) {
        if (scan != m_portScan)
            return; // the picker was opened manually
        m_portScan = nullptr;
        if (m_online || m_userClose || m_quitting || m_virtualPending || m_connectionOpening || !m_openPort.isEmpty())
            return;
        if (!startup && (!m_reTimer->isActive() || !shouldRetry()))
            return;
        applyPorts(scan->result());
        if (startup) {
            if (requested.isEmpty() && !m_ports->count()) {
                startVirtualMeter();
                return;
            }
            const int index = m_ports->findData(m_portList.startup(requested));
            if (index < 0) {
                m_lastPort = requested;
                m_goodPort = requested;
                if (m_autoReAct->isChecked())
                    m_reTimer->start();
                return;
            }
            m_ports->setCurrentIndex(index);
            toggleConnect();
            return;
        }
        const QString port = m_portList.retry(m_goodPort, m_goodSerial, m_deadPorts);
        if (!port.isEmpty()) {
            m_openPort = port;
            emit wantOpen(port);
        }
    });
}

void MainWindow::refreshPorts()
{
    // An explicit choice takes precedence over a delayed automatic scan.
    if (m_portScan) {
        m_portScan->cancel();
        m_portScan = nullptr;
    }
    applyPorts(scopeports::enumerate());
}

void MainWindow::applyPorts(const scopeports::List &ports)
{
    ports.updateFailures(m_portList, m_deadPorts);
    const bool changed = ports.names != m_portList.names;
    m_portList = ports;
    if (!changed)
        return;
    const QString selected = m_ports->currentData().toString();
    m_ports->clear();
    for (const QString &name : ports.names)
        m_ports->addItem(name, name);
    const int index = selected.isEmpty() ? -1 : m_ports->findData(selected);
    if (index >= 0)
        m_ports->setCurrentIndex(index);
}

void MainWindow::showConnectionCheck()
{
    if (m_connectionDialog) {
        m_connectionDialog->raise();
        m_connectionDialog->activateWindow();
        return;
    }
    m_connectionDialog = new ConnectionCheckDialog(this);
    m_connectionDialog->setAttribute(Qt::WA_DeleteOnClose);
    m_connectionDialog->setWindowModality(Qt::WindowModal);
    connect(m_connectionDialog, &QDialog::finished, this, &MainWindow::stopConnectionCheck);
    connect(m_connectionDialog->retryButton(), &QPushButton::clicked,
            this, &MainWindow::startConnectionCheck);
    m_connectionDialog->show();
    startConnectionCheck();
}

void MainWindow::startConnectionCheck()
{
    if (!m_connectionDialog)
        return;
    if (m_connectionFrameTimer)
        m_connectionFrameTimer->stop();
    if (m_connectionQueryTimer)
        m_connectionQueryTimer->stop();
    m_connectionOpening = false;
    m_connectionSession.reset();

    QString port;
    bool portPresent = false;
    if (m_online && !m_port.isEmpty()) {
        port = m_port;
        portPresent = true;
    } else if (m_ports) {
        port = m_ports->currentData().toString();
        for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
            if (info.portName().compare(port, Qt::CaseInsensitive) == 0) {
                portPresent = true;
                break;
            }
        }
    }

    m_connectionSession = std::make_unique<linkdiagnostics::Session>(port, true);
    const linkdiagnostics::Session::Start step =
        m_connectionSession->start(portPresent, m_online);
    m_connectionDialog->setPort(port, m_online);
    m_connectionDialog->setBusy(true);
    if (step == linkdiagnostics::Session::Start::Done) {
        updateConnectionCheck();
        return;
    }
    if (step == linkdiagnostics::Session::Start::Open) {
        m_connectionOpening = true;
        m_connectionDialog->setSummary(tr("Poort openen…"));
        emit wantOpen(port);
    } else {
        sendConnectionQueries();
    }
    updateConnectionCheck();
}

void MainWindow::sendConnectionQueries()
{
    if (!m_connectionSession)
        return;
    if (m_connectionQueryTimer)
        m_connectionQueryTimer->start();
    while (std::optional<linkdiagnostics::Session::Query> query = m_connectionSession->nextQuery())
        emit wantQuery(query->command, query->cookie);
    updateConnectionCheck();
}

void MainWindow::updateConnectionCheck()
{
    if (!m_connectionDialog || !m_connectionSession)
        return;

    const QVector<linkdiagnostics::Result> results =
        m_connectionSession->results(language::savedEnglish());
    m_connectionDialog->setResults(results);

    if (m_connectionSession->waitingForFrames()) {
        if (m_connectionQueryTimer)
            m_connectionQueryTimer->stop();
        m_connectionDialog->setBusy(true);
        m_connectionDialog->setSummary(tr("Wachten op frames…"));
        if (m_connectionFrameTimer && !m_connectionFrameTimer->isActive())
            m_connectionFrameTimer->start();
        return;
    }
    if (m_connectionFrameTimer)
        m_connectionFrameTimer->stop();
    if (!m_connectionSession->done()) {
        m_connectionDialog->setBusy(true);
        m_connectionDialog->setSummary(m_connectionOpening ? tr("Poort openen…")
                                                           : tr("Bezig met controleren…"));
        return;
    }

    if (m_connectionQueryTimer)
        m_connectionQueryTimer->stop();
    m_connectionDialog->setBusy(false);
    int failures = 0;
    int warnings = 0;
    for (const linkdiagnostics::Result &result : results) {
        failures += result.status == linkdiagnostics::Status::Fail;
        warnings += result.status == linkdiagnostics::Status::Warn;
    }
    if (failures > 0) {
        m_connectionDialog->setSummary(failures == 1
                                           ? tr("1 fout gevonden.")
                                           : tr("%1 fouten gevonden.").arg(failures));
    } else if (warnings > 0) {
        m_connectionDialog->setSummary(warnings == 1
                                           ? tr("1 aandachtspunt.")
                                           : tr("%1 aandachtspunten.").arg(warnings));
    } else {
        m_connectionDialog->setSummary(tr("Alle controles zijn geslaagd."));
    }
}

void MainWindow::stopConnectionCheck()
{
    if (m_connectionFrameTimer)
        m_connectionFrameTimer->stop();
    if (m_connectionQueryTimer)
        m_connectionQueryTimer->stop();
    m_connectionOpening = false;
    m_connectionSession.reset();
}
