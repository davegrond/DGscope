#pragma once

#include <QTimer>
#include <QWidget>

#include <functional>

class QComboBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QTableWidget;
class WaveView;
class DecodeTimeline;

class DecoderPanel : public QWidget {
public:
    using Request = std::function<void(int, const QString &, bool)>;
    using Command = std::function<void(const QString &)>;
    explicit DecoderPanel(Request request, Command command, WaveView *view, QWidget *parent = nullptr);

    static constexpr int kTagFirst = 200;
    static constexpr int kTagLast = 239;

    void setActive(bool on);
    void setExtendedProtocols(bool supported);
    void onReply(int tag, const QString &text, const QByteArray &raw);

protected:
    void showEvent(QShowEvent *event) override;

private:
    enum Phase { Probe, ReadSettings, VerifySettings, ReadField, VerifyField, Protocol, Result, Data };
    void send(Phase phase, const QString &cmd, bool raw = false);
    void finish(const QString &status);
    void retryResult(const QString &status);
    void showData(const QByteArray &raw);
    void probeSettings();
    void selectProtocolFields();
    void readField();
    QString fieldQuery() const;
    void readSettings(const QString &reply, bool verifying);

    Request m_request;
    Command m_command;
    QLabel *m_status = nullptr;
    QPushButton *m_fetch = nullptr;
    QComboBox *m_protocolChoice = nullptr;
    QPushButton *m_apply = nullptr;
    QComboBox *m_field = nullptr;
    QComboBox *m_value = nullptr;
    QSpinBox *m_linId = nullptr;
    QPushButton *m_applyField = nullptr;
    QLabel *m_fieldStatus = nullptr;
    DecodeTimeline *m_timeline = nullptr;
    QString m_requestedValue;
    QTableWidget *m_table = nullptr;
    QTimer m_timeout;
    QTimer m_resultRetry;
    int m_retriesLeft = 0;
    int m_tag = kTagLast;
    Phase m_phase = Protocol;
    bool m_active = false;
    bool m_settingsProbed = false;
    bool m_canSet = false;
    QString m_protocol;
    QString m_requestedProtocol;
};
