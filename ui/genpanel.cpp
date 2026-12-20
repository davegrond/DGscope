#include "core/replaywave.h"
#include "genpanel.h"
#include "instrumentled.h"
#include "core/framepump.h"

#include "theme.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QMouseEvent>
#include <QSaveFile>
#include <QtEndian>
#include <QSettings>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>
#include <QStackedWidget>

#include <algorithm>
#include <cmath>
#include <functional>
#include <iterator>

namespace {
// SOUR:FUNC? replies, in firmware shape order (src/scpi/generator.cpp).
enum class WaveShape { Sine, Square, Triangle, HalfSine, PositiveSine, Sawtooth };
struct ShapeChoice {
    const char *command;
    const char *label;
};
constexpr ShapeChoice kShapes[] = {
    {"SIN", "Sinus"}, {"SQU", "Blokgolf"}, {"TRI", "Driehoek"}, {"HALF", "Halve sinus"},
    {"POS", "Positieve sinus"}, {"RAMP", "Zaagtand"},
};
constexpr int kFirstPreset = int(std::size(kShapes));
constexpr int kPresetPoints = 200;
const char *const kPresetNames[] = {
    "Dalende zaagtand", "Dubbelgelijkgerichte sinus", "Puls 10%",
    "Trapsignaal", "Gedempte sinus", "Sinus met derde harmonische", "Sinus in stappen"
};
constexpr int kLoadedShape = kFirstPreset + int(std::size(kPresetNames));
constexpr int kAmplitudeStepPreset = kLoadedShape - 1;
constexpr int kDraftShape = kLoadedShape + 1;
constexpr int kCyclesInAmplitudePreset = 10;
constexpr int kMaxWavePoints = 1024;
constexpr int kMaxDacCode = 4095;

int codeAt(const QByteArray &wave, int index)
{
    return uchar(wave.at(2 * index)) | (int(uchar(wave.at(2 * index + 1))) << 8);
}

void setCode(QByteArray &wave, int index, int code)
{
    qToLittleEndian<quint16>(code, wave.data() + 2 * index);
}

double arbitraryFrequency(double requestedHz, int points)
{
    return qMax<qint64>(1, qRound64(requestedHz * points)) / double(points);
}

struct WaveLimits {
    int minPoints;
    int maxPoints;
    double nominalMaxRate;
};

WaveLimits waveLimits(const QString &model)
{
    if (model == QLatin1String("ZT706S"))
        return {20, 255, 200e6};
    if (model == QLatin1String("ZT703S"))
        return {2, kMaxWavePoints, 6.25e6};
    return {2, kMaxWavePoints, 0.0};
}

QByteArray resizedWave(const QByteArray &wave, int points)
{
    const int oldPoints = wave.size() / 2;
    if (oldPoints == points)
        return wave;
    QByteArray result(2 * points, '\0');
    for (int i = 0; i < points; ++i) {
        if (oldPoints == 0) {
            setCode(result, i, 2048);
            continue;
        }
        // A table represents one repeating period, including the final-to-first interval.
        const double position = double(i) * oldPoints / points;
        const int left = int(position);
        const int a = codeAt(wave, left);
        const int b = codeAt(wave, (left + 1) % oldPoints);
        setCode(result, i, qRound(a + (b - a) * (position - left)));
    }
    return result;
}

QByteArray presetCodes(int index)
{
    if (index < kFirstPreset || index >= kLoadedShape)
        return {};
    QByteArray codes(kPresetPoints * 2, '\0');
    constexpr double tau = 6.283185307179586;
    for (int i = 0; i < kPresetPoints; ++i) {
        const double phase = double(i) / kPresetPoints;
        double level = 0.0;
        switch (index - kFirstPreset) {
        case 0: level = 1.0 - phase; break;
        case 1: level = std::abs(std::sin(tau * phase / 2)); break;
        case 2: level = phase < 0.1 ? 1.0 : 0.0; break;
        case 3: level = std::floor(phase * 5) / 4; break;
        case 4: level = 0.5 + 0.5 * std::exp(-4 * phase) * std::sin(3 * tau * phase); break;
        case 5: level = 0.5 + 0.4 * std::sin(tau * phase) + 0.1 * std::sin(3 * tau * phase); break;
        case kAmplitudeStepPreset - kFirstPreset: {
            constexpr double amplitudes[] = {0.10, 0.18, 0.32, 0.56, 1.0};
            constexpr int samplesPerCycle = kPresetPoints / kCyclesInAmplitudePreset;
            static_assert(kCyclesInAmplitudePreset == 2 * std::size(amplitudes)
                          && kPresetPoints % kCyclesInAmplitudePreset == 0);
            const int step = i / (2 * samplesPerCycle);
            const double cyclePhase = double(i % samplesPerCycle) / samplesPerCycle;
            level = 0.5 + 0.5 * amplitudes[step] * std::sin(tau * cyclePhase);
            break;
        }
        }
        qToLittleEndian<quint16>(qBound(0, qRound(level * 4095), 4095), codes.data() + 2 * i);
    }
    return codes;
}

const char *const kProfs[] = {"DED", "LOW", "HIGH", "CUST"};
const char *const kProfNames[] = {"Specifiek voor golfvorm", "1 Vpp", "2,5 Vpp", "Aangepast"};
constexpr double kHzPerUnit[] = {1.0, 1000.0, 1000000.0};

class GeneratorFrequencyBox : public QDoubleSpinBox {
public:
    using QDoubleSpinBox::QDoubleSpinBox;

protected:
    bool event(QEvent *event) override
    {
        const bool handled = QDoubleSpinBox::event(event);
        // The themed spinbox can reserve the entire field for hidden step buttons.
        if (event->type() == QEvent::Resize || event->type() == QEvent::Show || event->type() == QEvent::StyleChange)
            lineEdit()->setGeometry(rect().adjusted(5, 1, -5, -1));
        return handled;
    }
};

class GeneratorPreview : public QWidget {
public:
    enum class Size { Compact, Panel, Scope };
    GeneratorPreview(const QComboBox *shape, const QDoubleSpinBox *duty,
                     const QDoubleSpinBox *frequency, const QComboBox *unit, const QByteArray &loadedWave,
                     const QByteArray &draftWave, QWidget *parent, Size size)
        : QWidget(parent), m_shape(shape), m_duty(duty), m_frequency(frequency), m_unit(unit),
          m_loadedWave(loadedWave), m_draftWave(draftWave), m_scope(size == Size::Scope)
    {
        setObjectName(QStringLiteral("generatorPreview"));
        switch (size) {
        case Size::Compact:
            setMinimumHeight(46);
            setMaximumHeight(58);
            setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
            break;
        case Size::Panel:
            setFixedHeight(164);
            break;
        case Size::Scope:
            setObjectName(QStringLiteral("generatorScopePreview"));
            setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            setMinimumHeight(200);
            break;
        }
        connect(shape, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                [this] { update(); });
        connect(duty, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
                [this] { update(); });
        connect(frequency, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
                [this] { update(); });
        connect(unit, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { update(); });
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        theme::drawInstrumentPlotBackground(painter, rect());
        const QRectF plot = height() < 70 ? QRectF(rect()).adjusted(8, 15, -8, -14)
                                               : QRectF(rect()).adjusted(14, 34, -14, -27);
        const int index = m_shape->currentIndex();
        if (plot.isEmpty() || index < 0)
            return;

        painter.setPen(QPen(theme::color(theme::kInstrumentPlotGrid), 1));
        for (int i = 1; i < 8; ++i) {
            const double x = plot.left() + i * plot.width() / 8;
            painter.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
        }
        for (int i = 1; i < 4; ++i) {
            const double y = plot.top() + i * plot.height() / 4;
            painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        }
        painter.setPen(QPen(theme::color(theme::kInstrumentPlotFrame), 1));
        painter.drawRect(plot);

        const QByteArray codes = index == kDraftShape ? m_draftWave
                               : index == kLoadedShape ? m_loadedWave : presetCodes(index);
        const WaveShape shape = WaveShape(index);
        const double duty = m_duty->value() / 100.0;
        constexpr double pi = 3.14159265358979323846;
        constexpr int samplesPerPeriod = 96;
        QPainterPath path;
        const bool amplitudeSteps = index == kAmplitudeStepPreset;
        if (amplitudeSteps && m_scope) {
            painter.setPen(QPen(theme::color(0x3b, 0x50, 0x6e, 165), 1.0, Qt::DashLine));
            constexpr int stages = kCyclesInAmplitudePreset / 2;
            for (int step = 1; step < stages; ++step) {
                const double x = plot.left() + step * plot.width() / stages;
                painter.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
            }
        }
        const int repeats = amplitudeSteps ? 1 : 2;
        for (int period = 0; period < repeats; ++period) {
            const auto position = [&](double phase, double level) {
                return QPointF(plot.left() + (period + phase) * plot.width() / repeats,
                               plot.bottom() - level * plot.height());
            };
            const auto point = [&](double phase, double level) {
                const QPointF pos = position(phase, level);
                if (period == 0 && phase == 0.0)
                    path.moveTo(pos);
                else
                    path.lineTo(pos);
            };
            if (index >= kFirstPreset) {
                const int points = codes.size() / 2;
                const auto sampleLevel = [&](int sample) { return codeAt(codes, sample) / double(kMaxDacCode); };
                if (amplitudeSteps && points > 2) {
                    // Draw a smooth curve through the actual DAC samples. Keep
                    // the uploaded table and the other presets' edges intact.
                    const auto samplePoint = [&](int sample) {
                        return position(double(sample) / points, sampleLevel((sample + points) % points));
                    };
                    path.moveTo(samplePoint(0));
                    for (int i = 0; i < points; ++i) {
                        const QPointF start = samplePoint(i);
                        const QPointF end = samplePoint(i + 1);
                        path.cubicTo(start + (end - samplePoint(i - 1)) / 6.0,
                                     end - (samplePoint(i + 2) - start) / 6.0, end);
                    }
                    continue;
                }
                double level = 0.0;
                for (int i = 0; i < points; ++i) {
                    const double phase = double(i) / points;
                    if (i > 0)
                        point(phase, level);
                    level = sampleLevel(i);
                    point(phase, level);
                }
                if (points > 0)
                    point(1.0, level);
                continue;
            }
            switch (shape) {
            case WaveShape::Square:
                point(0.0, 1.0);
                point(duty, 1.0);
                point(duty, 0.0);
                point(1.0, 0.0);
                break;
            case WaveShape::Triangle:
                point(0.0, 0.0);
                point(0.5, 1.0);
                point(1.0, 0.0);
                break;
            case WaveShape::Sawtooth:
                point(0.0, 0.0);
                point(1.0, 1.0);
                break;
            case WaveShape::Sine:
            case WaveShape::HalfSine:
            case WaveShape::PositiveSine:
                for (int i = 0; i <= samplesPerPeriod; ++i) {
                    const double phase = double(i) / samplesPerPeriod;
                    const double sine = std::sin(2.0 * pi * phase);
                    const double level = shape == WaveShape::Sine ? 0.5 + 0.5 * sine
                                       : shape == WaveShape::HalfSine ? std::max(0.0, sine)
                                                                  : std::sin(pi * phase);
                    point(phase, level);
                }
                break;
            }
        }
        painter.setRenderHint(QPainter::Antialiasing);
        const QColor generatorColor = theme::color("#e879c9");
        painter.setPen(QPen(generatorColor, 2.0));
        painter.drawPath(path);

        const double hz = m_frequency->value() * kHzPerUnit[m_unit->currentIndex()];
        painter.setPen(theme::color(0xe2, 0xe8, 0xf0));
        QFont heading = painter.font();
        heading.setBold(true);
        const bool compact = height() < 70;
        if (compact)
            heading.setPixelSize(10);
        else if (m_scope)
            heading.setPixelSize(14);
        painter.setFont(heading);
        const auto frequencyText = [&](double value) {
            return locale().toString(value, 'g', 9) + QLatin1Char(' ') + m_unit->currentText();
        };
        const QRectF title(plot.left(), compact ? 1 : 6, plot.width(), compact ? 13 : 23);
        const QString frequency = frequencyText(m_frequency->value());
        painter.drawText(title, Qt::AlignLeft | Qt::AlignVCenter,
                         amplitudeSteps ? tr("Reeks %1").arg(frequency) : frequency);
        if (amplitudeSteps)
            painter.drawText(title, Qt::AlignRight | Qt::AlignVCenter,
                             tr("Sinus %1").arg(frequencyText(m_frequency->value() * kCyclesInAmplitudePreset)));
        if (m_scope && title.width() > 420) {
            painter.setPen(generatorColor);
            const QString name = painter.fontMetrics().elidedText(m_shape->currentText(), Qt::ElideRight,
                                                                   int(title.width() / 2));
            painter.drawText(title, Qt::AlignCenter, name);
        }
        painter.setFont(compact ? heading : font());
        painter.setPen(theme::color(0x94, 0xa3, 0xb8));
        const QRectF axis(plot.left(), plot.bottom() + (compact ? 1 : theme::kPlotLabelGap),
                          plot.width(), compact ? 13 : 18);
        const double span = repeats / hz;
        struct TimeUnit { double seconds; QString label; };
        const TimeUnit units[] = {{1.0, QStringLiteral("s")}, {1e-3, QStringLiteral("ms")},
                                 {1e-6, QStringLiteral("µs")}, {1e-9, QStringLiteral("ns")}};
        const TimeUnit *unit = &units[3];
        for (const auto &candidate : units) {
            if (span >= candidate.seconds) {
                unit = &candidate;
                break;
            }
        }
        const auto time = [&](double seconds) {
            return locale().toString(seconds / unit->seconds, 'g', 4) + QLatin1Char(' ') + unit->label;
        };
        painter.drawText(axis, Qt::AlignLeft | Qt::AlignVCenter, time(0));
        painter.drawText(axis, Qt::AlignHCenter | Qt::AlignVCenter, time(span / 2));
        painter.drawText(axis, Qt::AlignRight | Qt::AlignVCenter, time(span));
    }

private:
    const QComboBox *m_shape;
    const QDoubleSpinBox *m_duty;
    const QDoubleSpinBox *m_frequency;
    const QComboBox *m_unit;
    const QByteArray &m_loadedWave;
    const QByteArray &m_draftWave;
    bool m_scope;
};
} // namespace

