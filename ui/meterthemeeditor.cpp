#include "meterthemeeditor.h"

#include "core/firmwaredrive.h"
#include "core/metertheme.h"

#include <QButtonGroup>
#include <QColorDialog>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QVBoxLayout>

#include <cmath>

namespace {

QString label(const char *text) { return QCoreApplication::translate("MeterThemeEditor", text); }

constexpr int kMaxThemeBytes = 10240;
struct ColorRole { const char *key; const char *caption; };
constexpr ColorRole kRoles[] = {
    {"background", "Achtergrond"}, {"foreground", "Tekst"}, {"accent", "Accent"}, {"grid", "Raster"},
    {"channel1", "Kanaal 1"}, {"channel2", "Kanaal 2"}, {"panel", "Paneel"}, {"muted", "Gedempte tekst"},
    {"generator", "Generator"}, {"math", "Rekenkanaal"}, {"reference", "Referentie"}, {"cursor", "Cursor"},
};
constexpr int kColorCount = int(sizeof kRoles / sizeof *kRoles);
constexpr const char *kPresets[][kColorCount] = {
    {"#0B1120", "#E2E8F0", "#38BDF8", "#243449", "#FACC15", "#38BDF8",
     "#132034", "#94A3B8", "#FB923C", "#4ADE80", "#A78BFA", "#E2E8F0"},
    {"#17120C", "#FFE5BE", "#F6A842", "#513A22", "#FFC864", "#82D6CC",
     "#2B2117", "#C2A586", "#FF986E", "#B3DC78", "#D2A4E8", "#FFE5BE"},
    {"#F6F8FD", "#17263A", "#005E9D", "#B1BECF", "#875100", "#00689D",
     "#E2E9F4", "#44596D", "#AB3F10", "#237046", "#67429A", "#25354A"},
};

bool validColor(const QString &value)
{
    static const QRegularExpression rgb(QStringLiteral("\\A#[0-9A-Fa-f]{6}\\z"));
    return rgb.match(value).hasMatch();
}

QJsonObject parseTheme(const QByteArray &bytes)
{
    if (bytes.size() > kMaxThemeBytes)
        return {};
    const auto doc = QJsonDocument::fromJson(bytes);
    const auto root = doc.object();
    if (root.value(QStringLiteral("schema")).toDouble() != 1)
        return {};
    const auto layout = root.value(QStringLiteral("layout"));
    if (!layout.isUndefined() && layout.toString() != QLatin1String("cards")
        && layout.toString() != QLatin1String("compact") && layout.toString() != QLatin1String("legacy"))
        return {};
    const auto palette = root.value(QStringLiteral("colors"));
    if (!palette.isUndefined() && !palette.isNull() && !palette.isObject())
        return {};
    const auto colors = palette.toObject();
    for (const auto &role : kRoles) {
        const auto color = colors.value(QLatin1String(role.key));
        if (!color.isUndefined() && !color.isNull() && !validColor(color.toString()))
            return {};
    }
    return root;
}

QColor paletteColor(const QJsonObject &palette, int index)
{
    const auto key = QLatin1String(kRoles[index].key);
    return QColor(palette.value(key).toString(QLatin1String(kPresets[0][index])));
}

} // namespace

class MeterThemePreview final : public QWidget {
public:
    explicit MeterThemePreview(QWidget *parent) : QWidget(parent)
    {
        setObjectName(QStringLiteral("meterThemePreview"));
        setMinimumSize(320, 278);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }

