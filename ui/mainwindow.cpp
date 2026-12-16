#include "language.h"
#include "mainwindow.h"
#include "settle.h"
#include "theme.h"
#include "videopanel.h"
#include "toolset.h"
#include "logicanalyzer.h"
#include "paneldetail.h"

#include "core/framepump.h"
#include "core/diagnosticreport.h"
#include "core/mcpserver.h"
#include "core/remoteapi.h"
#include "core/benchreport.h"
#include "core/livemark.h"
#include "core/remotehub.h"
#include "core/remoteserver.h"
#include "core/firmwarerelease.h"
#include "core/linkdiagnostics.h"
#include "core/version.h"
#include "core/scpiclient.h"
#include "core/updatecheck.h"
#include "controldock.h"
#include "dmmpanel.h"
#include "genpanel.h"
#include "analysispanel.h"
#include "decoderpanel.h"
#include "pcdecoderpanel.h"
#include <QTabWidget>
#include "scopesettingspanel.h"
#include "devicesettingspanel.h"
#include "meterfilespanel.h"
#include "firmwaredialog.h"
#include "feedbackdialog.h"
#include "connectioncheckdialog.h"
#include "virtualdialog.h"
#include "serverdialog.h"
#include "meterthemeeditor.h"
#include <QTabBar>
#include "measbar.h"
#include "overview.h"
#include "scopeicons.h"
#include "instrumentchrome.h"
#include "instrumentled.h"
#include "scopedial.h"
#include "waveview.h"
#include "xydialog.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QClipboard>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QDial>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QWindow>
#include <QSizeGrip>
#include <QGridLayout>
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QFileDialog>
#include <QFontMetrics>
#include <QButtonGroup>
#include <QStackedWidget>
#include <QSplitter>
#include <QActionGroup>
#include <QBuffer>
#include <QMenu>
#include <QNetworkInterface>
#include <QWidgetAction>
#include <QAction>
#include <QDesktopServices>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QRegularExpression>
#include <QShowEvent>
#include <QScreen>
#include <QSettings>
#include <QSysInfo>
#include <QTextStream>
#include <QGuiApplication>
#include <QImage>
#include <QKeyEvent>
#include <QKeySequence>
#include <QShortcut>
#include <QSlider>
#include <QStandardPaths>
#include <QFont>
#include <QHBoxLayout>
#include <QColorDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMetaType>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QSerialPortInfo>
#include <QStatusBar>
#include <QStyle>
#include <QStyleOptionButton>
#include <QAbstractEventDispatcher>
#include <QThread>
#include <QTime>
#include <QTimer>
#include <QVersionNumber>
#include <QTextBlock>
#include <QTextCursor>
#include <QVBoxLayout>

#include <cmath>
#include <functional>
#include <cstdio>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#endif

namespace {

// Dynamic-property states repaint only after a repolish.
void repolish(QWidget *w)
{
    w->style()->unpolish(w);
    w->style()->polish(w);
}

constexpr const char *kConsoleColors[] = {"#94a3b8", "#e2e8f0", "#f87171", "#64748b"};

void refreshConsoleColors(QTextDocument *document, const QHash<QRgb, QColor> &colors)
{
    struct Run { int first, length; QColor color; };
    QVector<Run> runs;
    for (QTextBlock block = document->begin(); block.isValid(); block = block.next()) {
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const auto part = it.fragment();
            const QRgb original = part.charFormat().foreground().color().rgb();
            if (part.isValid() && colors.contains(original))
                runs.append({part.position(), part.length(), colors.value(original)});
        }
    }
    QTextCursor cursor(document);
    cursor.beginEditBlock();
    for (const auto &run : runs) {
        cursor.setPosition(run.first);
        cursor.setPosition(run.first + run.length, QTextCursor::KeepAnchor);
        QTextCharFormat format;
        format.setForeground(run.color);
        cursor.mergeCharFormat(format);
    }
    cursor.endEditBlock();
}

class ToolbarButton : public panel::Key {
public:
    using panel::Key::Key;

protected:
    void paintEvent(QPaintEvent *event) override
    {
        if (property("panelKey").toBool()) {
            panel::Key::paintEvent(event);
            return;
        }
        QStyleOptionButton option;
        initStyleOption(&option);
        const QString label = option.text;
        const QIcon glyph = option.icon;
        option.text.clear();
        option.icon = QIcon();

        QPainter painter(this);
        style()->drawControl(QStyle::CE_PushButton, &option, &painter, this);

        constexpr int gap = 5;
        const int iconWidth = glyph.isNull() ? 0 : iconSize().width();
        const int labelWidth = fontMetrics().horizontalAdvance(label);
        const int spacing = iconWidth > 0 && !label.isEmpty() ? gap : 0;
        const int centerY = height() / 2;
        // A button can ask for a small shift of its glyph, so the icon
        // lines up with the text next to it.
        const int iconShift = property("iconShift").toInt();
        const int left = (width() - iconWidth - spacing - labelWidth) / 2;
        if (!glyph.isNull()) {
            const QRect iconRect(left, centerY - iconSize().height() / 2 + iconShift,
                                 iconWidth, iconSize().height());
            glyph.paint(&painter, iconRect, Qt::AlignCenter, isEnabled() ? QIcon::Normal : QIcon::Disabled);
        }
        painter.setPen(option.palette.color(QPalette::ButtonText));
        const int baseline = centerY + (fontMetrics().capHeight() + 1) / 2;
        painter.drawText(left + iconWidth + spacing, baseline, label);
    }
};

QIcon acquisitionIcon(bool running)
{
    static const QIcon play = scopeIcon({{{5,2},{13,8},{5,14},{5,2}}});
    static const QIcon stop = scopeIcon({{{4,4},{12,4},{12,12},{4,12},{4,4}}});
    return running ? stop : play;
}

QIcon connectionIcon(bool connected)
{
    static const QIcon plug = scopeIcon({{{5,2},{5,6}}, {{11,2},{11,6}}, {{3,6},{13,6}},
                                         {{4,6},{4,9},{6,11},{10,11},{12,9},{12,6}}, {{8,11},{8,14}}});
    static const QIcon unplug = scopeIcon({{{5,2},{5,4}}, {{11,2},{11,4}}, {{3,7},{13,7}},
                                           {{4,7},{4,10},{6,12},{10,12},{12,10},{12,7}}, {{8,12},{8,15}}});
    return connected ? unplug : plug;
}

// Speaker with sound waves while listening, crossed out when muted.
QIcon audioIcon(bool on)
{
    static const QIcon playing = scopeIcon({{{2,6},{5,6},{8,3},{8,13},{5,10},{2,10},{2,6}},
                                            {{11,5},{14,8},{11,11}}});
    static const QIcon muted = scopeIcon({{{2,6},{5,6},{8,3},{8,13},{5,10},{2,10},{2,6}},
                                          {{11,5},{15,9}}, {{15,5},{11,9}}});
    return on ? playing : muted;
}

const qint16 kZoyiVid = 0x0483; // STMicro CDC
const qint16 kZoyiPid = 0x572A;
constexpr int kLinkChipMaxWidth = 300;
constexpr int kFrontPanelHeight = 1050;
constexpr qreal kCaseRadius = 24.0;
constexpr QMargins kWindowCaseMargins(7, 8, 7, 7);
constexpr QMargins kFullScreenCaseMargins(7, 3, 7, 4);
// A one-row toolbar needs about 1500 px; 1600 still fits a Full HD screen.
constexpr int kMinimumWindowWidth = 1600;

} // namespace

namespace {

void paintScopeGrip(QPainter &painter, QPoint center, bool highlighted)
{
    const QRect grip(center.x() - 22, center.y() - 4, 44, 8);
    painter.setPen(theme::color("#748590"));
    painter.setBrush(theme::color(highlighted ? "#355a6b" : "#162631"));
    painter.drawRect(grip);
    for (int offset : {7, 18, 29}) {
        painter.fillRect(QRect(grip.x() + offset, grip.y() + 3, 8, 3),
                         theme::color("#e2e8f0"));
    }
}

class ScopeControlsGrip : public QPushButton
{
public:
    ScopeControlsGrip(QWidget *display, QDockWidget *dock, QWidget *parent)
        : QPushButton(parent), m_display(display), m_dock(dock)
    {
        setFixedSize(13, 46);
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        m_display->installEventFilter(this);
        m_dock->installEventFilter(this);
        placeOverSeam();
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        switch (event->type()) {
        case QEvent::Move:
        case QEvent::Resize:
        case QEvent::Show:
        case QEvent::Hide:
            placeOverSeam();
            break;
        default:
            break;
        }
        return QPushButton::eventFilter(watched, event);
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.translate(rect().center());
        painter.rotate(90);
        paintScopeGrip(painter, QPoint(), underMouse() || hasFocus() || isDown());
    }

private:
    void placeOverSeam()
    {
        if (!m_display || !m_dock)
            return;
        const QPoint topLeft = m_display->mapTo(parentWidget(), QPoint());
        const int rightEdge = topLeft.x() + m_display->width();
        const int x = m_dock->isHidden()
            ? rightEdge - width()
            : (rightEdge + m_dock->mapTo(parentWidget(), QPoint()).x() - width()) / 2;
        move(x, topLeft.y() + (m_display->height() - height()) / 2);
        raise();
    }

    QPointer<QWidget> m_display;
    QPointer<QDockWidget> m_dock;
};

class ScopePanelGrip : public QSplitterHandle
{
public:
    explicit ScopePanelGrip(ScopePanelSplitter *splitter);

protected:
    void mouseDoubleClickEvent(QMouseEvent *event) override;

    void paintEvent(QPaintEvent *event) override
    {
        QSplitterHandle::paintEvent(event);
        QPainter painter(this);
        paintScopeGrip(painter, rect().center(), underMouse());
    }
};

} // namespace

class ScopePanelSplitter : public QSplitter
{
public:
    explicit ScopePanelSplitter(QWidget *parent)
        : QSplitter(Qt::Vertical, parent)
    {
        setObjectName(QStringLiteral("scopePanelSplitter"));
        setChildrenCollapsible(false);
        setHandleWidth(13);
        connect(this, &QSplitter::splitterMoved, this, [this] {
            if (!m_heightKey.isEmpty())
                m_settings.setValue(m_heightKey, sizes().value(1));
        });
    }

    void setPanel(const QString &heightKey)
    {
        if (m_heightKey == heightKey)
            return;
        m_heightKey = heightKey;
        widget(1)->setVisible(!m_heightKey.isEmpty());
        restoreHeight();
    }

    void resetPanelHeight()
    {
        if (m_heightKey.isEmpty())
            return;
        m_settings.remove(m_heightKey);
        restoreHeight();
    }

protected:
    QSplitterHandle *createHandle() override
    {
        return new ScopePanelGrip(this);
    }

    void resizeEvent(QResizeEvent *event) override
    {
        QSplitter::resizeEvent(event);
        restoreHeight();
    }

private:
    void restoreHeight()
    {
        if (m_heightKey.isEmpty())
            return;
        const int room = qMax(0, contentsRect().height() - handleWidth());
        const int lower = qBound(0, m_settings.value(m_heightKey, theme::kBottomPanelHeight).toInt(), room);
        setSizes({room - lower, lower});
    }

    QSettings m_settings;
    QString m_heightKey;
};

namespace {

ScopePanelGrip::ScopePanelGrip(ScopePanelSplitter *splitter)
    : QSplitterHandle(splitter->orientation(), splitter)
{}

void ScopePanelGrip::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QSplitterHandle::mouseDoubleClickEvent(event);
        return;
    }
    static_cast<ScopePanelSplitter *>(splitter())->resetPanelHeight();
    event->accept();
}

void addToolbarSeparator(QHBoxLayout *row)
{
    auto *separator = new QWidget(row->parentWidget());
    auto *layout = new QHBoxLayout(separator);
    layout->setContentsMargins(4, 0, 4, 0);
    auto *line = new QFrame(separator);
    line->setObjectName(QStringLiteral("toolbarSeparator"));
    line->setFixedSize(1, 18);
    layout->addWidget(line);
    row->addWidget(separator, 0, Qt::AlignVCenter);
}

QIcon languageFlag(bool english)
{
    QPixmap flag(english ? QSize(60, 30) : QSize(54, 36));
    flag.fill(english ? QColor("#012169") : QColor(Qt::white));
    QPainter painter(&flag);
    if (english) {
        painter.setRenderHint(QPainter::Antialiasing);
        const QColor red("#c8102e");
        const auto diagonals = [&painter](const QColor &color, int width) {
            painter.setPen(QPen(color, width));
            painter.drawLine(0, 0, 60, 30);
            painter.drawLine(0, 30, 60, 0);
        };
        diagonals(Qt::white, 6);
        // Keep the red diagonals offset from the center of the white cross.
        const QPointF center(30, 15);
        QPainterPath offset;
        const auto addTriangle = [&offset, center](QPointF first, QPointF second) {
            offset.addPolygon(QPolygonF(QVector<QPointF>{center, first, second}));
        };
        addTriangle(QPointF(60, 15), QPointF(60, 30));
        addTriangle(QPointF(30, 30), QPointF(0, 30));
        addTriangle(QPointF(0, 15), QPointF(0, 0));
        addTriangle(QPointF(30, 0), QPointF(60, 0));
        painter.save();
        painter.setClipPath(offset);
        diagonals(red, 4);
        painter.restore();
        painter.fillRect(25, 0, 10, 30, Qt::white);
        painter.fillRect(0, 10, 60, 10, Qt::white);
        painter.fillRect(27, 0, 6, 30, red);
        painter.fillRect(0, 12, 60, 6, red);
    } else {
        painter.fillRect(0, 0, 54, 12, QColor("#ae1c28"));
        painter.fillRect(0, 24, 54, 12, QColor("#21468b"));
    }
    painter.end();
    return QIcon(flag);
}

// Both release notices ask GitHub the same way: same agent, same headers,
// same redirect rule and timeout.
QNetworkRequest githubRequest(const QString &url)
{
    QNetworkRequest request{QUrl(url)};
    request.setRawHeader("User-Agent", QByteArray("DGscope/") + QByteArray(DGSCOPE_VERSION));
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::UserVerifiedRedirectPolicy);
    request.setTransferTimeout(15000);
    return request;
}

// The status-bar notices share their look and their right-click menu; only the
// colour, the labels and what each choice remembers differ.
QPushButton *addStatusChip(QMainWindow *window, const QString &objectName, const QString &color,
                           const QString &hideText, const QString &stopText,
                           const std::function<void()> &hideForever,
                           const std::function<void()> &stopChecking)
{
    auto *chip = new QPushButton(window);
    chip->setObjectName(objectName);
    chip->setFlat(true);
    chip->setCursor(Qt::PointingHandCursor);
    chip->setContextMenuPolicy(Qt::CustomContextMenu);
    theme::setInlineStyle(
        chip, QStringLiteral("color:%1; background:transparent; border:none; padding:0 6px;")
                  .arg(color));
    QObject::connect(chip, &QWidget::customContextMenuRequested, window,
                     [window, chip, hideText, stopText, hideForever, stopChecking](const QPoint &pos) {
                         QMenu menu(window);
                         auto *hide = menu.addAction(hideText);
                         auto *stop = menu.addAction(stopText);
                         auto *chosen = menu.exec(chip->mapToGlobal(pos));
                         if (chosen == stop)
                             stopChecking();
                         else if (chosen == hide)
                             hideForever();
                         else
                             return;
                         chip->hide();
                     });
    window->statusBar()->addPermanentWidget(chip);
    return chip;
}

}

