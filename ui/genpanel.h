#pragma once

#include <QFrame>
#include <QHash>
#include <QQueue>
#include <QVector>

class QComboBox;
class QBoxLayout;
class QDoubleSpinBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QTimer;
class QVBoxLayout;
class GeneratorSketch;
struct WaveFrame;

// Generator page. Shown when the meter is in GEN mode
// (SYST:MODE GEN). Edits stay in the form until the meter confirms SET.
class InstrumentLed;

class GenPanel : public QFrame {
    Q_OBJECT
public:
    explicit GenPanel(QWidget *parent = nullptr, bool compact = false, bool embeddedPreview = true);

    static constexpr int kTagFirst = 40;
    static constexpr int kTagLast = 59;

    void setActive(bool on);
    void onReply(int tag, const QString &text, const QByteArray &raw = {});
    void addScopePreview(QVBoxLayout *layout);
    void setScopeCapture(const WaveFrame &capture);
    void setMeterModel(const QString &model);
    void selectDraftWave(const QByteArray &codes, const QString &name);
    bool applying() const { return !m_steps.isEmpty(); }

signals:
    void wantRequest(int tag, const QString &cmd, bool raw);
    void wantSet(const QString &cmd);
    void wantUpload(const QByteArray &codes);
    void returnToScope();
    void applyMessage(const QString &message);
    void previewDataChanged();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    enum Tag { TFunc = 40, TFreq, TDuty, TProf, TLow, THigh, TDrive, TPath, TOut, TStart, TArbPoints, TArbData };
    struct Setting { Tag tag; QString value; QByteArray block = {}; };
    static const char *query(Tag tag);
    void readAll();
    double frequencyHz() const;
    void apply(bool returnToScope, bool outputOn);
    void sendNext();
    void finishApply(const QString &error = {});
    void updateOutput(const QString &state);
    void setOutputLed(bool lit);
    void updateWaveSources();
    void showSketch(bool on);
    void updateSketchControls();
    QByteArray sketchSeed() const;
    bool loadCsvWave(const QString &path);
    bool saveCsvWave(const QString &path);
    void replayCapture(int channel);
    struct ReplayCapture {
        QVector<float> volts;
        bool peak = false;
        double interval = 0.0;
    };

    bool m_active = false;
    bool m_outOn = false;
    bool m_returnToScope = false;
    int m_applyTag = TArbData;
    int m_arbPoints = 0;
    QByteArray m_loadedWave;
    QByteArray m_draftWave;
    QString m_meterModel;
    ReplayCapture m_capture[2];
    QPushButton *m_loadCsv = nullptr;
    QPushButton *m_sketchToggle = nullptr;
    QPushButton *m_sketchUndo = nullptr;
    QSpinBox *m_sketchPoints = nullptr;
    QLabel *m_sketchRate = nullptr;
    QWidget *m_scopePreview = nullptr;
    QWidget *m_sketchPage = nullptr;
    GeneratorSketch *m_sketch = nullptr;
    QPushButton *m_replay[2] = {nullptr, nullptr};
    int m_frequencyUnit = 0;
    QBoxLayout *m_columns = nullptr;
    QTimer *m_applyTimer = nullptr;
    QHash<int, QString> m_confirmed;
    QQueue<Setting> m_steps;
    QComboBox *m_shape = nullptr;
    QComboBox *m_unitChoice = nullptr;
    QDoubleSpinBox *m_freq = nullptr;
    QDoubleSpinBox *m_duty = nullptr;
    QComboBox *m_prof = nullptr;
    QSpinBox *m_low = nullptr;
    QSpinBox *m_high = nullptr;
    QComboBox *m_drive = nullptr;
    QLabel *m_path = nullptr;
    QComboBox *m_startup = nullptr;
    QPushButton *m_out = nullptr;
    InstrumentLed *m_outLed = nullptr;
    QPushButton *m_apply = nullptr;
};