    void setMode(int mode) { m_mode = mode; update(); }
    void setTheme(const QJsonObject &theme) { m_theme = theme; update(); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        enum Role { Background, Foreground, Accent, Grid, Channel1, Channel2, Panel, Muted,
                    Generator, Math, Reference, Cursor };
        QPainter p(this);
        const QRectF space = QRectF(rect()).adjusted(12, 12, -12, -12);
        if (space.isEmpty())
            return;
        const qreal scale = qMin(space.width() / 320, space.height() / 240);
        p.translate(space.center() - QPointF(160 * scale, 120 * scale));
        p.scale(scale, scale);
        p.setRenderHint(QPainter::Antialiasing);
        const auto palette = m_theme.value(QStringLiteral("colors")).toObject();
        const auto color = [&palette](int index) { return paletteColor(palette, index); };
        p.fillRect(QRectF(0, 0, 320, 240), color(Background));
        p.setPen(color(Grid));
        p.drawRect(QRectF(0, 0, 320, 240));

        const auto text = [&](QRectF r, const QString &value, QColor ink, int pixels, bool bold = false) {
            QFont f = font();
            f.setPixelSize(pixels);
            f.setBold(bold);
            p.setFont(f);
            p.setPen(ink);
            p.drawText(r, Qt::AlignVCenter | Qt::AlignLeft, value);
        };

        const char *const screens[] = {"scope", "multimeter", "generator", "menu"};
        const char *const titles[] = {"Scope", "Multimeter", "Generator", "Menu"};
        const auto elements = m_theme.value(QLatin1String(screens[m_mode])).toArray();
        const auto elementColor = [&elements, &color](const char *id, int fallback) {
            for (const auto &entry : elements) {
                const auto o = entry.toObject();
                const auto ink = o.value(QStringLiteral("color")).toString();
                if (o.value(QStringLiteral("id")).toString() == QLatin1String(id) && validColor(ink))
                    return QColor(ink);
            }
            return color(fallback);
        };

        p.fillRect(QRectF(0, 0, 320, 30), color(Panel));
        text(QRectF(11, 0, 180, 30), label(titles[m_mode]), elementColor("status", Foreground), 13, true);
        text(QRectF(267, 0, 45, 30), QStringLiteral("USB"), color(Muted), 10);
        p.fillRect(QRectF(0, 212, 320, 28), color(Panel));

        const auto grid = [&](QRectF r) {
            p.setPen(QPen(color(Grid), 1));
            p.drawRect(r);
            for (int i = 1; i < 8; ++i) {
                const qreal x = r.left() + r.width() * i / 8;
                p.drawLine(QPointF(x, r.top()), QPointF(x, r.bottom()));
            }
            for (int i = 1; i < 4; ++i) {
                const qreal y = r.top() + r.height() * i / 4;
                p.drawLine(QPointF(r.left(), y), QPointF(r.right(), y));
            }
        };
        const auto trace = [&](QRectF r, QColor ink, qreal level, qreal height, bool pulse = false) {
            QPainterPath path;
            for (int i = 0; i <= 144; ++i) {
                const double phase = double(i) / 144;
                const double sine = std::sin(12.56637061436 * phase);
                const QPointF point(r.left() + r.width() * phase,
                                    r.top() + r.height() * (level - height * (pulse ? (sine >= 0 ? 1 : -1) : sine)));
                if (i == 0)
                    path.moveTo(point);
                else
                    path.lineTo(point);
            }
            p.setPen(QPen(ink, 1.8));
            p.drawPath(path);
        };

        if (m_mode == 0 || m_mode == 2) {
            const QRectF plot(12, 54, 296, 146);
            grid(plot);
            if (m_mode == 0) {
                trace(plot, color(Channel1), 0.39, 0.20);
                trace(plot, color(Channel2), 0.75, 0.12, true);
                p.setPen(QPen(color(Cursor), 1, Qt::DashLine));
                p.drawLine(QPointF(132, 54), QPointF(132, 200));
                text(QRectF(15, 32, 115, 20), QStringLiteral("CH1   100 mV/div"), color(Channel1), 11);
                text(QRectF(156, 32, 38, 20), QStringLiteral("MATH"), color(Math), 10);
                text(QRectF(204, 32, 32, 20), QStringLiteral("REF"), color(Reference), 10);
                text(QRectF(14, 212, 155, 28), QStringLiteral("CH2   200 mV/div"), color(Channel2), 11);
                text(QRectF(205, 212, 105, 28), QStringLiteral("500 µs/div"), elementColor("parameters", Foreground), 11);
            } else {
                trace(plot, color(Generator), 0.5, 0.36);
                text(QRectF(15, 32, 160, 20), QStringLiteral("1.000 kHz"), elementColor("parameters", Generator), 12, true);
                text(QRectF(15, 212, 175, 28), label("Sinus"), color(Accent), 11);
                text(QRectF(205, 212, 100, 28), QStringLiteral("2.5 Vpp"), color(Foreground), 11);
            }
        } else if (m_mode == 1) {
            text(QRectF(20, 42, 213, 76), QStringLiteral("6.1950"), elementColor("reading", Foreground), 53, true);
            text(QRectF(242, 51, 65, 65), QStringLiteral("V"), elementColor("unit", Accent), 28);
            const QRectF plot(18, 123, 284, 75);
            grid(plot);
            trace(plot, color(Accent), 0.56, 0.22);
            text(QRectF(16, 212, 100, 28), QStringLiteral("V DC"), color(Foreground), 12);
            text(QRectF(226, 212, 75, 28), QStringLiteral("AUTO"), color(Accent), 11, true);
        } else {
            const char *const entries[] = {"Weergave", "Bestanden op de meter", "Taal", "Apparaatinstellingen"};
            for (int row = 0; row < 4; ++row) {
                const QRectF item(12, 44 + 38 * row, 296, 32);
                p.fillRect(item, color(row == 0 ? Accent : Panel));
                const auto selectedInk = color(Accent).lightness() > 130 ? QColor(Qt::black) : QColor(Qt::white);
                text(item.adjusted(11, 0, -6, 0), label(entries[row]), row == 0 ? selectedInk : color(Foreground), 12);
            }
            text(QRectF(14, 212, 110, 28), label("Terug"), color(Muted), 11);
        }
    }

private:
    QJsonObject m_theme;
    int m_mode = 0;
};