class GeneratorSketch final : public QWidget {
public:
    GeneratorSketch(QWidget *parent, std::function<void(const QByteArray &)> changed)
        : QWidget(parent), m_changed(std::move(changed))
    {
        setObjectName(QStringLiteral("generatorSketchCanvas"));
        setFixedHeight(290);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setCursor(Qt::CrossCursor);
        setMouseTracking(true);
    }

    const QByteArray &wave() const { return m_wave; }
    bool canUndo() const { return !m_history.isEmpty(); }

    void setWave(const QByteArray &wave, bool undoable = false)
    {
        if (undoable && wave != m_wave)
            remember();
        if (!undoable)
            m_history.clear();
        resetGesture();
        m_wave = wave;
        update();
    }

    void setLineMode(bool lineMode)
    {
        m_lineMode = lineMode;
        resetGesture();
        update();
    }

    void resample(int points) { replaceWave(resizedWave(m_wave, points)); }
    void clearWave() { replaceWave(resizedWave({}, m_wave.size() / 2)); }

    void undo()
    {
        if (m_history.isEmpty())
            return;
        resetGesture();
        m_wave = m_history.takeLast();
        notifyChange();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        theme::drawInstrumentPlotBackground(painter, rect());
        const QRectF plot = plotRect();
        painter.setPen(QPen(theme::color(theme::kInstrumentPlotGrid), 1));
        for (int i = 1; i < 8; ++i) {
            const double x = plot.left() + i * plot.width() / 8;
            painter.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
        }
        for (int i = 1; i < 4; ++i) {
            const double y = plot.top() + i * plot.height() / 4;
            painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        }
        painter.setPen(QPen(theme::color(theme::kInstrumentPlotFrame), 1));
        painter.drawRect(plot);
        painter.setPen(theme::color("#94a3b8"));
        const auto label = [&](double y, const QString &text) {
            painter.drawText(QRectF(1, y - 10, plot.left() - 6, 20), Qt::AlignRight | Qt::AlignVCenter, text);
        };
        label(plot.top(), QStringLiteral("4095"));
        label(plot.center().y(), QStringLiteral("2048"));
        label(plot.bottom(), QStringLiteral("0"));
        const int count = m_wave.size() / 2;
        if (count < 2)
            return;
        const auto toPixel = [plot, count](QPoint sample) {
            return QPointF(plot.left() + sample.x() * plot.width() / (count - 1),
                           plot.bottom() - sample.y() * plot.height() / kMaxDacCode);
        };
        painter.setRenderHint(QPainter::Antialiasing);
        const QColor ink = theme::color("#e879c9");
        painter.setPen(QPen(ink, 2));
        QPolygonF points;
        points.reserve(count);
        for (int i = 0; i < count; ++i)
            points.append(toPixel(QPoint(i, codeAt(m_wave, i))));
        painter.drawPolyline(points);
        if (m_anchor.x() >= 0) {
            painter.setPen(QPen(ink, 1, Qt::DashLine));
            painter.drawLine(toPixel(m_anchor), toPixel(m_cursor));
            painter.drawEllipse(toPixel(m_anchor), 3, 3);
        }
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() != Qt::LeftButton || m_wave.size() < 4 || !plotRect().contains(mousePosition(event)))
            return;
        const QPoint point = toSample(mousePosition(event));
        m_cursor = point;
        if (m_lineMode) {
            if (m_anchor.x() >= 0) {
                commitLine(point);
            } else {
                m_anchor = point;
                m_pressPosition = mousePosition(event);
                m_pressed = true;
                update();
            }
            return;
        }
        m_pressed = true;
        m_beforeStroke = m_wave;
        m_last = point;
        paintSegment(point, point);
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (m_wave.size() < 4)
            return;
        m_cursor = toSample(mousePosition(event));
        if (!m_lineMode && m_pressed && event->buttons().testFlag(Qt::LeftButton)) {
            paintSegment(m_last, m_cursor);
            m_last = m_cursor;
        } else if (m_anchor.x() >= 0) {
            update();
        }
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (event->button() != Qt::LeftButton || !m_pressed)
            return;
        m_pressed = false;
        const QPoint point = toSample(mousePosition(event));
        if (m_lineMode) {
            if ((mousePosition(event) - m_pressPosition).manhattanLength() >= 4)
                commitLine(point);
        } else {
            paintSegment(m_last, point);
            const auto before = std::move(m_beforeStroke);
            if (before != m_wave) {
                remember(before);
                notifyChange();
            }
        }
    }

