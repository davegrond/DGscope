#pragma once

#include <QByteArray>
#include <QVector>
#include <QMetaType>
#include <QObject>
#include <QString>
#include <QStringList>

// One simulated input signal. Amplitude is the 0-peak value in volts and the
// frequency is independent of the timebase, like a real source. ac mirrors
// CHANx:COUP: an AC-coupled channel loses its DC level.
struct VirtualSource {
    enum Waveform { Sine = 0, Square, Triangle, Sawtooth, HalfSine, PositiveSine, Ramp, Arbitrary, VideoPal, VideoNtsc };
    bool video() const {
        return enabled && !generatorCoupled && (waveform == VideoPal || waveform == VideoNtsc);
    }
    bool enabled = true;
    Waveform waveform = Sine;
    double amplitude = 1.0; // V, 0-peak
    double frequency = 1000.0; // Hz
    double dc = 0.0;            // V
    double phase = 0.0;         // degrees, 0..360
    bool ac = false;            // CHANx:COUP AC
    double duty = 50.0;         // square-wave duty cycle, percent
    // The probe is wired to the virtual generator output. The generator then
    // supplies waveform, frequency, level and output state; the manual fields
    // above stay untouched so uncoupling restores them.
    bool generatorCoupled = false;
};
Q_DECLARE_METATYPE(VirtualSource)

// A ZT703S-shaped SCPI endpoint behind ScpiClient's own transport. It receives
// the exact command bytes the client would write to the serial port and
// answers with text lines and IEEE-488.2 blocks, so the client's frame
// parser, pipelining, timeouts and resync logic all stay in use.
//
// The scope (SCOP mode, WAVE data), the multimeter (DMM) and the generator
// (GEN) surfaces are served. Commands the simulator does not model answer NAN
// (queries) or queue a SCPI error (sets), which is what the firmware does for
// unsupported headers. WAV:DATA? returns one byte per sample, scaled exactly
// as WAV:PRE? reports it, and the waveform is locked to the trigger edge so a
// running capture is stationary. SOUR:ARB:DATA accepts and returns binary
// IEEE blocks without splitting them on LF.
class VirtualMeter : public QObject {
    Q_OBJECT
public:
    explicit VirtualMeter(QObject *parent = nullptr);

    // New link: reset the device state and the acquisition, keep the sources.
    void reset();
    // Command bytes, one or more LF-terminated lines.
    void receive(const QByteArray &bytes);
    // channel 1 or 2.
    void setSource(int channel, const VirtualSource &source);
    VirtualSource source(int channel) const;

signals:
    void reply(const QByteArray &bytes);

private slots:
    void flush();

private:
    struct SourceMetrics {
        bool live = false;
        double frequency = 0.0, mean = 0.0, acRms = 0.0, rms = 0.0;
        double min = 0.0, max = 0.0, duty = 50.0;
    };
    struct Channel {
        QVector<float> video;
        SourceMetrics videoMetrics;
        bool disp = true;
        double vdiv = 0.5; // V/div
        double offs = 0.0; // V
        double prob = 1.0;
        bool ac = false; // CHANx:COUP
        VirtualSource src;
    };
    struct Window {
        int first = 0;  // 0-based raw record index
        int stride = 1;
        int count = 0;
    };
    struct GeneratorSignal {
        double low = 0.0;
        double high = 1.0;
        double mean = 0.5;
        double acRms = 0.3535533905932738;
        double rms = 0.7071067811865476;
        double min = 0.0;
        double max = 1.0;
        double duty = 50.0;
    };

    void handleLine(const QString &line);
    void handleBlock(const QString &header, const QByteArray &payload);
    void text(const QString &answer);
    void dataBlock(int channel);
    void error(int code, const QString &message);

    double dmmRawValue(bool *live) const;
    double dmmFrequency() const;
    QString dmmResultLine();
    void dmmRecord(double value);
    void dmmResetStats();

    bool rolling() const;
    bool triggerEnabled() const;
    double baseInterval() const;
    int recordCount() const;
    int screenPoints() const;
    double sampleTime(int rawIndex) const;
    double sample(int channel, double time) const;
    double generatorNormalized(double phase) const;
    double generatorSample(bool ac, double time) const;
    SourceMetrics sourceMetrics(int channel) const;
    void updateGeneratorSignal();
    double channelLevel(int channel) const;
    void lockTrigger();
    Window window(int channel) const;
    int encode(int channel, double volts) const;
    QString preLine(int channel, const Window &win) const;
    QString measureReply() const;
    static QString number(double value);
    static QByteArray block(const QByteArray &payload);

    bool videoActive() const { return m_ch[0].src.video() || m_ch[1].src.video(); }
    int depth() const { return videoActive() ? 524288 : m_depth; }
    Channel m_ch[2];
    int m_trigSrc = 1;
    bool m_rising = true;
    double m_trigLevel = 0.0;
    bool m_nrej = false;
    int m_sweep = 0; // 0 AUTO, 1 NORM, 2 SING
    double m_scal = 0.0005; // s/div
    double m_pos = 50.0;    // trigger position, %
    bool m_roll = true;
    bool m_running = true;
    int m_depth = 65536;
    int m_start = 1;
    int m_stop = 0; // 0: whole record
    int m_poin = 0;
    int m_sour = 1;
    int m_seq = 0;
    double m_phase = 0.0; // s, trigger lock
    double m_rollTime = 0.0; // s, advances per SNAP while rolling
    int m_rollCount = 0;
    int m_ese = 0;
    QStringList m_errors;
    QByteArray m_in;
    QByteArray m_out;
    bool m_flushQueued = false;

    // The other two pages of the same virtual instrument.
    QString m_mode = QStringLiteral("SCOP");
    int m_dmmFn = 0; // dmm::Function order used by DmmPanel
    int m_dmmRange = 1;
    bool m_dmmAuto = true;
    bool m_dmmHold = false;
    bool m_dmmRel = false;
    double m_dmmHeld = 0.0;
    double m_dmmRelBase = 0.0;
    int m_dmmFunc2 = 0; // 0 none, 5 frequency
    QString m_dmmTempUnit = QStringLiteral("C");
    QString m_dmmTempType = QStringLiteral("K");
    unsigned long m_dmmSeq = 0;
    int m_dmmCount = 0;
    double m_dmmMin = 0.0;
    double m_dmmMax = 0.0;
    double m_dmmSum = 0.0;

    QString m_genFunc = QStringLiteral("SIN");
    double m_genFreq = 1000.0;
    double m_genDuty = 50.0;
    QString m_genProfile = QStringLiteral("DED");
    int m_genLow = 0;
    int m_genHigh = 4095;
    QString m_genDrive = QStringLiteral("FACT");
    QString m_genStart = QStringLiteral("OFF");
    bool m_genOut = false;
    int m_genArbPoints = 0;
    QByteArray m_genWave;
    GeneratorSignal m_genSignal;
};