MeterThemeEditor::MeterThemeEditor(QWidget *parent) : QWidget(parent)
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(8);
    auto *actions = new QHBoxLayout;
    const auto action = [this, actions](const char *title, const char *name) {
        auto *button = new QPushButton(label(title), this);
        button->setObjectName(QLatin1String(name));
        actions->addWidget(button);
        return button;
    };
    connect(action("Thema openen", "meterThemeLoad"), &QPushButton::clicked, this, &MeterThemeEditor::chooseFile);
    auto *fetch = action("Huidig meterthema ophalen", "meterThemeFetch");
    fetch->setToolTip(label("Lees theme.json van de OpenOSC Recovery-schijf."));
    connect(fetch, &QPushButton::clicked, this, &MeterThemeEditor::fetchCurrent);
    auto *save = action("Thema opslaan", "meterThemeSave");
    save->setProperty("mainAction", true);
    connect(save, &QPushButton::clicked, this, &MeterThemeEditor::saveFile);
    auto *write = action("Opslaan op meter", "meterThemeWrite");
    write->setToolTip(label("Zet de meter uit, start hem met F2 ingedrukt en verbind USB. Schrijf daarna theme.json naar openosc/UI, zet display.theme op custom en lees beide bestanden terug."));
    connect(write, &QPushButton::clicked, this, &MeterThemeEditor::writeToMeter);
    actions->addStretch(1);
    const char *const presets[] = {"Donker", "Amber", "Licht"};
    for (int i = 0; i < 3; ++i)
        connect(action(presets[i], "meterThemePreset"), &QPushButton::clicked, this, [this, i] { applyPreset(i); });
    outer->addLayout(actions);

    auto *restoreRow = new QHBoxLayout;
    auto *restoreLabel = new QLabel(label("Herstellen"), this);
    restoreLabel->setProperty("sectionLabel", true);
    restoreRow->addWidget(restoreLabel);
    auto *builtin = new QPushButton(label("Ingebouwd thema"), this);
    builtin->setObjectName(QStringLiteral("meterThemeBuiltin"));
    builtin->setToolTip(label("Zet de meter terug op het ingebouwde thema. De meter moet in Recovery staan: zet hem uit, houd F2 ingedrukt en zet hem aan."));
    connect(builtin, &QPushButton::clicked, this, &MeterThemeEditor::restoreBuiltinTheme);
    restoreRow->addWidget(builtin);
    auto *previous = new QPushButton(label("Vorige toestand"), this);
    previous->setObjectName(QStringLiteral("meterThemeRestore"));
    previous->setToolTip(label("Zet settings.json en theme.json terug naar de toestand van vóór de laatste schrijfactie. De meter moet in Recovery staan."));
    connect(previous, &QPushButton::clicked, this, &MeterThemeEditor::restorePreviousTheme);
    restoreRow->addWidget(previous);
    restoreRow->addStretch(1);
    outer->addLayout(restoreRow);

    auto *body = new QHBoxLayout;
    body->setSpacing(12);
    auto *example = new QVBoxLayout;
    auto *tabs = new QHBoxLayout;
    auto *group = new QButtonGroup(this);
    const char *const modes[] = {"Scope", "Multimeter", "Generator", "Menu"};
    m_preview = new MeterThemePreview(this);
    m_preview->setAccessibleName(label("Kleurvoorbeeld op de meter"));
    for (int i = 0; i < 4; ++i) {
        auto *button = new QPushButton(label(modes[i]), this);
        button->setCheckable(true);
        button->setProperty("pageSelector", true);
        group->addButton(button);
        button->setChecked(i == 0);
        tabs->addWidget(button);
        connect(button, &QPushButton::clicked, m_preview, [this, i] { m_preview->setMode(i); });
    }
    tabs->addStretch(1);
    example->addLayout(tabs);
    example->addWidget(m_preview, 1);
    body->addLayout(example, 1);

    auto *palette = new QFrame(this);
    palette->setObjectName(QStringLiteral("scopeSettingGroup"));
    auto *colors = new QFormLayout(palette);
    colors->setContentsMargins(10, 9, 10, 9);
    colors->setFormAlignment(Qt::AlignTop);
    colors->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    colors->setVerticalSpacing(4);
    for (int i = 0; i < kColorCount; ++i) {
        auto *swatch = new QPushButton(palette);
        swatch->setObjectName(QStringLiteral("meterThemeColor_%1").arg(QLatin1String(kRoles[i].key)));
        swatch->setAccessibleName(label(kRoles[i].caption));
        swatch->setIconSize(QSize(14, 14));
        connect(swatch, &QPushButton::clicked, this, [this, i] { chooseColor(i); });
        m_swatches.append(swatch);
        colors->addRow(label(kRoles[i].caption), swatch);
    }
    body->addWidget(palette, 0, Qt::AlignTop);
    outer->addLayout(body, 1);

    m_status = new QLabel(this);
    m_status->setTextFormat(Qt::PlainText);
    m_status->setWordWrap(true);
    m_status->setObjectName(QStringLiteral("meterThemeStatus"));
    outer->addWidget(m_status);
    const QSettings settings;
    m_document = parseTheme(settings.value(QStringLiteral("meterTheme/draft")).toByteArray());
    m_dirty = !m_document.isEmpty() && settings.value(QStringLiteral("meterTheme/dirty")).toBool();
    if (m_document.isEmpty())
        m_document = {{QStringLiteral("schema"), 1}, {QStringLiteral("palette_revision"), 1},
                      {QStringLiteral("layout"), QStringLiteral("cards")}};
    refresh();
}