MainWindow::MainWindow(const QString &autoPort, bool verbose, QWidget *parent, bool connectOnStartup)
    : QMainWindow(parent)
    , m_verbose(verbose)
{
    setWindowTitle(QStringLiteral("%1 %2 - ZOYI ZT703S / ZT706S")
                       .arg(QLatin1String(DGSCOPE_APP_NAME), QLatin1String(DGSCOPE_VERSION)));
    setWindowFlag(Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    const QSettings preferences;
    loadVirtualSources();
    resize(1600, kFrontPanelHeight);
    updateCaseMargins();

    // --- Toolbar --------------------------------------
    auto *topbar = new QWidget(this);
    topbar->setObjectName(QStringLiteral("topbar"));
    topbar->installEventFilter(this);
    topbar->setAttribute(Qt::WA_StyledBackground, true);
    auto *toolbarLayout = new QHBoxLayout(topbar);
    toolbarLayout->setContentsMargins(10, 7, 10, 7);
    toolbarLayout->setSpacing(8);
    auto *tlay = new QHBoxLayout;
    tlay->setSpacing(7);
    toolbarLayout->addLayout(tlay);
    auto *linkRow = new QHBoxLayout;
    linkRow->setSpacing(7);
    toolbarLayout->addLayout(linkRow, 1);
    linkRow->addStretch(1);

    const auto iconButton = [](QHBoxLayout *row, const char *name,
                                        const QString &label, const QIcon &icon) -> QPushButton * {
        auto *button = new ToolbarButton(icon, QString(), row->parentWidget());
        button->setObjectName(QString::fromLatin1(name));
        button->setAccessibleName(label);
        button->setToolTip(label);
        button->setIconSize(QSize(theme::kScopeButtonIconSize, theme::kScopeButtonIconSize));
        button->setFixedSize(theme::kScopeButtonWidth, theme::kScopeButtonHeight);
        row->addWidget(button);
        return button;
    };

    m_chip = new QLabel(QStringLiteral("OFFLINE"), topbar);
    m_chip->setObjectName(QStringLiteral("stateChip"));
    m_chip->setAlignment(Qt::AlignCenter);
    setChipState(QStringLiteral("stop"), tr("OFFLINE"));
    auto *brand = new QLabel(QLatin1String(DGSCOPE_APP_NAME), topbar);
    brand->setObjectName(QStringLiteral("scopeBrand"));
    brand->installEventFilter(this);
    tlay->addWidget(brand);
    tlay->addWidget(m_chip);

    m_run = new ToolbarButton(tr("Gestopt"), this);
    m_run->setObjectName(QStringLiteral("panelRun"));
    m_run->setCheckable(true);
    setScopeIconButton(m_run, tr("Start / stop"), acquisitionIcon(false),
                       tr("Start of stop de golfvormopname (spatiebalk)"));
    InstrumentLed::onButton(m_run, InstrumentLed::Accent::Running);
    connect(m_run, &QPushButton::clicked, this, [this] { emit wantRunStop(!m_acqRunning); });
    m_arm = new ToolbarButton(tr("Eenmalig"), this);
    setScopeIconButton(m_arm, tr("Eenmalige opname"), scopeIcon({{{2,11},{5,11},{5,5},{11,5},{11,11},{14,11}}}),
                       tr("Wacht op een trigger en houd daarna één opname vast (A)"));
    connect(m_arm, &QPushButton::clicked, this, [this] { emit wantArm(); });
    m_center = new panel::Key(tr("Centreren"), this);
    setScopeIconButton(m_center, tr("Centreren"),
        scopeIcon({{{8,2},{8,14}}, {{2,8},{6,8},{4,6}}, {{6,8},{4,10}}, {{14,8},{10,8},{12,6}}, {{10,8},{12,10}}}),
        tr("Centreer het triggerpunt horizontaal (C)"));
    m_force = new panel::Key(tr("Forceer trigger"), this);
    setScopeIconButton(m_force, tr("Forceer trigger"),
        scopeIcon({{{9,1},{4,9},{8,9},{7,15},{13,6},{9,6},{9,1}}}),
        tr("Forceer direct één trigger"));
    connect(m_force, &QPushButton::clicked, this, [this] { emit wantSet(QStringLiteral("TFOR")); });
    m_autoscale = new ToolbarButton(QStringLiteral("AUTO"), this);
    m_autoscale->setIcon(scopeIcon({{{1,5},{1,1},{5,1}}, {{11,1},{15,1},{15,5}},
        {{1,11},{1,15},{5,15}}, {{11,15},{15,15},{15,11}}, {{2,8},{5,8},{7,4},{9,12},{11,8},{14,8}}}));
    m_autoscale->setObjectName(QStringLiteral("scopeAutoscale"));
    m_autoscale->setAccessibleName(tr("Auto schalen"));
    m_autoscale->setFixedSize(theme::kScopeButtonWidth, theme::kScopeButtonHeight);
    m_autoscale->setToolTip(tr("Auto schalen") + QLatin1Char('\n')
                            + tr("Laat de meter V/div, de tijdbasis en de trigger instellen"));

    auto *autoscaleLed = InstrumentLed::onButton(m_autoscale, InstrumentLed::Accent::Autoscale, false);

    auto *smooth = iconButton(tlay, "smoothButton", tr("Middelen"),
                                 scopeIcon({{{4,3},{12,3}}, {{2,8},{14,8}}, {{4,13},{12,13}}}));
    smooth->setCheckable(true);
    smooth->setChecked(preferences.value(QStringLiteral("trace/smooth"), true).toBool());
    smooth->setToolTip(tr("Middelen") + QLatin1Char('\n')
                       + tr("Middel naburige meetpunten tot een dunnere lijn. Korte pieken kunnen wegvallen."));
    auto *stabilize = iconButton(tlay, "stabilizeButton", tr("Stabiliseren"),
        scopeIcon({{{2,6},{2,2},{6,2}}, {{10,2},{14,2},{14,6}}, {{14,10},{14,14},{10,14}},
                   {{6,14},{2,14},{2,10}}, {{4,9},{6,6},{9,10},{12,6}}}));
    stabilize->setCheckable(true);
    stabilize->setChecked(preferences.value(QStringLiteral("trace/stabilize"), true).toBool());
    stabilize->setToolTip(tr("Stabiliseren") + QLatin1Char('\n')
                          + tr("Demp kleine afwijkingen tussen opeenvolgende opnamen terwijl de meting doorloopt."));

    InstrumentLed::onButton(smooth);
    InstrumentLed::onButton(stabilize);
    addToolbarSeparator(tlay);

    auto *audioToggle = iconButton(tlay, "audioButton", tr("Audio aan/uit"), audioIcon(false));
    audioToggle->setCheckable(true);
    audioToggle->setToolTip(tr("Audio aan/uit") + QLatin1Char('\n')
                            + tr("Laat het gekozen kanaal horen via de geluidskaart.")
                            + QLatin1Char('\n')
                            + tr("Audio-instellingen") + QStringLiteral(": ")
                            + tr("Kies het kanaal en het volume voor de luidspreker."));
    InstrumentLed::onButton(audioToggle);
    connect(audioToggle, &QPushButton::toggled, this, [this, audioToggle](bool on) {
        if (!on) {
            m_audio.stop();
            audioToggle->setIcon(audioIcon(false));
            return;
        }
        if (m_audio.start()) {
            audioToggle->setIcon(audioIcon(true));
            return;
        }
        statusBar()->showMessage(tr("Audio kon niet starten: %1").arg(m_audio.error()), 5000);
        const QSignalBlocker block(audioToggle);
        audioToggle->setChecked(false);
        audioToggle->setIcon(audioIcon(false));
    });
    addToolbarSeparator(tlay);

    auto *stableTrigger = new panel::Key(tr("S-Trigger"), this);
    stableTrigger->setObjectName(QStringLiteral("stableTriggerButton"));
    stableTrigger->setCheckable(true);
    stableTrigger->setChecked(preferences.value(QStringLiteral("trace/stableTrigger"), false).toBool());
    setScopeIconButton(stableTrigger, tr("Stabiele trigger"),
        scopeIcon({{{1,10},{5,10},{5,5},{9,5}}, {{9,10},{11,12},{15,7}}}),
        tr("Vang een korte onderbreking in het spoor op en zoek in Auto bij een gemiste trigger naar de ingestelde flank."));
    InstrumentLed::onButton(stableTrigger);
    m_shotAct = new QAction(tr("Schermopname meter"), this);
    m_shotAct->setToolTip(tr("Schermopname van het scherm op de meter (Ctrl+P)"));
    connect(m_shotAct, &QAction::triggered, this, [this] {
        emit wantRequest(1, QStringLiteral("DISP:DATA?"), true);
    });
    m_remoteAct = new QAction(tr("Bediening op afstand"), this);
    m_remoteAct->setCheckable(true);
    connect(m_remoteAct, &QAction::triggered, this, [this](bool on) {
        emit wantSet(QStringLiteral("SYST:REM %1").arg(on ? 1 : 0));
        emit wantRequest(2, QStringLiteral("SYST:REM?"), false);
    });
    m_saveViewAct = new QAction(tr("Getoonde opname (CSV)"), this);
    connect(m_saveViewAct, &QAction::triggered, this, [this] { saveCsv(false); });
    m_saveRecordAct = new QAction(tr("Volledige opnamebuffer (CSV)"), this);
    connect(m_saveRecordAct, &QAction::triggered, this, [this] { saveCsv(true); });
    m_copyWaveAct = new QAction(tr("Golfvorm kopiëren"), this);
    m_copyWaveAct->setToolTip(tr("Kopieer de golfvorm als PNG naar het klembord (Ctrl+Shift+C)"));
    connect(m_copyWaveAct, &QAction::triggered, this, &MainWindow::copyWaveform);
    m_reportAct = new QAction(tr("Rapport opslaan…"), this);
    m_reportAct->setToolTip(
        tr("Schrijf een PDF met de golfvorm, de instellingen en de metingen (Ctrl+Shift+E)"));
    connect(m_reportAct, &QAction::triggered, this, &MainWindow::saveBenchReport);
    m_deviceAct = new QAction(tr("Apparaatinformatie"), this);
    connect(m_deviceAct, &QAction::triggered, this, &MainWindow::showDeviceInfo);
    m_spectrumAct = new QAction(tr("Spectrum"), this);
    m_bodeAct = new QAction(tr("Bode"), this);
    m_eyeAct = new QAction(tr("Eye"), this);
    m_spectrumAct->setToolTip(tr("Toon het frequentiespectrum onder de meting."));
    m_bodeAct->setToolTip(tr("Toon de Bode-grafiek en de sweepbediening onder de meting."));
    m_eyeAct->setToolTip(tr("Toon het eye-diagram met de jitterhistogram onder de meting."));
    for (auto *action : {m_spectrumAct, m_bodeAct, m_eyeAct}) {
        action->setCheckable(true);
        action->setEnabled(false);
    }
    m_decoderAct = new QAction(tr("Seriële decoder"), this);
    m_decoderAct->setCheckable(true);
    m_autoReAct = new QAction(tr("Automatisch opnieuw verbinden"), this);
    m_autoReAct->setCheckable(true);
    m_autoReAct->setChecked(true);
    m_parAct = new QAction(tr("Verbinding behouden bij moduswissel"), this);
    m_parAct->setCheckable(true);
    m_parAct->setToolTip(tr("Gebruik dezelfde USB-verbinding bij een moduswissel. Vereist OpenOSC 0.22.10 "
                           "of nieuwer en gaat in bij de volgende verbinding."));
    for (QPushButton *b : {m_run, m_arm, m_center, m_force, m_autoscale})
        b->setEnabled(false);
    m_shotAct->setEnabled(false);
    m_remoteAct->setEnabled(false);
    m_saveViewAct->setEnabled(false);
    m_saveRecordAct->setEnabled(false);

    // Compact connection controls leave the middle of the toolbar clear.
    m_ports = new QComboBox(topbar);
    m_ports->setObjectName(QStringLiteral("portCombo"));
    m_ports->setToolTip(tr("Seriële poort van de meter"));
    // Five characters is the widest label the picker shows (WIFI, COM10).
    // Size to that text plus the stylesheet padding and the arrow, no more.
    QFont comboFont = theme::monoFont();
    comboFont.setPixelSize(12);
    const QFontMetrics comboMetrics(comboFont);
    constexpr int kComboChrome = 30; // 7 px left + 21 px right padding + borders
    m_ports->setFixedSize(comboMetrics.horizontalAdvance(QStringLiteral("00000")) + kComboChrome,
                          theme::kScopeButtonHeight);
    m_ports->view()->setMinimumWidth(310);
    m_ports->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_ports->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_ports->setMinimumContentsLength(5);
    m_ports->installEventFilter(this); // a press on the picker looks for ports first
    linkRow->addWidget(m_ports);
    connect(m_ports, &QComboBox::currentTextChanged, this, [this](const QString &text) {
        m_ports->setToolTip(text.isEmpty() ? tr("Seriële poort van de meter") : text);
    });
    // The picker stays usable while linked: another port starts a new link, and
    // an explicit pick takes over from the auto retry of a port that fails.
    connect(m_ports, &QComboBox::activated, this, [this](int index) {
        const QString port = m_ports->itemData(index).toString();
        if (port.isEmpty())
            return;
        m_reTimer->stop();
        if (m_online) {
            if (port == m_port)
                return;
            m_portWant = port; // opened once the old link is closed
            toggleConnect();
            return;
        }
        m_userClose = false;
        m_portWant.clear();
        m_deadPorts.remove(port);
        m_openPort = port;
        emit wantOpen(port);
    });

    m_connect = iconButton(linkRow, "linkConnect", tr("Verbinden"), connectionIcon(false));
    connect(m_connect, &QPushButton::clicked, this, &MainWindow::toggleConnect);

    addToolbarSeparator(linkRow);
    // The two function pages that stay in the toolbar: save and connection.
    auto *saveButton = iconButton(linkRow, "saveButton", tr("Opslaan"),
        scopeIcon({{{2,2},{12,2},{14,4},{14,14},{2,14},{2,2}},
                   {{5,2},{5,6},{11,6},{11,2}}, {{5,14},{5,9},{11,9},{11,14}}}));
    saveButton->setToolTip(tr("Opslaan") + QLatin1Char('\n')
                           + tr("Schermopname, CSV-bestanden en een PDF-rapport."));
    m_connectionButton = iconButton(linkRow, "connectionButton", tr("Verbinding"),
        scopeIcon({{{3,4},{13,4}}, {{3,8},{13,8}}, {{3,12},{13,12}},
                   {{6,2},{6,6}}, {{10,6},{10,10}}, {{5,10},{5,14}}}));
    m_connectionButton->setToolTip(tr("Verbinding") + QLatin1Char('\n')
                                   + tr("Apparaatinfo, verbinding controleren, auto verbinden en SCPI-verkeer."));

    m_reTimer = new QTimer(this);
    m_reTimer->setInterval(1500);
    connect(m_reTimer, &QTimer::timeout, this, [this] {
        if (!m_modeWant.isEmpty() && m_modeWantClock.elapsed() >= 10000) {
            m_modeWant.clear();
            m_scopeNotice->hide();
            showInstrumentPanel();
            updateLowerPanels();
        }
        if (m_online || m_userClose || (m_modeWant.isEmpty() && !m_autoReAct->isChecked() && !m_firmwareDialog->restarting() && !m_firmwareDialog->waitingForFirmwareVersion())) {
            m_reTimer->stop();
            return;
        }
        // Keep the picker current while offline: a meter that is plugged in shows
        // up and is tried. Then try the port that answered first, else the others.
        refreshPorts();
        const QString port = nextRetryPort();
        if (!port.isEmpty()) {
            m_openPort = port;
            emit wantOpen(port);
        }
    });

    // A port that stays silent is not the meter. The link would otherwise sit on
    // it for minutes (kSilentMs), so the first contact tries the next port.
    m_probeTimer = new QTimer(this);
    m_probeTimer->setSingleShot(true);
    m_probeTimer->setInterval(4000);
    connect(m_probeTimer, &QTimer::timeout, this, [this] {
        if (!m_online || m_linkAnswered || m_port.isEmpty() || m_connectionSession
            || m_firmwareDialog->restarting() || m_firmwareDialog->waitingForFirmwareVersion())
            return;
        m_deadPorts.insert(m_port);
        m_openPort.clear();
        emit wantClose();
    });

    m_link = new QLabel(topbar);
    m_link->setObjectName(QStringLiteral("linkChip"));
    m_link->setProperty("cls", QStringLiteral("chip"));
    m_link->setMaximumWidth(kLinkChipMaxWidth);
    setLinkChip(QStringLiteral("#64748b"), tr("niet verbonden"));
    // The link chip sits on the right of the status bar (added there below),
    // the toolbar has no room left for it on the Scope page.

    addToolbarSeparator(linkRow);
    // The virtual meter sits with the device settings: both act on the
    // instrument rather than on the link.
    m_virtualButton = iconButton(linkRow, "virtualButton", tr("Virtueel"),
        scopeIcon({{{4,4},{12,4},{12,12},{4,12},{4,4}},
                   {{7.75,7.75},{8.25,7.75},{8.25,8.25},{7.75,8.25},{7.75,7.75}},
                   {{6.4,1.8},{6.4,4}}, {{9.6,1.8},{9.6,4}},
                   {{6.4,12},{6.4,14.2}}, {{9.6,12},{9.6,14.2}},
                   {{1.8,6.4},{4,6.4}}, {{1.8,9.6},{4,9.6}},
                   {{12,6.4},{14.2,6.4}}, {{12,9.6},{14.2,9.6}}}));
    m_virtualButton->setToolTip(tr("Virtuele meter") + QLatin1Char('\n')
                                + tr("Simuleer signalen op kanaal 1 en 2 en stel ze in."));
    m_virtualLed = InstrumentLed::onButton(m_virtualButton, InstrumentLed::Accent::Active, false);
    connect(m_virtualButton, &QPushButton::clicked, this, &MainWindow::showVirtualDialog);
    addToolbarSeparator(linkRow);
    // The server and its settings share one section: the switch starts and
    // stops it, the gear opens the address and the QR code. It calls the
    // same start and stop as the Server page, so both always agree.
    m_serverToggle = iconButton(linkRow, "serverToggleButton", tr("MCP-server"),
        scopeIcon({{{3,2},{13,2},{13,7},{3,7},{3,2}}, {{3,9},{13,9},{13,14},{3,14},{3,9}},
                   {{5.2,4.5},{5.9,4.5}}, {{5.2,11.5},{5.9,11.5}}}));
    m_serverToggle->setCheckable(true);
    m_serverLed = InstrumentLed::onButton(m_serverToggle);
    connect(m_serverToggle, &QPushButton::toggled, this, [this](bool on) {
        if (on)
            startServer(QSettings().value(QStringLiteral("server/lan"), false).toBool(),
                        quint16(QSettings().value(QStringLiteral("server/port"),
                                                  RemoteServer::kDefaultPort).toInt()));
        else
            stopServer();
    });
    updateServerToggle();
    m_serverToggle->setContextMenuPolicy(Qt::CustomContextMenu);
    m_serverToggle->setToolTip(tr("MCP-server") + QLatin1Char('\n')
                               + tr("Klik om de server aan of uit te zetten. Rechtsklik voor de instellingen en de QR-code."));
    connect(m_serverToggle, &QWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
        QMenu menu(this);
        auto *settings = menu.addAction(tr("Serverinstellingen en QR-code…"));
        if (menu.exec(m_serverToggle->mapToGlobal(pos)) == settings)
            showServerDialog();
    });
    auto *serverSettings = iconButton(linkRow, "serverSettingsButton",
                                     tr("Serverinstellingen en QR-code…"),
        scopeIcon({{{8,2},{8,4}}, {{8,12},{8,14}}, {{2,8},{4,8}}, {{12,8},{14,8}},
                   {{3.8,3.8},{5.2,5.2}}, {{10.8,10.8},{12.2,12.2}},
                   {{12.2,3.8},{10.8,5.2}}, {{5.2,10.8},{3.8,12.2}},
                   {{8,4.8},{10.2,6.1},{10.2,9.9},{8,11.2},{5.8,9.9},{5.8,6.1},{8,4.8}}}));
    serverSettings->setToolTip(tr("Serverinstellingen en QR-code…") + QLatin1Char('\n')
                               + tr("Adres, LAN, poort en de QR-code voor de telefoon."));
    connect(serverSettings, &QPushButton::clicked, this, [this] { showServerDialog(); });
    addToolbarSeparator(linkRow);
    m_meterSettingsButton = iconButton(linkRow, "meterSettingsButton", tr("Apparaatmenu’s"),
        scopeIcon({{{2,4},{14,4}}, {{2,8},{14,8}}, {{2,12},{14,12}}, {{5,2},{5,6}}, {{11,6},{11,10}}, {{7,10},{7,14}}}));
    m_meterSettingsButton->setCheckable(true);
    InstrumentLed::onButton(m_meterSettingsButton);
    auto *updateDevice = iconButton(linkRow, "deviceUpdateButton", tr("Apparaat bijwerken"),
        scopeIcon({{{8,2},{8,10}}, {{5,7},{8,10},{11,7}}, {{2,10},{2,14},{14,14},{14,10}}}));
#ifndef Q_OS_WIN
    updateDevice->setEnabled(false);
#endif
    addToolbarSeparator(linkRow);
    auto *themeCycle = iconButton(linkRow, "nextThemeButton", tr("Kleurthema"),
        scopeIcon({{{8,1},{11.5,2},{14,4.5},{15,8},{14,11.5},{11.5,14},{8,15},
                    {4.5,14},{2,11.5},{1,8},{2,4.5},{4.5,2},{8,1}},
                   {{8,1},{8,15}}, {{8,5},{13,5}}, {{8,8},{14,8}}, {{8,11},{13,11}}}));
    m_meterThemeButton = iconButton(linkRow, "editMeterThemeButton", tr("Thema’s bewerken"),
        scopeIcon({{{7,3},{2,3},{2,14},{13,14},{13,9}}, {{5,11},{6,8},{12,2},{15,5},{9,11},{5,11}},
                   {{10.5,3.5},{13.5,6.5}}}));
    m_meterThemeButton->setCheckable(true);
    m_meterThemeButton->setToolTip(tr("Thema’s bewerken") + QLatin1Char('\n')
                                   + tr("Bewerk het kleurthema van het scherm op de meter."));
    InstrumentLed::onButton(m_meterThemeButton);
    auto *glow = iconButton(linkRow, "traceGlowButton", tr("Gloed"),
        scopeIcon({{{6,6},{10,6},{11,8},{10,10},{6,10},{5,8},{6,6}},
                   {{8,1},{8,3}}, {{8,13},{8,15}}, {{1,8},{3,8}}, {{13,8},{15,8}},
                   {{3,3},{4,4}}, {{12,12},{13,13}}, {{13,3},{12,4}}, {{4,12},{3,13}}}));
    glow->setCheckable(true);
    glow->setChecked(preferences.value(QStringLiteral("trace/glow"), true).toBool());
    glow->setToolTip(tr("Gloed") + QLatin1Char('\n') + tr("Schakel de zachte gloed rond de scherpe trace."));
    InstrumentLed::onButton(glow);

    const QPair<QPushButton *, const char *> traceOptions[] = {
        {smooth, "trace/smooth"}, {stabilize, "trace/stabilize"}, {stableTrigger, "trace/stableTrigger"},
        {glow, "trace/glow"}
    };
    for (const auto &[button, setting] : traceOptions) {
        const QString key = QString::fromLatin1(setting);
        connect(button, &QPushButton::toggled, this, [key](bool checked) { QSettings().setValue(key, checked); });
    }

    const bool english = language::savedEnglish();
    auto *languageToggle = iconButton(linkRow, "languageToggle", english ? QStringLiteral("Nederlands")
                                                                     : QStringLiteral("English"),
                                         languageFlag(english));
    const QString languageHelp = english ? tr("Taal wijzigen naar Nederlands") : tr("Taal wijzigen naar Engels");
    languageToggle->setAccessibleName(languageHelp);
    languageToggle->setToolTip(languageHelp);
    languageToggle->setIconSize(QSize(19, 12));
    connect(languageToggle, &QPushButton::clicked, this, [this, languageToggle, english] {
        if (m_leaving || !m_modeWant.isEmpty() || m_analysis->sweepBusy() || m_gen->applying()) {
            statusBar()->showMessage(tr("Wacht tot de meter klaar is voordat je van taal wisselt."), 4500);
            return;
        }
        languageToggle->setEnabled(false);
        m_languageSwitch = !english;
        m_languagePort = m_online ? m_port : QString();
        close();
    });
    addToolbarSeparator(linkRow);
    auto *minimize = iconButton(linkRow, "windowMinimize", tr("Minimaliseren"), scopeIcon({{{3,8},{13,8}}}));
    auto *fullScreen = iconButton(linkRow, "windowFullScreen", tr("Volledig scherm aan of uit"),
        scopeIcon({{{2,6},{2,2},{6,2}}, {{10,2},{14,2},{14,6}},
                   {{14,10},{14,14},{10,14}}, {{6,14},{2,14},{2,10}}}));
    auto *closeWindow = iconButton(linkRow, "windowClose", tr("Venster sluiten"),
        scopeIcon({{{3,3},{13,13}}, {{13,3},{3,13}}}));
    connect(minimize, &QPushButton::clicked, this, &QWidget::showMinimized);
    connect(fullScreen, &QPushButton::clicked, this, &MainWindow::toggleFullScreen);
    auto *fullScreenKey = new QShortcut(QKeySequence(QStringLiteral("Alt+Return")), this);
    connect(fullScreenKey, &QShortcut::activated, this, &MainWindow::toggleFullScreen);
    connect(closeWindow, &QPushButton::clicked, this, &QWidget::close);
    setMenuWidget(topbar);

    // --- Central waveform view ---------------------------------------
    // Plot over the buffer overview strip.
    auto *centerBox = new QWidget(this);
    centerBox->setObjectName(QStringLiteral("scopeDisplay"));
    centerBox->setAttribute(Qt::WA_StyledBackground, true);
    auto *bezel = new QVBoxLayout(centerBox);
    bezel->setContentsMargins(4, 4, 4, 4);
    auto *displayWell = new QWidget(centerBox);
    displayWell->setObjectName(QStringLiteral("scopeDisplayWell"));
    displayWell->setAttribute(Qt::WA_StyledBackground, true);
    bezel->addWidget(displayWell);
    auto *clay = new QVBoxLayout(displayWell);
    clay->setContentsMargins(4, 4, 4, 4);
    clay->setSpacing(theme::kScopePanelGap);
    m_scopeNotice = new QLabel(centerBox);
    m_scopeNotice->setObjectName(QStringLiteral("scopeNotice"));
    m_scopeNotice->setWordWrap(true);
    m_scopeNotice->hide();
    clay->addWidget(m_scopeNotice);
    auto *timeDial = new ScopeDial(centerBox);
    timeDial->setObjectName(QStringLiteral("scopeTimeDial"));
    timeDial->setAccessibleName(tr("Tijdbasis"));
    // As the meter's Left/Right: left is faster, right is slower.
    timeDial->setClickReversed(true);
    timeDial->setToolTip(tr("Tijd/div: klik links voor sneller en rechts voor langzamer, sleep omhoog of omlaag, of gebruik het scrollwiel"));
    m_horiz = new HorizBar(timeDial, m_center, centerBox);
    m_scopeSplitter = new ScopePanelSplitter(displayWell);
    m_scopeStack = new QStackedWidget(m_scopeSplitter);
    m_scopeSplitter->addWidget(m_scopeStack);
    m_scopeSplitter->setStretchFactor(0, 1);
    auto *scopeScreen = new QWidget(m_scopeStack);
    auto *scopeLayout = new QVBoxLayout(scopeScreen);
    scopeLayout->setContentsMargins(0, 0, 0, 0);
    scopeLayout->setSpacing(theme::kScopePanelGap);
    m_scopeStack->addWidget(scopeScreen);
    clay->addWidget(m_scopeSplitter, 1);
    auto *screenHeader = new QWidget(scopeScreen);
    screenHeader->setObjectName(QStringLiteral("scopeScreenHeader"));
    auto *header = new QHBoxLayout(screenHeader);
    header->setContentsMargins(10, 4, 10, 4);
    auto *screenChannel = new QLabel(screenHeader);
    screenChannel->setObjectName(QStringLiteral("scopeScreenChannel"));
    auto *screenTime = new QLabel(tr("Tijd/div —"), screenHeader);
    auto *screenTrigger = new QLabel(tr("Trigger —"), screenHeader);
    m_screenRun = new QLabel(tr("Gestopt"), screenHeader);
    header->addWidget(screenChannel);
    header->addWidget(screenTime);
    header->addWidget(screenTrigger);
    header->addStretch();
    m_screenSource = new QLabel(screenHeader);
    m_screenSource->setObjectName("scopeSource");
    header->addWidget(m_screenSource);
    header->addWidget(m_screenRun);
    scopeLayout->addWidget(screenHeader);
    m_view = new WaveView(scopeScreen);
    scopeLayout->addWidget(m_view, 1);
    auto *overview = new OverviewStrip(m_view, scopeScreen);
    scopeLayout->addWidget(overview);
    m_view->setTraceGlow(glow->isChecked());
    connect(glow, &QPushButton::toggled, m_view, &WaveView::setTraceGlow);
    connect(glow, &QPushButton::toggled, overview, &OverviewStrip::refreshTheme);
    // Bottom row: measurements and hardware counter.
    auto *bottom = new QWidget(scopeScreen);
    bottom->setObjectName(QStringLiteral("bottomRow"));
    bottom->setProperty("scopeBottomPanel", true);
    bottom->setAttribute(Qt::WA_StyledBackground, true);
    auto *blay = new QVBoxLayout(bottom);
    blay->setContentsMargins(theme::kBottomPanelSideMargin, 3, theme::kBottomPanelSideMargin, 3);
    blay->setSpacing(theme::kBottomPanelSpacing);
    auto *summary = new QHBoxLayout;
    summary->setSpacing(theme::kBottomPanelSpacing);
    auto *channelOne = new QLabel(tr("CH1    —"), bottom);
    auto *channelTwo = new QLabel(tr("CH2    —"), bottom);
    auto *sampleInfo = new QLabel(tr("Opname    —"), bottom);
    auto *triggerInfo = new QLabel(tr("Trigger    —"), bottom);
    channelOne->setObjectName(QStringLiteral("scopeSummaryCh1"));
    channelTwo->setObjectName(QStringLiteral("scopeSummaryCh2"));
    for (auto *label : {channelOne, channelTwo, sampleInfo, triggerInfo}) {
        label->setProperty("scopeSummary", true);
        summary->addWidget(label);
    }
    // MATH and the marker controls sit with the measurement values: each
    // button is next to the number it changes. The toolbar keeps its room for
    // the scope functions.
    auto *mathButton = new QPushButton(tr("MATH"), bottom);
    mathButton->setObjectName(QStringLiteral("mathButton"));
    mathButton->setProperty("cls", QStringLiteral("measMath"));
    mathButton->setAccessibleName(tr("MATH en metingen"));
    mathButton->setToolTip(tr("MATH en metingen") + QLatin1Char('\n')
                           + tr("Kies CH1 + CH2 of CH1 − CH2 en welke waarden de meter toont."));
    summary->addWidget(mathButton);
    // Ripple and the decoder are analysis switches like MATH: text buttons
    // in the measurement row, next to the values they change.
    m_ripple = new QPushButton(tr("RIMPEL"), bottom);
    m_ripple->setObjectName(QStringLiteral("rippleButton"));
    m_ripple->setProperty("cls", QStringLiteral("measMath"));
    m_ripple->setAccessibleName(tr("Rimpel"));
    m_ripple->setCheckable(true);
    m_ripple->setChecked(preferences.value(QStringLiteral("analysis/ripple"), false).toBool());
    m_ripple->setToolTip(tr("Rimpel") + QLatin1Char('\n')
        + tr("Zoek een periodieke rimpel en toon de boven- en onderkant met de Vpp. ? bij ruis, clipping of te weinig resolutie."));
    connect(m_ripple, &QPushButton::toggled, this, [this](bool on) {
        QSettings().setValue(QStringLiteral("analysis/ripple"), on);
        m_rippleClock.invalidate();
        if (!on)
            clearRipple();
        else if (m_view && m_view->hasFrame())
            updateRipple(m_view->frame());
    });
    m_decoderButton = new QPushButton(tr("DECODER"), bottom);
    m_decoderButton->setObjectName(QStringLiteral("decoderButton"));
    m_decoderButton->setProperty("cls", QStringLiteral("measMath"));
    m_decoderButton->setAccessibleName(tr("Seriële decoder"));
    m_decoderButton->setCheckable(true);
    m_decoderButton->setToolTip(tr("Seriële decoder") + QLatin1Char('\n')
                                + tr("Toon de decoder onder de golfvorm."));
    summary->addSpacing(2);
    summary->addWidget(m_ripple);
    summary->addSpacing(2);
    summary->addWidget(m_decoderButton);
    // The other function switches are text buttons too, so the toolbar
    // keeps only the trace and audio controls.
    m_logicLevels = new QPushButton(tr("DIGITAL"), bottom);
    m_logicLevels->setObjectName(QStringLiteral("logicLevelsButton"));
    m_logicLevels->setProperty("cls", QStringLiteral("measMath"));
    m_logicLevels->setAccessibleName(tr("Logische niveaus"));
    m_logicLevels->setCheckable(true);
    m_logicLevels->setChecked(preferences.value(QStringLiteral("analysis/logicLevels"), false).toBool());
    m_logicLevels->setToolTip(tr("Logische niveaus") + QLatin1Char('\n')
        + tr("Toon 1 en 0 bij een digitaal signaal met twee stabiele niveaus, of ? bij een zwevend of onduidelijk signaal.")
        + QLatin1Char('\n') + tr("Bij te veel perioden in beeld blijven de labels weg."));
    connect(m_logicLevels, &QPushButton::toggled, this, [this](bool on) {
        QSettings().setValue(QStringLiteral("analysis/logicLevels"), on);
        if (!on)
            clearLogicLevels();
        else if (m_view && m_view->hasFrame())
            updateLogicLevels(m_view->frame());
    });
    m_xyButton = new QPushButton(tr("X-Y"), bottom);
    m_xyButton->setObjectName(QStringLiteral("xyButton"));
    m_xyButton->setProperty("cls", QStringLiteral("measMath"));
    m_xyButton->setAccessibleName(tr("X-Y (Lissajous)"));
    m_xyButton->setCheckable(true);
    m_xyButton->setToolTip(tr("X-Y (Lissajous)") + QChar(10)
        + tr("Zet CH1 op de X-as en CH2 op de Y-as en toon het faseverschil en de versterking tussen de kanalen."));
    connect(m_xyButton, &QPushButton::toggled, this, [this](bool on) {
        if (on) {
            if (!m_xy) {
                m_xy = new XyDialog(this);
                connect(m_xy, &QDialog::finished, this, [this] {
                    if (m_xyButton) {
                        const QSignalBlocker block(m_xyButton);
                        m_xyButton->setChecked(false);
                    }
                });
            }
            if (m_view && m_view->hasFrame())
                m_xy->setFrame(m_view->frame());
            m_xy->show();
            m_xy->raise();
            m_xy->activateWindow();
        } else if (m_xy) {
            m_xy->hide();
        }
    });
    m_eyeButton = new QPushButton(tr("EYE"), bottom);
    m_eyeButton->setObjectName(QStringLiteral("eyeButton"));
    m_eyeButton->setProperty("cls", QStringLiteral("measMath"));
    m_eyeButton->setAccessibleName(tr("Eye"));
    m_eyeButton->setCheckable(true);
    m_bodeButton = new QPushButton(tr("BODE"), bottom);
    m_bodeButton->setObjectName(QStringLiteral("bodeButton"));
    m_bodeButton->setProperty("cls", QStringLiteral("measMath"));
    m_bodeButton->setAccessibleName(tr("Bode"));
    m_bodeButton->setCheckable(true);
    summary->addSpacing(2);
    summary->addWidget(m_logicLevels);
    summary->addSpacing(2);
    summary->addWidget(m_xyButton);
    summary->addSpacing(2);
    summary->addWidget(m_eyeButton);
    summary->addSpacing(2);
    summary->addWidget(m_bodeButton);
    auto *videoButton = new QPushButton(QStringLiteral("VIDEO"), bottom);
    videoButton->setObjectName(QStringLiteral("videoButton"));
    videoButton->setProperty("cls", QStringLiteral("measMath"));
    videoButton->setToolTip(tr("Composietvideo als stilstaand beeld"));
    summary->addSpacing(2);
    summary->addWidget(videoButton);
    m_video = new VideoPanel(m_scopeStack);
    m_scopeStack->addWidget(m_video);
    connect(videoButton, &QPushButton::clicked, this, [this] {
        m_scopeStack->setCurrentWidget(m_video);
        if (m_virtual && (m_virtualSource[0].video() || m_virtualSource[1].video())) {
            m_video->openProbe(m_virtualSource[0].video() ? 1 : 2);
        } else if (m_video->status().isEmpty())
            m_video->start();
    });
    summary->addStretch();
    const auto bottomIcon = [bottom](QHBoxLayout *row, const char *name,
                                     const QString &label, const QIcon &icon) {
        auto *button = new ToolbarButton(icon, QString(), bottom);
        button->setObjectName(QString::fromLatin1(name));
        button->setAccessibleName(label);
        button->setToolTip(label);
        button->setProperty("markerButton", true);
        // The marker glyphs sit one pixel lower, in line with the values.
        button->setProperty("iconShift", 1);
        button->setIconSize(QSize(theme::kScopeButtonIconSize, theme::kScopeButtonIconSize));
        button->setFixedSize(theme::kScopeButtonWidth, theme::kScopeButtonHeight);
        row->addWidget(button);
        return button;
    };
    QPushButton *markerH = bottomIcon(summary, "markerH", tr("Marker-H"),
        scopeIcon({{{3,4},{13,4}}, {{3,12},{13,12}}}));
    QPushButton *markerV = bottomIcon(summary, "markerV", tr("Marker-V"),
        scopeIcon({{{4,3},{4,13}}, {{12,3},{12,13}}}));
    QPushButton *autoMarkers = bottomIcon(summary, "autoPlaceCursors", tr("Auto-Marker"),
        scopeIcon({{{3,3},{3,13}}, {{13,3},{13,13}}, {{5.5,11},{8,5},{10.5,11}}, {{6.5,9},{9.5,9}}}));
    QPushButton *markersOff = bottomIcon(summary, "markersOff", tr("Marker-Off"),
        scopeIcon({{{3,3},{3,13}}, {{13,3},{13,13}}, {{5.8,5.8},{10.2,10.2}}, {{10.2,5.8},{5.8,10.2}}}));
    QPushButton *markerChannel = bottomIcon(summary, "markerChannel", tr("Marker-kanaal"), QIcon());
    markerH->setCheckable(true);
    markerV->setCheckable(true);
    InstrumentLed::onButton(markerH);
    InstrumentLed::onButton(markerV);
    markerH->setToolTip(tr("Marker-H") + QLatin1Char('\n')
                       + tr("Plaats twee horizontale spanningsmarkers. Klik eerst voor A en daarna voor B."));
    markerV->setToolTip(tr("Marker-V") + QLatin1Char('\n')
                       + tr("Plaats twee verticale tijdmarkers. Klik eerst voor A en daarna voor B."));
    autoMarkers->setToolTip(tr("Auto-Marker") + QLatin1Char('\n')
                           + tr("Plaats alle markers op één periode van het zichtbare signaal."));
    markersOff->setToolTip(tr("Marker-Off") + QLatin1Char('\n') + tr("Markers uit"));
    blay->addLayout(summary);
    auto *readouts = new QDockWidget(tr("Metingen"), this);
    readouts->setObjectName(QStringLiteral("scopeReadoutsDock"));
    readouts->setFeatures(QDockWidget::NoDockWidgetFeatures);
    readouts->setAllowedAreas(Qt::BottomDockWidgetArea);
    readouts->setTitleBarWidget(new QWidget(readouts));
    m_meas = new MeasBar(readouts);
    connect(m_meas, &MeasBar::logFailed, this, [this](const QString &message) {
        statusBar()->showMessage(message, 30000);
    });
    readouts->setWidget(m_meas);
    addDockWidget(Qt::BottomDockWidgetArea, readouts);
    setCorner(Qt::BottomRightCorner, Qt::BottomDockWidgetArea);
    m_meas->show();
    scopeLayout->addWidget(bottom);
    setCentralWidget(centerBox);
    const auto instrumentScreen = [this](const QString &title, const QString &name,
                                         QWidget *&screen, QPushButton *&close, bool closeMeterMode = true) {
        screen = new QWidget(m_scopeStack);
        screen->setObjectName(name + QStringLiteral("Screen"));
        // Instrument settings must not contribute to the scope's minimum size.
        screen->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
        auto *layout = new QVBoxLayout(screen);
        layout->setContentsMargins(kInstrumentMargins);
        layout->setSpacing(kInstrumentSpacing);
        auto *header = new InstrumentHeader(title, name, tr("Sluiten"), screen);
        close = header->closeButton();
        close->setToolTip(tr("Terug naar de oscilloscoop"));
        layout->addWidget(header);
        if (closeMeterMode)
            connect(close, &QPushButton::clicked, this, [this] { requestMeterMode(QStringLiteral("SCOP")); });
        m_scopeStack->addWidget(screen);
        return layout;
    };
    const auto settingsCard = [](QWidget *parent) {
        auto *card = new QFrame(parent);
        card->setProperty("instrumentCard", true);
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(kInstrumentCardMargins);
        return card;
    };

    auto *generatorLayout = instrumentScreen(tr("Signaalgenerator"), QStringLiteral("generator"),
                                             m_generatorScreen, m_generatorClose);
    auto *generatorCard = settingsCard(m_generatorScreen);
    auto *generatorBody = qobject_cast<QVBoxLayout *>(generatorCard->layout());
    generatorBody->setSpacing(10);
    m_gen = new GenPanel(generatorCard, true, false);
    generatorBody->addWidget(m_gen);
    auto *generatorDivider = new QFrame(generatorCard);
    generatorDivider->setObjectName(QStringLiteral("generatorDivider"));
    generatorDivider->setFixedHeight(1);
    generatorBody->addWidget(generatorDivider);
    m_gen->addScopePreview(generatorBody);
    generatorLayout->addWidget(generatorCard, 1);

    auto *multimeterLayout = instrumentScreen(tr("Multimeter"), QStringLiteral("multimeter"),
                                              m_multimeterScreen, m_multimeterClose);
    auto *multimeterCard = settingsCard(m_multimeterScreen);
    m_dmm = new DmmPanel(multimeterCard, true, true);
    multimeterCard->layout()->addWidget(m_dmm);
    multimeterLayout->addWidget(multimeterCard, 1);
    QPushButton *closeSettings = nullptr;
    auto *meterLayout = instrumentScreen(tr("Apparaatinstellingen"), QStringLiteral("meterSettings"),
                                          m_meterSettingsScreen, closeSettings, false);
    m_firmwareDialog = new FirmwareDialog(
        [this](const QString &cmd, const QByteArray &data) { emit wantFirmwareWrite(cmd, data); },
        [this](const QString &cmd) { emit wantFirmwareQuery(FirmwareDialog::ReplyTag, cmd); },
        [this](bool paused) {
            if (paused) {
                m_capTimer->stop();
                m_modePoll->stop();
                emit wantPumpStop();
                m_decoder->setActive(false);
                m_analysis->setActive(false);
            } else if (m_online) {
                m_modePoll->start();
                if (m_meterMode == QLatin1String("SCOP")) {
                    m_decoder->setActive(true);
                    emit wantPumpStart();
                }
                updateLowerPanels();
            }
        }, this);
    m_firmwareDialog->setWizardReconnect([this](const QString &port) {
        if (m_online)
            return;
        m_userClose = false;
        if (!port.isEmpty()) {
            m_lastPort = port;
            emit wantOpen(port);
        } else if (!m_lastPort.isEmpty()) {
            m_reTimer->start();
        }
    });
    connect(updateDevice, &QPushButton::clicked, this, [this] {
        if (!m_analysis->sweepBusy())
            m_firmwareDialog->openUpdateWizard();
    });
    auto *firmwareButton = new QPushButton(tr("Firmwareonderhoud"), m_meterSettingsScreen);
    firmwareButton->setObjectName(QStringLiteral("firmwareMaintenanceButton"));
    auto *meterHeader = qobject_cast<QHBoxLayout *>(meterLayout->itemAt(0)->widget()->layout());
    meterHeader->insertWidget(meterHeader->count() - 1, firmwareButton);
    connect(firmwareButton, &QPushButton::clicked, this, [this] {
        if (!m_analysis->sweepBusy())
            m_firmwareDialog->exec();
    });
    auto *meterCard = settingsCard(m_meterSettingsScreen);
    m_meterControls = new ScopeSettingsPanel(
        [this](int tag, const QString &cmd) { emit wantLatestRequest(tag, cmd, false, QStringLiteral("meterMenus")); },
        [this](const QString &cmd) { emit wantSet(cmd); }, meterCard);
    m_meterControls->setObjectName(QStringLiteral("meterControls"));
    m_meterControls->addGroup(0, tr("Weergave"), "DISP:CONT",
        {{"Tracestijl", "TRACESTYLE"}, {"Raster", "GRID"}, {"Rasterhelderheid", "GRIDBRIGHTNESS"},
         {"Vierkant raster", "SQUAREGRID"}, {"Persistentie", "PERSISTENCE"}, {"Middelen", "AVERAGE"},
         {"Piek vasthouden", "PEAKHOLD"}, {"Interpolatie", "INTERPOLATION"}, {"MATH", "MATH"},
         {"Schermweergave", "VIEW"}, {"FFT-bron", "FFTSOURCE"}, {"FFT-venster", "FFTWINDOW"}, {"FFT zonder DC", "FFTDC"},
         {"FFT volle snelheid", "FFTFULLRATE"},
         {"Frequentieteller decimalen", "COUNTERDECIMALS"}, {"Frequentieteller bron", "COUNTERSOURCE"}});
    for (int channel = 1; channel <= 2; ++channel)
        m_meterControls->addGroup(1, tr("Kanaal %1").arg(channel), channel == 1 ? "CHAN1:CONT" : "CHAN2:CONT",
            {{"Kanaal aan/uit", "ENABLED"}, {"Koppeling", "COUPLING"}, {"Probefactor", "PROBE"},
             {"Schaal", "SCALE"}, {"Omkeren", "INVERT"}, {"Tracehelderheid", "BRIGHTNESS"}, {"Dichtheid", "DENSITY"}});
    m_meterControls->addGroup(2, tr("Opname"), "ACQ:CONT",
        {{"Tijdbasis", "TIMEBASE"}, {"Geheugen", "MEMORY"}, {"Samplefrequentie", "RATE"},
         {"Rolmodus", "ROLLING"}, {"Diep geheugen", "DEEPMEMORY"}});
    m_meterControls->addGroup(2, tr("Metingen"), "MEAS:CONT",
        {{"Meetbasis", "BASIS"}, {"Kort meetvenster", "SHORTWINDOW"},
         {"CH1 meting 1", "CH1M1"}, {"CH1 meting 2", "CH1M2"},
         {"CH2 meting 1", "CH2M1"}, {"CH2 meting 2", "CH2M2"}});
    m_meterSettingsNotice = new QLabel(tr("Verbind een meter met ondersteuning voor SCPI-apparaatmenu’s."), meterCard);
    m_meterTabs = new QTabBar(meterCard);
    m_meterTabs->setObjectName(QStringLiteral("meterSettingsTabs"));
    m_meterTabs->addTab(tr("Scope"));
    m_meterTabs->addTab(tr("Apparaat"));
    m_meterTabs->addTab(tr("Multimeter"));
    m_meterTabs->addTab(tr("Bestanden op de meter"));
    auto *meterPages = new QStackedWidget(meterCard);
    const auto writeSetting = [this](const QString &cmd) { emit wantSet(cmd); };
    const auto querySetting = [this](int tag, const QString &cmd) {
        emit wantLatestRequest(tag, cmd, false, QStringLiteral("meterMenus"));
    };
    m_meterDeviceControls = new DeviceSettingsPanel(querySetting, writeSetting, meterPages);
    m_meterDmmControls = new ScopeSettingsPanel(querySetting, writeSetting, meterPages, 80, 89);
    m_meterDmmControls->addGroup(0, tr("Meting"), "SYST:DMM:CONT",
        {{"Bereik", "RANGE"}, {"Relatief", "RELATIVE"}, {"Thermokoppel", "THERMOCOUPLE"},
         {"Referentiejunctie", "JUNCTION"}, {"Referentietemperatuur", "COLDJUNCTION"}, {"Temperatuureenheid", "TEMPUNIT"}});
    m_meterDmmControls->addGroup(1, tr("Weergave"), "SYST:DMM:CONT",
        {{"Weergave", "DISPLAY"}, {"Kleuren", "COLORS"}, {"Cijfers", "DIGITS"},
         {"Statistiek", "STATISTICS"}, {"Balkgrafiek", "BARGRAPH"}, {"Eenheid balk", "BARUNIT"}});
    m_meterDmmControls->addGroup(2, tr("Registratie"), "SYST:DMM:CONT",
        {{"Loggen", "LOGGING"}, {"Logmodus", "LOGMODE"}, {"Loginterval", "LOGINTERVAL"},
         {"Logduur", "LOGDURATION"}, {"Logdrempel", "LOGTHRESHOLD"}, {"Seriële uitvoer", "SERIAL"}});
    m_meterFiles = new MeterFilesPanel([this](int tag, const QString &cmd, bool raw) {
        emit wantLatestRequest(tag, cmd, raw, QStringLiteral("meterFiles"));
    }, writeSetting, meterPages);
    m_meterFiles->setUseAsMask([this](const WaveFrame &frame) {
        const int channel = frame.ch[0].valid ? 0 : frame.ch[1].valid ? 1 : -1;
        if (channel < 0 || !m_view->setReferenceFrame(frame.ch[channel], channel))
            return;
        m_view->setMaskEnabled(true);
        if (auto *check = findChild<QCheckBox *>(QStringLiteral("maskCheck"))) {
            const QSignalBlocker block(check);
            check->setEnabled(true);
            check->setChecked(true);
        }
        statusBar()->showMessage(tr("Masker geladen uit de opname."), 4000);
    });
    meterPages->addWidget(m_meterControls);
    meterPages->addWidget(m_meterDeviceControls);
    meterPages->addWidget(m_meterDmmControls);
    meterPages->addWidget(m_meterFiles);
    for (auto *panel : {m_meterControls, m_meterDmmControls})
        panel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    meterCard->layout()->addWidget(m_meterTabs);
    meterCard->layout()->addWidget(m_meterSettingsNotice);
    meterCard->layout()->addWidget(meterPages);
    meterLayout->addWidget(meterCard, 1);
    connect(m_meterTabs, &QTabBar::currentChanged, this, [this, meterPages](int tab) {
        meterPages->setCurrentIndex(tab);
        showInstrumentPanel();
    });
    connect(m_meterSettingsButton, &QPushButton::clicked, this, [this](bool on) {
        m_meterSettingsOpen = on && m_modeWant.isEmpty();
        if (m_meterSettingsOpen) {
            m_meterThemeOpen = false;
            // Scope and multimeter settings only work in their own mode, so show the page for the mode the meter is in.
            updateMeterSettingsTabs();
        }
        showInstrumentPanel();
        updateLowerPanels();
    });
    connect(closeSettings, &QPushButton::clicked, this, [this] {
        m_meterSettingsOpen = false;
        showInstrumentPanel();
        updateLowerPanels();
    });
    m_dmm->setActive(false);
    m_gen->setActive(false);
    QPushButton *closeMeterTheme = nullptr;
    auto *themeLayout = instrumentScreen(tr("Meterthema"), QStringLiteral("meterTheme"),
                                          m_meterThemeScreen, closeMeterTheme, false);
    auto *themeCard = settingsCard(m_meterThemeScreen);
    themeCard->layout()->addWidget(new MeterThemeEditor(themeCard));
    themeLayout->addWidget(themeCard, 1);
    const auto setMeterThemeOpen = [this](bool on) {
        m_meterThemeOpen = on && m_modeWant.isEmpty();
        if (m_meterThemeOpen)
            m_meterSettingsOpen = false;
        showInstrumentPanel();
        updateLowerPanels();
    };
    connect(m_meterThemeButton, &QPushButton::clicked, this, setMeterThemeOpen);
    connect(closeMeterTheme, &QPushButton::clicked, this, [setMeterThemeOpen] { setMeterThemeOpen(false); });
    m_view->setSmooth(smooth->isChecked());
    m_view->setStabilized(stabilize->isChecked());
    m_view->setStableTrigger(stableTrigger->isChecked());
    connect(smooth, &QPushButton::toggled, m_view, &WaveView::setSmooth);
    connect(stabilize, &QPushButton::toggled, m_view, &WaveView::setStabilized);
    connect(stableTrigger, &QPushButton::toggled, m_view, &WaveView::setStableTrigger);
    connect(m_dmm, &DmmPanel::wantRequest, this, &MainWindow::wantLatestRequest);
    connect(m_dmm, &DmmPanel::logError, this, [this](const QString &message) {
        statusBar()->showMessage(message, 10000);
    });
    connect(m_dmm, &DmmPanel::wantSet, this, &MainWindow::wantSet);
    connect(m_dmm, &DmmPanel::continuityChanged, this, &MainWindow::continuityChanged);
    connect(m_gen, &GenPanel::wantRequest, this, &MainWindow::wantRequest);
    connect(m_gen, &GenPanel::wantSet, this, &MainWindow::wantSet);
    connect(m_gen, &GenPanel::returnToScope, this,
            [this] { requestMeterMode(QStringLiteral("SCOP")); });
    connect(m_gen, &GenPanel::applyMessage, this, [this](const QString &message) {
        statusBar()->showMessage(message, 6000);
    });
    connect(m_center, &QPushButton::clicked, m_view, &WaveView::centerTrigger);

    auto *left = new QDockWidget(tr("Scopebediening"), this);
    left->setObjectName(QStringLiteral("channelsDock"));
    m_leftDock = left;
    left->setAllowedAreas(Qt::RightDockWidgetArea);
    left->setFeatures(QDockWidget::NoDockWidgetFeatures);
    left->setTitleBarWidget(new QWidget(left));
    m_controls = new ControlDock(left);
    left->setWidget(m_controls);

    auto *controlsGrip = new ScopeControlsGrip(centerBox, left, this);
    controlsGrip->setObjectName(QStringLiteral("scopeControlsGrip"));
    const auto updateGripLabel = [controlsGrip](bool collapsed) {
        const QString label = collapsed ? tr("Scopebediening uitklappen") : tr("Scopebediening inklappen");
        controlsGrip->setAccessibleName(label);
        controlsGrip->setToolTip(label);
    };
    updateGripLabel(false);
    connect(controlsGrip, &QPushButton::toggled, this, [this, updateGripLabel](bool collapsed) {
        m_controlsCollapsed = collapsed;
        m_leftDock->setVisible(!m_clean && !collapsed);
        updateGripLabel(collapsed);
    });

    const auto section = [this](const QString &name) {
        auto *card = new QFrame(m_controls);
        card->setObjectName(name);
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(8);
        return card;
    };
    auto *acquisition = section(QStringLiteral("scopeAcquisition"));
    auto *systemLayout = qobject_cast<QVBoxLayout *>(acquisition->layout());
    auto *acqRow = new QHBoxLayout;
    acqRow->setSpacing(6);
    systemLayout->addLayout(acqRow);
    auto *instruments = section(QStringLiteral("instrumentKeys"));
    auto *instrumentRow = new QHBoxLayout;
    auto *analysisRow = new QHBoxLayout;
    instrumentRow->setSpacing(8);
    analysisRow->setSpacing(8);
    auto *keys = qobject_cast<QVBoxLayout *>(instruments->layout());
    keys->addLayout(instrumentRow);
    keys->addLayout(analysisRow);
    const auto panelKey = [](QPushButton *key, const QString &caption) {
        key->setProperty("panelKey", true);
        key->setText(caption.toUpper());
        key->setMinimumSize(0, 38);
        key->setMaximumSize(QWIDGETSIZE_MAX, 64);
        key->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
    };
    panelKey(m_run, QStringLiteral("RUN/STOP"));
    panelKey(m_arm, tr("Eenmalig"));
    auto *singleLed = InstrumentLed::onButton(m_arm, InstrumentLed::Accent::Active, false);
    connect(m_arm, &QPushButton::pressed, singleLed, [singleLed] { singleLed->setLit(true); });
    connect(m_arm, &QPushButton::released, singleLed, [singleLed] { singleLed->setLit(false); });
    panelKey(m_autoscale, QStringLiteral("AUTO"));
    QPushButton *toolKey = new ToolbarButton(this);
    toolKey->setObjectName(QStringLiteral("toolsetButton"));
    toolKey->setCheckable(true);
    toolKey->setToolTip(tr("Elektronica-rekenhulpen"));
    toolKey->setIcon(scopeIcon({{{2,1},{14,1},{14,15},{2,15},{2,1}}, {{5,4},{11,4}},
        {{5,8},{6,8}}, {{10,8},{11,8}}, {{5,12},{6,12}}, {{10,12},{11,12}}}));
    panelKey(toolKey, QStringLiteral("Toolset"));
    InstrumentLed::onButton(toolKey);
    m_toolset = makeToolset(m_scopeStack, [toolKey] { toolKey->click(); });
    // The full-height calculator must not constrain the scope/analysis splitter.
    const auto measureIcon = scopeIcon({{{1,8},{4,8},{6,2},{9,14},{11,8},{15,8}}});
    for (auto *edit : m_toolset->findChildren<QLineEdit *>()) {
        if (ToolUnit::fromField(edit->accessibleName()).base.isEmpty())
            continue;
        auto *action = edit->addAction(measureIcon, QLineEdit::TrailingPosition);
        action->setObjectName("toolMeasure");
        action->setText(tr("Meetwaarde overnemen"));
        action->setToolTip(tr("Meetwaarde overnemen van de fysieke multimeter of oscilloscoop"));
        connect(action, &QAction::triggered, this, [this, edit] {
            const auto unit = ToolUnit::fromField(edit->accessibleName());
            auto *menu = new QMenu(edit);
            menu->setAttribute(Qt::WA_DeleteOnClose);
            menu->addSection(tr("Meting voor %1").arg(edit->accessibleName()));
            int choices = 0;
            auto offer = [&](const QString &source, double value) {
                if (!std::isfinite(value / unit.factor))
                    return;
                const auto number = QString::number(value / unit.factor, 'g', 9);
                const auto description = source + "   " + number + " " + unit.text;
                auto *choice = menu->addAction(description);
                connect(choice, &QAction::triggered, edit, [edit, number, description] {
                    edit->setText(number);
                    edit->setToolTip(description);
                });
                ++choices;
            };
            const bool physical = m_online && !m_virtual && !m_virtualPending && m_modeWant.isEmpty();
            if (physical && m_meterMode == "DMM") {
                QString base, label;
                double value = 0;
                if (m_dmm->toolReading(base, value, label) && base == unit.base)
                    offer(tr("Multimeter · %1").arg(label), value);
            }
            if (physical && m_meterMode == "SCOP") {
                for (int c = 0; c < 2; ++c) {
                    const auto res = m_meas->toolReading(c);
                    if (res.clipHigh || res.clipLow)
                        continue;
                    for (auto k : {meas::Mean, meas::Vpp, meas::Rms, meas::AcRms,
                                   meas::Min, meas::Max, meas::Freq, meas::Duty}) {
                        if (!res.has(k))
                            continue;
                        const bool fits = unit.base == QString::fromLatin1(meas::unit(k))
                            || (unit.base == "Vpp" && k == meas::Vpp)
                            || (unit.base == "Vrms" && k == meas::Rms);
                        if (fits)
                            offer(tr("Scope CH%1 · %2").arg(c+1).arg(QString::fromLatin1(meas::tag(k))),
                                  res.v[k]);
                    }
                }
            }
            if (!choices)
                menu->addAction(!physical ? tr("Sluit een fysieke meter aan.")
                    : tr("Kies eerst een passende meting op de multimeter of scope en open de tool opnieuw."))
                    ->setEnabled(false);
            menu->popup(edit->mapToGlobal(edit->rect().bottomLeft()));
        });
        connect(edit, &QLineEdit::textEdited, edit, [edit] { edit->setToolTip({}); });
    }
    m_toolset->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    m_scopeStack->addWidget(m_toolset);
    connect(toolKey, &QPushButton::clicked, this, [this](bool open) {
        if (open)
            m_beforeToolset = m_scopeStack->currentWidget();
        m_scopeStack->setCurrentWidget(open ? m_toolset : m_beforeToolset);
    });
    connect(m_scopeStack, &QStackedWidget::currentChanged, toolKey, [this, toolKey] {
        toolKey->setChecked(m_scopeStack->currentWidget() == m_toolset);
        updateLowerPanels();
    });
    for (auto *key : {m_run, m_arm, m_autoscale, toolKey})
        acqRow->addWidget(key, 1);

    m_generatorButton = iconButton(instrumentRow, "generatorButton", tr("Generator"),
        scopeIcon({{{1,8},{3,8},{5,3},{7,4},{9,12},{11,13},{13,8},{15,8}}}));
    m_multimeterButton = iconButton(instrumentRow, "multimeterButton", tr("Multimeter"),
        scopeIcon({{{3,1},{13,1},{13,15},{3,15},{3,1}}, {{5,4},{11,4},{11,7},{5,7},{5,4}}, {{7,11},{9,11}}}));
    auto *spectrumButton = iconButton(instrumentRow, "spectrumButton", tr("Spectrum"),
        scopeIcon({{{2,14},{14,14}}, {{3,11},{3,10}}, {{6,11},{6,5}}, {{9,11},{9,2}}, {{12,11},{12,7}}}));
    spectrumButton->setToolTip(tr("Spectrum (spectrumanalysator)") + QLatin1Char('\n') + m_spectrumAct->toolTip());
    spectrumButton->setCheckable(true);
    spectrumButton->setEnabled(m_spectrumAct->isEnabled());
    connect(spectrumButton, &QPushButton::toggled, m_spectrumAct, &QAction::setChecked);
    connect(m_spectrumAct, &QAction::toggled, spectrumButton, &QPushButton::setChecked);
    connect(m_spectrumAct, &QAction::changed, spectrumButton, [this, spectrumButton] {
        spectrumButton->setEnabled(m_spectrumAct->isEnabled());
    });
    m_eyeButton->setToolTip(tr("Eye-diagram (bitpatroon en jitter)") + QLatin1Char('\n') + m_eyeAct->toolTip());
    m_eyeButton->setEnabled(m_eyeAct->isEnabled());
    connect(m_eyeButton, &QPushButton::toggled, m_eyeAct, &QAction::setChecked);
    connect(m_eyeAct, &QAction::toggled, m_eyeButton, &QPushButton::setChecked);
    connect(m_eyeAct, &QAction::changed, m_eyeButton, [this] {
        m_eyeButton->setEnabled(m_eyeAct->isEnabled());
    });
    m_bodeButton->setToolTip(tr("Bode") + QLatin1Char('\n') + m_bodeAct->toolTip());
    m_bodeButton->setEnabled(m_bodeAct->isEnabled());
    connect(m_bodeButton, &QPushButton::toggled, m_bodeAct, &QAction::setChecked);
    connect(m_bodeAct, &QAction::toggled, m_bodeButton, &QPushButton::setChecked);
    connect(m_bodeAct, &QAction::changed, m_bodeButton, [this] {
        m_bodeButton->setEnabled(m_bodeAct->isEnabled());
    });
    connect(m_decoderButton, &QPushButton::toggled, m_decoderAct, &QAction::setChecked);
    connect(m_decoderAct, &QAction::toggled, m_decoderButton, &QPushButton::setChecked);
    for (auto *button : {m_generatorButton, m_multimeterButton, spectrumButton}) {
        panelKey(button, button->accessibleName());
        button->setProperty("instrumentShortcut", true);
        InstrumentLed::onButton(button);
    }
    // Keep the measurement strip operable with the side panel collapsed.
    const auto analysisKey = [&](QPushButton *source, const QIcon &icon) {
        auto *key = new ToolbarButton(icon, source->text(), instruments);
        panelKey(key, source->text());
        key->setToolTip(source->toolTip());
        key->setAccessibleName(source->accessibleName());
        key->setCheckable(true);
        key->setChecked(source->isChecked());
        key->setEnabled(source->isEnabled());
        InstrumentLed::onButton(key);
        connect(key, &QPushButton::clicked, source, &QPushButton::click);
        connect(source, &QPushButton::toggled, key, &QPushButton::setChecked);
        analysisRow->addWidget(key, 1);
        return key;
    };
    analysisKey(m_decoderButton, scopeIcon({{{1,12},{3,12},{3,4},{6,4},{6,12},{9,12},{9,4},{12,4},{12,12},{15,12}}}));
    auto *logicKey = new ToolbarButton(scopeIcon({
        {{1,4},{4,4},{4,1},{9,1},{9,4},{15,4}},
        {{1,9},{7,9},{7,6},{12,6},{12,9},{15,9}},
        {{1,14},{3,14},{3,11},{6,11},{6,14},{15,14}}}), QString(), instruments);
    logicKey->setObjectName("panelLogicAnalyzer");
    logicKey->setAccessibleName(QStringLiteral("Logic Analyzer"));
    logicKey->setToolTip(tr("Logic Analyzer · 8 digitale USB-ingangen via sigrok"));
    panelKey(logicKey, QStringLiteral("Logic Analyzer"));
    logicKey->setCheckable(true);
    InstrumentLed::onButton(logicKey);
    analysisRow->addWidget(logicKey, 1);
    connect(logicKey, &QPushButton::clicked, this, [this, logicKey](bool on) {
        if (!m_logicAnalyzer) {
            m_logicAnalyzer = new LogicAnalyzer(this);
            connect(m_logicAnalyzer, &QDialog::finished, logicKey, [logicKey] {
                logicKey->setChecked(false);
            });
        }
        if (on) {
            m_logicAnalyzer->show();
            m_logicAnalyzer->raise();
            m_logicAnalyzer->activateWindow();
        } else {
            m_logicAnalyzer->close();
        }
    });
    m_simulatorKey = analysisKey(m_virtualButton, m_virtualButton->icon());
    m_simulatorKey->setObjectName(QStringLiteral("panelSimulator"));
    panelKey(m_simulatorKey, QStringLiteral("Simulator"));
    connect(m_simulatorKey, &QPushButton::clicked, this, [this] { m_simulatorKey->setChecked(m_virtual); });
    connect(m_generatorButton, &QPushButton::clicked, this, [this] {
        requestMeterMode(m_meterMode == QLatin1String("GEN")
                             ? QStringLiteral("SCOP") : QStringLiteral("GEN"));
    });
    connect(m_multimeterButton, &QPushButton::clicked, this, [this] {
        requestMeterMode(m_meterMode == QLatin1String("DMM")
                             ? QStringLiteral("SCOP") : QStringLiteral("DMM"));
    });
    updateInstrumentButtons();

    // Channel and volume sit under the function buttons, so the toolbar only
    // carries the on/off speaker.
    auto *audioRow = new QHBoxLayout;
    audioRow->setSpacing(12);
    // Two extra pixels separate the audio row from the function buttons.
    audioRow->setContentsMargins(0, 2, 0, 0);
    auto *audioLabel = new QLabel(tr("Audio").toUpper(), acquisition);
    audioLabel->setProperty("cls", QStringLiteral("rowLabel"));
    audioRow->addWidget(audioLabel);
    auto *audioChannel = new QComboBox(acquisition);
    audioChannel->setObjectName(QStringLiteral("audioChannel"));
    audioChannel->addItems({QStringLiteral("CH1"), QStringLiteral("CH2")});
    audioChannel->setCurrentIndex(QSettings().value(QStringLiteral("audio/channel"), 0).toInt() == 1 ? 1 : 0);
    audioRow->addWidget(audioChannel);
    auto *audioVolume = new QSlider(Qt::Horizontal, acquisition);
    audioVolume->setObjectName(QStringLiteral("audioVolume"));
    audioVolume->setRange(0, 100);
    audioVolume->setValue(QSettings().value(QStringLiteral("audio/volume"), 40).toInt());
    audioRow->addWidget(audioVolume, 1);
    auto *audioValue = new panel::Display(QStringLiteral("%1%").arg(audioVolume->value()), acquisition);
    audioValue->setProperty("cls", QStringLiteral("val"));
    audioValue->setObjectName(QStringLiteral("scopeAudioVolumeValue"));
    audioValue->setAlignment(Qt::AlignCenter);
    audioValue->setFixedSize(59, theme::kScopeDisplayHeight);
    audioRow->addWidget(audioValue);
    systemLayout->addLayout(audioRow);
    m_audio.setChannel(audioChannel->currentIndex());
    m_audio.setVolume(audioVolume->value());
    connect(audioChannel, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int index) {
        m_audio.setChannel(index);
        QSettings().setValue(QStringLiteral("audio/channel"), index);
    });
    connect(audioVolume, &QSlider::valueChanged, this, [this, audioValue](int value) {
        m_audio.setVolume(value);
        QSettings().setValue(QStringLiteral("audio/volume"), value);
        audioValue->setText(QStringLiteral("%1%").arg(value));
    });

    auto *levelDial = new ScopeDial(m_controls);
    levelDial->setObjectName(QStringLiteral("scopeLevelDial"));
    levelDial->setAccessibleName(tr("Triggerniveau"));
    levelDial->setToolTip(tr("Triggerniveau: klik links of rechts op de knop, sleep omhoog of omlaag, of gebruik het scrollwiel"));
    levelDial->setTriggerAccent();
    auto *levelValue = new panel::Display(QStringLiteral("\u2014"), m_controls);
    levelValue->setProperty("cls", QStringLiteral("val"));
    levelValue->setProperty("dialValue", true);
    levelDial->linkDisplay(levelValue);
    levelValue->setObjectName(QStringLiteral("scopeLevelDialValue"));
    levelValue->setFixedHeight(30);
    levelValue->setAlignment(Qt::AlignCenter);
    m_controls->addTriggerControls(levelDial, levelValue, m_force, stableTrigger);
    const auto dialSteps = [](ScopeDial *dial, std::function<void(int)> step) {
        QObject::connect(dial, &QDial::valueChanged, dial,
                         [previous = dial->value(), step](int value) mutable {
            const int delta = (value - previous + 90) % 60 - 30;
            previous = value;
            if (delta)
                step(delta > 0 ? 1 : -1);
        });
    };
    dialSteps(timeDial, [this](int dir) {
        if (m_autoscale->isEnabled())
            m_view->zoomStep(-dir);
    });
    dialSteps(levelDial, [this](int dir) { m_controls->stepLevel(dir); });
    connect(m_controls, &ControlDock::triggerLevelTextChanged, this, [levelValue, screenTrigger](const QString &text) {
        levelValue->setText(text);
        screenTrigger->setText(tr("Trigger %1").arg(text));
    });

    connect(m_horiz, &HorizBar::timebaseTextChanged, this, [screenTime](const QString &time) {
        screenTime->setText(time + tr("/div"));
    });
    screenChannel->setText(tr("CH1    —"));
    connect(m_controls, &ControlDock::displayChannelChanged, this, [screenChannel](int channel, const QString &scale) {
        screenChannel->setText(channel > 0 ? tr("CH%1    %2").arg(channel).arg(scale) : tr("CH1    —"));
        theme::setInlineStyle(screenChannel, channel == 2 ? QStringLiteral("color: %CH2_HEADER%") : QString());
    });
    timeDial->setEnabled(false);
    levelDial->setEnabled(false);
    connect(m_controls, &ControlDock::onlineChanged, this,
            [this, timeDial, levelDial](bool online) {
        timeDial->setEnabled(online);
        levelDial->setEnabled(online);
        m_run->setEnabled(online);
        if (!online) {
            m_run->setChecked(false);
            m_run->setAccessibleName(tr("Start opname"));
            m_run->setToolTip(tr("Start opname") + QLatin1Char('\n') + tr("Start of stop de golfvormopname (spatiebalk)"));
            m_run->setIcon(acquisitionIcon(false));
            m_screenRun->setText(tr("Gestopt"));
        }
    });

    // The function card is gone: every page opens in its own popover, from
    // the toolbar or the measurement row.
    auto *comparison = section(QString());

    auto *comparisonLayout = qobject_cast<QVBoxLayout *>(comparison->layout());
    auto *mathRow = new QHBoxLayout;
    auto *math = new QComboBox(comparison);
    math->setObjectName(QStringLiteral("scopeMathMode"));
    math->setAccessibleName(tr("MATH-bewerking"));
    math->addItems({tr("Uit"), tr("CH1 + CH2"), tr("CH1 − CH2")});
    math->setToolTip(tr("Berekent een extra trace uit de opnamen van CH1 en CH2."));
    math->setFixedSize(145, theme::kFunctionControlHeight);
    mathRow->addWidget(new QLabel(tr("MATH"), comparison));
    mathRow->setSpacing(theme::kFunctionPanelSpacing);
    mathRow->addWidget(math);
    mathRow->addStretch();
    comparisonLayout->addLayout(mathRow);
    auto *refRow = new QHBoxLayout;
    auto *clearRef = new QPushButton(tr("Wis REF"), comparison);
    clearRef->setObjectName(QStringLiteral("clearReferenceButton"));
    clearRef->setFixedHeight(theme::kFunctionControlHeight);
    clearRef->setEnabled(false);
    auto *maskOn = new QCheckBox(tr("Masker"), comparison);
    maskOn->setObjectName(QStringLiteral("maskCheck"));
    maskOn->setFixedHeight(theme::kFunctionControlHeight);
    maskOn->setToolTip(tr("Vergelijk de golf met de referentie binnen een tolerantieband."));
    maskOn->setEnabled(false);
    auto *maskTol = new QDoubleSpinBox(comparison);
    maskTol->setObjectName(QStringLiteral("maskTolerance"));
    maskTol->setRange(1, 5000);
    maskTol->setDecimals(0);
    maskTol->setSuffix(tr(" mV"));
    maskTol->setValue(QSettings().value(QStringLiteral("trace/maskToleranceMv"), 50).toInt());
    maskTol->setFixedHeight(theme::kFunctionControlHeight);
    maskTol->setToolTip(tr("Toegestane afwijking boven en onder de referentie."));
    maskTol->setEnabled(false);
    for (int c = 0; c < 2; ++c) {
        auto *keep = new QPushButton(tr("REF CH%1").arg(c + 1), comparison);
        keep->setObjectName(QStringLiteral("referenceCh%1Button").arg(c + 1));
        keep->setFixedHeight(theme::kFunctionControlHeight);
        keep->setToolTip(tr("Leg de weergegeven golf van CH%1 vast als referentie.").arg(c + 1));
        refRow->addWidget(keep);
        connect(keep, &QPushButton::clicked, this, [this, clearRef, maskOn, c] {
            if (m_view->captureReference(c)) {
                clearRef->setEnabled(true);
                maskOn->setEnabled(true);
            } else {
                statusBar()->showMessage(tr("Er is nog geen opname voor CH%1.").arg(c + 1), 3000);
            }
        });
    }
    refRow->setSpacing(theme::kFunctionPanelSpacing);
    refRow->addWidget(clearRef);
    refRow->addWidget(maskOn);
    refRow->addWidget(maskTol);
    refRow->addStretch();
    connect(clearRef, &QPushButton::clicked, this, [this, clearRef, maskOn] {
        m_view->clearReference();
        clearRef->setEnabled(false);
        maskOn->setChecked(false);
        maskOn->setEnabled(false);
    });
    connect(maskOn, &QCheckBox::toggled, this, [this, maskTol](bool on) {
        QSettings().setValue(QStringLiteral("trace/maskOn"), on);
        m_view->setMaskEnabled(on);
        maskTol->setEnabled(on);
    });
    connect(maskTol, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double value) {
        QSettings().setValue(QStringLiteral("trace/maskToleranceMv"), int(value));
        m_view->setMaskTolerance(value / 1000.0);
    });
    m_view->setMaskTolerance(maskTol->value() / 1000.0);
    comparisonLayout->addLayout(refRow);
    connect(math, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, mathButton](int mode) {
        m_view->setMathMode(mode);
        QSettings().setValue(QStringLiteral("trace/math"), mode);
        mathButton->setText(mode == 0 ? QStringLiteral("MATH")
                           : mode == 1 ? QStringLiteral("MATH +") : QStringLiteral("MATH −"));
    });
    math->setCurrentIndex(qBound(0, preferences.value(QStringLiteral("trace/math"), 0).toInt(), 2));

    auto *capturePage = section(QString());
    auto *systemPage = section(QString());
    const auto buttonGrid = [](QWidget *page, int columns, int columnWidth) {
        auto *layout = qobject_cast<QVBoxLayout *>(page->layout());
        auto *grid = new QGridLayout;
        grid->setSpacing(theme::kFunctionPanelSpacing);
        for (int column = 0; column < columns; ++column)
            grid->setColumnMinimumWidth(column, columnWidth);
        grid->setColumnStretch(columns, 1);
        layout->addLayout(grid);
        layout->addStretch();
        return grid;
    };
    const auto actionButton = [](QWidget *page, QAction *action, const QString &label) {
        auto *button = new QPushButton(label, page);
        button->setFixedHeight(theme::kFunctionControlHeight);
        const auto update = [button, action] {
            button->setEnabled(action->isEnabled());
            button->setCheckable(action->isCheckable());
            button->setChecked(action->isChecked());
            button->setAccessibleName(action->text());
            button->setToolTip(action->toolTip());
        };
        QObject::connect(action, &QAction::changed, button, update);
        QObject::connect(button, &QPushButton::clicked, action, &QAction::trigger);
        update();
        return button;
    };
    comparisonLayout->addStretch();

    auto *captureGrid = buttonGrid(capturePage, 2, 108);
    auto *screenshotButton = actionButton(capturePage, m_shotAct, tr("Schermopname"));
    screenshotButton->setProperty("mainAction", true);
    captureGrid->addWidget(actionButton(capturePage, m_saveViewAct, tr("Beeld (CSV)")), 0, 0);
    captureGrid->addWidget(actionButton(capturePage, m_saveRecordAct, tr("Buffer (CSV)")), 0, 1);
    captureGrid->addWidget(screenshotButton, 1, 0);
    captureGrid->addWidget(actionButton(capturePage, m_copyWaveAct, tr("Golfvorm kopiëren")), 1, 1);
    captureGrid->addWidget(actionButton(capturePage, m_reportAct, tr("Rapport (PDF)")), 2, 0, 1, 2);

    systemPage->setProperty("systemSettings", true);
    auto *systemGrid = buttonGrid(systemPage, 3, 0);
    systemGrid->addWidget(actionButton(systemPage, m_deviceAct, tr("Apparaatinfo")), 0, 0);
    systemGrid->addWidget(actionButton(systemPage, m_remoteAct, tr("Op afstand")), 0, 1);
    auto *consoleButton = new QPushButton(tr("SCPI-verkeer"), systemPage);
    consoleButton->setFixedHeight(theme::kFunctionControlHeight);
    systemGrid->addWidget(consoleButton, 0, 2);
    auto *connectionOptions = new QHBoxLayout;
    connectionOptions->setSpacing(theme::kFunctionPanelSpacing);
    auto *autoConnect = actionButton(systemPage, m_autoReAct, tr("Auto verbinden"));
    auto *keepUsb = actionButton(systemPage, m_parAct, tr("USB behouden"));
    autoConnect->setMinimumWidth(106);
    keepUsb->setMinimumWidth(106);
    connectionOptions->addWidget(autoConnect);
    connectionOptions->addWidget(keepUsb);
    connectionOptions->addStretch();
    systemGrid->addLayout(connectionOptions, 1, 0, 1, 3);
    auto *checkConnection = new QPushButton(tr("Verbinding controleren"), systemPage);
    checkConnection->setObjectName(QStringLiteral("checkConnectionButton"));
    checkConnection->setFixedHeight(theme::kFunctionControlHeight);
    checkConnection->setProperty("mainAction", true);
    checkConnection->setAccessibleName(checkConnection->text());
    checkConnection->setToolTip(tr("Controleer poort, IDN, firmware, modus, klok en frames."));
    systemGrid->addWidget(checkConnection, 2, 0, 1, 3);
    connect(checkConnection, &QPushButton::clicked, this, &MainWindow::showConnectionCheck);
    auto *viewPage = section(QString());
    auto *viewLayout = qobject_cast<QVBoxLayout *>(viewPage->layout());
    auto *viewTabs = new QHBoxLayout;
    viewTabs->setSpacing(theme::kFunctionPanelSpacing);
    auto *viewPages = new QStackedWidget(viewPage);
    auto *colorsPage = new QWidget(viewPages);
    auto *graphPage = new QWidget(viewPages);
    graphPage->setObjectName(QStringLiteral("scopeBrightnessPage"));
    auto *tabGroup = new QButtonGroup(viewPage);
    for (const auto &tab : {qMakePair(tr("Kleuren"), colorsPage), qMakePair(tr("Grafiek"), graphPage)}) {
        auto *button = new QPushButton(tab.first, viewPage);
        button->setProperty("pageSelector", true);
        button->setCheckable(true);
        button->setMinimumWidth(75);
        button->setFixedHeight(theme::kFunctionControlHeight);
        const int index = viewPages->addWidget(tab.second);
        tabGroup->addButton(button, index);
        button->setChecked(index == 0);
        viewTabs->addWidget(button);
    }
    viewTabs->addStretch();
    connect(tabGroup, &QButtonGroup::idClicked, viewPages, &QStackedWidget::setCurrentIndex);
    viewLayout->addLayout(viewTabs);
    viewLayout->addWidget(viewPages);
    viewLayout->addStretch();
    const auto viewTabGrid = [](QWidget *page) {
        auto *grid = new QGridLayout(page);
        grid->setContentsMargins(0, 0, 0, 0);
        grid->setSpacing(theme::kFunctionPanelSpacing);
        grid->setColumnMinimumWidth(0, 112);
        grid->setColumnMinimumWidth(1, 112);
        grid->setColumnStretch(2, 1);
        return grid;
    };
    auto *colorsGrid = viewTabGrid(colorsPage);
    auto *graphGrid = new QGridLayout(graphPage);
    graphGrid->setContentsMargins(0, 0, 0, 0);
    graphGrid->setSpacing(theme::kFunctionPanelSpacing);
    graphGrid->setColumnStretch(1, 1);
    struct BrightnessSetting {
        const char *key;
        int minimum;
        QSlider *slider;
        QLabel *percent;
    };
    BrightnessSetting brightness[] = {
        {"gridBrightness", 0, new QSlider(Qt::Horizontal, graphPage), new QLabel(graphPage)},
        {"ch1Brightness", 10, new QSlider(Qt::Horizontal, graphPage), new QLabel(graphPage)},
        {"ch2Brightness", 10, new QSlider(Qt::Horizontal, graphPage), new QLabel(graphPage)}
    };
    const QString brightnessLabels[] = {tr("Raster"), tr("Lijn CH1"), tr("Lijn CH2")};
    const auto brightnessKey = [](const char *key) {
        return QStringLiteral("appearance/brightness/%1/%2").arg(int(theme::selected())).arg(QLatin1String(key));
    };
    const auto applyBrightness = [this, overview, brightness] {
        for (const auto &entry : brightness)
            entry.percent->setText(QStringLiteral("%1 %").arg(entry.slider->value()));
        m_view->setBrightness(brightness[0].slider->value(), brightness[1].slider->value(),
                              brightness[2].slider->value());
        overview->refreshTheme();
    };
    const auto restoreBrightness = [brightness, brightnessKey, applyBrightness] {
        const QSettings settings;
        for (const auto &entry : brightness) {
            const QSignalBlocker block(entry.slider);
            entry.slider->setValue(settings.value(brightnessKey(entry.key), 100).toInt());
        }
        applyBrightness();
    };
    for (int i = 0; i < int(std::size(brightness)); ++i) {
        const auto &entry = brightness[i];
        auto *slider = entry.slider;
        slider->setObjectName(QLatin1String(entry.key));
        slider->setAccessibleName(brightnessLabels[i]);
        slider->setRange(entry.minimum, 100);
        slider->setSingleStep(5);
        slider->setPageStep(10);
        slider->setFixedHeight(16);
        auto *caption = new QLabel(brightnessLabels[i], graphPage);
        caption->setBuddy(slider);
        auto *percent = entry.percent;
        percent->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        percent->setMinimumWidth(32);
        graphGrid->addWidget(caption, i, 0);
        graphGrid->addWidget(slider, i, 1);
        graphGrid->addWidget(percent, i, 2);
        connect(slider, &QSlider::valueChanged, graphPage, [entry, brightnessKey, applyBrightness](int value) {
            QSettings().setValue(brightnessKey(entry.key), value);
            applyBrightness();
        });
    }
    auto *keepZero = new QCheckBox(tr("AUTO houdt de 0 V-positie"), graphPage);
    keepZero->setObjectName(QStringLiteral("autoKeepZero"));
    keepZero->setChecked(QSettings().value(QStringLiteral("scope/autoKeepZero"), false).toBool());
    keepZero->setToolTip(tr("Auto schaalt V/div en tijd/div, maar laat de 0 V-lijn van elk kanaal "
                            "staan waar hij staat."));
    connect(keepZero, &QCheckBox::toggled, this, [](bool on) {
        QSettings().setValue(QStringLiteral("scope/autoKeepZero"), on);
    });
    auto *trail = new QSlider(Qt::Horizontal, graphPage);
    trail->setObjectName(QStringLiteral("scopeAfterglow"));
    trail->setRange(0, 100);
    trail->setAccessibleName(tr("Nagloed"));
    trail->setToolTip(tr("Helderheid van vorige traces. 0% schakelt nabeelden uit."));
    auto *trailValue = new QLabel(graphPage);
    trailValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    graphGrid->addWidget(new QLabel(tr("Nagloed"), graphPage), 3, 0);
    graphGrid->addWidget(trail, 3, 1);
    graphGrid->addWidget(trailValue, 3, 2);
    const auto showTrail = [trail, trailValue](int value) {
        const QSignalBlocker block(trail);
        trail->setValue(value);
        trailValue->setText(QString::number(value) + QLatin1Char('%'));
    };
    showTrail(m_view->afterglow());
    connect(m_view, &WaveView::afterglowChanged, graphPage, showTrail);
    connect(trail, &QSlider::valueChanged, m_view, &WaveView::setAfterglow);
    graphGrid->addWidget(keepZero, 4, 0, 1, 3);
    auto *feedback = new QCheckBox(tr("Knoppen en displays kort verlichten"), graphPage);
    feedback->setObjectName(QStringLiteral("dialFeedback"));
    const QString feedbackKey = QStringLiteral("appearance/dialFeedback");
    feedback->setChecked(QSettings().value(feedbackKey, true).toBool());
    graphGrid->addWidget(feedback, 5, 0, 1, 3);
    for (auto *dial : {timeDial, levelDial, m_controls->scaleDial(0), m_controls->scaleDial(1)}) {
        dial->setFeedback(feedback->isChecked());
        connect(feedback, &QCheckBox::toggled, dial, &ScopeDial::setFeedback);
    }
    connect(feedback, &QCheckBox::toggled, this, [feedbackKey](bool on) {
        QSettings().setValue(feedbackKey, on);
    });
    restoreBrightness();
    const QStringList themeNames = {tr("Standaard"), tr("Zwart"), tr("Wit"), tr("Donkerblauw"),
                                    tr("Donkergrijs"), tr("Donkergroen"), tr("Donkerpaars"), tr("Warm licht"), tr("Dark mode"),
                                    QStringLiteral("Night"), QStringLiteral("Amber"), QStringLiteral("Green"),
                                    QStringLiteral("Ocean"), QStringLiteral("Mono"), QStringLiteral("OLED"),
                                    QStringLiteral("Plum"), QStringLiteral("Ember")};
    auto *themeMenu = new QMenu(themeCycle);
    themeMenu->setObjectName(QStringLiteral("appearanceThemeMenu"));
    auto *themeOptions = new QActionGroup(themeMenu);
    for (int i = 0; i < themeNames.size(); ++i) {
        auto *option = themeMenu->addAction(themeNames[i]);
        option->setCheckable(true);
        option->setData(i);
        option->setIcon(theme::previewIcon(theme::Mode(i)));
        themeOptions->addAction(option);
        option->setChecked(i == int(theme::selected()));
    }
    themeMenu->addSeparator();
    auto *viewSettingsAction = themeMenu->addAction(tr("Kleuren en helderheid…"));
    connect(viewSettingsAction, &QAction::triggered, this, [this, themeCycle] {
        showPopover(m_viewPopover, themeCycle);
    });
    const auto updateThemeTip = [themeCycle, themeNames] {
        themeCycle->setToolTip(tr("Kleurthema") + QStringLiteral(" · ") + themeNames.at(int(theme::selected())));
    };
    updateThemeTip();
    const auto openThemes = [themeMenu, themeCycle] {
        const int x = themeCycle->width() - themeMenu->sizeHint().width();
        themeMenu->popup(themeCycle->mapToGlobal(QPoint(x, themeCycle->height() + 3)));
    };
    connect(themeCycle, &QPushButton::clicked, themeMenu, openThemes);
    themeCycle->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(themeCycle, &QWidget::customContextMenuRequested, themeMenu, openThemes);
    auto *ch1Color = new QPushButton(tr("CH1-kleur"), colorsPage);
    auto *ch2Color = new QPushButton(tr("CH2-kleur"), colorsPage);
    colorsGrid->addWidget(ch1Color, 0, 0);
    colorsGrid->addWidget(ch2Color, 0, 1);
    auto *resetColors = new QPushButton(tr("Herstel kleuren"), colorsPage);
    resetColors->setAccessibleName(tr("Herstel kanaalkleuren"));
    resetColors->setToolTip(tr("Gebruik de standaardkanaalkleuren voor dit thema"));
    colorsGrid->addWidget(resetColors, 1, 0);
    for (auto *button : {ch1Color, ch2Color, resetColors})
        button->setFixedHeight(theme::kFunctionControlHeight);
    const auto refreshSwatches = [ch1Color, ch2Color] {
        int channel = 0;
        for (auto *button : {ch1Color, ch2Color}) {
            QPixmap swatch(14, 14);
            swatch.fill(theme::channel(channel++));
            button->setIcon(QIcon(swatch));
            button->setIconSize(QSize(12, 12));
        }
    };
    const auto refreshAppearance = [this, overview, refreshSwatches] {
        theme::refreshInline(this);
        refreshSwatches();
        m_view->refreshTheme();
        overview->refreshTheme();
        update();
    };
    refreshSwatches();
    const auto chooseChannel = [this, refreshAppearance](int index) {
        const QColor choice = QColorDialog::getColor(theme::channel(index), this,
            tr("Kleur van CH%1").arg(index + 1), QColorDialog::DontUseNativeDialog);
        if (!choice.isValid())
            return;
        theme::setChannelColor(index, choice);
        refreshAppearance();
        if (theme::channel(index).name() != choice.name())
            statusBar()->showMessage(tr("De kanaalkleur is aangepast voor voldoende contrast."), 4500);
    };
    connect(ch1Color, &QPushButton::clicked, this, [chooseChannel] { chooseChannel(0); });
    connect(ch2Color, &QPushButton::clicked, this, [chooseChannel] { chooseChannel(1); });
    connect(resetColors, &QPushButton::clicked, this, [refreshAppearance] {
        theme::resetChannelColors();
        refreshAppearance();
    });
    connect(themeOptions, &QActionGroup::triggered, this,
            [this, refreshAppearance, restoreBrightness, updateThemeTip](QAction *option) {
        const int index = option->data().toInt();
        QVector<QColor> oldColors;
        for (const char *base : kConsoleColors)
            oldColors.append(theme::color(base));
        theme::apply(theme::Mode(index));
        QHash<QRgb, QColor> consoleColors;
        for (int i = 0; i < oldColors.size(); ++i)
            consoleColors.insert(oldColors.at(i).rgb(), theme::color(kConsoleColors[i]));
        refreshConsoleColors(m_console->document(), consoleColors);
        restoreBrightness();
        refreshAppearance();
        QSettings().setValue(QStringLiteral("appearance/theme"), index);
        updateThemeTip();
    });
    m_controls->setFrontSections(acquisition, m_horiz, instruments);

    // One popover per page. MATH also holds the readout choice, so the old
    // Metingen page has a home.
    if (auto *layout = qobject_cast<QVBoxLayout *>(comparison->layout())) {
        if (auto *readouts = m_controls->scopeReadoutCard()) {
            readouts->setParent(comparison);
            readouts->show();
            layout->insertWidget(qMax(0, layout->count() - 1), readouts);
        }
    }
    m_mathPopover = new InstrumentDialog(tr("MATH en metingen"), QStringLiteral("mathPopover"), this);
    m_mathPopover->contentLayout()->addWidget(comparison);
    connect(mathButton, &QPushButton::clicked, this, [this, mathButton] {
        showPopover(m_mathPopover, mathButton);
    });

    m_savePopover = new InstrumentDialog(tr("Opslaan"), QStringLiteral("savePopover"), this);
    m_savePopover->contentLayout()->addWidget(capturePage);
    connect(saveButton, &QPushButton::clicked, this, [this, saveButton] {
        showPopover(m_savePopover, saveButton);
    });

    m_systemPopover = new InstrumentDialog(tr("Verbinding"), QStringLiteral("connectionPopover"), this);
    m_systemPopover->contentLayout()->addWidget(systemPage);
    connect(m_connectionButton, &QPushButton::clicked, this, [this] {
        showPopover(m_systemPopover, m_connectionButton);
    });

    m_viewPopover = new InstrumentDialog(tr("Weergave"), QStringLiteral("viewPopover"), this);
    m_viewPopover->contentLayout()->addWidget(viewPage);
    m_info = section(QString());
    m_info->setObjectName(QStringLiteral("deviceInfoPage"));
    auto *deviceField = new QComboBox(m_info);
    deviceField->setAccessibleName(tr("Apparaatgegeven"));
    deviceField->setObjectName(QStringLiteral("deviceInfoField"));
    deviceField->setFixedSize(160, theme::kFunctionControlHeight);
    auto *deviceValues = new QStackedWidget(m_info);
    const QString labels[] = {tr("Identificatie"), tr("Prestaties"), tr("Geheugen"),
                              tr("Opstarttijden"), tr("Onderbrekingen"), tr("Klok (MHz)"), tr("SCPI-versie")};
    for (const QString &label : labels) {
        auto *value = new QLineEdit(QStringLiteral("—"), m_info);
        value->setReadOnly(true);
        if (!m_infoVals.isEmpty()) {
            value->setProperty("numericDisplay", true);
            value->setAlignment(Qt::AlignCenter);
        }
        value->setAccessibleName(label);
        value->setFixedHeight(theme::kFunctionControlHeight);
        deviceField->addItem(label);
        deviceValues->addWidget(value);
        m_infoVals.append(value);
    }
    connect(deviceField, QOverload<int>::of(&QComboBox::currentIndexChanged),
            deviceValues, &QStackedWidget::setCurrentIndex);
    auto *actions = new QHBoxLayout;
    actions->setSpacing(theme::kFunctionPanelSpacing);
    auto *infoBack = new QPushButton(tr("Terug"), m_info);
    auto *infoRefresh = new QPushButton(tr("Vernieuwen"), m_info);
    auto *infoFeedback = new QPushButton(tr("Probleem melden"), m_info);
    infoFeedback->setObjectName(QStringLiteral("feedbackButton"));
    for (auto *button : {infoBack, infoRefresh, infoFeedback})
        button->setFixedHeight(theme::kFunctionControlHeight);
    infoRefresh->setProperty("mainAction", true);
    actions->addWidget(infoBack);
    actions->addStretch();
    actions->addWidget(infoFeedback);
    actions->addWidget(infoRefresh);
    connect(infoBack, &QPushButton::clicked, this, [this] {
        if (m_infoPopover)
            m_infoPopover->hide();
    });
    connect(infoRefresh, &QPushButton::clicked, this, &MainWindow::refreshDeviceInfo);
    connect(infoFeedback, &QPushButton::clicked, this, &MainWindow::showFeedback);
    auto *infoLayout = qobject_cast<QVBoxLayout *>(m_info->layout());
    infoLayout->addWidget(deviceField, 0, Qt::AlignLeft);
    infoLayout->addWidget(deviceValues);
    auto *version = new QLabel(QStringLiteral("DGscope %1 (build %2)\n%3")
                                   .arg(QLatin1String(DGSCOPE_VERSION))
                                   .arg(DGSCOPE_BUILD)
                                   .arg(QLatin1String(ZOYI_GUI_VERSION)),
                               m_info);
    version->setObjectName(QStringLiteral("appVersionInfo"));
    version->setToolTip(tr("Appversie %1").arg(version->text()));
    version->setProperty("cls", QStringLiteral("dim"));
    infoLayout->addLayout(actions);
    infoLayout->addWidget(version);
    infoLayout->addStretch();
    m_infoPopover = new InstrumentDialog(tr("Apparaatinfo"), QStringLiteral("deviceInfoPopover"), this);
    m_infoPopover->contentLayout()->addWidget(m_info);
    addDockWidget(Qt::RightDockWidgetArea, left);

    // FFT/Bode and the decoder share the space below the scope readouts.
    m_lowerPane = new QWidget(m_scopeSplitter);
    m_scopeSplitter->addWidget(m_lowerPane);
    m_scopeSplitter->setStretchFactor(1, 0);
    auto *grip = m_scopeSplitter->handle(1);
    grip->setToolTip(tr("Sleep omhoog of omlaag om de hoogte aan te passen.\nDubbelklik voor de standaardhoogte."));
    grip->setAccessibleName(tr("Hoogte van analysepaneel"));
    m_lowerPane->hide();
    auto *lowerLayout = new QVBoxLayout(m_lowerPane);
    lowerLayout->setContentsMargins(0, 0, 0, 0);
    lowerLayout->setSpacing(0);
    m_analysis = new AnalysisPanel(m_lowerPane);
    m_analysis->setTraceGlow(glow->isChecked());
    connect(glow, &QPushButton::toggled, m_analysis, &AnalysisPanel::setTraceGlow);
    lowerLayout->addWidget(m_analysis);
    m_analysis->hide();
    connect(m_analysis, &AnalysisPanel::wantRequest, this, &MainWindow::wantLatestRequest);
    connect(m_analysis, &AnalysisPanel::wantSet, this, &MainWindow::wantSet);

    m_decoder = new DecoderPanel([this](int tag, const QString &cmd, bool raw) {
        emit wantLatestRequest(tag, cmd, raw, QStringLiteral("decoder"));
    }, [this](const QString &cmd) {
        emit wantSet(cmd);
    }, m_view, m_lowerPane);
    m_decoderTabs = new QTabWidget(m_lowerPane);
    m_decoderTabs->setObjectName("decoderTabs");
    m_pcDecoder = new PcDecoderPanel(m_decoderTabs);
    auto *terminal = new QPushButton(tr("Terminal"), m_decoderTabs);
    terminal->setObjectName("terminalButton");
    terminal->setToolTip(tr("UART RX via CH1 of CH2"));
    m_decoderTabs->setCornerWidget(terminal);
    connect(terminal, &QPushButton::clicked, m_pcDecoder, &PcDecoderPanel::openTerminal);
    m_decoderTabs->addTab(m_decoder, tr("Meter"));
    m_decoderTabs->addTab(m_pcDecoder, tr("PC · volledige opname"));
    connect(m_pcDecoder, &PcDecoderPanel::decoded, m_view, &WaveView::setDecode);
    connect(m_pcDecoder, &PcDecoderPanel::showSpan, m_view, &WaveView::showSpan);
    lowerLayout->addWidget(m_decoderTabs);
    m_decoderTabs->hide();
    for (auto *selected : {m_spectrumAct, m_bodeAct, m_eyeAct, m_decoderAct}) {
        connect(selected, &QAction::toggled, this, [this, selected](bool shown) {
            if (shown)
                for (auto *other : {m_spectrumAct, m_bodeAct, m_eyeAct, m_decoderAct})
                    if (other != selected)
                        other->setChecked(false);
            updateLowerPanels();
        });
    }

    // --- Status bar -----------------------------------
    auto *sb = new QStatusBar(this);
    sb->setObjectName(QStringLiteral("status"));
