#pragma once

#include "instrumentchrome.h"

class QCheckBox;
class QLabel;
class QPushButton;
class QSpinBox;

// Server page: switch, port, LAN access, pairing code, token and the list of
// connected phones. MainWindow owns the server and the settings; the dialog
// only shows state and asks for changes.
class ServerDialog : public InstrumentDialog {
    Q_OBJECT
public:
    explicit ServerDialog(QWidget *parent = nullptr);

    void setRunning(bool running, const QString &url);
    void setPairingCode(const QString &code, int secondsLeft);
    void setClients(const QStringList &names);
    bool lanEnabled() const;
    quint16 port() const;
    bool pairingRequired() const;

signals:
    void startRequested(bool lan, quint16 port);
    void stopRequested();
    void newCodeRequested();
    void newTokenRequested();
    void pairingChanged(bool required);

private:
    void updateStartButton();
    static QString label(const char *text)
    {
        return QCoreApplication::translate("ServerDialog", text);
    }

    QCheckBox *m_enabled = nullptr;
    QSpinBox *m_port = nullptr;
    QCheckBox *m_lan = nullptr;
    QCheckBox *m_pairing = nullptr;
    QLabel *m_url = nullptr;
    QLabel *m_code = nullptr;
    QLabel *m_codeAge = nullptr;
    QLabel *m_clients = nullptr;
    QLabel *m_state = nullptr;
    QPushButton *m_newCode = nullptr;
    QPushButton *m_newToken = nullptr;
    bool m_running = false;
};