private:
    QRectF plotRect() const { return QRectF(rect()).adjusted(45, 14, -14, -14); }

    static QPointF mousePosition(const QMouseEvent *event)
    {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        return event->position();
#else
        return event->localPos();
#endif
    }

    QPoint toSample(const QPointF &point) const
    {
        const QRectF plot = plotRect();
        const double x = qBound(0.0, (point.x() - plot.left()) / plot.width(), 1.0);
        const double y = qBound(0.0, (plot.bottom() - point.y()) / plot.height(), 1.0);
        return QPoint(qRound(x * (m_wave.size() / 2 - 1)), qRound(y * kMaxDacCode));
    }

    void paintSegment(QPoint start, QPoint end)
    {
        if (start.x() == end.x()) {
            setCode(m_wave, end.x(), end.y());
        } else {
            if (start.x() > end.x())
                std::swap(start, end);
            const double slope = double(end.y() - start.y()) / (end.x() - start.x());
            for (int x = start.x(); x <= end.x(); ++x)
                setCode(m_wave, x, qRound(start.y() + slope * (x - start.x())));
        }
        update();
    }

    void commitLine(QPoint end)
    {
        const QByteArray before = m_wave;
        paintSegment(m_anchor, end);
        resetGesture();
        if (before != m_wave) {
            remember(before);
            notifyChange();
        }
    }

    void replaceWave(const QByteArray &wave)
    {
        if (wave != m_wave) {
            setWave(wave, true);
            notifyChange();
        }
    }

    void remember() { remember(m_wave); }

    void remember(const QByteArray &wave)
    {
        if (m_history.size() == 32)
            m_history.removeFirst();
        m_history.append(wave);
    }

    void resetGesture()
    {
        m_pressed = false;
        m_anchor = QPoint(-1, 0);
        m_beforeStroke.clear();
    }

    void notifyChange()
    {
        m_changed(m_wave);
        update();
    }

    std::function<void(const QByteArray &)> m_changed;
    QByteArray m_wave;
    QByteArray m_beforeStroke;
    QVector<QByteArray> m_history;
    QPoint m_anchor{-1, 0};
    QPoint m_cursor;
    QPoint m_last;
    QPointF m_pressPosition;
    bool m_lineMode = false;
    bool m_pressed = false;
};

