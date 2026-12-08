#pragma once

#include <QColor>
#include <QElapsedTimer>
#include <QVector>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class EyeView;
class WaterfallView;
class QLabel;
class QPushButton;
class QSpinBox;
struct WaveFrame;
class QStackedWidget;
class QTimer;

// One plot: x linear or log, y in dB (or degrees), one or two traces,
// a hover readout. Gaps (NaN y) break the line.
class AnalysisPlot : public QWidget {
    Q_OBJECT
public:
    explicit AnalysisPlot(QWidget *parent = nullptr, bool spectrum = false);
    struct Trace {
        QVector<double> x, y;
        QColor color;
        QString unit;          // "dBV", "dB", "deg"
        bool rightAxis = false; // phase on the right scale
        int channel = -1;       // spectrum channel, zero based
    };
    void setTraces(const QVector<Trace> &traces);
    void setLogX(bool on);
    void setTraceGlow(bool on) { m_traceGlow = on; update(); }
    void setMarker(double x, const QString &text); // NaN x: none
    void setEmptyText(const QString &text);
    void resetZoom();
    void setFollowPeak(bool on);
    void setPeakSpan(double hz);
    void clearCursor();

signals:
    void followPeakChanged(bool on);

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void leaveEvent(QEvent *) override;
    void wheelEvent(QWheelEvent *e) override;

private:
    double toX(double v, const QRectF &r) const;
    double fromX(double px, const QRectF &r) const;
    QRectF plotRect() const;
    void fitRange();
    void drawSpectrumCursor(QPainter &p, const QRectF &r);
    QVector<Trace> m_traces;
    const bool m_spectrum;
    bool m_logX = false;
    bool m_traceGlow = true;
    bool m_followPeak = true;
    double m_peakSpan = 0.0; // 0 uses the automatic peak window
    double m_dataMin = 0, m_dataMax = 1;
    double m_binWidth = 0;
    double m_x0 = 0, m_x1 = 1;
    double m_zoomMin = qQNaN(), m_zoomMax = qQNaN();
    double m_markerX = qQNaN();
    double m_cursorHz = qQNaN();
    QString m_markerText, m_empty;
    int m_hoverX = -1;
};

// Host-side analysis of USB captures, with support for firmware that exports
// its own spectrum or previously acquired sweep results.
class AnalysisPanel : public QWidget {
    Q_OBJECT
public:
    enum Page { Spectrum, Bode, Eye };
    explicit AnalysisPanel(QWidget *parent = nullptr);

    static constexpr int kTagFirst = 100; // a range per request kind, cycled: replies to
    static constexpr int kTagLast = 199;  // an earlier copy are told apart and dropped

    void setAvailable(bool spec, bool bode, bool menus = false, bool bodeControl = false);
    void setPage(Page page);
    void setTraceGlow(bool on) { m_fft->setTraceGlow(on); }
    void setActive(bool on);
    void setFrame(const WaveFrame &frame);
    void setSpectrumRecord(const WaveFrame &frame);
    void setBodeStatus(bool busy, const QString &message);
    void addBodePoint(double hz, double gain, double phase);
    bool sweepBusy() const { return m_sweepBusy; }
    void reset();                            // link closed: no data, old replies dropped
    void onReply(int tag, const QString &text, const QByteArray &raw);

signals:
    void fftCaptureChanged(bool on);
    void startSweep(double firstHz, double lastHz, int points);
    void cancelSweep();
    void wantRequest(int tag, const QString &cmd, bool raw, const QString &key); // FramePump::requestLatest
    void wantSet(const QString &command);

private:
    enum Kind { KSpec, KStat, KData, KindCount };
    static constexpr int kRange[KindCount][2] = {{100, 139}, {140, 169}, {170, 199}};
    static_assert(kRange[0][0] == kTagFirst && kRange[KindCount - 1][1] == kTagLast && kTagLast <= 255,
                  "tags fit FramePump::request's 8 bits and MainWindow's routing range");
    static_assert(kRange[1][0] == kRange[0][1] + 1 && kRange[2][0] == kRange[1][1] + 1, "contiguous ranges");
    // One outstanding request a kind: its tag, sent at most kBusyMs ago (a reply lost to a
    // timeout or resync must not stop the polling; its late reply no longer matches).
    static constexpr int kBusyMs = 3000;
    struct Pending { int tag = -1, next = 0; QElapsedTimer sent; };
    Pending m_req[KindCount];
    bool outstanding(Kind k) const { return m_req[k].tag >= 0 && m_req[k].sent.elapsed() < kBusyMs; }
    void send(Kind k, const QString &cmd, bool raw);
    void tick();
    void updateFftCapture();
    void updateSpectrum(const WaveFrame &frame, bool record);
    void updateEye(const WaveFrame &frame);
    void showSpectrum(const QByteArray &raw);
    void showBode(const QByteArray &raw);
    void syncFftAverage();
    void refreshMeterAnalysisControls();
    bool m_spec = false, m_bode = false, m_known = false, m_active = false;
    QString m_bodeHave;      // "sweep,measured" of the points shown
    QString m_bodeGen;       // ... their sweep
    int m_bodeBad = 0;       // ... their invalid points
    int m_bodeShown = 0;     // ... the points plotted
    QElapsedTimer m_fftDraw;
    QElapsedTimer m_fftRecordDraw;
    bool m_sweepBusy = false;
    bool m_localSweep = false;
    bool m_meterMenus = false, m_bodeControl = false, m_meterBodeRunning = false;
    int m_fftAverageTag = -1, m_nextFftAverageTag = 30;
    class QComboBox *m_fftAverage = nullptr;
    QPushButton *m_meterSweep = nullptr;
    class MeterControls *m_bodeSetup = nullptr;
    QList<QWidget *> m_desktopSweepFields;
    AnalysisPlot::Trace m_measuredGain, m_measuredPhase;
    QPushButton *m_sweep = nullptr;
    QSpinBox *m_firstHz = nullptr, *m_lastHz = nullptr, *m_points = nullptr;
    int m_specEmpty = 0;     // empty WAV:SPEC? answers in a row
    QStackedWidget *m_pages = nullptr;
    WaterfallView *m_waterfall = nullptr;
    QCheckBox *m_waterfallOn = nullptr;
    EyeView *m_eye = nullptr;
    QComboBox *m_eyeChannel = nullptr;
    QCheckBox *m_eyeAuto = nullptr;
    QDoubleSpinBox *m_eyePeriod = nullptr;
    QLabel *m_eyeInfo = nullptr;
    QElapsedTimer m_waterfallClock;
    QElapsedTimer m_eyeClock;
    double m_eyeDetected = 0.0;
    AnalysisPlot *m_fft = nullptr, *m_gain = nullptr;
    QLabel *m_fftInfo = nullptr, *m_bodeInfo = nullptr;
    QCheckBox *m_fftLog = nullptr;
    QTimer *m_timer = nullptr;
    int m_tick = 0;
};
