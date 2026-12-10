#pragma once

#include "instrumentchrome.h"

class QCheckBox;
class QLabel;
class QSpinBox;

// Server page: switch, port, LAN access, the QR code the phone scans and the
// list of connected phones. MainWindow owns the server and the settings; the
// dialog only shows state and asks for changes.
//
// There is no password. Anyone who can reach the port may read the scope and
// drive it, so LAN access is a deliberate choice and stays off by default.
class ServerDialog : public InstrumentDialog {
    Q_OBJECT
public:
    explicit ServerDialog(QWidget *parent = nullptr);

    void setRunning(bool running, const QString &url);
    // The text the phone scans: dgscope://connect?host=...&port=...
    // An empty uri, or lanReady false, hides the code and explains why.
    void setConnectInfo(const QString &uri, bool lanReady);
    void setClients(const QStringList &names);
    bool lanEnabled() const;
    quint16 port() const;

signals:
    void startRequested(bool lan, quint16 port);
    void stopRequested();

private:
    void updateStartButton();
    static QString label(const char *text)
    {
        return QCoreApplication::translate("ServerDialog", text);
    }

    QCheckBox *m_enabled = nullptr;
    QSpinBox *m_port = nullptr;
    QCheckBox *m_lan = nullptr;
    QLabel *m_qr = nullptr;
    QLabel *m_qrHint = nullptr;
    QLabel *m_url = nullptr;
    QLabel *m_clients = nullptr;
    QLabel *m_state = nullptr;
    bool m_running = false;
    QString m_uri; // the code on show, so the image is made once
};