#ifdef Q_OS_WIN
    sb->setSizeGripEnabled(false);
#else
    sb->setSizeGripEnabled(true);
#endif
    m_statLed = new QLabel(sb);
    m_statTrig = new QLabel(sb);
    m_statAcq = new QLabel(sb);
    m_statCore = new QLabel(sb);
    m_statLink = new QLabel(sb);
    m_statLink->setObjectName(QStringLiteral("linkMark"));
    m_statLink->setToolTip(tr("Status van de verbinding"));
    m_statTrig->setToolTip(tr("Huidige triggerstatus"));
    m_statAcq->setToolTip(tr("Bemonsteringsfrequentie en geheugendiepte"));
    m_statCore->setToolTip(tr("Klokfrequentie van de meter. Opnemen via USB vereist het snelle klokprofiel."));
    for (QLabel *l : {m_statLed, m_statTrig, m_statAcq, m_statCore, m_statLink})
        sb->addWidget(l);
    auto *appVersion = new QLabel(QStringLiteral("%1 %2 (%3)")
                                      .arg(QLatin1String(DGSCOPE_APP_NAME), QLatin1String(DGSCOPE_VERSION))
                                      .arg(DGSCOPE_BUILD),
                                  sb);
    appVersion->setObjectName(QStringLiteral("appVersionLabel"));
    appVersion->setToolTip(tr("Versie van deze app") + QLatin1Char('\n')
                           + QStringLiteral("DGscope %1 (build %2) · %3")
                                 .arg(QLatin1String(DGSCOPE_VERSION))
                                 .arg(DGSCOPE_BUILD)
                                 .arg(QLatin1String(ZOYI_GUI_VERSION)));
    theme::setInlineStyle(appVersion, QStringLiteral("color:#64748b"));
    sb->addPermanentWidget(appVersion);
    sb->addPermanentWidget(m_link);
    setStatusBar(sb);
    theme::setRichText(m_statLed, QStringLiteral("<span style=\"color:#64748b\">&#9679;</span>"));
    m_statTrig->setText(tr("offline"));
    checkForUpdates();

    // --- SCPI console dock") ----------------
    auto *dock = new QDockWidget(tr("SCPI-verkeer (diagnostiek)"), this);
    dock->setObjectName(QStringLiteral("consoleDock"));
    connect(consoleButton, &QPushButton::clicked, dock, [dock] { dock->setVisible(!dock->isVisible()); });
    dock->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea);
    auto *body = new QWidget(dock);
    auto *lay = new QVBoxLayout(body);
    lay->setContentsMargins(6, 6, 6, 6);

    m_console = new QPlainTextEdit(body);
    m_console->setObjectName(QStringLiteral("console"));
    m_console->setReadOnly(true);
    m_console->setMaximumBlockCount(4000);
    m_console->setFont(theme::monoFont());
    lay->addWidget(m_console);

    auto *row = new QHBoxLayout;
    m_input = new QLineEdit(body);
    m_input->setObjectName(QStringLiteral("cmdInput"));
    m_input->setPlaceholderText(tr("SCPI-opdracht, bijvoorbeeld *IDN? (Enter om te verzenden)"));
    connect(m_input, &QLineEdit::returnPressed, this, &MainWindow::sendManual);
    row->addWidget(m_input, 1);
    auto *send = new QPushButton(tr("Verzenden"), body);
    connect(send, &QPushButton::clicked, this, &MainWindow::sendManual);
    row->addWidget(send);
    lay->addLayout(row);

    dock->setWidget(body);
    addDockWidget(Qt::BottomDockWidgetArea, dock);
    dock->hide();

    // --- Worker thread + client + frame pump ------------------------------
    qRegisterMetaType<WaveFrame>("WaveFrame");
    qRegisterMetaType<DeviceState>("DeviceState");
    qRegisterMetaType<DeviceCaps>("DeviceCaps");
    qRegisterMetaType<meas::Result>("meas::Result");
    m_thread = new QThread(this);
    m_client = new ScpiClient; // no parent: lives in m_thread
    m_pump = new FramePump;    // ditto; drives the client directly in-thread
    m_pump->setClient(m_client);
    connect(overview, &OverviewStrip::lineModeChanged, m_pump, &FramePump::setOverviewLine);
    m_client->moveToThread(m_thread);
    m_pump->moveToThread(m_thread);
    connect(m_thread, &QThread::finished, m_client, &QObject::deleteLater);
    connect(m_thread, &QThread::finished, m_pump, &QObject::deleteLater);

    connect(this, &MainWindow::wantOpen, m_client, &ScpiClient::openPort);
    connect(this, &MainWindow::wantClose, m_client, &ScpiClient::closePort);
    connect(this, &MainWindow::wantLeave, m_client, &ScpiClient::leaveThenClose);
    connect(this, &MainWindow::wantModeSwitch, m_client, &ScpiClient::commandThenClose);
    connect(this, &MainWindow::wantCommand, m_client, &ScpiClient::command);
    connect(this, &MainWindow::wantQuery, m_client, &ScpiClient::query);

    connect(m_client, &ScpiClient::opened, this, &MainWindow::onOpened);
    connect(m_client, &ScpiClient::closed, this, &MainWindow::onClosed);
    connect(m_client, &ScpiClient::failed, this, &MainWindow::onFailed);
    connect(m_client, &ScpiClient::traffic, this, &MainWindow::onTraffic);
    connect(m_client, &ScpiClient::response, this, &MainWindow::onResponse);
    connect(m_client, &ScpiClient::scpiError, this, &MainWindow::onScpiError);

    // Same-thread (direct) wiring inside the worker: the pump listens to
    // client responses and follows the link state.
    connect(m_client, &ScpiClient::response, m_pump, &FramePump::onText);
    connect(m_client, &ScpiClient::rawResponse, m_pump, &FramePump::onRaw);
    connect(m_client, &ScpiClient::resynced, m_pump, &FramePump::onResynced);
    // 5: the pump starts once SYST:MODE? says SCOP (setMeterMode).
    connect(this, &MainWindow::wantPumpStart, m_pump, &FramePump::start);
    connect(this, &MainWindow::wantPumpStop, m_pump, &FramePump::stop);
    connect(this, &MainWindow::wantOpenVirtual, m_client, &ScpiClient::openVirtual);
    connect(this, &MainWindow::wantVirtualSource, m_client, &ScpiClient::setVirtualSource);
    connect(this, &MainWindow::wantChannelSet, m_pump, &FramePump::setChannelValue);
    connect(m_client, &ScpiClient::closed, m_pump, &FramePump::stop);
    connect(m_client, &ScpiClient::failed, m_pump, &FramePump::stop);

    // Shared remote layer: the hub sits with the pump. MCP and the phone API
    // live in that thread too, so frame encoding and op execution need no
    // thread hop; only the HTTP server stays here.
    m_hub = new RemoteHub;
    m_hub->moveToThread(m_thread);
    connect(m_thread, &QThread::finished, m_hub, &QObject::deleteLater);
    QMetaObject::invokeMethod(m_hub, [hub = m_hub, pump = m_pump] { hub->attachPump(pump); },
                             Qt::QueuedConnection);

    m_mcp = new McpServer(m_hub);
    m_mcp->setScreenshotCache(&m_shots);
    m_mcp->moveToThread(m_thread);
    connect(m_thread, &QThread::finished, m_mcp, &QObject::deleteLater);
    // The phone API lives with the hub. Its sockets stay in this thread; text
    // arrives and leaves as queued calls, so a frame burst never blocks here.
    m_api = new RemoteApi(m_hub);
    m_api->moveToThread(m_thread);
    connect(m_thread, &QThread::finished, m_api, &QObject::deleteLater);
    connect(m_api, &RemoteApi::clientListChanged, this, [this](const QStringList &names) {
        m_serverClients = names;
        updateServerDialog();
    });

    m_server = new RemoteServer(this);
    m_server->setMcp(m_mcp);
    m_server->setApi(m_api);
    m_server->setScreenshots(&m_shots);
    m_server->setVideoProvider([this](bool capture) {
        QJsonObject result;
        if (!m_video->isVisible())
            return result;
        if (capture && !m_video->busy())
            m_video->start();
        result.insert("status", m_video->status());
        result.insert("busy", m_video->busy());
        if (!capture && !m_video->busy())
            result.insert("png", QString::fromLatin1(m_video->png().toBase64()));
        return result;
    });
    m_server->setInfoProvider([this] {
        QJsonObject device;
        device.insert(QStringLiteral("model"), m_firmwareModel);
        device.insert(QStringLiteral("firmware"), m_firmwareVersion);
        device.insert(QStringLiteral("app"), QLatin1String(DGSCOPE_VERSION));
        return device;
    });
    m_serverShot = new QTimer(this);
    m_serverShot->setInterval(1000);
    connect(m_serverShot, &QTimer::timeout, this, &MainWindow::refreshServerScreenshot);
    m_serverUi = new QTimer(this);
    m_serverUi->setInterval(1000);
    connect(m_serverUi, &QTimer::timeout, this, &MainWindow::updateServerDialog);

    // The link mark asks the view every half second, so a lost link shows up
    // even when no frame arrives to repaint the plot.
    m_liveTimer = new QTimer(this);
    m_liveTimer->setInterval(500);
    connect(m_liveTimer, &QTimer::timeout, this, [this] {
        if (!m_statLink)
            return;
        // No frame ever arrived and no link: nothing to say about the link.
        if (!m_frameClock.isValid() && !m_online) {
            m_statLink->clear();
            return;
        }
        const bool live = m_online && m_frameClock.isValid();
        const QString text = liveMark::text(
            live, m_frameClock.isValid() ? int(m_frameClock.elapsed()) : -1);
        const QString colour = !live ? QStringLiteral("#ef4444")
            : text.startsWith(QLatin1String("OLD")) ? QStringLiteral("#f59e0b")
                                                    : QStringLiteral("#22c55e");
        theme::setRichText(m_statLink,
                           QStringLiteral("&#183; <span style=\"color:%1\">%2</span>")
                               .arg(colour, text.toHtmlEscaped()));
    });
    m_liveTimer->start();

    // The server stays on across starts; the switch is on the Server page.
    if (QSettings().value(QStringLiteral("server/enabled"), false).toBool()) {
        QTimer::singleShot(0, this, [this] {
            startServer(QSettings().value(QStringLiteral("server/lan"), false).toBool(),
                        quint16(QSettings().value(QStringLiteral("server/port"),
                                                  RemoteServer::kDefaultPort).toInt()));
        });
    }

    // Frames and console notes cross back to the UI thread (queued).
    connect(m_pump, &FramePump::frame, m_view, [this](const WaveFrame &frame) {
        m_frameClock.start();
        if (m_meterMode == QLatin1String("SCOP") && m_modeWant.isEmpty()) {
            m_view->setFrame(frame);
            if (frame.running)
                m_pcDecoder->setRecord(frame);
        }
    });
    connect(m_pump, &FramePump::frame, this, [this](const WaveFrame &frame) {
        if (m_meterMode == QLatin1String("SCOP") && m_modeWant.isEmpty()
            && m_logicLevels && m_logicLevels->isChecked())
            updateLogicLevels(frame);
        if (m_meterMode == QLatin1String("SCOP") && m_modeWant.isEmpty()
            && m_ripple && m_ripple->isChecked())
            updateRipple(frame);
        if (m_meterMode == QLatin1String("SCOP") && m_modeWant.isEmpty()
            && m_xy && m_xy->isVisible())
            m_xy->setFrame(frame);
    });
    m_video->live = [this] {
        return m_online && m_meterMode == QLatin1String("SCOP") && m_modeWant.isEmpty();
    };
    m_video->request = [this](bool on) { emit wantVideoRecord(on); };
    connect(this, &MainWindow::wantVideoRecord, m_pump, &FramePump::requestVideoRecord);
    connect(m_pump, &FramePump::videoRecord, m_video, &VideoPanel::receive);
    connect(m_pump, &FramePump::record, m_video, &VideoPanel::held);
    connect(m_pump, &FramePump::frame, m_video, [this](const WaveFrame &frame) {
        if (frame.running)
            m_video->held({});
    });
    connect(m_pump, &FramePump::record, m_view, [this](const WaveFrame &record) {
        if (m_meterMode == QLatin1String("SCOP") && m_modeWant.isEmpty()) {
            m_view->setRecord(record);
            m_pcDecoder->simulated = m_virtual;
            m_pcDecoder->setRecord(record);
        }
    });
    connect(m_pump, &FramePump::frame, this, [this](const WaveFrame &) {
        if (m_connectionSession && m_connectionSession->waitingForFrames()) {
            m_connectionSession->onFrameSeen();
            updateConnectionCheck();
        }
    });
    connect(m_pump, &FramePump::frame, m_analysis, &AnalysisPanel::setFrame);
    connect(m_pump, &FramePump::frame, this, [this](const WaveFrame &frame) {
        m_audio.push(frame);
    });
    connect(m_pump, &FramePump::record, m_analysis, [this](const WaveFrame &frame) {
        if (!frame.running)
            m_analysis->setSpectrumRecord(frame);
    });
    connect(m_pump, &FramePump::fftFrame, m_analysis, &AnalysisPanel::setSpectrumRecord);
    connect(m_analysis, &AnalysisPanel::fftCaptureChanged, m_pump, &FramePump::setDesktopFft);
    connect(m_analysis, &AnalysisPanel::fftCaptureChanged, this, [this](bool on) {
        if (on && m_view->hasFrame()) {
            const WaveFrame &shown = m_view->frame();
            if (!shown.running && m_view->hasRecord() && m_view->record().seq == shown.seq)
                m_analysis->setSpectrumRecord(m_view->record());
            else
                m_analysis->setFrame(shown);
        }
    });
    connect(m_analysis, &AnalysisPanel::startSweep, m_pump, &FramePump::startBode);
    connect(m_analysis, &AnalysisPanel::cancelSweep, m_pump, &FramePump::cancelBode);
    connect(m_pump, &FramePump::bodePoint, m_analysis, &AnalysisPanel::addBodePoint);
    connect(m_pump, &FramePump::bodeStatus, this, [this](bool busy, const QString &message) {
        m_analysis->setBodeStatus(busy, message);
        updateInstrumentButtons();
        const bool ready = !busy && m_online && m_meterMode == QLatin1String("SCOP") && m_modeWant.isEmpty();
        for (auto *button : {m_run, m_arm, m_center, m_force, m_autoscale})
            button->setEnabled(ready);
        m_controls->setOnline(ready);
        m_horiz->setOnline(ready);
        statusBar()->showMessage(message, busy ? 0 : 8000);
        if (!busy && m_closeAfterSweep) {
            m_closeAfterSweep = false;
            QTimer::singleShot(0, this, &QWidget::close);
        } else if (!busy && m_disconnectAfterSweep) {
            m_disconnectAfterSweep = false;
            if (m_online)
                QTimer::singleShot(0, this, &MainWindow::toggleConnect);
        }
    });
    connect(m_pump, &FramePump::frame, m_meas, &MeasBar::setFrame);
    connect(m_pump, &FramePump::measReady, m_meas, &MeasBar::setFirmwareMeas);
    connect(m_pump, &FramePump::status, this, &MainWindow::onAcqStatus);
    connect(this, &MainWindow::wantRunStop, m_pump, &FramePump::runStop);
    connect(this, &MainWindow::wantArm, m_pump, &FramePump::arm);
    connect(m_view, &WaveView::centerRequested, m_pump, &FramePump::center);
    connect(m_pump, &FramePump::info, this, &MainWindow::onTraffic);
    // One-off requests and sets from the UI (screenshot, remote, ...).
    connect(this, &MainWindow::wantRequest, m_pump, &FramePump::request);
    connect(this, &MainWindow::wantLatestRequest, m_pump, &FramePump::requestLatest);
    connect(this, &MainWindow::wantSet, m_pump, &FramePump::sendCommand);
    connect(this, &MainWindow::wantFirmwareQuery, m_pump, &FramePump::requestFirmware);
    connect(this, &MainWindow::wantFirmwareWrite, m_pump, &FramePump::sendFirmwareWrite);
    connect(m_gen, &GenPanel::wantUpload, m_pump, &FramePump::uploadGeneratorWave);
    connect(m_autoscale, &QPushButton::clicked, m_pump, &FramePump::autoScale);
    const auto clearAutoscaleLed = [autoscaleLed] { autoscaleLed->setLit(false); };
    connect(this, &MainWindow::wantPumpStop, autoscaleLed, clearAutoscaleLed);
    connect(m_client, &ScpiClient::closed, autoscaleLed, clearAutoscaleLed);
    connect(m_pump, &FramePump::autoScaleState, this, [this, autoscaleLed](bool busy, bool confirmed) {
        const bool available = m_online && m_meterMode == QLatin1String("SCOP") && m_modeWant.isEmpty();
        autoscaleLed->setLit(available && busy);
        if (!available)
            return;
        m_autoscale->setEnabled(!busy);
        if (busy) {
            m_view->followAutoScale();
            statusBar()->showMessage(tr("Automatisch schalen…"));
        } else {
            statusBar()->showMessage(confirmed ? tr("Nieuwe schaalinstellingen opgehaald.")
                                               : tr("Meterinstellingen opnieuw uitlezen…"), 4000);
        }
    });
    connect(m_pump, &FramePump::reply, this, &MainWindow::onPumpReply);
    auto *triggerSettings = new QWidget(m_controls);
    auto *field = new QComboBox(triggerSettings);
    field->setObjectName(QStringLiteral("advancedTriggerField"));
    field->setAccessibleName(tr("Instelling"));
    field->setToolTip(tr("Instelling"));
    auto *value = new QComboBox(triggerSettings);
    value->setObjectName(QStringLiteral("advancedTriggerValue"));
    value->setAccessibleName(tr("Waarde"));
    value->setToolTip(tr("Waarde"));
    auto *save = new QPushButton(triggerSettings);
    setScopeIconButton(save, tr("Toepassen"), scopeIcon({{{3,8},{7,12},{13,4}}}));
    save->setProperty("mainAction", true);
    auto *status = new QLabel(triggerSettings);
    status->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    auto *actionsRow = new QHBoxLayout(triggerSettings);
    actionsRow->setContentsMargins(0, 0, 0, 0);
    actionsRow->setSpacing(theme::kScopeCardSpacing);
    actionsRow->addWidget(status, 1);
    value->setFixedSize(3 * theme::kScopeButtonWidth + 2 * theme::kScopeCardSpacing,
                        theme::kScopeButtonHeight);
    actionsRow->addWidget(value);
    actionsRow->addWidget(save);
    m_controls->addTriggerSettings(field, triggerSettings);
    const auto add = [field](const QString &label, const char *path, const char *options = "") {
        field->addItem(label, QString::fromLatin1(path));
        field->setItemData(field->count() - 1,
            QString::fromLatin1(options).split(QLatin1Char(' '), Qt::SkipEmptyParts), Qt::UserRole + 1);
    };
    add(tr("Triggertype"), "TRIG:MODE", "EDGE PULS RUNT SLOP VID");
    add(tr("Polariteit"), "TRIG:POL", "POS NEG");
    add(tr("Tijdvoorwaarde"), "TRIG:WHEN", "ANY LESS GRE INS OUTS");
    add(tr("Ondergrens tijd (s)"), "TRIG:TIME:LOW");
    add(tr("Bovengrens tijd (s)"), "TRIG:TIME:UPP");
    add(tr("Ondergrens niveau (V)"), "TRIG:LEV:LOW");
    add(tr("Bovengrens niveau (V)"), "TRIG:LEV:HIGH");
    add(tr("Videostandaard"), "TRIG:VID:STAN", "PAL NTSC");
    add(tr("Videosynchronisatie"), "TRIG:VID:SYNC", "FIEL ODD EVEN ALIN LINE");
    add(tr("Videolijnnummer"), "TRIG:VID:LINE");
    field->setProperty("replyTag", 239);
    const auto ask = [this, field, value, save, status] {
        const int previous = field->property("replyTag").toInt();
        const int tag = previous == 255 ? 240 : previous + 1;
        field->setProperty("replyTag", tag);
        save->setEnabled(false);
        value->setEnabled(false);
        status->setText(tr("Uitlezen…"));
        status->setToolTip(status->text());
        emit wantLatestRequest(tag, field->currentData().toString() + QLatin1Char('?'),
                               false, QStringLiteral("triggerSettings"));
    };
    connect(field, QOverload<int>::of(&QComboBox::activated), triggerSettings, [ask](int) { ask(); });
    connect(m_pump, &FramePump::reply, triggerSettings, [field, value, save, status, this]
            (int replyTag, const QString &answer, const QByteArray &) {
        if (replyTag != field->property("replyTag").toInt() || !m_online || m_meterMode != QLatin1String("SCOP"))
            return;
        const QStringList choices = field->currentData(Qt::UserRole + 1).toStringList();
        const QString response = answer.trimmed();
        const bool available = !response.isEmpty() && response != QLatin1String("NAN");
        value->clear();
        value->setEditable(choices.isEmpty());
        QStringList items = choices;
        const QString command = field->currentData().toString();
        if (command == QLatin1String("TRIG:MODE"))
            items = QStringList{tr("Flank"), tr("Pulsbreedte"), tr("Runt"), tr("Stijg- / daaltijd"), tr("Video")};
        value->addItems(items);
        if (choices.isEmpty())
            value->setEditText(available ? response : QString());
        else
            value->setCurrentIndex(choices.indexOf(response));
        value->setEnabled(available);
        save->setEnabled(available);
        status->setText(available ? tr("Uitgelezen") : tr("Niet beschikbaar"));
        status->setToolTip(status->text());
    });
    connect(save, &QPushButton::clicked, triggerSettings, [this, field, value, status, ask] {
        if (!m_online || m_meterMode != QLatin1String("SCOP"))
            return;
        QString setting = value->currentText().trimmed();
        setting.replace(QLatin1Char(','), QLatin1Char('.'));
        const QStringList choices = field->currentData(Qt::UserRole + 1).toStringList();
        if (!choices.isEmpty())
            setting = choices.value(value->currentIndex());
        bool numeric = false;
        const double parsed = setting.toDouble(&numeric);
        if ((choices.isEmpty() && (!numeric || !std::isfinite(parsed)))
            || (!choices.isEmpty() && !choices.contains(setting))) {
            status->setText(tr("Ongeldige waarde"));
            status->setToolTip(status->text());
            return;
        }
        emit wantSet(field->currentData().toString() + QLatin1Char(' ') + setting);
        ask();
    });
    auto *typeButton = m_controls->findChild<QPushButton *>(QStringLiteral("triggerTypeButton"));
    connect(typeButton, &QPushButton::clicked, this, [this, ask] {
        if (m_controls->triggerSettingsShown()) {
            m_controls->showTriggerSettings(false);
        } else if (m_online && m_meterMode == QLatin1String("SCOP")) {
            m_controls->showTriggerSettings(true);
            ask();
        }
    });
    connect(m_controls, &ControlDock::onlineChanged, triggerSettings, [this, ask, field, value, save](bool online) {
        field->setEnabled(online);
        if (!online) {
            value->setEnabled(false);
            save->setEnabled(false);
        } else if (m_controls->triggerSettingsShown()) {
            ask();
        }
    });

    connect(m_pump, &FramePump::capsKnown, this, &MainWindow::onCaps);
    auto *shotKey = new QShortcut(QKeySequence(QStringLiteral("Ctrl+P")), this);
    connect(shotKey, &QShortcut::activated, this, [this] {
        if (m_shotAct->isEnabled())
            m_shotAct->trigger();
    });
    auto *copyWaveKey = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+C")), this);
    auto *reportKey = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+E")), this);
    connect(reportKey, &QShortcut::activated, this, [this] {
        if (m_reportAct->isEnabled())
            m_reportAct->trigger();
    });
    connect(copyWaveKey, &QShortcut::activated, this, [this] {
        if (m_copyWaveAct->isEnabled())
            m_copyWaveAct->trigger();
    });
    // Shortcuts. Line edits and spin boxes keep their own keys (they
    // accept the ShortcutOverride for text keys).
    auto key = [this](const char *seq, QPushButton *b) {
        auto *sc = new QShortcut(QKeySequence(QString::fromLatin1(seq)), this);
        connect(sc, &QShortcut::activated, this, [this, b] {
            if (b->isEnabled())
                b->click();
        });
    };
    key("Space", m_run);
    key("A", m_arm);
    key("C", m_center);
    // Clean view (OBS capture): plot only, no toolbar, docks,
    // status bar or rows. F11 or the plot's context menu toggles it.
    auto cleanToggle = [this, bottom, readouts, dock, screenHeader, controlsGrip] {
        const bool clean = !m_clean;
        if (clean)
            m_normalState = saveState();
        m_clean = clean;
        menuWidget()->setVisible(!clean);
        statusBar()->setVisible(!clean);
        bottom->setVisible(!clean);
        readouts->setVisible(!clean && m_scopeStack->currentIndex() == 0);
        screenHeader->setVisible(!clean);
        controlsGrip->setVisible(!clean);
        if (clean)
            dock->hide();
        else if (!m_normalState.isEmpty())
            restoreState(m_normalState);
        for (auto *popover : {m_savePopover, m_systemPopover, m_viewPopover, m_mathPopover, m_infoPopover})
            if (popover)
                popover->hide();
        showInstrumentPanel();
        updateLowerPanels();
    };
    // A mode changed on the meter (or by another client) does not always restart its USB link.
    m_modePoll = new QTimer(this);
    m_modePoll->setInterval(2000);
    connect(m_modePoll, &QTimer::timeout, this, [this] {
        if (!m_online || m_leaving)
            return;
        if (!m_modeWant.isEmpty() && m_modeWantClock.elapsed() >= 10000) {
            m_modeWant.clear();
            m_modeSwitching = false;
            setMeterMode(m_meterMode.isEmpty() ? QStringLiteral("SCOP") : m_meterMode, true);
            statusBar()->showMessage(tr("De meter heeft de moduswissel niet bevestigd."), 5000);
        }
        emit wantLatestRequest(5, QStringLiteral("SYST:MODE?"), false, QStringLiteral("mode"));
        const bool recheck = m_parallel && ++m_parTick % 5 == 0; // turned off by another client
        if ((!m_parKnown && m_parAsks < 5) || recheck) { // or a reply lost in the connect burst
            ++m_parAsks;
            emit wantLatestRequest(6, QStringLiteral("SYST:PAR?"), false, QStringLiteral("par"));
        }
    });
    m_capTimer = new QTimer(this);
    m_capTimer->setInterval(3000);
    connect(m_capTimer, &QTimer::timeout, this, [this] {
        if (!m_online || ++m_capTries > 5) {
            m_capTimer->stop();
            return;
        }
        emit wantLatestRequest(4, QStringLiteral("SYST:CAP?"), false, QStringLiteral("cap"));
    });
    m_modeTimer = new QTimer(this);
    m_modeTimer->setSingleShot(true);
    connect(m_modeTimer, &QTimer::timeout, this, [this] {
        if (m_online && m_meterMode.isEmpty())
            setMeterMode(QStringLiteral("SCOP"));
    });
    m_connectionFrameTimer = new QTimer(this);
    m_connectionFrameTimer->setSingleShot(true);
    m_connectionFrameTimer->setInterval(5000);
    connect(m_connectionFrameTimer, &QTimer::timeout, this, [this] {
        if (m_connectionSession && m_connectionSession->waitingForFrames()) {
            m_connectionSession->onFrameTimeout();
            updateConnectionCheck();
        }
    });
    m_connectionQueryTimer = new QTimer(this);
    m_connectionQueryTimer->setSingleShot(true);
    m_connectionQueryTimer->setInterval(10000);
    connect(m_connectionQueryTimer, &QTimer::timeout, this, [this] {
        if (m_connectionSession && !m_connectionSession->done()) {
            m_connectionSession->onLinkLost(tr("Geen antwoord op de diagnosevragen."));
            updateConnectionCheck();
        }
    });
    auto *cleanKey = new QShortcut(QKeySequence(Qt::Key_F11), this);
    connect(cleanKey, &QShortcut::activated, this, cleanToggle);
    connect(m_view, &WaveView::cleanViewToggled, this, cleanToggle);
    auto *saveKey = new QShortcut(QKeySequence::Save, this);
    connect(saveKey, &QShortcut::activated, this, [this] {
        if (m_saveViewAct->isEnabled())
            saveCsv(false);
    });

    // Device state model: the dock shows read-back values, its sets and
    // the ground tag drags go through the pump (set + read-back barrier).
    connect(m_controls, &ControlDock::channelSummaryChanged, this,
            [channelOne, channelTwo](int channel, const QString &value) {
        (channel == 1 ? channelOne : channelTwo)->setText(tr("CH%1    %2").arg(channel).arg(value));
    });
    connect(m_pump, &FramePump::stateChanged, bottom, [sampleInfo, triggerInfo](const DeviceState &state) {
        const auto &telemetry = state.tele;
        const QString rate = telemetry.known & (1 << DeviceState::YSrat)
            ? tr("%1 MS/s").arg(telemetry.srat / 1e6, 0, 'g', 4) : tr("Opname");
        const QString depth = telemetry.known & (1 << DeviceState::YMdep)
            ? tr("%1K").arg(telemetry.mdep / 1024) : QStringLiteral("—");
        sampleInfo->setText(rate + QStringLiteral(" · ") + depth);
        const auto &trigger = state.trig;
        triggerInfo->setText(trigger.known & (1 << DeviceState::TSour)
            ? tr("Trigger CH%1 %2").arg(trigger.source).arg(trigger.rising ? QChar(0x2197) : QChar(0x2198))
            : tr("Trigger    —"));
    });
    connect(m_pump, &FramePump::stateChanged, m_controls, &ControlDock::setState);
    connect(m_pump, &FramePump::stateChanged, this, [this](const DeviceState &state) {
        m_lastState = state;
        for (int c = 0; c < 2; ++c)
            m_virtualSource[c].ac = state.ch[c].ac;
    });
    connect(m_controls, &ControlDock::channelValue, m_pump, &FramePump::setChannelValue);
    // Trigger: dock + level tag drag -> pump; model -> view + status bar.
    connect(m_controls, &ControlDock::triggerValue, m_pump, &FramePump::setTriggerValue);
    // The plot confirms a change with a short pop-up, so the side panel and
    // the plot agree on the value the meter will get.
    connect(m_controls, &ControlDock::channelValue, this,
            [this](int ch, int field, double value) {
        switch (field) {
        case DeviceState::Disp:
            m_view->showAdjustment(tr("CH%1 %2").arg(ch).arg(value != 0.0 ? tr("aan") : tr("uit")));
            break;
        case DeviceState::Coup:
            m_view->showAdjustment(tr("CH%1 koppeling %2").arg(ch)
                                   .arg(value != 0.0 ? QStringLiteral("AC") : QStringLiteral("DC")));
            break;
        case DeviceState::Prob:
            m_view->showAdjustment(tr("CH%1 sonde %2x").arg(ch).arg(value, 0, 'g', 3));
            break;
        case DeviceState::Offs:
            m_view->showAdjustment(tr("CH%1 positie %2").arg(ch).arg(fmt::volts(value)));
            break;
        case DeviceState::Scal:
            m_view->showAdjustment(tr("CH%1 %2/div").arg(ch).arg(fmt::volts(value)));
            break;
        default:
            break;
        }
    });
    connect(m_controls, &ControlDock::triggerValue, this, [this](int field, double value) {
        if (field == DeviceState::TLev)
            m_view->showAdjustment(tr("Trigger %1").arg(fmt::volts(value)));
    });
    connect(m_controls, &ControlDock::trigAlignChanged, m_pump, &FramePump::setTrigAlign);
    connect(m_view, &WaveView::renderSincChanged, m_pump, &FramePump::setTrigAlignSinc);
    connect(stableTrigger, &QPushButton::toggled, m_pump, &FramePump::setStableTrigger);
    connect(markersOff, &QPushButton::clicked, m_view, &WaveView::clearCursors);
    connect(autoMarkers, &QPushButton::clicked, m_view, &WaveView::autoPlaceCursors);
    connect(markerChannel, &QPushButton::clicked, m_view, [this] {
        const int channel = 1 - m_view->cursorChannel();
        QSettings().setValue(QStringLiteral("cursors/channel"), channel);
        m_view->setCursorChannel(channel);
    });
    connect(m_view, &WaveView::cursorsChanged, markerChannel, [markerChannel](int, double, double, double, double, int ch) {
        const QString label = tr("Marker-kanaal") + QStringLiteral(" (CH%1)").arg(ch + 1);
        markerChannel->setAccessibleName(label);
        markerChannel->setToolTip(label + QLatin1Char('\n') + tr("Kanaal waarop de spanningscursors meten"));
        markerChannel->setIcon(ch == 0
            ? scopeIcon({{{2,8},{4,8},{6,3},{8,12}}, {{10,6},{12,4},{12,12}}, {{10,12},{14,12}}})
            : scopeIcon({{{2,8},{4,8},{6,3},{8,12}}, {{10,5},{12,4},{14,5},{14,7},{10,11},{10,12},{14,12}}}));
    });
    connect(markerH, &QPushButton::clicked, m_view, [this] { m_view->toggleCursorPairPlacement(2); });
    connect(markerV, &QPushButton::clicked, m_view, [this] { m_view->toggleCursorPairPlacement(0); });
    connect(m_scopeStack, &QStackedWidget::currentChanged, m_view, [this, scopeScreen, readouts, markerH, markerV, autoMarkers, markersOff, markerChannel, glow] {
        const bool showingScope = m_scopeStack->currentWidget() == scopeScreen;
        readouts->setVisible(showingScope && !m_clean);
        for (auto *button : {markerH, markerV, autoMarkers, markersOff, markerChannel, glow})
            button->setEnabled(showingScope);
        if (!showingScope)
            m_view->cancelCursorPlacement();
    });
    const QString placementA = tr("Klik in de grafiek voor marker A. Esc annuleert.");
    const QString placementB = tr("Klik in de grafiek voor marker B. Esc annuleert.");
    connect(m_view, &WaveView::cursorPlacementChanged, this,
            [this, markerH, markerV, placementA, placementB](int marker) {
        markerH->setChecked(marker >= 2);
        markerV->setChecked(marker >= 0 && marker < 2);
        if (marker >= 0)
            statusBar()->showMessage(marker % 2 == 0 ? placementA : placementB);
        else if (statusBar()->currentMessage() == placementA || statusBar()->currentMessage() == placementB)
            statusBar()->clearMessage();
    });
    connect(m_view, &WaveView::cursorNotice, this, [this](const QString &message) {
        statusBar()->showMessage(message, 4500);
    });
    connect(m_view, &WaveView::copyImageRequested, this, &MainWindow::copyWaveform);
    connect(m_view, &WaveView::virtualMeterRequested, this, &MainWindow::startVirtualMeter);
    auto *cancelCursor = new QShortcut(QKeySequence(Qt::Key_Escape), m_view);
    cancelCursor->setContext(Qt::WidgetWithChildrenShortcut);
    connect(cancelCursor, &QShortcut::activated, m_view, &WaveView::cancelCursorPlacement);
    connect(m_view, &WaveView::readoutClicked, m_controls, &ControlDock::chooseReadout);
    connect(m_meas, &MeasBar::scopeReadoutChanged, m_view, &WaveView::setScopeReadout);
    const auto syncReadouts = [this](int ch, unsigned mask) {
        m_view->setReadoutKinds(ch, m_controls->readoutKinds(ch));
        m_view->setScopeReadoutMask(ch, mask);
        m_meas->setReadoutMask(ch, mask);
    };
    connect(m_controls, &ControlDock::scopeReadoutMaskChanged, this, syncReadouts);
    for (int ch = 0; ch < 2; ++ch)
        syncReadouts(ch, m_controls->scopeReadoutMask(ch));
    connect(m_view, &WaveView::cursorsChanged, m_controls, &ControlDock::setCursorReadout);
    m_view->restoreCursors();
    connect(m_view, &WaveView::triggerLevelRequested, m_pump, [this](double v) {
        m_pump->setTriggerValue(DeviceState::TLev, v);
    });
    connect(m_pump, &FramePump::stateChanged, this, [this](const DeviceState &s) {
        m_view->setTrigger(s.trig.source, s.trig.level,
                           s.trig.known & (1 << DeviceState::TLev));
        setStatusTele(s.tele.srat, s.tele.mdep, s.tele.coreHz, s.tele.known);
        m_horiz->setRoll(s.tele.known & (1 << DeviceState::YRoll), s.tele.roll);
        const bool displayKnown = (s.ch[0].known & s.ch[1].known & (1 << DeviceState::Disp)) != 0;
        const int channels = displayKnown ? int(s.ch[0].disp) + int(s.ch[1].disp) : 0;
        m_horiz->setRecordDepth(s.tele.known & (1 << DeviceState::YMdep) ? s.tele.mdep : 0, channels);
        m_meas->setCounter(s.tele.known & (1 << DeviceState::YFcnt), s.tele.fcnt,
                           (s.tele.known & (1 << DeviceState::YFqual)) ? s.tele.fqual : -1,
                           s.trig.source);
    });
    connect(m_horiz, &HorizBar::rollChanged, m_pump, &FramePump::setRoll);
    connect(m_pcDecoder, &PcDecoderPanel::depthRequested, m_pump, &FramePump::setRecordDepth);
    connect(m_pump, &FramePump::stateChanged, m_pcDecoder, &PcDecoderPanel::setState);
    connect(m_horiz, &HorizBar::recordDepthChanged, m_pump, &FramePump::setRecordDepth);
    connect(m_view, &WaveView::channelOffsetRequested, m_pump,
            [this](int ch, double v) {
                m_pump->setChannelValue(ch, DeviceState::Offs, v);
            });
    connect(m_pump, &FramePump::frame, m_horiz, [this](const WaveFrame &f) {
        m_horiz->setHoriz(f.scal, f.pos);
    });

    // View-is-the-device: the wheel becomes TIM:SCAL, a drag a pan in
    // the record (running), or STAR/STOP re-fetches (stopped); coalesced
    // UI-lane groups in the pump. Render stats go to the console (debug
    // window).
    connect(m_view, &WaveView::scaleChangeRequested, m_pump,
            &FramePump::stepTimeScale);
    connect(m_view, &WaveView::viewShiftRequested, m_pump, &FramePump::setViewShift);
    connect(m_view, &WaveView::viewWindowChanged, m_pump,
            &FramePump::setViewWindow);
    connect(m_view, &WaveView::renderStats, this,
            [this](double fps, qreal ms, qreal drawMs) {
                onTraffic(QStringLiteral(". Weergave %1 beelden/s, tekenen %2 ms, traces %3 ms")
                              .arg(fps, 0, 'f', 1)
                              .arg(ms, 0, 'f', 1)
                              .arg(drawMs, 0, 'f', 1));
            });
    m_thread->start();

    // Window layout, Reconnect and the last port (render options are
    // kept by WaveView itself, trace/*).
    {
        QSettings s;
        const bool restored = restoreGeometry(s.value(QStringLiteral("window/geometry")).toByteArray());
        restoreState(s.value(QStringLiteral("window/state")).toByteArray());
        addDockWidget(Qt::RightDockWidgetArea, m_leftDock);
        setCorner(Qt::BottomRightCorner, Qt::BottomDockWidgetArea);
        readouts->setVisible(m_scopeStack->currentWidget() == scopeScreen);
        m_leftDock->setFixedWidth(366);
        m_leftDock->show();
        m_controls->setCollapsed(false);

        m_adjustRestoredHeight = restored && !s.value(QStringLiteral("window/compactPanelHeightAdjusted")).toBool();
        m_autoReAct->setChecked(s.value(QStringLiteral("link/reconnect"), true).toBool());
        m_parAct->setChecked(s.value(QStringLiteral("link/parallel"), false).toBool());
    }
    refreshPorts();
    // Always start with the last port in the list: the meter gets the newest
    // number. The scan moves on when that port does not answer.
    if (m_ports->count() > 0)
        m_ports->setCurrentIndex(m_ports->count() - 1);
    if (!connectOnStartup)
        return;
    if (!autoPort.isEmpty()) {
        const int idx = m_ports->findData(autoPort);
        if (idx < 0) {
            m_lastPort = autoPort;
            if (m_autoReAct->isChecked())
                m_reTimer->start();
            return;
        }
        m_ports->setCurrentIndex(idx);
    }
    if (m_ports->count() > 0 && !m_ports->currentData().toString().isEmpty()) {
        QTimer::singleShot(250, this, [this] {
            if (!m_online && !m_userClose)
                toggleConnect();
        });
    } else if (m_ports->count() == 0) {
        // No hardware at all: the internal meter keeps the scope alive.
        QTimer::singleShot(250, this, [this] {
            if (!m_online && !m_userClose)
                startVirtualMeter();
        });
    }
}