GenPanel::GenPanel(QWidget *parent, bool compact, bool embeddedPreview)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("genPanel"));
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    if (compact)
        root->setSpacing(2);
    auto *left = new QVBoxLayout;
    auto *right = new QVBoxLayout;
    m_apply = new QPushButton(tr("SET"), this);
    m_apply->setObjectName(QStringLiteral("generatorSet"));
    m_apply->setMinimumWidth(76);
    m_apply->setProperty("mainAction", true);
    m_apply->setToolTip(tr("Zet de uitgang aan met deze instellingen en start de oscilloscoop met automatische schaling."));
    connect(m_apply, &QPushButton::clicked, this, [this] { apply(true, true); });
    m_applyTimer = new QTimer(this);
    m_applyTimer->setSingleShot(true);
    connect(m_applyTimer, &QTimer::timeout, this, [this] {
        finishApply(tr("De generator bevestigt de instelling niet. Controleer de uitgang en probeer SET opnieuw."));
    });
    const bool wideControls = compact && !embeddedPreview;
    QScrollArea *scroll = nullptr;
    QWidget *surface = nullptr;
    QHBoxLayout *signalHeader = nullptr;
    if (wideControls) {
        root->setSpacing(8);
        signalHeader = new QHBoxLayout;
        auto *signalHeading = new QLabel(tr("Signaal"), this);
        signalHeading->setProperty("cls", QStringLiteral("cardTitle"));
        signalHeader->addWidget(signalHeading);
        signalHeader->addStretch();
        m_outLed = new InstrumentLed(this, InstrumentLed::Accent::Running);
        m_outLed->setObjectName(QStringLiteral("generatorOutputLed"));
        signalHeader->addWidget(m_outLed, 0, Qt::AlignVCenter);
        signalHeader->addWidget(m_apply);
        root->addLayout(signalHeader);
        root->addLayout(left);

        auto *outputHeading = new QLabel(tr("Uitgangsinstellingen"), this);
        outputHeading->setProperty("cls", QStringLiteral("cardTitle"));
        right->addWidget(outputHeading);
        root->addLayout(right);
    } else if (compact) {
        auto *pages = new QStackedWidget(this);
        auto *signalPage = new QWidget(pages);
        auto *outputPage = new QWidget(pages);
        signalPage->setLayout(left);
        outputPage->setLayout(right);
        pages->addWidget(signalPage);
        pages->addWidget(outputPage);
        auto *tabs = new QHBoxLayout;
        auto *signalButton = new QPushButton(tr("Signaal"), this);
        auto *outputButton = new QPushButton(tr("Uitgangsinstellingen"), this);
        for (auto *button : {signalButton, outputButton}) {
            button->setCheckable(true);
            button->setProperty("pageSelector", true);
        }
        tabs->addWidget(signalButton);
        tabs->addWidget(outputButton);
        tabs->addStretch();
        tabs->addWidget(m_apply);
        connect(signalButton, &QPushButton::clicked, pages, [pages, signalButton] {
            pages->setCurrentIndex(0);
            signalButton->setChecked(true);
        });
        connect(outputButton, &QPushButton::clicked, pages, [pages, outputButton] {
            pages->setCurrentIndex(1);
            outputButton->setChecked(true);
        });
        pages->setCurrentIndex(qBound(0, QSettings().value(QStringLiteral("generator/page"), 0).toInt(), 1));
        signalButton->setChecked(pages->currentIndex() == 0);
        outputButton->setChecked(pages->currentIndex() == 1);
        connect(pages, &QStackedWidget::currentChanged, this, [signalButton, outputButton](int page) {
            signalButton->setChecked(page == 0);
            outputButton->setChecked(page == 1);
        });
        connect(pages, &QStackedWidget::currentChanged, this, [](int page) {
            QSettings().setValue(QStringLiteral("generator/page"), page);
        });
        root->addLayout(tabs);
        root->addWidget(pages);
        for (auto *layout : {left, right}) {
            layout->setContentsMargins(0, 0, 0, 0);
            layout->setSpacing(1);
        }
    } else {
        scroll = new QScrollArea(this);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidgetResizable(true);
        scroll->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
        root->addWidget(scroll);
        surface = new QWidget;
        surface->setObjectName(QStringLiteral("generatorSurface"));
        surface->setAttribute(Qt::WA_StyledBackground, true);
        surface->setMaximumWidth(1120);
        auto *page = new QVBoxLayout(surface);
        page->setContentsMargins(20, 18, 20, 18);
        auto *body = new QWidget(surface);
        page->addWidget(body);
        page->addStretch();
        m_columns = new QBoxLayout(QBoxLayout::LeftToRight, body);
        m_columns->setContentsMargins(0, 0, 0, 0);
        m_columns->setSpacing(16);
        left->setSpacing(16);
        right->setSpacing(16);
        m_columns->addLayout(left, 4);
        m_columns->addLayout(right, 6);
        root->addWidget(m_apply, 0, Qt::AlignRight);
    }

    const auto makeCard = [compact](const QString &name, QVBoxLayout *column) {
        auto *card = new QFrame;
        card->setObjectName(QStringLiteral("card"));
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(compact ? 5 : 16, compact ? 2 : 14, compact ? 5 : 16, compact ? 2 : 14);
        layout->setSpacing(compact ? 5 : 12);
        auto *title = new QLabel(name, card);
        title->setProperty("cls", QStringLiteral("cardTitle"));
        if (!compact)
            layout->addWidget(title);
        else
            title->hide();
        column->addWidget(card);
        return layout;
    };
    const auto makeForm = [compact](QBoxLayout *card, int stretch = 0) {
        auto *form = new QFormLayout;
        form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        form->setHorizontalSpacing(compact ? 4 : 12);
        form->setVerticalSpacing(compact ? 5 : 10);
        card->addLayout(form, stretch);
        return form;
    };

    auto *signal = makeCard(tr("Signaal"), left);
    auto *form = makeForm(signal);
    auto *output = compact ? signal : makeCard(tr("Uitgang"), left);

    m_out = new QPushButton(tr("Uitgang onbekend"), this);
    m_out->setObjectName(QStringLiteral("generatorOutput"));
    m_out->setCheckable(true);
    m_out->setMinimumHeight(compact ? 22 : 34);
    connect(m_out, &QPushButton::clicked, this,
            [this](bool on) {
        m_out->setChecked(m_outOn);
        apply(false, on);
    });
    if (wideControls)
        signalHeader->insertWidget(signalHeader->count() - 1, m_out);
    else if (!compact)
        output->addWidget(m_out);

    m_shape = new QComboBox(this);
    m_shape->setObjectName(QStringLiteral("generatorShape"));
    m_shape->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_shape->setMinimumContentsLength(8);
    for (const auto &shape : kShapes)
        m_shape->addItem(tr(shape.label), QString::fromLatin1(shape.command));
    if (!compact)
        form->addRow(tr("Golfvorm"), m_shape);

    m_freq = new GeneratorFrequencyBox(this);
    m_freq->setObjectName(QStringLiteral("generatorFrequency"));
    m_freq->setDecimals(3);
    m_freq->setRange(0.001, 10e6);
    m_freq->setValue(1000.0);
    m_freq->setKeyboardTracking(false);
    m_freq->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_freq->setStepType(QAbstractSpinBox::AdaptiveDecimalStepType);
    m_freq->setMinimumHeight(compact ? 27 : 34);
    m_freq->setAlignment(Qt::AlignCenter);
    if (compact) {
        QFont font = m_freq->font();
        font.setPixelSize(wideControls ? 17 : 11);
        m_freq->setFont(font);
        if (auto *editor = m_freq->findChild<QLineEdit *>())
            editor->setTextMargins(0, 0, 0, 0);
    }
    const auto updateFrequencyTip = [this] {
        m_freq->setToolTip(m_shape->currentIndex() == kAmplitudeStepPreset
            ? tr("Herhalingsfrequentie van de hele reeks. De sinusfrequentie is tien keer zo hoog.")
            : tr("Uitgangsfrequentie. Het maximum hangt af van de golfvorm. Boven 200 kHz is de "
                 "sinusfrequentie alleen in vaste stappen instelbaar."));
    };
    updateFrequencyTip();
    connect(m_shape, QOverload<int>::of(&QComboBox::currentIndexChanged), m_freq, updateFrequencyTip);

    auto *frequencyRow = new QHBoxLayout;
    frequencyRow->setSpacing(compact ? 2 : 6);
    auto *unit = m_unitChoice = new QComboBox(this);
    unit->setObjectName(QStringLiteral("generatorFrequencyUnit"));
    unit->addItems({QStringLiteral("Hz"), QStringLiteral("kHz"), QStringLiteral("MHz")});
    unit->setAccessibleName(tr("Frequentie-eenheid"));
    unit->setMinimumHeight(compact ? 22 : 34);
    connect(unit, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int index) {
        if (index < 0)
            return;
        const double hz = frequencyHz();
        m_frequencyUnit = index;
        const double factor = kHzPerUnit[index];
        const QSignalBlocker block(m_freq);
        m_freq->setDecimals(3 + 3 * index);
        m_freq->setRange(0.001 / factor, 10e6 / factor);
        m_freq->setValue(hz / factor);
        QSettings().setValue(QStringLiteral("generator/frequencyUnit"), index);
    });
    unit->setCurrentIndex(qBound(0, QSettings().value(QStringLiteral("generator/frequencyUnit"), 0).toInt(), 2));
    auto *lower = new QPushButton(QStringLiteral("\u25BC"), this);
    auto *raise = new QPushButton(QStringLiteral("\u25B2"), this);
    lower->setObjectName(QStringLiteral("generatorFrequencyDown"));
    raise->setObjectName(QStringLiteral("generatorFrequencyUp"));
    lower->setAccessibleName(tr("Frequentie verlagen"));
    raise->setAccessibleName(tr("Frequentie verhogen"));
    for (auto *arrow : {lower, raise}) {
        arrow->setProperty("instrumentStep", true);
        arrow->setFixedSize(compact ? 24 : 38, compact ? 24 : 34);
        arrow->setAutoRepeat(true);
        arrow->setAutoRepeatInterval(80);
        arrow->setToolTip(arrow->accessibleName() + tr(". Houd ingedrukt om door te stappen."));
    }
    connect(lower, &QPushButton::clicked, m_freq, &QDoubleSpinBox::stepDown);
    connect(raise, &QPushButton::clicked, m_freq, &QDoubleSpinBox::stepUp);
    frequencyRow->addWidget(m_freq, 1);
    frequencyRow->addWidget(unit);
    frequencyRow->addWidget(lower);
    frequencyRow->addWidget(raise);
    if (!compact)
        form->addRow(tr("Frequentie"), frequencyRow);

    m_duty = new QDoubleSpinBox(this);
    m_duty->setAlignment(Qt::AlignCenter);
    m_duty->setDecimals(1);
    m_duty->setRange(0.1, 99.9);
    m_duty->setValue(50.0);
    m_duty->setSuffix(QStringLiteral(" %"));
    m_duty->setKeyboardTracking(false);
    m_duty->setToolTip(tr("Alleen voor blokgolven en pulsen"));
    if (compact) {
        auto *shapeRow = new QHBoxLayout;
        shapeRow->setSpacing(4);
        m_shape->setAccessibleName(tr("Golfvorm"));
        m_duty->setAccessibleName(tr("Pulsbreedte"));
        if (wideControls) {
            shapeRow->setSpacing(8);
            shapeRow->addWidget(new QLabel(tr("Golfvorm"), this));
            m_shape->setMinimumWidth(172);
            m_shape->setMaximumWidth(320);
            m_freq->setMinimumWidth(106);
            m_freq->setMaximumWidth(162);
        }
        shapeRow->addWidget(m_shape, 1);
        if (wideControls) {
            shapeRow->addSpacing(10);
            shapeRow->addWidget(new QLabel(tr("Frequentie"), this));
            shapeRow->addLayout(frequencyRow);
            shapeRow->addSpacing(10);
        }
        auto *dutyLabel = new QLabel(tr("Puls"), this);
        shapeRow->addWidget(dutyLabel);
        shapeRow->addWidget(m_duty);
        connect(m_shape, QOverload<int>::of(&QComboBox::currentIndexChanged), dutyLabel,
                [this, dutyLabel](int index) {
            const bool showDuty = index == int(::WaveShape::Square);
            dutyLabel->setVisible(showDuty);
            m_duty->setVisible(showDuty);
        });
        dutyLabel->setVisible(m_shape->currentIndex() == int(::WaveShape::Square));
        m_duty->setVisible(m_shape->currentIndex() == int(::WaveShape::Square));
        if (wideControls)
            shapeRow->addStretch();
        form->addRow(shapeRow);
        if (!wideControls)
            form->addRow(tr("Frequentie"), frequencyRow);
    } else {
        form->addRow(tr("Pulsbreedte"), m_duty);
    }

    auto *sourceRow = new QHBoxLayout;
    sourceRow->setSpacing(wideControls ? 8 : 5);
    if (wideControls)
        sourceRow->addWidget(new QLabel(tr("Golfvorm laden"), this));
    m_loadCsv = new QPushButton(tr("CSV laden"), this);
    m_loadCsv->setObjectName(QStringLiteral("generatorLoadCsv"));
    m_loadCsv->setToolTip(tr("Laad een OpenOSC-golftabel met één DAC-code van 0 tot 4095 per regel."));
    connect(m_loadCsv, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(this, tr("Golfvorm laden"), {}, tr("CSV (*.csv)"));
        if (!path.isEmpty())
            loadCsvWave(path);
    });
    sourceRow->addWidget(m_loadCsv);
    m_sketchToggle = new QPushButton(tr("Golfvorm tekenen"), this);
    m_sketchToggle->setObjectName(QStringLiteral("generatorSketchToggle"));
    m_sketchToggle->setCheckable(true);
    m_sketchToggle->setToolTip(tr("Bewerk één periode in het golfscherm van de generator."));
    m_sketchToggle->hide();
    connect(m_sketchToggle, &QPushButton::toggled, this, &GenPanel::showSketch);
    sourceRow->addWidget(m_sketchToggle);
    for (int c = 0; c < 2; ++c) {
        m_replay[c] = new QPushButton(tr("CH%1 afspelen").arg(c + 1), this);
        m_replay[c]->setObjectName(QStringLiteral("generatorReplayCh%1").arg(c + 1));
        m_replay[c]->setToolTip(tr("Zet de laatste scope-opname van CH%1 om naar een golftabel. "
                                  "De spanning wordt herschaald naar het DAC-bereik.").arg(c + 1));
        connect(m_replay[c], &QPushButton::clicked, this, [this, c] { replayCapture(c); });
        sourceRow->addWidget(m_replay[c]);
    }
    sourceRow->addStretch();
    form->addRow(sourceRow);
    updateWaveSources();

    if (embeddedPreview) {
        auto *previewCard = compact ? signal : makeCard(tr("Voorbeeld golfvorm"), right);
        auto *preview = new GeneratorPreview(m_shape, m_duty, m_freq, unit, m_loadedWave, m_draftWave, this,
                                             compact ? GeneratorPreview::Size::Compact : GeneratorPreview::Size::Panel);
        preview->setAccessibleName(tr("Voorbeeld golfvorm"));
        connect(this, &GenPanel::previewDataChanged, preview, qOverload<>(&QWidget::update));
        previewCard->addWidget(preview);
    }
    if (compact && !wideControls) {
        output->addSpacing(3);
        output->addWidget(m_out, 0, Qt::AlignRight);
    }

    auto *settings = makeCard(tr("Uitgangsinstellingen"), right);
    QFormLayout *outputOptions = nullptr;
    if (wideControls) {
        auto *columns = new QHBoxLayout;
        columns->setSpacing(24);
        form = makeForm(columns, 1);
        outputOptions = makeForm(columns, 1);
        columns->addStretch(1);
        settings->addLayout(columns);
    } else {
        form = makeForm(settings);
        outputOptions = form;
    }
    m_prof = new QComboBox(this);
    for (const char *n : kProfNames)
        m_prof->addItem(tr(n));
    m_prof->setToolTip(tr("De waarden in Vpp zijn nominale uitgangsniveaus. Bij Aangepast stel je de DAC-codes zelf in."));
    form->addRow(tr("Niveau"), m_prof);

    auto *codes = new QHBoxLayout;
    m_low = new QSpinBox(this);
    m_low->setAccessibleName(tr("Lage DAC-code"));
    m_high = new QSpinBox(this);
    m_high->setAccessibleName(tr("Hoge DAC-code"));
    for (QSpinBox *s : {m_low, m_high}) {
        s->setAlignment(Qt::AlignCenter);
        s->setRange(0, 4095);
        s->setKeyboardTracking(false);
        codes->addWidget(s);
    }
    codes->addStretch(1);
    m_low->setToolTip(tr("Lage DAC-code van 0 tot 4095. Kiest het profiel Aangepast."));
    m_high->setToolTip(tr("Hoge DAC-code van 0 tot 4095. Kiest het profiel Aangepast."));
    for (auto *spin : {m_low, m_high})
        connect(spin, QOverload<int>::of(&QSpinBox::valueChanged), this,
                [this] { m_prof->setCurrentIndex(3); });
    form->addRow(tr("Codes laag / hoog"), codes);

    m_drive = new QComboBox(this);
    m_drive->addItems({tr("Standaard"), tr("PWM")});
    m_drive->setToolTip(tr("Blokgolfuitgang. Standaard gebruikt de meter DAC onder 1 kHz en PWM vanaf 1 kHz."));
    m_path = new QLabel(QStringLiteral("--"), this);
    m_path->setProperty("cls", QStringLiteral("val"));
    m_path->setAlignment(Qt::AlignCenter);
    if (compact)
        m_path->setFixedHeight(21);
    m_path->setToolTip(tr("Uitgang die de meter gebruikt"));
    if (wideControls)
        m_path->setFixedWidth(72);
    outputOptions->addRow(tr("Blokgolfuitgang"), m_drive);
    outputOptions->addRow(tr("Uitgangspad"), m_path);

    m_startup = new QComboBox(this);
    m_startup->addItems({tr("Uit"), tr("Vorige stand herstellen")});
    m_startup->setToolTip(tr("Stand van de uitgang bij het openen van de generator"));
    outputOptions->addRow(tr("Bij starten"), m_startup);

    auto *note = new QLabel(tr("De uitgang blijft actief als je de app afsluit of de verbinding verbreekt. "
                               "Zet de uitgang hier of op de meter uit."),
                            this);
    note->setProperty("cls", QStringLiteral("dim"));
    note->setWordWrap(true);
    if (compact) {
        m_out->setToolTip(note->text());
        note->hide();
    } else {
        output->addWidget(note);
    }
    left->addStretch();
    right->addStretch();
    if (scroll)
        scroll->setWidget(surface);
}

