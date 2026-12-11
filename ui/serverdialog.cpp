#include "serverdialog.h"

#include "core/qrimage.h"
#include "core/remoteserver.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpinBox>

ServerDialog::ServerDialog(QWidget *parent)
    : InstrumentDialog(label("Server"), QStringLiteral("serverDialog"), parent)
{
    const QSettings settings;
    contentLayout()->addWidget(
        new QLabel(label("Laat een AI-client of telefoon meekijken en de scope bedienen."), this));

    // The phone code comes first: it is what most people open this panel for.
    auto *phoneTitle = new QLabel(label("Telefoon"), this);
    phoneTitle->setProperty("cls", QStringLiteral("cardTitle"));
    contentLayout()->addWidget(phoneTitle);

    m_qr = new QLabel(this);
    m_qr->setObjectName(QStringLiteral("serverQr"));
    m_qr->setAlignment(Qt::AlignCenter);
    m_qr->setMinimumSize(232, 232);
    contentLayout()->addWidget(m_qr);
    m_qrHint = new QLabel(this);
    m_qrHint->setWordWrap(true);
    m_qrHint->setProperty("cls", QStringLiteral("note"));
    contentLayout()->addWidget(m_qrHint);
    setConnectInfo(QString(), false); // no server yet: no code to scan

    m_url = new QLabel(this);
    m_url->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_url->setObjectName(QStringLiteral("serverUrl"));
    m_url->setWordWrap(true);
    contentLayout()->addWidget(m_url);

    auto *serverTitle = new QLabel(label("Server"), this);
    serverTitle->setProperty("cls", QStringLiteral("cardTitle"));
    contentLayout()->addWidget(serverTitle);

    m_enabled = new QCheckBox(label("Server aan"), this);
    m_enabled->setObjectName(QStringLiteral("serverEnabled"));
    contentLayout()->addWidget(m_enabled);

    auto *portRow = new QHBoxLayout;
    portRow->addWidget(new QLabel(label("Poort"), this));
    m_port = new QSpinBox(this);
    m_port->setRange(1024, 65535);
    m_port->setValue(qBound(1024, settings.value(QStringLiteral("server/port"),
                                                 RemoteServer::kDefaultPort).toInt(),
                            65535));
    portRow->addWidget(m_port);
    portRow->addStretch();
    contentLayout()->addLayout(portRow);

    m_lan = new QCheckBox(label("Ook op het netwerk (voor de telefoon)"), this);
    m_lan->setChecked(settings.value(QStringLiteral("server/lan"), false).toBool());
    contentLayout()->addWidget(m_lan);
    auto *warning = new QLabel(
        label("Geen wachtwoord: elke telefoon op dit netwerk kan verbinden. "
              "Zet dit alleen aan op een netwerk dat je vertrouwt."),
        this);
    warning->setWordWrap(true);
    warning->setProperty("cls", QStringLiteral("note"));
    contentLayout()->addWidget(warning);

    m_clients = new QLabel(label("Geen clients."), this);
    m_clients->setWordWrap(true);
    contentLayout()->addWidget(m_clients);

    m_state = new QLabel(label("De server is uit."), this);
    m_state->setObjectName(QStringLiteral("serverState"));
    contentLayout()->addWidget(m_state);
    contentLayout()->addStretch();

    connect(m_enabled, &QCheckBox::toggled, this, [this](bool on) {
        if (on)
            emit startRequested(m_lan->isChecked(), port());
        else
            emit stopRequested();
    });
    connect(m_lan, &QCheckBox::toggled, this, [this](bool on) {
        QSettings().setValue(QStringLiteral("server/lan"), on);
        if (m_running)
            emit startRequested(on, port());
    });
    connect(m_port, &QSpinBox::valueChanged, this, [this](int) {
        QSettings().setValue(QStringLiteral("server/port"), port());
        if (m_running)
            emit startRequested(lanEnabled(), port());
    });
    updateStartButton();
}

bool ServerDialog::lanEnabled() const
{
    return m_lan->isChecked();
}

quint16 ServerDialog::port() const
{
    return quint16(m_port->value());
}

void ServerDialog::updateStartButton()
{
    m_enabled->setText(m_running ? label("Server aan") : label("Server aan"));
    m_port->setEnabled(!m_running);
}

void ServerDialog::setRunning(bool running, const QString &url)
{
    m_running = running;
    const QSignalBlocker block(m_enabled);
    m_enabled->setChecked(running);
    m_port->setEnabled(!running);
    m_url->setText(url.isEmpty() ? QString() : label("Adres: ") + url);
    m_state->setText(running ? label("De server luistert. Sluit de app om hem te stoppen.")
                             : label("De server is uit."));
    updateStartButton();
}

void ServerDialog::setConnectInfo(const QString &uri, bool lanReady)
{
    if (uri.isEmpty()) {
        m_uri.clear();
        m_qr->clear();
        m_qr->setVisible(false);
        m_qrHint->setText(label("Zet de server aan om de code te tonen."));
        return;
    }
    if (!lanReady) {
        m_uri.clear();
        m_qr->clear();
        m_qr->setVisible(false);
        m_qrHint->setText(label("Zet 'Ook op het netwerk' aan en de code verschijnt."));
        return;
    }
    if (uri != m_uri) {
        m_uri = uri;
        m_qr->setPixmap(QPixmap::fromImage(qrImage(uri, 216)));
    }
    m_qr->setVisible(true);
    m_qrHint->setText(label("Scan deze code met de telefoon-app. De app verbindt meteen "
                            "en onthoudt het adres."));
}

void ServerDialog::setClients(const QStringList &names)
{
    if (names.isEmpty()) {
        m_clients->setText(label("Geen clients."));
        return;
    }
    m_clients->setText(label("Clients: ") + names.join(QStringLiteral(", ")));
}