bool MainWindow::hasRoundedCase() const
{
    return !isFullScreen() && !isMaximized();
}

void MainWindow::updateCaseMargins()
{
    setContentsMargins(hasRoundedCase() ? kWindowCaseMargins : kFullScreenCaseMargins);
}

void MainWindow::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange) {
        updateCaseMargins();
        update();
    }
}

void MainWindow::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.setCompositionMode(QPainter::CompositionMode_Source);
    painter.fillRect(event->rect(), Qt::transparent);
    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);

    const QBrush &grain = panel::caseGrain();
    if (!hasRoundedCase()) {
        painter.fillRect(event->rect(), theme::color("#27323c"));
        painter.fillRect(event->rect(), grain);
        return;
    }

    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF body = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    QLinearGradient caseFinish(0, body.top(), 0, body.bottom());
    caseFinish.setColorAt(0.0, theme::color("#293a46"));
    caseFinish.setColorAt(0.075, theme::color("#202b34"));
    caseFinish.setColorAt(0.90, theme::color("#202b34"));
    caseFinish.setColorAt(1.0, theme::color("#293a46"));
    QLinearGradient rim(0, body.top(), 0, body.bottom());
    rim.setColorAt(0.0, theme::color("#748590"));
    rim.setColorAt(0.25, theme::color("#495b68"));
    rim.setColorAt(1.0, theme::color("#111a22"));
    painter.setBrush(caseFinish);
    painter.setPen(QPen(QBrush(rim), 1.0));
    painter.drawRoundedRect(body, kCaseRadius, kCaseRadius);
    painter.setPen(Qt::NoPen);
    painter.setBrush(grain);
    painter.drawRoundedRect(body, kCaseRadius, kCaseRadius);
}

