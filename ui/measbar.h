#pragma once

#include <QElapsedTimer>
#include <QFrame>
#include <QList>

#include "core/measlog.h"
#include "core/measstats.h"
#include "core/measure.h"

class QGridLayout;
class QHBoxLayout;
class QLabel;
class QPushButton;
class Sparkline;
struct WaveFrame;

// Bottom measurement card: one line, CH1
// items | CH2 items, each "tag value". "+" adds a measurement, a click on
// an item removes it and a right click opens its options: statistics, a
// trend line and CSV logging. Statistics and trend share one table under
// the line and one window per readout; the log writes one row per update.
// Changing an item's options while the log runs stops it (its columns move).
// Values come from meas::screenBasis() on the raw screen window, 4 times a
// second like the meter (ReadoutScheduler 250 ms).
// A decimated window (5 us/div and slower) shows "--" until the firmware
// sends its own readouts (batch 17 item 1).
class MeasBar : public QFrame {
    Q_OBJECT
public:
    // What an item shows and whether the log records it.
    enum Option { Stats = 1, Trend = 2, Log = 4 };

    explicit MeasBar(QWidget *parent = nullptr);

    meas::Result toolReading(int ch) const
    {
        if (ch < 0 || ch > 1 || !m_on[ch] || !m_age[ch].isValid() || m_age[ch].elapsed() > 2000)
            return {};
        return m_res[ch];
    }
    void setReadoutMask(int channel, unsigned mask) {
        m_readoutMask[channel] = mask;
        paintValues();
    }
    unsigned options(int channel, meas::Kind kind) const;
    void setOptions(int channel, meas::Kind kind, unsigned flags);

    // CSV log of the live values, one row per update and one column per
    // logged measurement. The CSV button asks for the path; these do not.
    void setLogSource(const QString &source) {
        if (source != m_source && logging()) stopLog();
        m_source = source;
    }
    bool startLog(const QString &path, QString *error = nullptr);
    void stopLog();
    bool logging() const { return m_log.isOpen(); }
    QString logPath() const { return m_log.path(); }

public slots:
    void setFrame(const WaveFrame &f);
    void setFirmwareMeas(int ch, const meas::Result &res);
    void setOnline(bool on);
    // Hardware counter (MEAS:FCNT?, trigger channel) at the right end.
    void setCounter(bool known, double hz, int quality, int channel);

signals:
    void logFailed(const QString &message);
    void scopeReadoutChanged(int ch, meas::Kind kind, const QString &value);

protected:
    bool eventFilter(QObject *o, QEvent *e) override;

private:
    static constexpr unsigned defaultMask = (1u << meas::Vpp) | (1u << meas::Rms);
    unsigned m_readoutMask[2] = {defaultMask, defaultMask};
    struct Slot {
        Slot() = default;
        Slot(meas::Kind k, unsigned o)
            : kind(k)
            , options(o)
        {
        }
        meas::Kind kind = meas::Off;
        unsigned options = Log;
        measstats::Series series;
        QLabel *item = nullptr; // "tag value" on the line
        QLabel *mean = nullptr, *min = nullptr, *max = nullptr, *dev = nullptr;
        Sparkline *trend = nullptr;
    };
    void rebuild();
    void buildStats();
    void saveSelection(int channel) const;
    void paintValues();
    void refreshStats();
    void logRow();
    void askLog(bool on);
    void addMenu(int ch, QPushButton *anchor);
    void itemMenu(int ch, meas::Kind kind, QWidget *anchor);
    bool has(int channel, meas::Kind kind) const;

    QHBoxLayout *m_line = nullptr;
    QWidget *m_stats = nullptr;
    QGridLayout *m_statsGrid = nullptr;
    QList<Slot> m_slots[2];
    meas::Result m_res[2];
    meas::Result m_fwRes[2];
    bool m_fwHas[2] = {false, false};
    bool m_decimated[2] = {false, false};
    bool m_on[2] = {false, false};
    QString m_why[2]; // tooltip when a channel has no values
    QElapsedTimer m_age[2];
    QElapsedTimer m_last;
    QElapsedTimer m_clock; // seconds since the card came up, for the window
    QPushButton *m_logButton = nullptr;
    QLabel *m_counter = nullptr;
    QString m_counterText;
    QString m_source;
    measlog::Csv m_log;
    bool m_menu = false; // a context menu runs: rebuild once it closed
    bool m_rebuild = false;
};