void MeterThemeEditor::chooseFile()
{
    const auto path = QFileDialog::getOpenFileName(this, label("Thema openen"), {}, label("OpenOSC-thema (*.json)"));
    if (!path.isEmpty())
        loadTheme(path);
}

void MeterThemeEditor::fetchCurrent()
{
    const auto root = chooseRecoveryRoot(label("Huidig meterthema ophalen"));
    if (!root.isEmpty())
        loadRecoveryTheme(root);
}

QString MeterThemeEditor::chooseRecoveryRoot(const QString &title)
{
    QStringList paths;
    for (const auto &volume : firmwareDrive::mountedVolumes()) {
        if (volume.mode == firmwareDrive::Mode::Recovery)
            paths.append(QDir::toNativeSeparators(volume.root));
    }
    if (paths.isEmpty()) {
        m_status->setText(label("Geen OpenOSC Recovery-schijf gevonden. Sluit de meter normaal af, start met F2 ingedrukt, verbind via USB en klik opnieuw."));
        return {};
    }
    if (paths.size() == 1)
        return paths.first();
    bool ok = false;
    const auto path = QInputDialog::getItem(this, title, label("Kies de OpenOSC Recovery-schijf."),
                                            paths, 0, false, &ok);
    return ok ? path : QString();
}