void MainWindow::toggleFullScreen()
{
    setWindowState(windowState() ^ Qt::WindowFullScreen);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_ports) { // looking for the meter: show every port there is
        bool opens = event->type() == QEvent::MouseButtonPress;
        if (event->type() == QEvent::KeyPress) {
            const int key = static_cast<QKeyEvent *>(event)->key();
            opens = key == Qt::Key_Down || key == Qt::Key_Up || key == Qt::Key_Space
                    || key == Qt::Key_F4;
        }
        if (opens)
            refreshPorts();
    }
    if (watched == menuWidget() || watched->objectName() == QLatin1String("scopeBrand")) {
        if (event->type() == QEvent::MouseButtonDblClick
            && static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton) {
            toggleFullScreen();
            return true;
        }
        if (event->type() == QEvent::MouseButtonPress
            && static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton
            && !isFullScreen() && windowHandle() && windowHandle()->startSystemMove())
            return true;
    }
    return QMainWindow::eventFilter(watched, event);
}

#ifdef Q_OS_WIN
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
bool MainWindow::nativeEvent(const QByteArray &eventType, void *message, qintptr *result)
#else
bool MainWindow::nativeEvent(const QByteArray &eventType, void *message, long *result)
#endif
{
    const MSG &msg = *static_cast<const MSG *>(message);
    if (msg.message == WM_NCHITTEST && !isFullScreen() && !isMaximized()) {
        RECT bounds{};
        if (GetWindowRect(msg.hwnd, &bounds)) {
            const int border = qRound(6 * devicePixelRatioF());
            const int x = GET_X_LPARAM(msg.lParam);
            const int y = GET_Y_LPARAM(msg.lParam);
            const bool left = x < bounds.left + border;
            const bool right = x >= bounds.right - border;
            const bool top = y < bounds.top + border;
            const bool bottom = y >= bounds.bottom - border;
            if (top || bottom || left || right) {
                if (top)
                    *result = left ? HTTOPLEFT : right ? HTTOPRIGHT : HTTOP;
                else if (bottom)
                    *result = left ? HTBOTTOMLEFT : right ? HTBOTTOMRIGHT : HTBOTTOM;
                else
                    *result = left ? HTLEFT : HTRIGHT;
                return true;
            }
        }
    }
    return QMainWindow::nativeEvent(eventType, message, result);
}
#endif

