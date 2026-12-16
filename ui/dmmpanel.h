#pragma once

#include <QElapsedTimer>
#include <QFile>
#include <QFrame>
#include <QTextStream>
#include <QVector>

class QComboBox;
class QLabel;
class QPushButton;
class QTimer;
class DmmTrend;
class DmmBarGraph;
class DmmReadout;

// DMM page. Shown when the meter is in DMM mode (SYST:MODE DMM).
// Requests the current reading more often than statistics. Replacing older
// queued requests keeps the readout current when the link is busy. Function keys send
// CONF:*, the rest AUTO, RANG, SYST:DMM:HOLD/REL, FUNC2 and
// SYST:DMM:TEMP:UNIT. Each set is followed by a fresh poll, so the page
// always shows what the meter reports, never what was asked.
class DmmPanel : public QFrame {
    Q_OBJECT
public:
    explicit DmmPanel(QWidget *parent = nullptr, bool compact = false, bool largeDisplay = false);

    static constexpr int kTagFirst = 20;
    static constexpr int kTagLast = 29;

    bool toolReading(QString &unit, double &value, QString &label) const;
    void setActive(bool on); // polling on/off (page shown and link up)
    void setPrefixed(bool on) { m_prefixed = on; } // SYST:PAR ON: sets go out as DMM:<cmd>
    void onReply(int tag, const QString &text);

signals:
    void wantRequest(int tag, const QString &cmd, bool raw, const QString &key);
    void wantSet(const QString &cmd);
    void continuityChanged(bool closed);
    void logError(const QString &message);

private:
    enum Tag { TRes = 20, TStat, TRanges, TUnit, TType };
    void request(Tag tag, const QString &cmd);
    void poll();
    void set(const QString &cmd);
    void applyResult(const QString &text);
    void applyStats(const QString &text);
    void applyRanges(const QString &text);
    void toggleLog(bool on);
    void flushLog();
    void setReadout(const QString &value, const QString &unit = {});
    QString unitFor(int fn) const;
    void setContinuity(bool closed);

    QTimer *m_timer = nullptr;
    QTimer *m_continuityTimeout = nullptr;
    QElapsedTimer m_statsClock;
    QElapsedTimer m_resultAge;
    QString m_lastResult;
    bool m_prefixed = false;
    bool m_active = false;
    bool m_filtered = false;
    bool m_trendGap = false;
    bool m_continuityClosed = false;
    unsigned long m_continuitySeq = 0;
    int m_fn = -1;           // dmm::Function index, -1 unknown
    QVector<double> m_ranges; // full scales of the current function
    unsigned long m_lastSeq = 0;

    DmmReadout *m_readout = nullptr;
    QLabel *m_func = nullptr;
    QLabel *m_second = nullptr;
    QLabel *m_flags = nullptr;
    QLabel *m_stats = nullptr;
    QList<QPushButton *> m_fnButtons;
    QComboBox *m_functions = nullptr;
    QPushButton *m_auto = nullptr;
    QComboBox *m_range = nullptr;
    QPushButton *m_hold = nullptr;
    QPushButton *m_rel = nullptr;
    QPushButton *m_freq = nullptr;
    QComboBox *m_tunit = nullptr;
    QComboBox *m_thermocouple = nullptr;
    QPushButton *m_log = nullptr;
    QPushButton *m_filter = nullptr;
    DmmBarGraph *m_barGraph = nullptr;
    DmmTrend *m_trend = nullptr;
    QFile m_logFile;
    QTextStream m_logOut;
};
