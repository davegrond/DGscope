#pragma once

#include <QElapsedTimer>
#include <QComboBox>
#include <QFrame>
#include <QTimer>
#include <QWidget>

#include "core/devicestate.h"
#include "core/measure.h"
#include <array>

class QCheckBox;
class QStackedWidget;
class QVBoxLayout;
class QLabel;
class QPushButton;
class ScopeDial;

// Scope front panel: per channel the display
// switch, V/div dial, position in divisions with arrows and zero,
// coupling AC/DC and probe 1x/10x/100x. Values come from the device state
// model (FramePump::stateChanged); every control emits a set that the pump
// sends and reads back, so the widgets always show what the meter holds.
class ControlDock : public QWidget {
    Q_OBJECT
public:
    explicit ControlDock(QWidget *parent = nullptr);
    void setFrontSections(QWidget *acquisition, QWidget *horizontal, QWidget *instruments);
    void addTriggerControls(ScopeDial *dial, QLabel *value, QPushButton *force, QPushButton *stable);
    void addTriggerSettings(QComboBox *field, QWidget *page);
    void showTriggerSettings(bool advanced);
    bool triggerSettingsShown() const;
    void setTriggerCardVisible(bool visible);
    void stepLevel(int dir);
    ScopeDial *scaleDial(int ch) const { return m_card[ch].scaleDial; }
    // The readout card lives in a popover now, outside the front panel.
    QWidget *scopeReadoutCard() const { return m_readoutCard; }
    bool isCollapsed() const { return m_collapsed; }
    const std::array<meas::Kind, 3> &readoutKinds(int ch) const { return m_readoutKinds[ch]; }
    void chooseReadout(int ch, meas::Kind current, QPoint global);
    unsigned scopeReadoutMask(int ch) const { return m_visibleScopeReadoutMask[ch]; }

public slots:
    void setState(const DeviceState &s);
    void setOnline(bool online);
    void setCollapsed(bool collapsed);
    void setCursorReadout(int mode, double tA, double tB, double vA, double vB, int ch);

signals:
    void channelValue(int ch, int field, double value); // DeviceState::Field
    void triggerValue(int field, double value);         // DeviceState::TrigField
    void trigAlignChanged(bool on);                     // PC sub-sample alignment
    void collapsedChanged(bool collapsed);
    void triggerLevelTextChanged(const QString &text);
    void channelSummaryChanged(int channel, const QString &value);
    void displayChannelChanged(int channel, const QString &scale);
    void onlineChanged(bool online);
    void scopeReadoutMaskChanged(int ch, unsigned mask);

protected:
    void paintEvent(QPaintEvent *) override;
    bool eventFilter(QObject *o, QEvent *e) override;

private:
    // Trigger card.
    struct TrigCard {
        QPushButton *src[2] = {nullptr, nullptr};
        QPushButton *rise = nullptr, *fall = nullptr;
        QPushButton *swe[3] = {nullptr, nullptr, nullptr};
        QPushButton *noiseFilter = nullptr;
    };
    QWidget *buildTrigCard();
    QWidget *buildScopeReadoutCard();
    QWidget *m_readoutCard = nullptr;
    void refreshScopeReadouts(int ch);
    std::array<meas::Kind, 3> m_readoutKinds[2];
    unsigned m_scopeReadoutMask[2] = {};
    unsigned m_visibleScopeReadoutMask[2] = {};
    QCheckBox *m_scopeReadoutChecks[2][3] = {};
    void refreshTrig();
    TrigCard m_trig;
    bool m_online = false;

    struct Card {
        QPushButton *on = nullptr;
        ScopeDial *scaleDial = nullptr;
        QPushButton *coupling[2] = {nullptr, nullptr};
        QComboBox *probe = nullptr;
        QLabel *scale = nullptr;
        QLabel *pos = nullptr;
    };
    QWidget *buildCard(int c);
    void setScaleIndex(int c, int idx);
    void stepPos(int c, double divs);
    void refresh(int c);
    void applyState(const DeviceState &s);
    void localStep(); // an arrow step changed m_state locally

    QWidget *buildSummaryBox();
    struct SumCard {
        QLabel *scale = nullptr;
        QLabel *meta = nullptr;
        QLabel *pos = nullptr;
    };
    struct SumTrig {
        QLabel *main = nullptr;
        QLabel *level = nullptr;
        QLabel *sweep = nullptr;
    };
    QPushButton *m_toggleBtn = nullptr;
    QWidget *m_fullBox = nullptr;
    QWidget *m_channelBox = nullptr;
    QFrame *m_triggerFrame = nullptr;
    QWidget *m_triggerPage = nullptr;
    QPushButton *m_triggerType = nullptr;
    QPushButton *m_triggerZero = nullptr;
    QPushButton *m_triggerAlign = nullptr;
    QStackedWidget *m_triggerHeader = nullptr;
    QStackedWidget *m_triggerCard = nullptr;
    QVBoxLayout *m_frontLayout = nullptr;
    QWidget *m_sumBox = nullptr;
    SumCard m_sumCh[2];
    SumTrig m_sumTrig;
    QLabel *m_sumCur = nullptr;
    bool m_collapsed = false;

    Card m_card[2];
    DeviceState m_state;
    // The pump reports the meter's value after every set, so a
    // refused step snaps back. While arrow steps auto-repeat, read-backs of
    // earlier steps would pull the local value back mid-burst: hold them
    // until kHoldMs after the last local step, then show the newest one.
    static constexpr int kHoldMs = 450;
    QElapsedTimer m_lastStep;
    QTimer m_hold;
    DeviceState m_pending;
    bool m_havePending = false;
};

// Record-depth picker: the presets the firmware offers for the active
// channel count (64K-512K for one channel, 32K-256K for two) plus the
// value the meter reports. Used by the TIME/DIV card.
class RecordDepthBox : public QComboBox {
    Q_OBJECT
public:
    explicit RecordDepthBox(QWidget *parent = nullptr);

public slots:
    void setOnline(bool online);
    void setDepth(int points, int channels = 0);

signals:
    void depthChosen(int points); // user picked a preset: ACQ:MDEP

private:
    int m_depthChannels = -1;
    int m_depthPresets = 0;
    bool m_online = false;
};

// Time/Div card: timebase, position, roll and record depth.
class HorizBar : public QFrame {
    Q_OBJECT
public:
    HorizBar(ScopeDial *timeDial, QPushButton *center, QWidget *parent = nullptr);

public slots:
    void setHoriz(double scal, double pos); // s/div, TRIG:POS %
    void setOnline(bool online);
    void setRoll(bool known, bool on);      // ACQ:ROLL read-back
    void setRecordDepth(int points, int channels = 0);

signals:
    void timebaseTextChanged(const QString &text);
    void rollChanged(bool on);  // ACQ:ROLL 0|1
    void recordDepthChanged(int points);

private:
    QLabel *m_tb = nullptr;
    QLabel *m_pos = nullptr;
    QPushButton *m_roll = nullptr;
    RecordDepthBox *m_recordDepth = nullptr;
    bool m_online = false;
};

namespace fmt {
QString volts(double v);    // 500 mV, 1.00 V
QString seconds(double s);  // 200 us, 1.00 ms (micro sign)
} // namespace fmt