void MainWindow::lockMinimumWindowSize()
{
    const bool showLowerPane = !m_lowerPane->isHidden();
    const bool showDecoder = !m_decoderTabs->isHidden();
    const bool showAnalysis = !m_analysis->isHidden();
    m_meas->show();

    // Reserve room for either lower panel, even when both are closed at startup.
    m_lowerPane->show();
    m_analysis->hide();
    m_decoderTabs->show();
    m_scopeSplitter->refresh();
    layout()->activate();
    QSize minimum = minimumSizeHint();
    m_decoderTabs->hide();
    m_analysis->show();
    m_scopeSplitter->refresh();
    layout()->activate();
    minimum = minimum.expandedTo(minimumSizeHint());
    const int heightOutsideControls = height() - m_controls->height();
    minimum.setHeight(qMax(minimum.height(), heightOutsideControls + m_controls->minimumSizeHint().height()));
    const QMargins currentMargins = contentsMargins();
    minimum.rheight() += kWindowCaseMargins.top() + kWindowCaseMargins.bottom()
                         - currentMargins.top() - currentMargins.bottom();
    minimum.setWidth(qMax(minimum.width(), kMinimumWindowWidth));
    m_decoderTabs->setVisible(showDecoder);
    m_analysis->setVisible(showAnalysis);
    m_lowerPane->setVisible(showLowerPane);
    setMinimumSize(minimum);
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
    if (m_windowSizeLocked)
        return;
    m_windowSizeLocked = true;
    lockMinimumWindowSize();
    if (isMaximized() || isFullScreen())
        return;

    const QScreen *display = screen();
    const QRect available = display ? display->availableGeometry() : geometry();
    QRect fitted = geometry();
    if (m_adjustRestoredHeight)
        fitted.setHeight(qMax(fitted.height(), kFrontPanelHeight));
    fitted.setSize(fitted.size().boundedTo(available.size()).expandedTo(minimumSize()));
    fitted.moveLeft(qBound(available.left(), fitted.left(),
                           qMax(available.left(), available.right() - fitted.width() + 1)));
    fitted.moveTop(qBound(available.top(), fitted.top(),
                          qMax(available.top(), available.bottom() - fitted.height() + 1)));
    if (fitted != geometry())
        setGeometry(fitted);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_firmwareDialog->busy()) {
        event->ignore();
        return;
    }
    if (m_analysis->sweepBusy()) {
        m_closeAfterSweep = true;
        emit m_analysis->cancelSweep();
        event->ignore();
        return;
    }
    // SYST:PAR OFF must reach the meter before the worker goes: onClosed (or 4 s) closes again.
    if (!m_forceQuit && (m_leaving || leaveParallel())) {
        if (!m_quitting)
            QTimer::singleShot(4000, this, [this] { m_forceQuit = true; close(); });
        m_quitting = m_userClose = true;
        m_reTimer->stop();
        event->ignore();
        return;
    }
    QSettings s;
    s.setValue(QStringLiteral("window/geometry"), saveGeometry());
    s.setValue(QStringLiteral("window/compactPanelHeightAdjusted"), true);
    // Do not persist docks hidden by Clean view.
    if (!m_clean)
        s.setValue(QStringLiteral("window/state"), saveState());
    else if (!m_normalState.isEmpty())
        s.setValue(QStringLiteral("window/state"), m_normalState);
    s.setValue(QStringLiteral("link/reconnect"), m_autoReAct->isChecked());
    s.setValue(QStringLiteral("link/parallel"), m_parAct->isChecked());
    if (m_languageSwitch.has_value())
        s.setValue(QStringLiteral("appearance/language"), *m_languageSwitch ? QStringLiteral("en")
                                                                           : QStringLiteral("nl"));
    s.sync();
    m_userClose = true;
    m_reTimer->stop();
    m_modeTimer->stop();
    QMainWindow::closeEvent(event);
    if (event->isAccepted()) {
        if (m_languageSwitch.has_value())
            emit languageChangeRequested(*m_languageSwitch, m_languagePort);
        emit closeAccepted();
    }
}

bool MainWindow::leaveParallel()
{
    // Only a parallel mode this app turned on (or may have: an unanswered ON); one found on
    // is another client's (a USBTMC script) and stays. OFF is always accepted when it is off.
    if (!m_online || !(m_parOurs || (m_parTried && !m_parKnown)))
        return false;
    emit wantPumpStop();
    emit wantLeave(QStringLiteral("SYST:PAR OFF")); // closes the port
    m_leaving = true;
    if (m_parTried && !m_parKnown)
        m_parOurs = true; // an unanswered ON: ours until a link reads 0
    m_parallel = m_parTried = false; // m_parOurs stays until a link reads 0: the OFF can be lost
    m_dmm->setPrefixed(false);
    updateInstrumentButtons();
    m_connect->setEnabled(false);
    m_connect->setToolTip(tr("Verbinding wordt verbroken"));
    return true;
}

void MainWindow::updateInstrumentButtons()
{
    for (auto *button : {m_generatorButton, m_multimeterButton}) {
        button->setEnabled(m_online && !m_meterMode.isEmpty() && m_modeWant.isEmpty()
                           && !m_leaving && (!m_analysis || !m_analysis->sweepBusy()));
        const bool selected = (button == m_generatorButton && m_meterMode == QLatin1String("GEN"))
            || (button == m_multimeterButton && m_meterMode == QLatin1String("DMM"));
        button->setCheckable(true);
        button->setChecked(selected);
        const QString name = button->accessibleName().isEmpty() ? button->text() : button->accessibleName();
        const QString hint = selected ? tr("Gebruik Sluiten om terug te gaan naar de oscilloscoop.")
                                      : tr("Open %1 in het hoofdscherm.").arg(name);
        button->setToolTip(name + QLatin1Char('\n') + hint);
    }
}

void MainWindow::requestMeterMode(const QString &mode)
{
    if (!m_online || m_userClose || m_leaving || !m_modeWant.isEmpty()
        || m_analysis->sweepBusy() || m_gen->applying())
        return;
    if (mode == m_meterMode) {
        showInstrumentPanel();
        return;
    }

    if (mode == QLatin1String("GEN") && m_meterMode == QLatin1String("SCOP") && m_view->hasFrame())
        m_gen->setScopeCapture(m_view->frame());

    if (mode == QLatin1String("SCOP") && m_meterMode == QLatin1String("GEN"))
        m_view->resetCapture();

    m_modeWant = mode;
    m_modeWantClock.start();
    m_scopeNotice->setText(tr("De meter wisselt van modus…"));
    m_scopeNotice->show();
    updateInstrumentButtons();
    showInstrumentPanel();
    for (auto *button : {m_run, m_arm, m_center, m_force, m_autoscale})
        button->setEnabled(false);
    m_saveViewAct->setEnabled(false);
    m_saveRecordAct->setEnabled(false);
    m_controls->setOnline(false);
    m_horiz->setOnline(false);
    m_dmm->setActive(false);
    m_gen->setActive(false);
    m_pcDecoder->reset();
    m_decoder->setActive(false);
    updateLowerPanels();
    emit wantPumpStop();
    const QString command = QStringLiteral("SYST:MODE %1").arg(mode);
    if (m_parallel || m_virtual) {
        emit wantSet(command);
        emit wantLatestRequest(5, QStringLiteral("SYST:MODE?"), false, QStringLiteral("mode"));
    } else {
        // Legacy firmware reopens USB for a mode switch. Reconnect even when
        // automatic recovery from an unexpected disconnect is disabled.
        m_modeSwitching = true;
        emit wantModeSwitch(command);
    }
}

void MainWindow::showInstrumentPanel()
{
    QWidget *screen = m_view->parentWidget();
    const QString mode = m_modeWant.isEmpty() ? m_meterMode : m_modeWant;
    if (m_meterThemeOpen && m_modeWant.isEmpty())
        screen = m_meterThemeScreen;
    else if (m_meterSettingsOpen && m_modeWant.isEmpty())
        screen = m_meterSettingsScreen;
    else if (mode == QLatin1String("GEN"))
        screen = m_generatorScreen;
    else if (mode == QLatin1String("DMM"))
        screen = m_multimeterScreen;
    else if (m_modeWant == QLatin1String("SCOP") && m_scopeStack->currentWidget() != m_meterThemeScreen)
        screen = m_scopeStack->currentWidget();

    else if (m_scopeStack->currentWidget() == m_video || m_scopeStack->currentWidget() == m_toolset)
        screen = m_scopeStack->currentWidget();
    if (screen != m_meterSettingsScreen)
        m_meterSettingsOpen = false;
    m_meterSettingsButton->setChecked(screen == m_meterSettingsScreen);
    m_meterSettingsButton->setEnabled(m_modeWant.isEmpty());
    if (screen != m_meterThemeScreen)
        m_meterThemeOpen = false;
    m_meterThemeButton->setChecked(screen == m_meterThemeScreen);
    m_meterThemeButton->setEnabled(m_modeWant.isEmpty());
    const int tab = m_meterTabs->currentIndex();
    const bool scope = mode == QLatin1String("SCOP");
    const bool dmm = mode == QLatin1String("DMM") || m_parallel;
    const bool visible = screen == m_meterSettingsScreen;
    const bool available = m_online && (tab == 3 || (tab == 1 && m_meterPaths)
        || (m_meterMenus && ((tab == 0 && scope) || (tab == 2 && dmm))));
    m_meterSettingsNotice->setText(tab == 2 && m_online && !dmm
        ? tr("Open de multimeter om de multimeterinstellingen te gebruiken.")
        : tab == 0 && m_online && !scope ? tr("Open de oscilloscoop om de scope-instellingen te gebruiken.")
        : tr("Verbind een meter met ondersteuning voor SCPI-apparaatmenu’s."));
    m_meterSettingsNotice->setVisible(!available);
    m_meterControls->setActive(visible && available && tab == 0);
    m_meterDeviceControls->setActive(visible && available && tab == 1);
    m_meterDmmControls->setActive(visible && available && tab == 2);
    m_meterFiles->setActive(visible && available && tab == 3, scope && m_meterMenus);
    m_firmwareDialog->setMeter(m_online && scope && !m_firmwareModel.isEmpty(),
                              m_firmwareModel, m_firmwareVersion);

    m_scopeStack->setCurrentWidget(screen);
    if (screen != m_view->parentWidget())
        m_view->cancelCursorPlacement();
    m_leftDock->setVisible(!m_clean && !m_controlsCollapsed);
    const bool ready = m_online && m_modeWant.isEmpty();
    m_generatorClose->setEnabled(ready);
    m_multimeterClose->setEnabled(ready);
}

MainWindow::~MainWindow()
{
    if (m_server)
        m_server->close();
    // Delete the pump-thread objects in their own thread, and only there: an
    // object whose thread has stopped must not be deleted from this thread,
    // and a half-dead object must not receive a queued frame later.
    QAbstractEventDispatcher *dispatcher =
        m_thread->isRunning() ? QAbstractEventDispatcher::instance(m_thread) : nullptr;
    if (m_hub && dispatcher) {
        QMetaObject::invokeMethod(dispatcher, [this] {
            if (m_api) {
                m_api->closeClients();
                delete m_api;
                m_api = nullptr;
            }
            delete m_mcp;
            m_mcp = nullptr;
            delete m_hub;
            m_hub = nullptr;
            QThread::currentThread()->quit();
        }, Qt::QueuedConnection);
        m_thread->wait(5000);
    }
    // Sockets die with the server; the API is already gone.
    delete m_server;
    m_server = nullptr;
    m_thread->quit();
    m_thread->wait(2000);
}

void MainWindow::loadVirtualSources()
{
    QSettings settings;
    for (int c = 0; c < 2; ++c) {
        VirtualSource &source = m_virtualSource[c];
        const QString base = QStringLiteral("virtual/ch%1/").arg(c + 1);
        source.enabled = settings.value(base + QStringLiteral("enabled"), true).toBool();
        // waveform arrived in Beta 1.27; an older setting only had square true/false.
        const int waveform = settings.value(base + QStringLiteral("waveform"), -1).toInt();
        if ((waveform >= VirtualSource::Sine && waveform <= VirtualSource::Sawtooth)
            || waveform == VirtualSource::VideoPal || waveform == VirtualSource::VideoNtsc) {
            source.waveform = VirtualSource::Waveform(waveform);
        } else {
            source.waveform = settings.value(base + QStringLiteral("square"), c == 1).toBool()
                                  ? VirtualSource::Square
                                  : VirtualSource::Sine;
        }
        source.amplitude =
            settings.value(base + QStringLiteral("amplitude"), c == 0 ? 1.0 : 0.5).toDouble();
        source.frequency =
            settings.value(base + QStringLiteral("frequency"), c == 0 ? 1000.0 : 500.0).toDouble();
        source.dc = settings.value(base + QStringLiteral("dc"), c == 0 ? 0.0 : 1.0).toDouble();
        source.phase = settings.value(base + QStringLiteral("phase"), 0.0).toDouble();
        source.ac = false;
        source.generatorCoupled =
            settings.value(base + QStringLiteral("generatorCoupled"), false).toBool();
    }
}

void MainWindow::startVirtualMeter()
{
    if (m_online || m_virtualPending)
        return;
    m_userClose = false;
    m_reTimer->stop();
    m_lastPort.clear();
    m_virtualPending = true;
    emit wantOpenVirtual();
}

void MainWindow::applyVirtualSource(int channel, const VirtualSource &source)
{
    if (channel < 1 || channel > 2)
        return;
    const auto previous = m_virtualSource[channel - 1];
    m_virtualSource[channel - 1] = source;
    QSettings settings;
    const QString base = QStringLiteral("virtual/ch%1/").arg(channel);
    settings.setValue(base + QStringLiteral("enabled"), source.enabled);
    settings.setValue(base + QStringLiteral("waveform"), int(source.waveform));
    // Keep the old key meaningful, so a downgrade still opens a square where one was chosen.
    settings.setValue(base + QStringLiteral("square"), source.waveform == VirtualSource::Square);
    settings.setValue(base + QStringLiteral("amplitude"), source.amplitude);
    settings.setValue(base + QStringLiteral("frequency"), source.frequency);
    settings.setValue(base + QStringLiteral("dc"), source.dc);
    settings.setValue(base + QStringLiteral("phase"), source.phase);
    settings.setValue(base + QStringLiteral("generatorCoupled"), source.generatorCoupled);
    emit wantVirtualSource(channel, source);
    if (m_virtual && (previous.video() || source.video())) {
        m_video->held({});
        QMetaObject::invokeMethod(m_pump, &FramePump::refreshVirtualRecord, Qt::QueuedConnection);
    }
}

