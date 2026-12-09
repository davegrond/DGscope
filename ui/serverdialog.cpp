#include "serverdialog.h"

#include "core/remoteauth.h"
#include "core/remoteserver.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpinBox>

ServerDialog::ServerDialog(QWidget *parent)
    : InstrumentDialog(label("Server"), QStringLiteral("serverDialog"), parent)
{
    const QSettings settings;
    contentLayout()->addWidget(
        new QLabel(label("Laat een AI-client of telefoon meekijken en de scope bedienen."), this));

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
        label("Zonder TLS: gebruik dit alleen op een eigen, vertrouwd netwerk."), this);
    warning->setWordWrap(true);
    warning->setProperty("cls", QStringLiteral("note"));
    contentLayout()->addWidget(warning);

    m_pairing = new QCheckBox(label("Koppelcode vereisen"), this);
    m_pairing->setObjectName(QStringLiteral("serverPairing"));
    m_pairing->setChecked(settings.value(QStringLiteral("server/pairing"), true).toBool());
    contentLayout()->addWidget(m_pairing);
    auto *pairingNote = new QLabel(
        label("Uit: elke telefoon op dit netwerk komt binnen zonder code. "
              "Alleen voor een eigen, vertrouwd netwerk."),
        this);
    pairingNote->setWordWrap(true);
    pairingNote->setProperty("cls", QStringLiteral("note"));
    contentLayout()->addWidget(pairingNote);

    m_url = new QLabel(this);
    m_url->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_url->setObjectName(QStringLiteral("serverUrl"));
    m_url->setWordWrap(true);
    contentLayout()->addWidget(m_url);

    auto *codeRow = new QHBoxLayout;
    codeRow->addWidget(new QLabel(label("Koppelcode"), this));
    m_code = new QLabel(QStringLiteral("------"), this);
    m_code->setObjectName(QStringLiteral("serverPairingCode"));
    QFont codeFont = m_code->font();
    codeFont.setPointSizeF(codeFont.pointSizeF() * 1.8);
    codeFont.setBold(true);
    codeFont.setLetterSpacing(QFont::AbsoluteSpacing, 3);
    m_code->setFont(codeFont);
    codeRow->addWidget(m_code);
    m_codeAge = new QLabel(this);
    codeRow->addWidget(m_codeAge);
    m_newCode = new QPushButton(label("Nieuwe code"), this);
    codeRow->addWidget(m_newCode);
    codeRow->addStretch();
    contentLayout()->addLayout(codeRow);
    contentLayout()->addWidget(
        new QLabel(label("De code is twee minuten geldig en werkt een keer."), this));

    m_clients = new QLabel(label("Geen clients."), this);
    m_clients->setWordWrap(true);
    contentLayout()->addWidget(m_clients);

    auto *tokenRow = new QHBoxLayout;
    m_newToken = new QPushButton(label("Nieuw token"), this);
    tokenRow->addWidget(m_newToken);
    tokenRow->addStretch();
    contentLayout()->addLayout(tokenRow);
    auto *tokenNote = new QLabel(
        label("Een nieuw token verbreekt gekoppelde telefoons."), this);
    tokenNote->setWordWrap(true);
    contentLayout()->addWidget(tokenNote);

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
    connect(m_pairing, &QCheckBox::toggled, this, [this](bool on) {
        QSettings().setValue(QStringLiteral("server/pairing"), on);
        emit pairingChanged(on);
    });
    connect(m_newCode, &QPushButton::clicked, this, &ServerDialog::newCodeRequested);
    connect(m_newToken, &QPushButton::clicked, this, &ServerDialog::newTokenRequested);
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

bool ServerDialog::pairingRequired() const
{
    return m_pairing->isChecked();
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
    m_newCode->setEnabled(running);
    m_newToken->setEnabled(true);
    updateStartButton();
}

void ServerDialog::setPairingCode(const QString &code, int secondsLeft)
{
    m_code->setText(code.isEmpty() ? QStringLiteral("------") : code);
    m_codeAge->setText(code.isEmpty() || secondsLeft <= 0
                           ? QString()
                           : label("%1 s").arg(secondsLeft));
    m_newCode->setEnabled(m_running);
}

void ServerDialog::setClients(const QStringList &names)
{
    if (names.isEmpty()) {
        m_clients->setText(label("Geen clients."));
        return;
    }
    m_clients->setText(label("Clients: ") + names.join(QStringLiteral(", ")));
}