void GenPanel::addScopePreview(QVBoxLayout *layout)
{
    auto *parent = layout->parentWidget();
    auto *preview = new GeneratorPreview(m_shape, m_duty, m_freq, m_unitChoice, m_loadedWave, m_draftWave,
                                         parent, GeneratorPreview::Size::Scope);
    m_scopePreview = preview;
    auto *summary = new QLabel(parent);
    summary->setAlignment(Qt::AlignCenter);
    summary->setStyleSheet(QStringLiteral("font-size: 17px; font-weight: bold;"));
    layout->addWidget(summary);
    const auto refresh = [this, summary] {
        const bool changed = (m_confirmed.contains(TFunc) && m_shape->currentData().isValid()
                && m_confirmed.value(TFunc) != m_shape->currentData().toString())
            || (m_confirmed.contains(TFreq)
            && m_confirmed.value(TFreq) != QString::number(frequencyHz(), 'f', 3))
            || (!m_duty->isHidden() && m_confirmed.contains(TDuty)
                && m_confirmed.value(TDuty) != QString::number(m_duty->value(), 'f', 1));
        summary->setText(tr("Voorbeeld") + QStringLiteral("   %1 %2").arg(m_freq->text(), m_unitChoice->currentText())
            + (!m_duty->isHidden() ? QStringLiteral("   ·   ") + m_duty->text() : QString())
            + QStringLiteral("     |     ") + m_out->text()
            + (changed ? tr("   ·   Wijziging nog niet toegepast") : QString()));
    };
    connect(m_freq, qOverload<double>(&QDoubleSpinBox::valueChanged), summary, refresh);
    connect(m_duty, qOverload<double>(&QDoubleSpinBox::valueChanged), summary, refresh);
    connect(m_unitChoice, &QComboBox::currentTextChanged, summary, refresh);
    connect(m_shape, &QComboBox::currentTextChanged, summary, refresh);
    connect(this, &GenPanel::previewDataChanged, summary, refresh);
    connect(this, &GenPanel::applyMessage, summary, refresh);
    refresh();
    preview->setAccessibleName(tr("Voorbeeld van de generatorgolf"));
    connect(this, &GenPanel::previewDataChanged, preview, qOverload<>(&QWidget::update));
    layout->addWidget(preview, 1);

    m_sketchPage = new QWidget(parent);
    auto *editor = new QVBoxLayout(m_sketchPage);
    editor->setContentsMargins(0, 0, 0, 0);
    editor->setSpacing(6);
    m_sketch = new GeneratorSketch(m_sketchPage, [this](const QByteArray &wave) {
        selectDraftWave(wave, tr("Eigen golfvorm"));
        updateSketchControls();
    });
    m_sketch->setAccessibleName(tr("Golfvorm tekenen"));
    editor->addWidget(m_sketch);
    auto *tools = new QHBoxLayout;
    tools->setSpacing(6);
    const auto button = [this, tools](const QString &text, const char *name) {
        auto *control = new QPushButton(text, m_sketchPage);
        control->setObjectName(QString::fromLatin1(name));
        tools->addWidget(control);
        return control;
    };
    auto *freehand = button(tr("Vrij tekenen"), "generatorSketchFreehand");
    auto *line = button(tr("Lijn"), "generatorSketchLine");
    auto *modes = new QButtonGroup(m_sketchPage);
    for (auto *mode : {freehand, line}) {
        mode->setCheckable(true);
        modes->addButton(mode);
    }
    freehand->setChecked(true);
    connect(line, &QPushButton::toggled, m_sketch, &GeneratorSketch::setLineMode);
    line->setToolTip(tr("Klik twee punten of sleep een rechte lijn."));
    m_sketchUndo = button(tr("Ongedaan maken"), "generatorSketchUndo");
    connect(m_sketchUndo, &QPushButton::clicked, m_sketch, &GeneratorSketch::undo);
    auto *clear = button(tr("Wissen"), "generatorSketchClear");
    connect(clear, &QPushButton::clicked, m_sketch, &GeneratorSketch::clearWave);
    auto *save = button(tr("CSV opslaan"), "generatorSketchSave");
    connect(save, &QPushButton::clicked, this, [this] {
        QFileDialog dialog(this, tr("Golfvorm opslaan"), QString(), tr("CSV (*.csv)"));
        dialog.setAcceptMode(QFileDialog::AcceptSave);
        dialog.setDefaultSuffix(QStringLiteral("csv"));
        dialog.selectFile(QStringLiteral("golfvorm.csv"));
        if (dialog.exec() == QDialog::Accepted)
            saveCsvWave(dialog.selectedFiles().first());
    });
    tools->addStretch(1);
    auto *pointsLabel = new QLabel(tr("Punten"), m_sketchPage);
    tools->addWidget(pointsLabel);
    m_sketchPoints = new QSpinBox(m_sketchPage);
    m_sketchPoints->setObjectName(QStringLiteral("generatorSketchPoints"));
    m_sketchPoints->setAccessibleName(pointsLabel->text());
    m_sketchPoints->setKeyboardTracking(false);
    tools->addWidget(m_sketchPoints);
    connect(m_sketchPoints, QOverload<int>::of(&QSpinBox::valueChanged), m_sketch, &GeneratorSketch::resample);
    editor->addLayout(tools);
    m_sketchRate = new QLabel(m_sketchPage);
    m_sketchRate->setObjectName(QStringLiteral("generatorSketchRate"));
    m_sketchRate->setWordWrap(true);
    editor->addWidget(m_sketchRate);
    connect(m_freq, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &GenPanel::updateSketchControls);
    connect(m_unitChoice, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &GenPanel::updateSketchControls);
    connect(m_shape, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int index) {
        if (m_sketchToggle->isChecked() && index != kDraftShape)
            showSketch(true);
    });
    connect(m_duty, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this] {
        if (m_sketchToggle->isChecked() && m_shape->currentIndex() == int(WaveShape::Square))
            showSketch(true);
    });
    layout->addWidget(m_sketchPage);
    m_sketchPage->hide();
    m_sketchToggle->show();
}