void MainWindow::checkForUpdates()
{
    // Only the real app checks; the screenshot and test tools construct this
    // window too and must stay offline and deterministic.
    if (QCoreApplication::applicationName() != QLatin1String("zt703s"))
        return;
    QSettings settings;
    if (!settings.value(QStringLiteral("update/check"), true).toBool())
        return;
    const auto last = QDateTime::fromString(settings.value(QStringLiteral("update/lastCheck")).toString(),
                                            Qt::ISODate);
    if (last.isValid() && last.secsTo(QDateTime::currentDateTimeUtc()) < 24 * 3600)
        return;

    if (!m_updateNetwork) {
        m_updateNetwork = new QNetworkAccessManager(this);
        connect(m_updateNetwork, &QNetworkAccessManager::finished, this, [this](QNetworkReply *reply) {
            reply->deleteLater();
            if (reply->error() != QNetworkReply::NoError)
                return;
            // Only a real answer counts: an offline start should try again next time.
            QSettings().setValue(QStringLiteral("update/lastCheck"),
                                 QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
            const auto releases = QJsonDocument::fromJson(reply->readAll()).array();
            for (const auto &entry : releases) {
                const auto release = entry.toObject();
                const QString version = updatecheck::versionFromTag(
                    release.value(QStringLiteral("tag_name")).toString());
                if (version.isEmpty())
                    continue;
                if (!updatecheck::isNewerVersion(version, QString::fromLatin1(DGSCOPE_VERSION)))
                    continue;
                if (QSettings().value(QStringLiteral("update/skip")).toString() == version)
                    break;
                showUpdateChip(version, release.value(QStringLiteral("html_url")).toString());
                break;
            }
        });
    }
    m_updateNetwork->get(githubRequest(QStringLiteral(
        "https://api.github.com/repos/davegrond/DGscope/releases?per_page=10")));
}

void MainWindow::showUpdateChip(const QString &version, const QString &url)
{
    if (url.isEmpty() || m_updateChip)
        return;
    m_updateChip = addStatusChip(
        this, QStringLiteral("updateChip"), QStringLiteral("#7dd3fc"),
        tr("Deze melding verbergen"), tr("Niet meer controleren"),
        [version] { QSettings().setValue(QStringLiteral("update/skip"), version); },
        [] { QSettings().setValue(QStringLiteral("update/check"), false); });
    m_updateChip->setText(tr("DGscope %1 beschikbaar").arg(version));
    m_updateChip->setToolTip(tr("Klik om de releasepagina te openen.") + QLatin1Char('\n')
                             + tr("Rechtsklik om deze melding uit te zetten."));
    connect(m_updateChip, &QPushButton::clicked, this, [this, version, url] {
        QDesktopServices::openUrl(QUrl(url));
        QSettings().setValue(QStringLiteral("update/skip"), version);
        m_updateChip->hide();
    });
}

void MainWindow::checkFirmwareUpdates()
{
    // The screenshot and test tools construct this window too and must stay
    // offline; only the real app asks GitHub.
    if (QCoreApplication::applicationName() != QLatin1String("zt703s"))
        return;
    if (!m_online || m_virtual || m_firmwareVersion.isEmpty()
        || (m_firmwareModel != QLatin1String("ZT703S")
            && m_firmwareModel != QLatin1String("ZT706S")))
        return;

    QSettings settings;
    if (!settings.value(QStringLiteral("firmwareUpdate/check"), true).toBool())
        return;
    const QString model = m_firmwareModel;
    const QString version = m_firmwareVersion;
    const bool skipped = settings.value(QStringLiteral("firmwareUpdate/skip")).toString()
        == model + QLatin1Char(' ') + m_firmwareUpdateVersion;
    if (!skipped && m_firmwareUpdateModel == model
        && firmwareRelease::isNewerVersion(m_firmwareUpdateVersion, version)) {
        showFirmwareUpdateChip(model, m_firmwareUpdateVersion);
    }
    const auto last = QDateTime::fromString(
        settings.value(QStringLiteral("firmwareUpdate/lastCheck/") + model).toString(),
        Qt::ISODate);
    if (last.isValid() && last.secsTo(QDateTime::currentDateTimeUtc()) < 24 * 3600)
        return;
    if (m_firmwareUpdateFetching)
        return;

    if (!m_firmwareUpdateNetwork) {
        m_firmwareUpdateNetwork = new QNetworkAccessManager(this);
    }
    m_firmwareUpdateFetching = true;
    auto *reply = m_firmwareUpdateNetwork->get(githubRequest(QStringLiteral(
        "https://api.github.com/repos/bve/OpenOSC/releases?per_page=20")));
    connect(reply, &QNetworkReply::finished, this, [this, reply, model, version] {
        reply->deleteLater();
        m_firmwareUpdateFetching = false;
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() != QNetworkReply::NoError || status != 200)
            return;

        QSettings().setValue(QStringLiteral("firmwareUpdate/lastCheck/") + model,
                             QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
        const auto release = firmwareRelease::latestFirmware(reply->readAll(), model,
                                                              !version.contains(QLatin1Char('-')));
        if (m_firmwareModel != model || m_firmwareVersion != version || !m_online || m_virtual)
            return;
        if (release.version.isEmpty()
            || !firmwareRelease::isNewerVersion(release.version, version)
            || QSettings().value(QStringLiteral("firmwareUpdate/skip")).toString()
                   == model + QLatin1Char(' ') + release.version) {
            if (m_firmwareUpdateChip && m_firmwareUpdateModel == model)
                m_firmwareUpdateChip->hide();
            return;
        }
        showFirmwareUpdateChip(model, release.version);
    });
}

void MainWindow::showFirmwareUpdateChip(const QString &model, const QString &version)
{
    m_firmwareUpdateModel = model;
    m_firmwareUpdateVersion = version;
    if (!m_firmwareUpdateChip) {
        m_firmwareUpdateChip = addStatusChip(
            this, QStringLiteral("firmwareUpdateChip"), QStringLiteral("#fbbf24"),
            tr("Deze melding verbergen"), tr("Niet meer controleren"),
            [this] {
                QSettings().setValue(QStringLiteral("firmwareUpdate/skip"),
                                     m_firmwareUpdateModel + QLatin1Char(' ')
                                         + m_firmwareUpdateVersion);
            },
            [] { QSettings().setValue(QStringLiteral("firmwareUpdate/check"), false); });
        connect(m_firmwareUpdateChip, &QPushButton::clicked, this, [this] {
            if (m_firmwareUpdateModel == QLatin1String("ZT703S") && m_firmwareDialog) {
                m_firmwareDialog->show();
                m_firmwareDialog->raise();
                m_firmwareDialog->activateWindow();
            } else {
                QDesktopServices::openUrl(QUrl(QStringLiteral(
                    "https://github.com/bve/OpenOSC/releases")));
            }
        });
    }
    m_firmwareUpdateChip->setText(tr("OpenOSC %1 beschikbaar").arg(version));
    m_firmwareUpdateChip->setToolTip(
        (model == QLatin1String("ZT703S") ? tr("Klik om firmwareonderhoud te openen.")
                                          : tr("Klik om de releasepagina te openen."))
        + QLatin1Char('\n') + tr("Rechtsklik om deze melding uit te zetten."));
    m_firmwareUpdateChip->show();
}

void MainWindow::showVirtualDialog()
{
    if (!m_virtualDialog) {
        m_virtualDialog = new VirtualDialog(this);
        connect(m_virtualDialog, &VirtualDialog::sourceChanged, this,
                &MainWindow::applyVirtualSource);
        connect(m_virtualDialog, &VirtualDialog::couplingRequested, this,
                [this](int channel, bool ac) {
                    emit wantChannelSet(channel, DeviceState::Coup, ac ? 1.0 : 0.0);
                });
        connect(m_virtualDialog, &VirtualDialog::startRequested, this,
                &MainWindow::startVirtualMeter);
        connect(m_virtualDialog, &VirtualDialog::stopRequested, this, [this] {
            if (m_online)
                toggleConnect();
        });
        connect(m_pump, &FramePump::stateChanged, m_virtualDialog, &VirtualDialog::setState);
    }
    m_virtualDialog->setSources(m_virtualSource[0], m_virtualSource[1]);
    m_virtualDialog->setState(m_lastState);
    m_virtualDialog->setLinkState(m_virtual, m_online && !m_virtual);
    m_virtualDialog->show();
    m_virtualDialog->raise();
    m_virtualDialog->activateWindow();
}

QString MainWindow::nextRetryPort() const
{
    // The retry timer refreshes the picker first, so its list is current.
    if (!m_goodPort.isEmpty()) {
        if (m_ports->findData(m_goodPort) < 0)
            return QString(); // the port that worked is unplugged: keep waiting
        return m_goodPort;
    }
    // The picker's order, but a Bluetooth link last: that is never the meter.
    QString last;
    for (int i = 0; i < m_ports->count(); ++i) {
        const QString port = m_ports->itemData(i).toString();
        if (m_deadPorts.contains(port))
            continue;
        if (!m_wirelessPorts.contains(port))
            return port;
        if (last.isEmpty())
            last = port;
    }
    return last;
}

void MainWindow::refreshPorts()
{
    // ZOYI CDC ports first, everything else after, in system order. Bluetooth
    // links are marked: they are never the meter.
    const auto ports = QSerialPortInfo::availablePorts();
    QStringList names;
    QSet<QString> wireless;
    for (const auto &p : ports)
        if (p.vendorIdentifier() == kZoyiVid && p.productIdentifier() == kZoyiPid)
            names << p.portName();
    for (const auto &p : ports) {
        if (p.vendorIdentifier() == kZoyiVid && p.productIdentifier() == kZoyiPid)
            continue;
        names << p.portName();
        if (p.description().contains(QLatin1String("Bluetooth"), Qt::CaseInsensitive))
            wireless.insert(p.portName());
    }
    if (names == m_portNames && wireless == m_wirelessPorts)
        return; // the same list: leave the picker (and an open popup) alone
    const QString selected = m_ports->currentData().toString();
    m_portNames = names;
    m_wirelessPorts = wireless;
    m_ports->clear();
    for (const QString &name : names)
        m_ports->addItem(name, name);
    const int index = selected.isEmpty() ? -1 : m_ports->findData(selected);
    if (index >= 0)
        m_ports->setCurrentIndex(index);
}

void MainWindow::toggleConnect()
{
    if (m_online) {
        if (m_analysis->sweepBusy()) {
            m_disconnectAfterSweep = true;
            emit m_analysis->cancelSweep();
            return;
        }
        m_userClose = true;
        m_reTimer->stop();
        if (!leaveParallel())
            emit wantClose();
        return;
    }
    const QString port = m_ports->currentData().toString();
    if (port.isEmpty())
        return;
    m_userClose = false;
    m_portWant.clear();
    m_deadPorts.remove(port); // an explicit connect always tries this port
    m_openPort = port;
    m_reTimer->stop();
    emit wantOpen(port);
}

void MainWindow::onOpened(const QString &port)
{
    const bool virtualLink = port == QLatin1String("virtual");
    m_online = true;
    m_linkAnswered = false; // set when the meter answers a query
    m_virtual = virtualLink;
    m_screenSource->setText(virtualLink ? tr("SIMULATIE") : tr("METER"));
    m_screenSource->setStyleSheet(virtualLink ? QStringLiteral("font-weight:bold; color:#df8f20;")
                                             : QStringLiteral("font-weight:bold;"));
    m_meas->setLogSource(virtualLink ? QStringLiteral("simulation") : QStringLiteral("meter"));
    m_virtualPending = false;
    m_view->setSimulated(virtualLink);
    if (m_virtualLed)
        m_virtualLed->setLit(virtualLink);
    if (m_simulatorKey)
        m_simulatorKey->setChecked(virtualLink);
    if (!virtualLink && port != m_lastPort) {
        m_parOurs = false; // another meter: a parallel mode found there is not ours
        m_gen->setScopeCapture(WaveFrame{});
    }
    m_port = port;
    m_connect->setAccessibleName(tr("Verbreken"));
    m_connect->setIcon(connectionIcon(true));
    m_connect->setToolTip(tr("Verbreken") + QLatin1Char('\n') + tr("Verbreek de verbinding met de meter"));
    m_openPort.clear();
    if (!virtualLink && port != m_goodPort)
        m_probeTimer->start(); // no answer soon: not the meter, try the next port
    if (!virtualLink) {
        if (m_ports->findData(port) < 0)
            refreshPorts(); // the port came in after the last list
        const int index = m_ports->findData(port);
        if (index >= 0 && index != m_ports->currentIndex())
            m_ports->setCurrentIndex(index);
    }
    setChipState(QStringLiteral("ok"), virtualLink ? tr("VIRTUEEL") : tr("ONLINE"));
    setLinkChip(virtualLink ? QStringLiteral("#fbbf24") : QStringLiteral("#4ade80"),
                virtualLink ? tr("Virtuele meter") : port);
    m_shotAct->setEnabled(!virtualLink);
    m_remoteAct->setEnabled(!virtualLink);
    if (!virtualLink)
        m_lastPort = port;
    m_userClose = false;
    m_reTimer->stop();
    emit wantQuery(QStringLiteral("*IDN?"), ++m_cookie);
    emit wantRequest(2, QStringLiteral("SYST:REM?"), false);
    // 5: the mode picks the page and whether the scope pump runs. Firmware
    // with no SYST:MODE? (or a lost reply): scope after 2.5 s.
    m_meterMode.clear();
    updateMeterSettingsTabs();
    emit wantRequest(3, QStringLiteral("SYST:MODE?"), false);
    m_parallel = m_parTried = m_parKnown = false; // m_parOurs survives a lost link
    m_parAsks = 1;
    m_parZeros = m_parTick = 0;
    m_dmm->setPrefixed(false);
    updateInstrumentButtons();
    emit wantRequest(6, QStringLiteral("SYST:PAR?"), false); // even with the option off: it may be on
    m_modeTimer->start(2500);
    // 4: what the firmware serves, in any mode (the pump probes it only in scope mode);
    // asked again every 3 s until it answers (a reply lost in the connect burst).
    m_capTries = 0;
    emit wantLatestRequest(4, QStringLiteral("SYST:CAP?"), false, QStringLiteral("cap"));
    m_capTimer->start();
    m_modePoll->start();
    m_firmwareDialog->onConnect();
    if (m_infoPopover && m_infoPopover->isVisible())
        refreshDeviceInfo();
    if (m_connectionOpening) {
        m_connectionOpening = false;
        if (m_connectionSession && !m_connectionSession->done()) {
            m_connectionSession->onOpened();
            if (m_connectionDialog)
                m_connectionDialog->setPort(port, true);
            sendConnectionQueries();
        }
    }
    if (virtualLink) {
        emit wantVirtualSource(1, m_virtualSource[0]);
        emit wantVirtualSource(2, m_virtualSource[1]);
    }
    if (m_virtualDialog)
        m_virtualDialog->setLinkState(virtualLink, m_online && !virtualLink);
}

void MainWindow::updateLogicLevels(const WaveFrame &frame)
{
    WaveView::LogicBadges badges;
    badges.active = true;
    for (int c = 0; c < 2; ++c) {
        const ChannelFrame &ch = frame.ch[c];
        if (!ch.valid || ch.v.size() < 32 || !(ch.xinc > 0.0)) {
            m_logicShown[c] = logiclevel::State::Unknown;
            m_logicCandidate[c] = logiclevel::State::Unknown;
            m_logicFrames[c] = 0;
            continue;
        }

        const logiclevel::Result r = logiclevel::classify(ch.v, ch.xinc);
        m_logicShown[c] = settle(m_logicShown[c], r.state, m_logicCandidate[c],
                                 m_logicFrames[c], logiclevel::State::Unknown);

        // While a new verdict settles, do not label plateaus this frame does
        // not have: the old 1/0 would sit on an analog or floating trace.
        if (r.state != m_logicShown[c])
            continue;

        using Place = WaveView::LogicMark::Place;
        const double centre = ch.xorig + 0.5 * (ch.v.size() - 1) * ch.xinc;
        const auto add = [&](double t, double volts, const QString &text, Place place,
                             bool plateau = false) {
            WaveView::LogicMark mark;
            mark.t = t;
            mark.volts = volts;
            mark.channel = c;
            mark.text = text;
            mark.place = place;
            mark.plateau = plateau;
            badges.marks.append(mark);
        };

        // A square line gets one label per plateau: 1 at the top of every
        // high pulse and 0 at the bottom of every low one. A non-TTL square
        // keeps the same positions but marks both levels with ?.
        if ((m_logicShown[c] == logiclevel::State::Square
             || m_logicShown[c] == logiclevel::State::NotTtl)
            && !r.runs.isEmpty()) {
            for (const logiclevel::Run &run : r.runs) {
                add(ch.xorig + run.mid, run.volts,
                    logiclevel::runBadge(m_logicShown[c], run.high),
                    run.high ? Place::Above : Place::Below, true);
            }
            continue;
        }

        switch (m_logicShown[c]) {
        case logiclevel::State::Square:
            add(centre, r.high, QStringLiteral("1"), Place::Above);
            add(centre, r.low, QStringLiteral("0"), Place::Below);
            break;
        case logiclevel::State::High:
            add(centre, r.high, QStringLiteral("1"), Place::Above);
            break;
        case logiclevel::State::Low:
            add(centre, r.low, QStringLiteral("0"), Place::Below);
            break;
        case logiclevel::State::NotTtl:
        case logiclevel::State::Floating:
            // A floating line gets its ? at the height it actually sits at,
            // not pinned to the top of the plot.
            add(centre, r.mean, QStringLiteral("?"), Place::At);
            break;
        case logiclevel::State::Unknown:
            break;
        }
    }

    if (!badges.marks.isEmpty())
        m_view->setLogicBadges(badges);
    else
        m_view->clearLogicBadges();
}

void MainWindow::clearLogicLevels()
{
    for (int c = 0; c < 2; ++c) {
        m_logicShown[c] = logiclevel::State::Unknown;
        m_logicCandidate[c] = logiclevel::State::Unknown;
        m_logicFrames[c] = 0;
    }
    if (m_view)
        m_view->clearLogicBadges();
}

void MainWindow::updateRipple(const WaveFrame &frame)
{
    if (m_rippleClock.isValid() && m_rippleClock.elapsed() < 180)
        return;
    m_rippleClock.restart();

    WaveView::RippleOverlay overlay;
    overlay.active = true;
    bool any = false;
    for (int c = 0; c < 2; ++c) {
        const ChannelFrame &ch = frame.ch[c];
        ripple::Result result;
        if (!ch.valid || ch.v.size() < 32 || !(ch.xinc > 0.0)) {
            result.status = ripple::Status::Unknown;
        } else {
            ripple::Limits limits;
            limits.known = ch.vdiv > 0.0;
            limits.minVolts = -4.0 * ch.vdiv - ch.offs;
            limits.maxVolts = 4.0 * ch.vdiv - ch.offs;
            limits.lsb = ch.yinc;
            result = ripple::analyze(ch.v, ch.vHi, ch.xinc, limits);
        }

        // The first verdict is immediate; a later status needs two matching
        // frames so a noisy edge cannot flicker the overlay.
        const ripple::Status status = settle(m_rippleShown[c].status, result.status,
                                             m_rippleCandidate[c], m_rippleFrames[c],
                                             ripple::Status::Unknown);
        if (status == result.status)
            m_rippleShown[c] = result; // the markers stay current while it holds

        const ripple::Result &shown = m_rippleShown[c];
        overlay.ch[c].shown = shown.status != ripple::Status::Unknown;
        overlay.ch[c].valid = shown.valid();
        overlay.ch[c].top = shown.top;
        overlay.ch[c].bottom = shown.bottom;
        any = any || overlay.ch[c].shown;
    }

    const bool two = overlay.ch[0].shown && overlay.ch[1].shown;
    const auto hertzText = [](double hz) {
        if (!(hz > 0.0) || !std::isfinite(hz))
            return QStringLiteral("--");
        if (hz >= 1.0e6)
            return QStringLiteral("%1 MHz").arg(hz / 1.0e6, 0, 'f', hz >= 1.0e7 ? 0 : 1);
        if (hz >= 1.0e3)
            return QStringLiteral("%1 kHz").arg(hz / 1.0e3, 0, 'f', hz >= 1.0e4 ? 0 : 1);
        return QStringLiteral("%1 Hz").arg(hz, 0, 'f', hz >= 100.0 ? 0 : 1);
    };
    for (int c = 0; c < 2; ++c) {
        if (!overlay.ch[c].shown)
            continue;
        const QString prefix = two ? (c == 0 ? QStringLiteral("CH1 ") : QStringLiteral("CH2 "))
                                   : QString();
        if (overlay.ch[c].valid) {
            overlay.ch[c].text = prefix + tr("Rimpel %1 · %2")
                .arg(fmt::volts(m_rippleShown[c].vpp) + QStringLiteral("pp"),
                     hertzText(m_rippleShown[c].frequency));
        } else {
            overlay.ch[c].text = prefix + QStringLiteral("?");
        }
    }

    if (any)
        m_view->setRippleOverlay(overlay);
    else
        m_view->clearRippleOverlay();
}

void MainWindow::clearRipple()
{
    for (int c = 0; c < 2; ++c) {
        m_rippleShown[c] = ripple::Result{};
        m_rippleCandidate[c] = ripple::Status::Unknown;
        m_rippleFrames[c] = 0;
    }
    m_rippleClock.invalidate();
    if (m_view)
        m_view->clearRippleOverlay();
}

void MainWindow::onClosed()
{
    const QString closedPort = m_port; // m_port is cleared below
    m_probeTimer->stop();
    if (m_connectionOpening) {
        m_connectionOpening = false;
        if (m_connectionSession && !m_connectionSession->done()) {
            m_connectionSession->onOpenFailed(tr("De poort kon niet worden geopend."));
            updateConnectionCheck();
        }
    } else if (m_connectionSession && !m_connectionSession->done()) {
        m_connectionSession->onLinkLost(tr("Verbinding verbroken."));
        updateConnectionCheck();
    }
    m_online = false;
    m_screenSource->clear();
    m_meas->setLogSource({});
    m_video->held({});
    m_virtual = false;
    m_virtualPending = false;
    clearLogicLevels();
    clearRipple();
    m_view->setSimulated(false);
    if (m_virtualLed)
        m_virtualLed->setLit(false);
    if (m_simulatorKey)
        m_simulatorKey->setChecked(false);
    if (m_virtualDialog)
        m_virtualDialog->setLinkState(false, false);
    m_firmwareModel.clear();
    m_gen->setMeterModel(QString());
    m_firmwareVersion.clear();
    if (m_firmwareUpdateChip)
        m_firmwareUpdateChip->hide();
    m_firmwareDialog->onDisconnect();
    m_meterMenus = false;
    m_meterPaths = false;
    m_decoder->setExtendedProtocols(false);
    m_port.clear();
    m_modeTimer->stop();
    m_connect->setAccessibleName(tr("Verbinden"));
    m_connect->setEnabled(true);
    m_connect->setIcon(connectionIcon(false));
    m_connect->setToolTip(tr("Verbinden") + QLatin1Char('\n') + tr("Verbind met de geselecteerde poort"));
    m_ports->setEnabled(true);
    setChipState(QStringLiteral("stop"), tr("OFFLINE"));
    setLinkChip(QStringLiteral("#64748b"), tr("niet verbonden"));
    m_remoteAct->setChecked(false);
    for (QPushButton *b : {m_run, m_arm, m_center, m_force, m_autoscale})
        b->setEnabled(false);
    m_saveViewAct->setEnabled(false);
    m_saveRecordAct->setEnabled(false);
    m_shotAct->setEnabled(false);
    m_remoteAct->setEnabled(false);
    m_meterMode.clear();
    updateMeterSettingsTabs();
    m_dmm->setActive(false);
    m_gen->setActive(false);
    m_capTimer->stop();
    m_modePoll->stop();
    m_modeSwitching = false;
    if (m_parTried && !m_parKnown)
        m_parOurs = true; // an unanswered ON (it can re-enumerate the meter): ours on the next link
    m_parallel = m_parTried = m_parKnown = m_leaving = false;
    if (m_userClose)
        m_modeWant.clear();
    m_dmm->setPrefixed(false);
    m_scopeNotice->setVisible(!m_modeWant.isEmpty());
    updateInstrumentButtons();
    showInstrumentPanel();
    m_analysis->reset();
    m_pcDecoder->reset();
    m_decoder->setActive(false);
    if (m_xy)
        m_xy->clear();
    m_spectrumAct->setEnabled(false);
    m_bodeAct->setEnabled(false);
    m_eyeAct->setEnabled(false);
    updateLowerPanels();
    m_capsShown.clear();
    m_openPort.clear();
    if (!closedPort.isEmpty() && !m_linkAnswered)
        m_deadPorts.insert(closedPort); // opened, but no meter answered on it
    if (!m_userClose && (m_autoReAct->isChecked() || !m_modeWant.isEmpty() || m_firmwareDialog->restarting() || m_firmwareDialog->waitingForFirmwareVersion()))
        m_reTimer->start();
    if (!m_portWant.isEmpty()) { // another port was picked while connected
        const QString next = m_portWant;
        m_portWant.clear();
        m_reTimer->stop();
        m_userClose = false;
        m_lastPort = next;
        const int index = m_ports->findData(next);
        if (index >= 0)
            m_ports->setCurrentIndex(index);
        m_openPort = next;
        emit wantOpen(next);
    }
    if (m_quitting)
        QTimer::singleShot(0, this, &QWidget::close);
    m_controls->setOnline(false);
    m_horiz->setOnline(false);
    m_meas->setOnline(false);
    m_view->setTrigger(1, 0.0, false);
    theme::setRichText(m_statLed, QStringLiteral("<span style=\"color:#64748b\">&#9679;</span>"));
    m_statTrig->setText(tr("offline"));
    m_statAcq->clear();
    m_statCore->clear();
}

void MainWindow::setStatusTele(double srat, int mdep, double coreHz, int known)
{
    QStringList acq;
    if ((known & (1 << DeviceState::YSrat)) && srat > 0.0) {
        const double a = srat;
        acq << (a >= 1e6   ? QStringLiteral("%1 MS/s").arg(a / 1e6, 0, 'f', 1)
                : a >= 1e3 ? QStringLiteral("%1 kS/s").arg(a / 1e3, 0, 'f', 1)
                           : QStringLiteral("%1 S/s").arg(a, 0, 'f', 0));
    }
    if ((known & (1 << DeviceState::YMdep)) && mdep > 0)
        acq << (mdep >= 1024 && mdep % 1024 == 0 ? QStringLiteral("%1K").arg(mdep / 1024)
                                                 : QString::number(mdep))
                   + tr(" punten");
    if ((known & (1 << DeviceState::YSrat)) && srat > 0.0)
        acq << fmt::seconds(1.0 / srat) + tr("/punt");
    m_statAcq->setText(acq.join(QStringLiteral(", ")));
    if (known & (1 << DeviceState::YPerf)) {
        const bool ok = std::abs(coreHz - 200e6) <= 0.5;
        theme::setRichText(m_statCore, tr("klok <b style=\"color:%1\">%2 MHz</b>")
                                .arg(ok ? QStringLiteral("#e2e8f0") : QStringLiteral("#f87171"))
                                .arg(coreHz / 1e6, 0, 'f', 0));
    } else {
        m_statCore->clear();
    }
}

void MainWindow::onAcqStatus(const QString &stat)
{
    if (!m_online || m_meterMode != QLatin1String("SCOP") || !m_modeWant.isEmpty())
        return;
    // TRIG:STAT? -> chip states. AUTO = Auto sweep running untriggered.
    m_acqRunning = !stat.startsWith(QLatin1String("STOP"));
    if (stat.startsWith(QLatin1String("TD")))
        setChipState(QStringLiteral("ok"), tr("GETRIGGERD"));
    else if (stat.startsWith(QLatin1String("WAIT")))
        setChipState(QStringLiteral("wait"), tr("WACHT"));
    else if (stat.startsWith(QLatin1String("AUTO")))
        setChipState(QStringLiteral("wait"), tr("AUTO"));
    else if (stat.startsWith(QLatin1String("RUN")))
        setChipState(QStringLiteral("ok"), tr("BEZIG"));
    else if (stat.startsWith(QLatin1String("ROLL")))
        setChipState(QStringLiteral("ok"), tr("ROLLEND")); // Pump-made state
    else
        setChipState(QStringLiteral("stop"), tr("STOP"));
    // Status bar: LED green when triggered, amber waiting/auto, gray else.
    const QString led = stat.startsWith(QLatin1String("TD"))      ? QStringLiteral("#4ade80")
                        : stat.startsWith(QLatin1String("WAIT"))
                                || stat.startsWith(QLatin1String("AUTO"))
                            ? QStringLiteral("#fbbf24")
                            : QStringLiteral("#64748b");
    theme::setRichText(m_statLed, QStringLiteral("<span style=\"color:%1\">&#9679;</span>").arg(led));
    m_statTrig->setText(QStringLiteral("<b>%1</b>").arg(m_chip->text()));
    const QString cls = m_acqRunning ? QStringLiteral("primary") : QString();
    const QString text = m_acqRunning ? tr("Loopt") : tr("Gestopt");
    m_run->setChecked(m_acqRunning);
    m_screenRun->setText(text);
    if (m_run->property("cls").toString() != cls) {
        const QString action = m_acqRunning ? tr("Stop opname") : tr("Start opname");
        m_run->setAccessibleName(action);
        m_run->setToolTip(action + QLatin1Char('\n') + tr("Start of stop de golfvormopname (spatiebalk)"));
        const QIcon icon = acquisitionIcon(m_acqRunning);
        m_run->setIcon(icon);
        m_run->setProperty("cls", cls);
        repolish(m_run);
    }
}

void MainWindow::onFailed(const QString &what)
{
    if (m_connectionSession && !m_connectionSession->done()) {
        if (m_connectionOpening)
            m_connectionSession->onOpenFailed(what);
        else
            m_connectionSession->onLinkLost(what);
        updateConnectionCheck();
    }
    m_connectionOpening = false;
    clearLogicLevels();
    clearRipple();
    setChipState(QStringLiteral("wait"), tr("FOUT"));
    setLinkChip(QStringLiteral("#f87171"), tr("verbindingsfout"));
    const QString w = what.toLower();
    const bool busy = w.contains(QLatin1String("denied")) || w.contains(QLatin1String("busy"))
                      || w.contains(QLatin1String("in use"));
    statusBar()->showMessage(busy ? tr("Poort in gebruik door een ander programma") : what, 8000);
    if (!m_online && !m_openPort.isEmpty()) {
        m_deadPorts.insert(m_openPort); // the port could not be opened at all
        m_openPort.clear();
    }
    if (!m_userClose && (m_autoReAct->isChecked() || m_firmwareDialog->restarting() || m_firmwareDialog->waitingForFirmwareVersion()))
        m_reTimer->start();
}

void MainWindow::onPumpReply(int tag, const QString &text, const QByteArray &raw)
{
    if (tag == 1) {
        saveScreenshot(raw);
    } else if (tag == 2) {
        const QSignalBlocker block(m_remoteAct);
        m_remoteAct->setChecked(text.startsWith(QLatin1Char('1')));
    } else if (tag == 3) {
        const QString t = text.trimmed().toUpper();
        if (t.startsWith(QLatin1String("DMM")))
            setMeterMode(QStringLiteral("DMM"));
        else if (t.startsWith(QLatin1String("GEN")))
            setMeterMode(QStringLiteral("GEN"));
        else
            setMeterMode(QStringLiteral("SCOP"));
    } else if (tag == 5) {
        // The 2 s poll: only a clear answer moves the page (a NAN or a stray line does not).
        const QString t = text.trimmed().toUpper();
        if (t == QLatin1String("SCOP") || t == QLatin1String("DMM") || t == QLatin1String("GEN"))
            setMeterMode(t);
    } else if (tag == 6) {
        if (m_leaving)
            return; // a late reply must not send SYST:PAR ON again
        const QString t = text.trimmed();
        if (t == QLatin1String("1")) { // on (by us, or left on): follow it whatever the option says
            m_parKnown = true;
            if (!m_parallel)
                onTraffic(tr(". Parallelmodus actief. Moduswissels behouden de verbinding."));
            m_parallel = true;
            m_parOurs = m_parOurs || m_parTried; // ours, on this link or a lost one (else found on)
            m_dmm->setPrefixed(true); // unprefixed DMM commands follow the session's profile only
        } else if (t == QLatin1String("0")) {
            if (m_parallel) { // turned off elsewhere: a later ON is not ours
                m_parallel = m_parOurs = false;
                m_parKnown = true;
                m_dmm->setPrefixed(false);
                onTraffic(tr(". Parallelmodus uit"));
                return;
            }
            if (m_parTried && ++m_parZeros < 3)
                return; // a reply to an ask sent before our ON; the poll asks again
            if (m_parTried || !m_parAct->isChecked()) {
                m_parKnown = true; // off, or our ON was refused
                m_parOurs = false;
                return;
            }
            // From the DMM profile the meter may re-enumerate: only with auto-reconnect to follow.
            // Mode not known yet: the 2 s poll asks again.
            if (m_meterMode.isEmpty())
                return;
            if (m_meterMode != QLatin1String("SCOP") && !m_autoReAct->isChecked()) {
                m_parKnown = true;
                m_parOurs = false;
                return;
            }
            m_parTried = true;
            m_parAsks = 1; // the poll retries the re-ask too
            m_parZeros = 0;
            emit wantSet(QStringLiteral("SYST:PAR ON"));
            emit wantRequest(6, QStringLiteral("SYST:PAR?"), false);
        } else if (!m_parKnown) {
            m_parKnown = true; // NAN: not served (the client drains its -113 itself)
        }
    } else if (tag == 4) {
        DeviceCaps caps;
        caps.parseCap(text);
        if (caps.cap) { // else the retry asks again; a stray line must not undo the pump's caps
            m_capTimer->stop();
            onCaps(caps);
        }
    } else if (tag == FirmwareDialog::ReplyTag) {
        m_firmwareDialog->onReply(text);
    } else if (tag >= 8 && tag <= 19) {
        m_meterFiles->onReply(tag, text, raw);
    } else if (tag >= 90 && tag <= 99) {
        m_meterDeviceControls->onReply(tag, text);
    } else if (tag >= 80 && tag <= 89) {
        m_meterDmmControls->onReply(tag, text);
    } else if (tag >= ScopeSettingsPanel::FirstTag && tag <= ScopeSettingsPanel::LastTag) {
        m_meterControls->onReply(tag, text);
    } else if (tag >= DmmPanel::kTagFirst && tag <= DmmPanel::kTagLast) {
        m_dmm->onReply(tag, text);
    } else if (tag >= GenPanel::kTagFirst && tag <= GenPanel::kTagLast) {
        m_gen->onReply(tag, text, raw);
    } else if ((tag >= AnalysisPanel::kTagFirst && tag <= AnalysisPanel::kTagLast)
               || (tag >= 30 && tag <= 39) || (tag >= 240 && tag <= 255)) {
        m_analysis->onReply(tag, text, raw);
    } else if (tag >= DecoderPanel::kTagFirst && tag <= DecoderPanel::kTagLast) {
        m_decoder->onReply(tag, text, raw);
    } else if (tag >= 60 && tag < 60 + m_infoVals.size()) {
        // Space out the comma-separated device response for the field and its tooltip.
        QString t = text;
        t.replace(QLatin1Char(','), QLatin1String(", "));
        auto *field = m_infoVals.at(tag - 60);
        field->setText(t.isEmpty() ? QStringLiteral("—") : t);
        field->setCursorPosition(0);
        field->setToolTip(t);

    }
}

void MainWindow::onCaps(const DeviceCaps &caps)
{
    m_firmwareModel = caps.model;
    m_gen->setMeterModel(caps.model);
    m_firmwareVersion = caps.fw;
    m_meterMenus = caps.data.contains(QStringLiteral("CONT"));
    m_meterPaths = caps.data.contains(QStringLiteral("MENU")) || m_meterMenus;
    if (QVersionNumber::fromString(caps.fw) >= QVersionNumber(0, 23, 0) || m_meterMenus)
        m_decoder->setExtendedProtocols(true);
    m_analysis->setAvailable(caps.spec, caps.bode, m_meterMenus, caps.data.contains(QStringLiteral("BODECTL")));
    showInstrumentPanel();
    if (caps.cap && caps.model + caps.fw != m_capsShown) {
        m_capsShown = caps.model + caps.fw;
        statusBar()->showMessage(tr("%1, OpenOSC %2").arg(caps.model, caps.fw), 6000);
    }
    const bool firmwareChecks = QSettings().value(QStringLiteral("firmwareUpdate/check"), true).toBool();
    const bool skipped = QSettings().value(QStringLiteral("firmwareUpdate/skip")).toString()
        == m_firmwareUpdateModel + QLatin1Char(' ') + m_firmwareUpdateVersion;
    if (m_firmwareUpdateChip && (!firmwareChecks || skipped || m_firmwareUpdateModel != caps.model
            || !firmwareRelease::isNewerVersion(m_firmwareUpdateVersion, caps.fw)))
        m_firmwareUpdateChip->hide();
    if (firmwareChecks && !skipped && m_firmwareUpdateModel == caps.model
        && firmwareRelease::isNewerVersion(m_firmwareUpdateVersion, caps.fw))
        showFirmwareUpdateChip(m_firmwareUpdateModel, m_firmwareUpdateVersion);
    QTimer::singleShot(0, this, &MainWindow::checkFirmwareUpdates);
    updateLowerPanels();
}

void MainWindow::updateLowerPanels()
{
    const bool scope = m_meterMode == QLatin1String("SCOP") && m_modeWant.isEmpty();
    const bool spectrum = m_spectrumAct->isEnabled() && m_spectrumAct->isChecked();
    const bool bode = m_bodeAct->isEnabled() && m_bodeAct->isChecked();
    const bool eye = m_eyeAct->isEnabled() && m_eyeAct->isChecked();
    const bool analysis = !m_clean && scope && !m_meterSettingsOpen && !m_meterThemeOpen && m_online
                          && m_scopeStack->currentWidget() != m_toolset && (spectrum || bode || eye);
    const bool decoder = !analysis && !m_clean && (scope || !m_online) && m_decoderAct->isChecked()
                         && m_scopeStack->currentWidget() == m_view->parentWidget();
    if (analysis)
        m_analysis->setPage(bode ? AnalysisPanel::Bode
                                 : eye ? AnalysisPanel::Eye : AnalysisPanel::Spectrum);
    m_decoderTabs->setVisible(decoder);
    m_analysis->setVisible(analysis);

    QString heightKey;
    if (analysis)
        heightKey = bode ? QStringLiteral("window/lowerPanel/bode")
                  : eye ? QStringLiteral("window/lowerPanel/eye")
                        : QStringLiteral("window/lowerPanel/spectrum");
    else if (decoder)
        heightKey = QStringLiteral("window/lowerPanel/decoder");
    m_scopeSplitter->setPanel(heightKey);
    m_analysis->setActive(analysis);
}

void MainWindow::updateMeterSettingsTabs()
{
    if (!m_meterTabs)
        return;
    // The scope and multimeter pages only work in their own mode, so the mode
    // the meter is in decides which of the two is offered at all.
    constexpr int scopeTab = 0;
    constexpr int dmmTab = 2;
    const bool scope = m_meterMode == QLatin1String("SCOP");
    const bool dmm = m_meterMode == QLatin1String("DMM");
    m_meterTabs->setTabVisible(scopeTab, !dmm);
    m_meterTabs->setTabVisible(dmmTab, !scope);
    if (scope)
        m_meterTabs->setCurrentIndex(scopeTab);
    else if (dmm)
        m_meterTabs->setCurrentIndex(dmmTab);
}

void MainWindow::setMeterMode(const QString &mode, bool refresh)
{
    if (!m_online || m_modeSwitching || (!m_modeWant.isEmpty() && mode != m_modeWant))
        return;
    m_modeTimer->stop();
    if (!refresh && mode == m_meterMode && m_modeWant.isEmpty())
        return;
    if (mode == QLatin1String("GEN") && m_modeWant.isEmpty()
        && m_meterMode == QLatin1String("SCOP") && m_view->hasFrame())
        m_gen->setScopeCapture(m_view->frame());
    m_modeWant.clear();
    const bool scope = mode == QLatin1String("SCOP");
    const bool modeChanged = mode != m_meterMode;
    m_meterMode = mode;
    if (modeChanged)
        updateMeterSettingsTabs();
    m_spectrumAct->setEnabled(scope);
    m_bodeAct->setEnabled(scope);
    m_eyeAct->setEnabled(scope);
    for (QPushButton *b : {m_run, m_arm, m_center, m_force, m_autoscale})
        b->setEnabled(scope);
    m_saveViewAct->setEnabled(scope);
    m_saveRecordAct->setEnabled(scope);
    m_copyWaveAct->setEnabled(scope);
    m_reportAct->setEnabled(scope);
    m_controls->setOnline(scope);
    m_horiz->setOnline(scope);
    m_meas->setOnline(scope);
    if (!scope)
        m_pcDecoder->reset();
    m_decoder->setActive(scope);
    m_dmm->setActive(mode == QLatin1String("DMM"));
    m_gen->setActive(mode == QLatin1String("GEN"));
    updateInstrumentButtons();
    showInstrumentPanel();
    updateLowerPanels();
    m_scopeNotice->hide();
    if (scope) {
        emit wantPumpStart();
    } else {
        emit wantPumpStop(); // the link may have stayed up: no scope traffic in DMM/GEN
        const QString instrument = mode == QLatin1String("DMM") ? tr("Multimeter") : tr("Generator");
        setChipState(QStringLiteral("ok"), instrument.toUpper());
        m_statTrig->setText(QStringLiteral("<b>%1</b>").arg(m_chip->text()));
    }
}

void MainWindow::copyWaveform()
{
    if (!m_view)
        return;
    const QPixmap shot = m_view->grab();
    if (shot.isNull())
        return;
    QGuiApplication::clipboard()->setImage(shot.toImage());
    statusBar()->showMessage(tr("Golfvorm naar het klembord gekopieerd (PNG)"), 5000);
}

void MainWindow::saveBenchReport()
{
    if (!m_view)
        return;
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString name = QStringLiteral("dgscope-%1.pdf")
                             .arg(QDateTime::currentDateTime().toString(
                                 QStringLiteral("yyyyMMdd-HHmm")));
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Rapport opslaan"), QDir(folder).filePath(name), tr("PDF (*.pdf)"));
    if (path.isEmpty())
        return;

    BenchReport report;
    report.plot = m_view->grab().toImage();
    report.model = (m_virtual ? tr("SIMULATIE") + " " : QString()) + m_firmwareModel;
    report.firmware = m_firmwareVersion;
    report.appVersion = QLatin1String(DGSCOPE_VERSION);
    report.mode = m_meterMode;
    report.port = m_port;
    report.madeAt = QLocale().toString(QDateTime::currentDateTime(), QLocale::ShortFormat);
    report.settings = m_view->reportSettings();
    report.measurements = m_view->reportMeasurements();

    QString error;
    if (!writeBenchReport(path, report, &error)) {
        QMessageBox::warning(this, tr("Rapport opslaan"),
                             tr("Het rapport kon niet worden geschreven: %1").arg(error));
        return;
    }
    statusBar()->showMessage(tr("Rapport opgeslagen: %1").arg(path), 8000);
}

void MainWindow::saveCsv(bool whole)
{
    if (whole ? !m_view->hasRecord() : !m_view->hasFrame()) {
        statusBar()->showMessage(whole ? tr("De volledige opnamebuffer is nog niet opgehaald") : tr("Nog geen opname"),
                                 6000);
        return;
    }
    const WaveFrame f = whole ? m_view->record() : m_view->frame(); // copy: frames keep coming
    // One time column when the channels share their sampling (always the
    // case for one SNAP lease), one per channel otherwise.
    QList<int> chans;
    for (int c = 0; c < 2; ++c)
        if (f.ch[c].valid && !f.ch[c].v.isEmpty())
            chans << c;
    if (chans.isEmpty()) {
        statusBar()->showMessage(tr("De opname bevat geen kanaalgegevens"), 6000);
        return;
    }
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString def = QDir(dir).filePath(
        QStringLiteral("zoyi_%1_%2.csv")
            .arg(whole ? QStringLiteral("record") : QStringLiteral("frame"),
                 QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"))));
    const QString path = QFileDialog::getSaveFileName(
        this, whole ? tr("Volledige opnamebuffer opslaan") : tr("Getoonde opname opslaan"), def, tr("CSV (*.csv)"));
    if (path.isEmpty())
        return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        statusBar()->showMessage(tr("Kan %1 niet schrijven").arg(path), 8000);
        return;
    }
    QTextStream out(&file);
    const ChannelFrame &a = f.ch[chans.first()];
    bool shared = true;
    for (int c : chans) {
        const ChannelFrame &b = f.ch[c];
        if (b.v.size() != a.v.size() || std::abs(b.xinc - a.xinc) > 1e-15
            || std::abs(b.xorig - a.xorig) > 1e-12)
            shared = false;
    }
    out << (m_virtual ? "# SIMULATION " : "# ZOYI ") << (whole ? "whole record" : "shown frame") << ", "
        << QDateTime::currentDateTime().toString(Qt::ISODate) << ", timebase "
        << QString::number(f.scal, 'g', 6) << " s/div, seq " << f.seq << '\n';
    QStringList head;
    if (shared)
        head << QStringLiteral("time_s");
    for (int c : chans) {
        if (!shared)
            head << QStringLiteral("time%1_s").arg(c + 1);
        if (f.ch[c].isPeak())
            head << QStringLiteral("ch%1_min_V").arg(c + 1)
                 << QStringLiteral("ch%1_max_V").arg(c + 1);
        else
            head << QStringLiteral("ch%1_V").arg(c + 1);
    }
    out << head.join(QLatin1Char(',')) << '\n';
    int rows = 0;
    for (int c : chans)
        rows = qMax(rows, int(f.ch[c].v.size()));
    for (int i = 0; i < rows; ++i) {
        QStringList cells;
        if (shared)
            cells << QString::number(a.xorig + i * a.xinc, 'g', 12);
        for (int c : chans) {
            const ChannelFrame &ch = f.ch[c];
            const bool have = i < ch.v.size();
            if (!shared)
                cells << (have ? QString::number(ch.xorig + i * ch.xinc, 'g', 12) : QString());
            cells << (have ? QString::number(ch.v.at(i), 'g', 7) : QString());
            if (ch.isPeak())
                cells << (have ? QString::number(ch.vHi.at(i), 'g', 7) : QString());
        }
        out << cells.join(QLatin1Char(',')) << '\n';
    }
    out.flush(); // also the file's own buffer: a full disk shows here
    if (out.status() != QTextStream::Ok) {
        statusBar()->showMessage(tr("Kan %1 niet schrijven").arg(path), 8000);
        return;
    }
    statusBar()->showMessage(tr("%1 rijen opgeslagen in %2").arg(rows).arg(path), 8000);
}

void MainWindow::showPopover(InstrumentDialog *popover, QWidget *anchor)
{
    if (!popover)
        return;
    const bool wasVisible = popover->isVisible();
    for (auto *other : {m_savePopover, m_systemPopover, m_viewPopover, m_mathPopover, m_infoPopover})
        if (other && other != popover)
            other->hide();
    if (wasVisible) {
        popover->hide();
        return;
    }
    popover->showAt(anchor);
}

void MainWindow::showDeviceInfo()
{
    showPopover(m_infoPopover, m_connectionButton);
    refreshDeviceInfo();
}

void MainWindow::refreshDeviceInfo()
{
    static const char *const cmds[] = {"*IDN?", "SYST:PERF?", "SYST:MEM?", "SYST:BOOT?",
                                       "SYST:STAL?", "SYST:CLOC:MODE?", "SYST:VERS?"};
    for (QLineEdit *value : m_infoVals) {
        value->setText(m_online ? tr("Uitlezen…") : QStringLiteral("—"));
        value->setToolTip(m_online ? QString() : tr("Verbind de meter om deze gegevens uit te lezen."));
    }
    if (m_online)
        for (int i = 0; i < int(std::size(cmds)); ++i)
            emit wantRequest(60 + i, QString::fromLatin1(cmds[i]), false);
}

void MainWindow::showFeedback()
{
    DiagnosticReportInput input;
    input.generatedAt = QDateTime::currentDateTime().toString(Qt::ISODate);
    input.appVersion = QStringLiteral("%1 %2 (build %3) · %4")
                           .arg(QLatin1String(DGSCOPE_APP_NAME), QLatin1String(DGSCOPE_VERSION))
                           .arg(DGSCOPE_BUILD)
                           .arg(QLatin1String(ZOYI_GUI_VERSION));

    QStringList osParts;
    const QString product = QSysInfo::prettyProductName();
    const QString kernel = QSysInfo::kernelVersion();
    const QString architecture = QSysInfo::currentCpuArchitecture();
    if (!product.isEmpty())
        osParts << product;
    if (!kernel.isEmpty())
        osParts << kernel;
    if (!architecture.isEmpty())
        osParts << architecture;
    input.os = osParts.join(QStringLiteral(" · "));

    input.qt = QString::fromLatin1(qVersion());
    input.connected = m_online;
    input.port = m_online ? m_port : QString();
    input.meterModel = m_firmwareModel;
    if (!m_firmwareVersion.isEmpty()) {
        input.firmware = m_firmwareVersion.startsWith(QLatin1String("OpenOSC"), Qt::CaseInsensitive)
            ? m_firmwareVersion
            : QStringLiteral("OpenOSC %1").arg(m_firmwareVersion);
    }

    const auto infoValue = [this](int index) {
        if (index >= m_infoVals.size())
            return QString();
        const QString value = m_infoVals.at(index)->text();
        return value == QStringLiteral("—") || value == tr("Uitlezen…") ? QString() : value;
    };
    if (m_online) {
        input.clock = infoValue(5);
        input.scpiVersion = infoValue(6);
    }

    const bool english = language::savedEnglish();
    FeedbackDialog dialog(diagnosticReport(input, english), this);
    dialog.exec();
}

void MainWindow::showConnectionCheck()
{
    if (m_connectionDialog) {
        m_connectionDialog->raise();
        m_connectionDialog->activateWindow();
        return;
    }
    m_connectionDialog = new ConnectionCheckDialog(this);
    m_connectionDialog->setAttribute(Qt::WA_DeleteOnClose);
    m_connectionDialog->setWindowModality(Qt::WindowModal);
    connect(m_connectionDialog, &QDialog::finished, this, &MainWindow::stopConnectionCheck);
    connect(m_connectionDialog->retryButton(), &QPushButton::clicked,
            this, &MainWindow::startConnectionCheck);
    m_connectionDialog->show();
    startConnectionCheck();
}

void MainWindow::startConnectionCheck()
{
    if (!m_connectionDialog)
        return;
    if (m_connectionFrameTimer)
        m_connectionFrameTimer->stop();
    if (m_connectionQueryTimer)
        m_connectionQueryTimer->stop();
    m_connectionOpening = false;
    m_connectionSession.reset();

    QString port;
    bool portPresent = false;
    if (m_online && !m_port.isEmpty()) {
        port = m_port;
        portPresent = true;
    } else if (m_ports) {
        port = m_ports->currentData().toString();
        for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
            if (info.portName().compare(port, Qt::CaseInsensitive) == 0) {
                portPresent = true;
                break;
            }
        }
    }

    m_connectionSession = std::make_unique<linkdiagnostics::Session>(port, true);
    const linkdiagnostics::Session::Start step =
        m_connectionSession->start(portPresent, m_online);
    m_connectionDialog->setPort(port, m_online);
    m_connectionDialog->setBusy(true);
    if (step == linkdiagnostics::Session::Start::Done) {
        updateConnectionCheck();
        return;
    }
    if (step == linkdiagnostics::Session::Start::Open) {
        m_connectionOpening = true;
        m_connectionDialog->setSummary(tr("Poort openen…"));
        emit wantOpen(port);
    } else {
        sendConnectionQueries();
    }
    updateConnectionCheck();
}

void MainWindow::sendConnectionQueries()
{
    if (!m_connectionSession)
        return;
    if (m_connectionQueryTimer)
        m_connectionQueryTimer->start();
    while (std::optional<linkdiagnostics::Session::Query> query = m_connectionSession->nextQuery())
        emit wantQuery(query->command, query->cookie);
    updateConnectionCheck();
}

void MainWindow::updateConnectionCheck()
{
    if (!m_connectionDialog || !m_connectionSession)
        return;

    const QVector<linkdiagnostics::Result> results =
        m_connectionSession->results(language::savedEnglish());
    m_connectionDialog->setResults(results);

    if (m_connectionSession->waitingForFrames()) {
        if (m_connectionQueryTimer)
            m_connectionQueryTimer->stop();
        m_connectionDialog->setBusy(true);
        m_connectionDialog->setSummary(tr("Wachten op frames…"));
        if (m_connectionFrameTimer && !m_connectionFrameTimer->isActive())
            m_connectionFrameTimer->start();
        return;
    }
    if (m_connectionFrameTimer)
        m_connectionFrameTimer->stop();
    if (!m_connectionSession->done()) {
        m_connectionDialog->setBusy(true);
        m_connectionDialog->setSummary(m_connectionOpening ? tr("Poort openen…")
                                                           : tr("Bezig met controleren…"));
        return;
    }

    if (m_connectionQueryTimer)
        m_connectionQueryTimer->stop();
    m_connectionDialog->setBusy(false);
    int failures = 0;
    int warnings = 0;
    for (const linkdiagnostics::Result &result : results) {
        failures += result.status == linkdiagnostics::Status::Fail;
        warnings += result.status == linkdiagnostics::Status::Warn;
    }
    if (failures > 0) {
        m_connectionDialog->setSummary(failures == 1
                                           ? tr("1 fout gevonden.")
                                           : tr("%1 fouten gevonden.").arg(failures));
    } else if (warnings > 0) {
        m_connectionDialog->setSummary(warnings == 1
                                           ? tr("1 aandachtspunt.")
                                           : tr("%1 aandachtspunten.").arg(warnings));
    } else {
        m_connectionDialog->setSummary(tr("Alle controles zijn geslaagd."));
    }
}

void MainWindow::stopConnectionCheck()
{
    if (m_connectionFrameTimer)
        m_connectionFrameTimer->stop();
    if (m_connectionQueryTimer)
        m_connectionQueryTimer->stop();
    m_connectionOpening = false;
    m_connectionSession.reset();
}

void MainWindow::saveScreenshot(const QByteArray &bmp)
{
    QImage img = QImage::fromData(bmp, "BMP");
    if (img.isNull()) {
        statusBar()->showMessage(tr("Schermopname mislukt: de meter stuurde geen beeld"), 8000);
        return;
    }
    QGuiApplication::clipboard()->setImage(img);
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    const QString def = QDir(dir).filePath(
        QStringLiteral("zoyi_%1.png")
            .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"))));
    const QString path = QFileDialog::getSaveFileName(this, tr("Schermopname van de meter opslaan"), def,
                                                      tr("PNG-afbeelding (*.png)"));
    if (path.isEmpty()) {
        statusBar()->showMessage(tr("Schermopname naar het klembord gekopieerd"), 5000);
        return;
    }
    if (img.save(path, "PNG"))
        statusBar()->showMessage(tr("Schermopname opgeslagen als %1 en naar het klembord gekopieerd").arg(path), 8000);
    else
        statusBar()->showMessage(tr("Kan %1 niet opslaan").arg(path), 8000);
}

void MainWindow::onTraffic(const QString &line)
{
    const char *color = kConsoleColors[0]; // "->" sent
    if (line.startsWith(QLatin1String("<-")))
        color = kConsoleColors[1];
    else if (line.startsWith(QLatin1Char('!')))
        color = kConsoleColors[2];
    else if (line.startsWith(QLatin1Char('.')))
        color = kConsoleColors[3];
    m_console->appendHtml(QStringLiteral("<span style=\"color:%1\">[%2] %3</span>")
                              .arg(theme::color(color).name(),
                                   QTime::currentTime().toString(QStringLiteral("HH:mm:ss.zzz")),
                                   line.toHtmlEscaped()));
    if (m_verbose)
        std::fprintf(stderr, "%s\n", line.toLocal8Bit().constData());
}

void MainWindow::onResponse(qint64 cookie, const QString &cmd, const QString &answer)
{
    if (!linkdiagnostics::ownsCookie(cookie) && m_online && !m_virtual && !m_port.isEmpty()
        && !m_linkAnswered) {
        m_linkAnswered = true; // the meter answers here: this is the port to keep
        m_probeTimer->stop();
        m_goodPort = m_port;
        m_deadPorts.clear();
    }
    if (linkdiagnostics::ownsCookie(cookie)) {
        if (m_connectionSession) {
            m_connectionSession->onResponse(cookie, cmd, answer);
            updateConnectionCheck();
        }
        return;
    }
    if (cmd != QLatin1String("*IDN?") || !m_online || m_port.isEmpty() || answer.size() > 160)
        return;

    // A fragment of waveform data can also contain commas. Accept only a
    // short, printable identity before using it in the status bar.
    static const QRegularExpression printable(QStringLiteral("\\A[ -~]+\\z"));
    static const QRegularExpression name(QStringLiteral("\\A[A-Za-z0-9][A-Za-z0-9 ._+()/:-]*\\z"));
    const QStringList parts = answer.split(QLatin1Char(','));
    if (parts.size() != 4 || !printable.match(answer).hasMatch())
        return;
    const QString vendor = parts.at(0).trimmed();
    const QString version = parts.at(3).trimmed();
    if (vendor.size() > 32 || version.size() > 48
        || !name.match(vendor).hasMatch() || !name.match(version).hasMatch())
        return;
    setLinkChip(m_virtual ? QStringLiteral("#fbbf24") : QStringLiteral("#4ade80"),
                QStringLiteral("%1 - %2 %3")
                    .arg(m_virtual ? tr("Virtuele meter") : m_port, vendor, version));
    if (vendor.compare(QStringLiteral("OpenOSC"), Qt::CaseInsensitive) == 0)
        m_firmwareDialog->onMeterIdentity(parts.at(2).trimmed(), version);
    if (vendor.compare(QStringLiteral("OpenOSC"), Qt::CaseInsensitive) == 0
        && QVersionNumber::fromString(version) >= QVersionNumber(0, 23, 0))
        m_decoder->setExtendedProtocols(true);
}

void MainWindow::onScpiError(const QString &err)
{
    Q_UNUSED(err); // already visible in the console as "! SYST:ERR ..."
}

void MainWindow::sendManual()
{
    if (m_analysis->sweepBusy())
        return;
    const QString cmd = m_input->text().trimmed();
    if (cmd.isEmpty())
        return;
    m_input->clear();
    // A query may have arguments after its header, e.g. WAV:MEAS? REC.
    static const QRegularExpression queryHeader(QStringLiteral(R"((?:^|;)\s*[^;\s?]+\?(?=\s|;|$))"));
    if (queryHeader.match(cmd).hasMatch())
        emit wantQuery(cmd, ++m_cookie);
    else
        emit wantCommand(cmd, ++m_cookie);
}

void MainWindow::setChipState(const QString &cls, const QString &text)
{
    m_chip->setText(text);
    m_chip->setProperty("cls", cls);
    repolish(m_chip);
}

void MainWindow::setLinkChip(const QString &ledColor, const QString &text)
{
    m_link->ensurePolished();
    // Reserve room for the dot and the chip's padding.
    const QString visible = QFontMetrics(m_link->font()).elidedText(text, Qt::ElideRight,
                                                                   kLinkChipMaxWidth - 44);
    theme::setRichText(m_link, QStringLiteral("<span style=\"color:%1\">&#9679;</span>  %2")
                        .arg(ledColor, visible.toHtmlEscaped()));
    m_link->setToolTip(visible == text ? QString() : text.toHtmlEscaped());
}
// --- Server page -----------------------------------------------------------

QString MainWindow::serverPageUrl() const
{
    if (!m_server || !m_server->isListening())
        return QString();
    if (m_server->address().isLoopback())
        return QStringLiteral("http://127.0.0.1:%1/").arg(m_server->port());
    QString ip;
    for (const QNetworkInterface &iface : QNetworkInterface::allInterfaces()) {
        const auto flags = iface.flags();
        if (!flags.testFlag(QNetworkInterface::IsUp)
            || flags.testFlag(QNetworkInterface::IsLoopBack))
            continue;
        for (const QNetworkAddressEntry &entry : iface.addressEntries()) {
            if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol) {
                ip = entry.ip().toString();
                break;
            }
        }
        if (!ip.isEmpty())
            break;
    }
    return QStringLiteral("http://%1:%2/")
        .arg(ip.isEmpty() ? QStringLiteral("127.0.0.1") : ip)
        .arg(m_server->port());
}

void MainWindow::updateServerToggle()
{
    if (!m_serverToggle)
        return;
    const bool running = m_server && m_server->isListening();
    const QSignalBlocker block(m_serverToggle);
    m_serverToggle->setChecked(running);
    m_serverToggle->setToolTip(
        tr("MCP-server") + QLatin1Char('\n')
        + (running ? tr("Aan: %1").arg(serverPageUrl() + QStringLiteral("mcp"))
                   : tr("Uit. Klik om de server en de telefoonpagina aan te zetten.")));
}

void MainWindow::showServerDialog()
{
    if (!m_serverDialog) {
        m_serverDialog = new ServerDialog(this);
        connect(m_serverDialog, &ServerDialog::startRequested, this, &MainWindow::startServer);
        connect(m_serverDialog, &ServerDialog::stopRequested, this, &MainWindow::stopServer);
    }
    m_serverDialog->show();
    m_serverDialog->raise();
    updateServerDialog(); // the dialog must be visible for this to fill it
}

void MainWindow::startServer(bool lan, quint16 port)
{
    const QHostAddress address =
        lan ? QHostAddress(QHostAddress::Any) : QHostAddress(QHostAddress::LocalHost);
    if (!m_server->listen(address, port)) {
        statusBar()->showMessage(tr("De server kan niet luisteren op poort %1.").arg(port), 6000);
        updateServerDialog();
        updateServerToggle();
        return;
    }
    QSettings().setValue(QStringLiteral("server/port"), port);
    QSettings().setValue(QStringLiteral("server/lan"), lan);
    QSettings().setValue(QStringLiteral("server/enabled"), true);
    m_serverShot->start();
    m_serverUi->start();
    refreshServerScreenshot();
    updateServerDialog();
    updateServerToggle();
}

void MainWindow::stopServer()
{
    if (m_server)
        m_server->close();
    if (m_serverShot)
        m_serverShot->stop();
    if (m_serverUi)
        m_serverUi->stop();
    m_shots.clear();
    QSettings().setValue(QStringLiteral("server/enabled"), false);
    updateServerDialog();
    updateServerToggle();
}

void MainWindow::updateServerDialog()
{
    if (!m_serverDialog || !m_serverDialog->isVisible())
        return;
    const bool running = m_server && m_server->isListening();
    m_serverDialog->setRunning(running, running ? serverPageUrl() : QString());
    // The phone scans this code to learn where the server listens. Loopback
    // has no address a phone can reach, so the code waits for LAN access.
    if (!running) {
        m_serverDialog->setConnectInfo(QString(), false);
    } else {
        const QUrl url(serverPageUrl());
        const QString uri = QStringLiteral("dgscope://connect?host=%1&port=%2")
                                .arg(url.host(), QString::number(url.port()));
        m_serverDialog->setConnectInfo(uri, !m_server->address().isLoopback());
    }
    m_serverDialog->setClients(m_serverClients);
}

void MainWindow::refreshServerScreenshot()
{
    if (!m_server || !m_server->isListening() || !m_view)
        return;
    const auto encode = [](const QPixmap &pixmap) {
        QByteArray bytes;
        QBuffer buffer(&bytes);
        buffer.open(QIODevice::WriteOnly);
        pixmap.toImage().save(&buffer, "PNG");
        return bytes;
    };
    const QByteArray view = encode(m_view->grab());
    const QByteArray window = encode(grab());
    m_shots.set(view, window);
}