void MeterThemeEditor::writeToMeter()
{
    const auto root = chooseRecoveryRoot(label("Opslaan op meter"));
    if (root.isEmpty())
        return;
    if (QMessageBox::question(this, label("Opslaan op meter"),
                              label("Het bewerkte thema naar de meter schrijven? De meter moet in Recovery staan: zet hem uit, houd F2 ingedrukt en zet hem aan. DGscope bewaart een back-up van settings.json en theme.json, zet display.theme op custom en leest beide bestanden terug. Start de meter daarna opnieuw."),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes) != QMessageBox::Yes)
        return;
    auto bytes = QJsonDocument(m_document).toJson(QJsonDocument::Indented);
    if (bytes.size() > kMaxThemeBytes)
        bytes = QJsonDocument(m_document).toJson(QJsonDocument::Compact);
    QString detail;
    switch (meterTheme::write(root, bytes, &detail)) {
    case meterTheme::Result::Saved:
        m_dirty = false;
        QSettings().setValue(QStringLiteral("meterTheme/dirty"), false);
        m_status->setText(label("Thema naar de meter geschreven. Werp de schijf veilig uit en start de meter opnieuw."));
        break;
    case meterTheme::Result::InvalidTheme:
        m_status->setText(label("Het thema is niet geldig; er is niets gewijzigd."));
        break;
    case meterTheme::Result::InvalidBackup:
        m_status->setText(label("De herstelgegevens op de meter zijn niet geldig; er is niets gewijzigd."));
        break;
    case meterTheme::Result::NoBackup:
        m_status->setText(label("Er is geen vorige toestand gevonden; er is niets gewijzigd."));
        break;
    case meterTheme::Result::MissingFolders:
        m_status->setText(label("De Recovery-schijf heeft geen openosc/SETTINGS- of openosc/UI-map. Start de meter met F2 ingedrukt opnieuw in Recovery; er is niets gewijzigd."));
        break;
    case meterTheme::Result::MissingSettings:
        m_status->setText(label("Op de Recovery-schijf staat geen openosc/SETTINGS/settings.json. Start de meter één keer normaal op en daarna weer in Recovery; er is niets gewijzigd."));
        break;
    case meterTheme::Result::InvalidSettings:
        m_status->setText(label("De settings.json op de meter is niet geldig; er is niets gewijzigd."));
        break;
    case meterTheme::Result::WriteFailed:
        m_status->setText(label("Schrijven naar de Recovery-schijf mislukt: %1").arg(detail));
        break;
    case meterTheme::Result::VerifyFailed:
        m_status->setText(label("Teruglezen mislukt; de vorige bestanden zijn teruggezet."));
        break;
    case meterTheme::Result::RestoreFailed:
        m_status->setText(label("Teruglezen of terugzetten mislukt. Herstel theme.json en settings.json uit de .bak-bestanden voordat je de meter opnieuw start."));
        break;
    }
}

void MeterThemeEditor::restoreBuiltinTheme()
{
    const auto root = chooseRecoveryRoot(label("Ingebouwd thema"));
    if (root.isEmpty())
        return;
    if (QMessageBox::question(this, label("Ingebouwd thema"),
                              label("Terug naar het ingebouwde thema? De meter moet in Recovery staan: zet hem uit, houd F2 ingedrukt en zet hem aan. DGscope zet display.theme op builtin, herstelt de eerder bewaarde plotvoorkeur en laat theme.json staan. Start de meter daarna opnieuw."),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes) != QMessageBox::Yes)
        return;
    restore(root, true, label("Het ingebouwde thema is hersteld. Werp de schijf veilig uit en start de meter opnieuw."));
}