void GenPanel::setMeterModel(const QString &model)
{
    if (m_meterModel == model)
        return;
    m_meterModel = model;
    if (m_sketchToggle->isChecked())
        showSketch(true);
}

QByteArray GenPanel::sketchSeed() const
{
    const int index = m_shape->currentIndex();
    if (index == kDraftShape)
        return m_draftWave;
    if (index == kLoadedShape)
        return m_loadedWave;
    if (index >= kFirstPreset)
        return presetCodes(index);

    QByteArray wave(kPresetPoints * 2, '\0');
    constexpr double pi = 3.14159265358979323846;
    for (int i = 0; i < kPresetPoints; ++i) {
        const double phase = double(i) / kPresetPoints;
        double level = 0.5;
        switch (WaveShape(index)) {
        case WaveShape::Sine: level = 0.5 + 0.5 * std::sin(2 * pi * phase); break;
        case WaveShape::Square: level = phase < m_duty->value() / 100.0 ? 1.0 : 0.0; break;
        case WaveShape::Triangle: level = 1.0 - std::abs(2.0 * phase - 1.0); break;
        case WaveShape::HalfSine: level = std::max(0.0, std::sin(2 * pi * phase)); break;
        case WaveShape::PositiveSine: level = std::sin(pi * phase); break;
        case WaveShape::Sawtooth: level = phase; break;
        }
        setCode(wave, i, qRound(level * kMaxDacCode));
    }
    return wave;
}

void GenPanel::showSketch(bool on)
{
    if (!m_sketch)
        return;
    if (on) {
        const auto seed = sketchSeed();
        const auto limits = waveLimits(m_meterModel);
        const int points = qBound(limits.minPoints, seed.isEmpty() ? kPresetPoints : int(seed.size() / 2), limits.maxPoints);
        const auto wave = resizedWave(seed, points);
        if (m_sketch->wave() != wave)
            m_sketch->setWave(wave);
        if (!seed.isEmpty() && seed != wave) {
            selectDraftWave(wave, tr("Eigen golfvorm"));
            emit applyMessage(tr("De golfvorm is herschaald naar %1 punten voor deze meter.").arg(points));
        }
    }
    m_scopePreview->setVisible(!on);
    m_sketchPage->setVisible(on);
    m_sketchToggle->setText(on ? tr("Tekenen sluiten") : tr("Golfvorm tekenen"));
    updateSketchControls();
}

void GenPanel::updateSketchControls()
{
    if (!m_sketch)
        return;
    m_sketchPage->setEnabled(m_active && !applying());
    const int points = m_sketch->wave().size() / 2;
    if (!m_sketchToggle->isChecked() || points < 2)
        return;
    const auto limits = waveLimits(m_meterModel);
    const QSignalBlocker block(m_sketchPoints);
    m_sketchPoints->setRange(limits.minPoints, limits.maxPoints);
    m_sketchPoints->setValue(points);
    m_sketchUndo->setEnabled(m_sketch->canUndo());
    const double hz = arbitraryFrequency(frequencyHz(), points);
    const auto format = [this](double value) { return locale().toString(value, 'g', 8); };
    QString text = tr("Nominale frequentie %1 Hz · %2 Sa/s").arg(format(hz), format(hz * points));
    if (limits.nominalMaxRate > 0)
        text += tr(" · Richtwaarde maximaal %1 Hz").arg(format(limits.nominalMaxRate / points));
    m_sketchRate->setText(text);
}

void GenPanel::setScopeCapture(const WaveFrame &capture)
{
    for (int c = 0; c < 2; ++c) {
        const ChannelFrame &channel = capture.ch[c];
        m_capture[c] = {};
        if (!channel.valid || channel.v.size() < 2 || !std::isfinite(channel.xinc) || channel.xinc <= 0.0)
            continue;
        m_capture[c].interval = channel.xinc;
        m_capture[c].volts = channel.v;
        m_capture[c].peak = channel.isPeak();
    }
    updateWaveSources();
}

void GenPanel::updateWaveSources()
{
    const bool arbitraryAvailable = m_shape->count() > kLoadedShape;
    m_loadCsv->setEnabled(arbitraryAvailable);
    m_sketchToggle->setEnabled(arbitraryAvailable);
    for (int c = 0; c < 2; ++c)
        m_replay[c]->setEnabled(arbitraryAvailable && m_capture[c].volts.size() > 1);
}

void GenPanel::selectDraftWave(const QByteArray &codes, const QString &name)
{
    m_draftWave = codes;
    if (m_shape->count() <= kDraftShape)
        m_shape->addItem(name);
    else
        m_shape->setItemText(kDraftShape, name);
    m_shape->setCurrentIndex(kDraftShape);
    emit previewDataChanged();
}

bool GenPanel::loadCsvWave(const QString &path)
{
    if (!m_active || !m_loadCsv->isEnabled())
        return false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text) || file.size() > 64 * 1024) {
        emit applyMessage(tr("Het CSV-bestand kan niet worden geopend of is te groot."));
        return false;
    }

    QByteArray codes;
    int lineNumber = 0;
    bool firstContent = true;
    const auto limits = waveLimits(m_meterModel);
    while (!file.atEnd()) {
        QByteArray line = file.readLine().trimmed();
        if (++lineNumber == 1 && line.startsWith("\xEF\xBB\xBF"))
            line = line.mid(3).trimmed();
        if (line.isEmpty() || line.startsWith('#'))
            continue;
        if (firstContent && line.toLower() == "code") {
            firstContent = false;
            continue;
        }
        firstContent = false;
        bool valid = false;
        const int code = line.toInt(&valid);
        if (!valid || code < 0 || code > 4095) {
            emit applyMessage(tr("Ongeldige DAC-code op CSV-regel %1. Gebruik gehele getallen van 0 tot 4095.").arg(lineNumber));
            return false;
        }
        if (codes.size() / 2 >= limits.maxPoints) {
            emit applyMessage(tr("Deze meter ondersteunt maximaal %1 punten per golfvorm.").arg(limits.maxPoints));
            return false;
        }
        char sample[2];
        qToLittleEndian<quint16>(code, sample);
        codes.append(sample, sizeof sample);
    }
    if (file.error() != QFileDevice::NoError || codes.size() < 4) {
        emit applyMessage(tr("De CSV-golfvorm moet minstens twee leesbare meetpunten bevatten."));
        return false;
    }
    if (codes.size() / 2 < limits.minPoints) {
        emit applyMessage(tr("Deze meter vereist minimaal %1 punten per golfvorm.").arg(limits.minPoints));
        return false;
    }
    selectDraftWave(codes, QFileInfo(path).completeBaseName());
    if (m_sketchToggle->isChecked()) {
        m_sketch->setWave(codes, true);
        updateSketchControls();
    }
    emit applyMessage(tr("Golfvorm geladen. Gebruik SET om deze naar de meter te sturen."));
    return true;
}

