#pragma once

#include "core/devicestate.h"
#include "core/virtualmeter.h"
#include "instrumentchrome.h"

class QCheckBox;
class QDoubleSpinBox;
class QLabel;
class QPushButton;

// Settings for the internal meter: per channel the waveform, amplitude,
// frequency and DC level, plus the channel coupling the meter reports. The
// dialog only edits; MainWindow owns the values and the link.
class VirtualDialog : public InstrumentDialog {
    Q_OBJECT
public:
    explicit VirtualDialog(QWidget *parent = nullptr);

    void setSources(const VirtualSource &ch1, const VirtualSource &ch2);
    void setState(const DeviceState &state); // CHANx:COUP read-back
    // active: the virtual link is up. realMeter: a physical meter is connected.
    void setLinkState(bool active, bool realMeter);

signals:
    void sourceChanged(int channel, const VirtualSource &source);
    void couplingRequested(int channel, bool ac);
    void startRequested();
    void stopRequested();

private:
    QWidget *buildCard(int channel);
    void emitCard(int channel);
    void updateCardEnabled(int channel);

    struct Card {
        QCheckBox *enabled = nullptr;
        QPushButton *sine = nullptr;
        QPushButton *square = nullptr;
        QPushButton *triangle = nullptr;
        QPushButton *pal = nullptr, *ntsc = nullptr;
        QPushButton *sawtooth = nullptr;
        QDoubleSpinBox *amplitude = nullptr;
        QDoubleSpinBox *frequency = nullptr;
        QDoubleSpinBox *dc = nullptr;
        QDoubleSpinBox *phase = nullptr;
        QPushButton *dcCoupling = nullptr;
        QPushButton *acCoupling = nullptr;
        QLabel *generatorStatus = nullptr;
        bool ac = false;
    };
    Card m_card[2];
    QCheckBox *m_generatorCh[2] = {nullptr, nullptr};
    QLabel *m_generatorNote = nullptr;
    QLabel *m_note = nullptr;
    QPushButton *m_action = nullptr;
    bool m_active = false;
    bool m_realMeter = false;
    bool m_updating = false;
};