void MeterThemeEditor::restorePreviousTheme()
{
    const auto root = chooseRecoveryRoot(label("Vorige toestand"));
    if (root.isEmpty())
        return;
    if (QMessageBox::question(this, label("Vorige toestand"),
                              label("De toestand van vóór de laatste schrijfactie terugzetten? De meter moet in Recovery staan: zet hem uit, houd F2 ingedrukt en zet hem aan. DGscope herstelt settings.json en, indien aanwezig, theme.json uit de .bak-bestanden. Start de meter daarna opnieuw."),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes) != QMessageBox::Yes)
        return;
    restore(root, false, label("De vorige toestand is hersteld. Werp de schijf veilig uit en start de meter opnieuw."));
}

bool MeterThemeEditor::restore(const QString &root, bool builtin, const QString &success)
{
    QString detail;
    const auto result = builtin ? meterTheme::restoreBuiltin(root, &detail)
                                : meterTheme::restorePrevious(root, &detail);
    switch (result) {
    case meterTheme::Result::Saved: {
        m_dirty = false;
        QSettings().setValue(QStringLiteral("meterTheme/dirty"), false);
        if (loadRecoveryTheme(root))
            m_status->setText(success);
        return true;
    }
    case meterTheme::Result::InvalidTheme:
        m_status->setText(label("Het thema is niet geldig; er is niets gewijzigd."));
        break;
    case meterTheme::Result::InvalidBackup:
        m_status->setText(label("De herstelgegevens op de meter zijn niet geldig; er is niets gewijzigd."));
        break;
    case meterTheme::Result::NoBackup:
        m_status->setText(label("Er is geen vorige toestand gevonden; er is niets gewijzigd."));
        break;
    case meterTheme::Result::MissingFolders:
        m_status->setText(label("De Recovery-schijf heeft geen openosc/SETTINGS- of openosc/UI-map. Start de meter met F2 ingedrukt opnieuw in Recovery; er is niets gewijzigd."));
        break;
    case meterTheme::Result::MissingSettings:
        m_status->setText(label("Op de Recovery-schijf staat geen openosc/SETTINGS/settings.json. Start de meter één keer normaal op en daarna weer in Recovery; er is niets gewijzigd."));
        break;
    case meterTheme::Result::InvalidSettings:
        m_status->setText(label("De settings.json op de meter is niet geldig; er is niets gewijzigd."));
        break;
    case meterTheme::Result::WriteFailed:
        m_status->setText(label("Schrijven naar de Recovery-schijf mislukt: %1").arg(detail));
        break;
    case meterTheme::Result::VerifyFailed:
        m_status->setText(label("Teruglezen mislukt; de vorige bestanden zijn teruggezet."));
        break;
    case meterTheme::Result::RestoreFailed:
        m_status->setText(label("Teruglezen of terugzetten mislukt. Herstel theme.json en settings.json uit de .bak-bestanden voordat je de meter opnieuw start."));
        break;
    }
    return false;
}

bool MeterThemeEditor::loadRecoveryTheme(const QString &root)
{
    const QDir drive(QDir::fromNativeSeparators(root));
    QFile settings(drive.filePath(QStringLiteral("openosc/SETTINGS/settings.json")));
    const auto display = settings.open(QIODevice::ReadOnly)
        ? QJsonDocument::fromJson(settings.read(64 * 1024)).object().value(QStringLiteral("display")).toObject()
        : QJsonObject{};
    const auto path = drive.filePath(QStringLiteral("openosc/UI/theme.json"));
    if (display.value(QStringLiteral("theme")).toString() == QLatin1String("builtin")) {
        QJsonObject stock{{QStringLiteral("schema"), 1}, {QStringLiteral("palette_revision"), 1},
                          {QStringLiteral("layout"), QStringLiteral("cards")}};
        if (display.value(QStringLiteral("remember_plot")).toBool()) {
            QFile file(path);
            if (file.open(QIODevice::ReadOnly)) {
                const auto plot = parseTheme(file.read(kMaxThemeBytes + 1)).value(QStringLiteral("plot"));
                if (plot.isObject())
                    stock.insert(QStringLiteral("plot"), plot);
            }
        }
        return replaceTheme(stock, label("Het ingebouwde meterthema is actief en is geladen."));
    }
    if (!QFileInfo(path).isFile()) {
        m_status->setText(label("Op de Recovery-schijf staat geen theme.json in openosc/UI."));
        return false;
    }
    return loadTheme(path);
}