bool GenPanel::saveCsvWave(const QString &path)
{
    if (!m_active || applying() || !m_sketch || !m_sketchToggle->isChecked() || m_sketch->wave().size() < 4)
        return false;
    const QByteArray &wave = m_sketch->wave();
    QByteArray csv("code\n");
    for (int i = 0; i < wave.size() / 2; ++i) {
        csv += QByteArray::number(codeAt(wave, i));
        csv += '\n';
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(csv) != csv.size() || !file.commit()) {
        emit applyMessage(tr("De golfvorm kon niet worden opgeslagen."));
        return false;
    }
    emit applyMessage(tr("Golfvorm opgeslagen als %1.").arg(QFileInfo(path).fileName()));
    return true;
}

void GenPanel::replayCapture(int channel)
{
    const auto &capture = m_capture[channel];
    const auto &samples = capture.volts;
    if (!m_active || !m_replay[channel]->isEnabled() || samples.size() < 2)
        return;

    if (capture.peak) {
        emit applyMessage(tr("Piekopname zonder tijdvolgorde. Maak een ruwe opname voor afspelen."));
        return;
    }
    const auto limits = waveLimits(m_meterModel);
    const double hz = 1.0 / (samples.size() * capture.interval);
    const int points = replay::tableSize(int(samples.size()), hz, limits.minPoints,
                                         limits.maxPoints, limits.nominalMaxRate);
    if (!points) {
        emit applyMessage(tr("Opnameduur valt buiten het bereik van de generator. Kies een andere tijdbasis."));
        return;
    }
    const auto codes = replay::encode(samples, points);
    if (codes.isEmpty()) {
        emit applyMessage(tr("De scope-opname bevat ongeldige meetpunten."));
        return;
    }
    selectDraftWave(codes, tr("Scope-opname CH%1").arg(channel + 1));
    if (m_sketchToggle->isChecked()) {
        m_sketch->setWave(codes, true);
        updateSketchControls();
    }
    m_freq->setValue(hz / kHzPerUnit[m_frequencyUnit]);
    const double actual = arbitraryFrequency(frequencyHz(), points);
    if (points < samples.size()) {
        emit applyMessage(tr("%1 naar %2 punten. Korte pulsen kunnen veranderen of samenvallen. Controleer de golfvorm voor SET.").arg(samples.size()).arg(points));
        return;
    }
    if (std::abs(actual - hz) > hz * 0.001) {
        emit applyMessage(tr("Frequentie afgerond naar %1 Hz. Controleer de golfvorm voor SET.").arg(actual, 0, 'g', 6));
        return;
    }
    emit applyMessage(tr("Opname herschaald naar het DAC-bereik. Gebruik SET om af te spelen."));
}

void GenPanel::resizeEvent(QResizeEvent *event)
{
    QFrame::resizeEvent(event);
    if (!m_columns)
        return;
    m_columns->setDirection(event->size().width() < 760 ? QBoxLayout::TopToBottom
                                                       : QBoxLayout::LeftToRight);
}

void GenPanel::setActive(bool on)
{
    if (m_active == on) {
        setEnabled(on && !applying());
        updateSketchControls();
        return;
    }
    m_active = on;
    m_steps.clear();
    m_applyTimer->stop();
    m_confirmed.clear();
    m_apply->setText(tr("SET"));
    updateOutput({});
    setEnabled(on);
    updateSketchControls();
    if (!on)
        return; // The scope preview remains visible during the mode handover.
    m_sketchToggle->setChecked(false);
    if (m_sketch)
        m_sketch->setWave({});
    m_arbPoints = 0;
    m_loadedWave.clear();
    m_draftWave.clear();
    while (m_shape->count() > kFirstPreset)
        m_shape->removeItem(m_shape->count() - 1);
    updateWaveSources();
    readAll();
}

const char *GenPanel::query(Tag tag)
{
    static const char *const queries[] = {"SOUR:FUNC?", "SOUR:FREQ?", "SOUR:PULS:DCYC?",
        "SOUR:LEV:PROF?", "SOUR:LEV:LOW?", "SOUR:LEV:HIGH?", "SOUR:SQU:DRIV?",
        "SOUR:LEV:PATH?", "OUTP?", "OUTP:STAR?", "SOUR:ARB:POIN?", "SOUR:ARB:DATA?"};
    return queries[tag - TFunc];
}

void GenPanel::readAll()
{
    for (int tag = TFunc; tag <= TArbPoints; ++tag)
        emit wantRequest(tag, QString::fromLatin1(query(Tag(tag))), false);
}

double GenPanel::frequencyHz() const
{
    return m_freq->value() * kHzPerUnit[m_frequencyUnit];
}

void GenPanel::apply(bool returnToScope, bool outputOn)
{
    if (!m_active || applying())
        return;
    const bool replacingUnloadedWave = m_confirmed.value(TFunc) == QLatin1String("ARB")
        && m_shape->currentIndex() >= 0 && m_shape->currentIndex() != kLoadedShape;
    if (!m_confirmed.contains(TOut) || ((outputOn || returnToScope)
        && (!m_confirmed.contains(TFunc) || (!m_confirmed.contains(TFreq) && !replacingUnloadedWave)))) {
        emit applyMessage(tr("Wacht tot de generatorinstellingen zijn uitgelezen."));
        return;
    }

    m_returnToScope = returnToScope;
    if (returnToScope || outputOn) {
        for (auto *spin : {static_cast<QAbstractSpinBox *>(m_freq), static_cast<QAbstractSpinBox *>(m_duty),
                           static_cast<QAbstractSpinBox *>(m_low), static_cast<QAbstractSpinBox *>(m_high)})
            spin->interpretText();

        const int shapeIndex = m_shape->currentIndex();
        if (shapeIndex < 0)
            return;
        const QByteArray preset = shapeIndex == kDraftShape ? m_draftWave : presetCodes(shapeIndex);
        const bool arbitrary = shapeIndex >= kFirstPreset;
        const int points = preset.isEmpty() ? m_arbPoints : int(preset.size() / 2);
        if (arbitrary && points <= 0) {
            emit applyMessage(tr("Kies eerst een geladen golfvorm of een preset."));
            return;
        }
        const QString shape = arbitrary ? QStringLiteral("ARB") : QString::fromLatin1(kShapes[shapeIndex].command);
        const double requestedHz = frequencyHz();
        const auto limits = waveLimits(m_meterModel);
        if (arbitrary && (points < limits.minPoints || points > limits.maxPoints)) {
            emit applyMessage(tr("Kies tussen %1 en %2 punten voor deze meter.").arg(limits.minPoints).arg(limits.maxPoints));
            return;
        }
        const double hz = arbitrary ? arbitraryFrequency(requestedHz, points) : requestedHz;
        const QString freq = QString::number(hz, 'f', 3);
        const QString profile = QString::fromLatin1(kProfs[m_prof->currentIndex()]);
        const QString drive = m_drive->currentIndex() ? QStringLiteral("PWM") : QStringLiteral("FACT");
        const auto changed = [this](Tag tag, const QString &value) {
            return m_confirmed.contains(tag) && m_confirmed.value(tag) != value;
        };
        const auto append = [this, &changed](Tag tag, const QString &value) {
            if (changed(tag, value))
                m_steps.enqueue({tag, value});
        };
        const QString low = QString::number(m_low->value()), high = QString::number(m_high->value());
        const bool custom = profile == QLatin1String("CUST") && m_confirmed.contains(TLow)
            && m_confirmed.contains(THigh) && (changed(TProf, profile) || changed(TLow, low) || changed(THigh, high));
        if (custom && m_low->value() >= m_high->value()) {
            emit applyMessage(tr("De lage DAC-code moet kleiner zijn dan de hoge DAC-code."));
            return;
        }

        const bool upload = !preset.isEmpty() && preset != m_loadedWave;
        const bool rangeChange = changed(TFunc, shape) || changed(TProf, profile) || changed(TDrive, drive);
        if (rangeChange && !arbitrary)
            append(TFreq, QStringLiteral("1000.000"));
        if (upload)
            m_steps.enqueue({TArbData, {}, preset});
        append(TFunc, shape);
        append(TDrive, drive);
        if (custom) {
            // Setting a DAC code selects the custom profile. Start from zero
            // so that moving both ends at once cannot invert their order.
            m_steps.enqueue({TLow, QStringLiteral("0")});
            m_steps.enqueue({THigh, high});
            if (m_low->value() != 0)
                m_steps.enqueue({TLow, low});
        } else {
            append(TProf, profile);
        }
        if (upload || (rangeChange && (arbitrary || !m_confirmed.contains(TFreq) || freq != QLatin1String("1000.000"))))
            m_steps.enqueue({TFreq, freq});
        else if (!rangeChange)
            append(TFreq, freq);
        if (shape == QLatin1String("SQU"))
            append(TDuty, QString::number(m_duty->value(), 'f', 1));
        append(TStart, m_startup->currentIndex() ? QStringLiteral("REST") : QStringLiteral("OFF"));
    }

    const bool outputPaused = !m_steps.isEmpty() && m_outOn;
    if (outputPaused)
        m_steps.prepend({TOut, QStringLiteral("0")});
    if (returnToScope || outputOn != (m_outOn && !outputPaused))
        m_steps.enqueue({TOut, outputOn ? QStringLiteral("1") : QStringLiteral("0")});
    if (m_steps.isEmpty()) {
        finishApply();
        return;
    }
    if (returnToScope)
        m_apply->setText(tr("Bezig…"));
    setEnabled(false);
    updateSketchControls();
    emit applyMessage(tr("Generatorinstellingen toepassen…"));
    sendNext();
}

void GenPanel::sendNext()
{
    const Setting &step = m_steps.head();
    QString command = QString::fromLatin1(query(step.tag));
    command.chop(1);
    m_applyTag = m_applyTag == kTagLast ? TArbData + 1 : m_applyTag + 1;
    m_applyTimer->start(4500);
    if (step.tag == TArbData)
        emit wantUpload(step.block);
    else
        emit wantSet(command + QLatin1Char(' ') + step.value);
    emit wantRequest(m_applyTag, QString::fromLatin1(query(step.tag)), step.tag == TArbData);
}

void GenPanel::finishApply(const QString &error)
{
    m_applyTimer->stop();
    m_steps.clear();
    m_apply->setText(tr("SET"));
    setEnabled(m_active);
    updateSketchControls();
    if (!error.isEmpty()) {
        m_confirmed.remove(TOut);
        updateOutput({});
        if (m_active) readAll();
    }
    emit applyMessage(error.isEmpty() ? tr("Generatorinstellingen bevestigd.") : error);
    if (error.isEmpty() && m_returnToScope)
        emit returnToScope();
}

void GenPanel::updateOutput(const QString &state)
{
    m_outOn = state == QLatin1String("1");
    setOutputLed(m_outOn);
    const QSignalBlocker block(m_out);
    m_out->setChecked(m_outOn);
    m_out->setText(state.isEmpty() ? tr("Uitgang onbekend") : m_outOn ? tr("Uitgang AAN") : tr("Uitgang UIT"));
    m_out->setProperty("cls", m_outOn ? QStringLiteral("primary") : QString());
    m_out->style()->unpolish(m_out);
    m_out->style()->polish(m_out);
    emit previewDataChanged();
}

void GenPanel::setOutputLed(bool lit)
{
    if (m_outLed)
        m_outLed->setLit(lit);
}

void GenPanel::onReply(int tag, const QString &text, const QByteArray &raw)
{
    if (!m_active)
        return;
    const QString t = text.trimmed().toUpper();
    bool ok = false;
    if (tag > TArbData) {
        if (!applying() || tag != m_applyTag)
            return;
        const Setting step = m_steps.head();
        QString value = t;
        bool valid = false;
        if (step.tag == TArbData) {
            valid = raw == step.block;
            if (valid) {
                m_loadedWave = raw;
                m_arbPoints = raw.size() / 2;
                emit previewDataChanged();
            }
        } else if (step.tag == TFreq || step.tag == TDuty) {
            const double number = t.toDouble(&ok);
            valid = ok && std::isfinite(number);
            if (valid)
                value = QString::number(number, 'f', step.tag == TFreq ? 3 : 1);
        } else if (step.tag == TProf) {
            for (const char *profile : kProfs) {
                if (t.startsWith(QLatin1String(profile))) {
                    value = QString::fromLatin1(profile);
                    valid = true;
                    break;
                }
            }
        } else if (step.tag == TLow || step.tag == THigh) {
            const int code = t.toInt(&ok);
            valid = ok && code >= 0 && code <= 4095;
        } else if (step.tag == TFunc) {
            valid = t == QLatin1String("ARB") || std::any_of(std::begin(kShapes), std::end(kShapes), [&t](const ShapeChoice &shape) {
                return t == QLatin1String(shape.command);
            });
        } else if (step.tag == TOut) {
            valid = t == QLatin1String("0") || t == QLatin1String("1");
            if (valid)
                updateOutput(t);
        } else if (step.tag == TDrive) {
            valid = t == QLatin1String("PWM") || t == QLatin1String("FACT");
        } else if (step.tag == TStart) {
            valid = t == QLatin1String("OFF") || t == QLatin1String("REST");
        }
        if (valid)
            m_confirmed.insert(step.tag, value);
        if (!valid || value != step.value) {
            finishApply(tr("De meter bevestigt %1 niet. Controleer de instellingen en probeer SET opnieuw.")
                        .arg(QString::fromLatin1(query(step.tag)).chopped(1)));
            return;
        }
        if (step.tag == TLow || step.tag == THigh)
            m_confirmed.insert(TProf, QStringLiteral("CUST"));
        m_steps.dequeue();
        if (m_steps.isEmpty())
            finishApply();
        else
            sendNext();
        return;
    }
    if (applying())
        return;
    switch (tag) {
    case TArbPoints: {
        const int points = t.toInt(&ok);
        if (!ok || points < 0 || points > 1024)
            break;
        m_arbPoints = points;
        if (m_shape->count() == kFirstPreset) {
            for (const char *label : kPresetNames)
                m_shape->addItem(tr(label));
            m_shape->addItem(tr("Geladen golfvorm"));
            updateWaveSources();
        }
        if (m_confirmed.value(TFunc) == QLatin1String("ARB")) {
            if (m_shape->currentIndex() != kDraftShape)
                m_shape->setCurrentIndex(kLoadedShape);
            if (points > 0)
                emit wantRequest(TArbData, QString::fromLatin1(query(TArbData)), true);
        }
        break;
    }
    case TArbData:
        if (raw.size() == m_arbPoints * 2 && !raw.isEmpty()) {
            m_loadedWave = raw;
            emit previewDataChanged();
            int index = kLoadedShape;
            for (int i = kFirstPreset; i < kLoadedShape; ++i)
                if (presetCodes(i) == raw) {
                    index = i;
                    break;
                }
            if (m_shape->currentIndex() != kDraftShape) {
                const bool selectionChanged = m_shape->currentIndex() != index;
                m_shape->setCurrentIndex(index);
                if (!selectionChanged && m_sketchToggle->isChecked())
                    showSketch(true);
            }
        }
        break;
    case TFunc:
        if (t == QLatin1String("ARB")) {
            m_confirmed.insert(TFunc, t);
            if (m_shape->count() > kLoadedShape && m_shape->currentIndex() != kDraftShape)
                m_shape->setCurrentIndex(kLoadedShape);
            break;
        }
        for (int i = 0; i < int(std::size(kShapes)); ++i) {
            if (t == QLatin1String(kShapes[i].command)) {
                m_confirmed.insert(TFunc, t);
                if (m_shape->currentIndex() != kDraftShape)
                    m_shape->setCurrentIndex(i);
                break;
            }
        }
        break;
    case TFreq:
    case TDuty: {
        const double v = t.toDouble(&ok);
        if (ok && std::isfinite(v) && (tag == TDuty || v > 0)) {
            m_confirmed.insert(tag, QString::number(v, 'f', tag == TFreq ? 3 : 1));
            if (tag == TFreq)
                m_freq->setValue(v / kHzPerUnit[m_frequencyUnit]);
            else
                m_duty->setValue(v);
        }
        break;
    }
    case TProf:
        for (int i = 0; i < 4; ++i)
            if (t.startsWith(QLatin1String(kProfs[i]))) {
                const QSignalBlocker b(m_prof);
                m_confirmed.insert(TProf, QString::fromLatin1(kProfs[i]));
                m_prof->setCurrentIndex(i);
            }
        break;
    case TLow:
    case THigh: {
        QSpinBox *s = tag == TLow ? m_low : m_high;
        const int v = t.toInt(&ok);
        if (ok) {
            const QSignalBlocker b(s);
            m_confirmed.insert(tag, QString::number(v));
            s->setValue(v);
        }
        break;
    }
    case TDrive: {
        const QSignalBlocker b(m_drive);
        if (t == QLatin1String("PWM") || t.startsWith(QLatin1String("FACT"))) {
            m_confirmed.insert(TDrive, t == QLatin1String("PWM") ? t : QStringLiteral("FACT"));
            m_drive->setCurrentIndex(t == QLatin1String("PWM") ? 1 : 0);
        }
        break;
    }
    case TPath:
        m_path->setText(t.isEmpty() ? QStringLiteral("--") : t);
        break;
    case TOut: {
        if (t == QLatin1String("0") || t == QLatin1String("1")) {
            m_confirmed.insert(TOut, t);
            updateOutput(t);
        }
        break;
    }
    case TStart: {
        const QSignalBlocker b(m_startup);
        if (t == QLatin1String("OFF") || t.startsWith(QLatin1String("REST"))) {
            const bool restore = t.startsWith(QLatin1String("REST"));
            m_confirmed.insert(TStart, restore ? QStringLiteral("REST") : QStringLiteral("OFF"));
            m_startup->setCurrentIndex(restore ? 1 : 0);
        }
        break;
    }
    default:
        break;
    }
}