bool MeterThemeEditor::loadTheme(const QString &path)
{
    QFile file(path);
    const auto next = file.open(QIODevice::ReadOnly) ? parseTheme(file.read(kMaxThemeBytes + 1)) : QJsonObject{};
    if (next.isEmpty()) {
        m_status->setText(label("Dit bestand kon niet als OpenOSC-thema worden geopend."));
        return false;
    }
    return replaceTheme(next, label("Thema geopend uit %1.").arg(QDir::toNativeSeparators(path)));
}

bool MeterThemeEditor::replaceTheme(const QJsonObject &next, const QString &message)
{
    if (m_dirty && next != m_document
        && QMessageBox::question(this, label("Thema openen"), label("Het bewerkte thema vervangen zonder op te slaan?"),
                                 QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return false;
    m_document = next;
    m_dirty = false;
    QSettings settings;
    settings.setValue(QStringLiteral("meterTheme/draft"), QJsonDocument(m_document).toJson(QJsonDocument::Compact));
    settings.setValue(QStringLiteral("meterTheme/dirty"), false);
    refresh();
    m_status->setText(message);
    return true;
}

void MeterThemeEditor::saveFile()
{
    QFileDialog dialog(this, label("Thema opslaan"), {}, label("OpenOSC-thema (*.json)"));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix(QStringLiteral("json"));
    dialog.selectFile(QStringLiteral("theme.json"));
    if (dialog.exec() == QDialog::Accepted)
        saveTheme(dialog.selectedFiles().first());
}

bool MeterThemeEditor::saveTheme(const QString &path)
{
    auto bytes = QJsonDocument(m_document).toJson(QJsonDocument::Indented);
    if (bytes.size() > kMaxThemeBytes)
        bytes = QJsonDocument(m_document).toJson(QJsonDocument::Compact);
    QSaveFile file(path);
    if (bytes.size() > kMaxThemeBytes || !file.open(QIODevice::WriteOnly)
        || file.write(bytes) != bytes.size() || !file.commit()) {
        m_status->setText(label("Het thema kon niet worden opgeslagen."));
        return false;
    }
    m_dirty = false;
    QSettings().setValue(QStringLiteral("meterTheme/dirty"), false);
    m_status->setText(label("Thema opgeslagen als %1.").arg(QFileInfo(path).fileName()));
    return true;
}

void MeterThemeEditor::applyPreset(int preset)
{
    auto palette = m_document.value(QStringLiteral("colors")).toObject();
    for (int i = 0; i < kColorCount; ++i)
        palette.insert(QLatin1String(kRoles[i].key), QLatin1String(kPresets[preset][i]));
    m_document.insert(QStringLiteral("colors"), palette);
    markChanged();
}

void MeterThemeEditor::chooseColor(int index)
{
    auto palette = m_document.value(QStringLiteral("colors")).toObject();
    const QColor choice = QColorDialog::getColor(paletteColor(palette, index), this, label(kRoles[index].caption),
                                                 QColorDialog::DontUseNativeDialog);
    if (!choice.isValid())
        return;
    palette.insert(QLatin1String(kRoles[index].key), choice.name().toUpper());
    m_document.insert(QStringLiteral("colors"), palette);
    markChanged();
}

void MeterThemeEditor::refresh()
{
    const auto palette = m_document.value(QStringLiteral("colors")).toObject();
    for (int i = 0; i < kColorCount; ++i) {
        const auto ink = paletteColor(palette, i);
        QPixmap chip(14, 14);
        chip.fill(ink);
        m_swatches[i]->setIcon(QIcon(chip));
        m_swatches[i]->setText(ink.name().toUpper());
    }
    m_preview->setTheme(m_document);
}

void MeterThemeEditor::markChanged()
{
    m_dirty = true;
    QSettings settings;
    settings.setValue(QStringLiteral("meterTheme/draft"), QJsonDocument(m_document).toJson(QJsonDocument::Compact));
    settings.setValue(QStringLiteral("meterTheme/dirty"), true);
    m_status->setText(label("Thema bewerkt."));
    refresh();
}
