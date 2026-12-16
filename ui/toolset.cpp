#include "toolset.h"
#include "instrumentchrome.h"
#include "theme.h"
#include "toolschematics.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QLineEdit>
#include <QShortcut>
#include <QPainter>
#include <QRegularExpression>
#include <QStackedWidget>
#include <QStyleOptionButton>
#include <algorithm>
#include <cmath>

namespace {
class ToolKey final : public QPushButton {
public:
    ToolKey(const QString &name, ToolDiagramKind kind)
        : QPushButton(name), diagram(kind)
    {
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        setMinimumHeight(40);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QStyleOptionButton option;
        initStyleOption(&option);
        option.text.clear();
        QPainter painter(this);
        style()->drawControl(QStyle::CE_PushButton, &option, &painter, this);
        painter.setRenderHint(QPainter::Antialiasing);
        if (isDown())
            painter.translate(0, 1);
        painter.save();
        painter.translate(8, height() / 2.0);
        drawSymbol(painter);
        painter.restore();
        const QRect caption = rect().adjusted(34, 0, -5, 0);
        QFont face = font();
        for (int pixels = 12; pixels >= 9; --pixels) {
            face.setPixelSize(pixels);
            if (QFontMetrics(face).horizontalAdvance(text()) <= caption.width())
                break;
        }
        painter.setFont(face);
        painter.setPen(palette().buttonText().color());
        painter.drawText(caption, Qt::AlignLeft | Qt::AlignVCenter, text());
    }

private:
    ToolDiagramKind diagram;

    void drawSymbol(QPainter &p) const
    {
        using Kind = ToolDiagramKind;
        auto stroke = [&](const char *colour) {
            p.setPen(QPen(theme::color(QString::fromLatin1(colour)), 1.65,
                          Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        };
        switch (diagram) {
        case Kind::TPad: case Kind::PiPad: case Kind::Drift: case Kind::Johnson:
        case Kind::StarDelta: case Kind::DeltaStar:
        case Kind::ColourCode: case Kind::Ohm: case Kind::Divider: case Kind::Resistors:
        case Kind::ESeries: case Kind::ESeriesPair: case Kind::Wheatstone:
        case Kind::LoadedDivider: case Kind::CurrentShunt: case Kind::TemperatureSensor:
            stroke("#facc15");
            p.drawLine(0, 0, 3, 0);
            p.drawRect(QRectF(3, -2.5, 13, 5));
            p.drawLine(16, 0, 19, 0);
            break;
        case Kind::LedResistor: case Kind::LedsSeries: case Kind::LedHv:
        case Kind::Zener: case Kind::TvsProtection: case Kind::RectifierSmoothing:
            stroke("#86efac");
            p.drawLine(0, 0, 5, 0);
            p.drawPolygon(QPolygonF{{5,-6},{14,0},{5,6}});
            p.drawLine(14,-6,14,6);
            p.drawLine(14,0,19,0);
            break;
        case Kind::Battery: case Kind::BatteryRuntime: case Kind::BatteryCharger:
        case Kind::Lm3xxCharger: case Kind::Inrush: case Kind::BuckBoost:
        case Kind::BoostConverter: case Kind::BuckConverter: case Kind::AcPower:
        case Kind::Transformerless: case Kind::ChargeHv: case Kind::CurrentLimit:
            stroke("#86efac");
            p.drawRoundedRect(QRectF(1,-5,15,10),2,2);
            p.drawLine(19,-2,19,2);
            p.drawLine(5,-2,5,2);
            p.drawLine(9,-2,9,2);
            break;
        case Kind::TraceWidth: case Kind::TraceResistance: case Kind::TraceImpedance:
        case Kind::WireAwg: case Kind::CableDiameter: case Kind::CableLoss:
        case Kind::Heatsink: case Kind::Kirchhoff: case Kind::Units:
            stroke("#fb923c");
            p.drawEllipse(QPointF(3,5),2.5,2.5);
            p.drawEllipse(QPointF(16,-5),2.5,2.5);
            p.drawPolyline(QPolygonF{{3,2.5},{3,-1},{7,-5},{13.5,-5}});
            p.drawPolyline(QPolygonF{{16,-2.5},{16,1},{12,5},{9,5}});
            break;
        case Kind::CoilPair: case Kind::RlStep: case Kind::MagneticEnergy:
        case Kind::Transformer: case Kind::TransformerEfficiency: case Kind::TransformerVa:
        case Kind::Inductor: case Kind::InductorSaturation: case Kind::ToroidCore:
        case Kind::LcCircuit:
            stroke("#fb923c");
            for (int i = 0; i < 3; ++i)
                p.drawArc(QRectF(1 + i * 6,-5,6,16),0,180*16);
            break;
        case Kind::CapPair: case Kind::Esr:
        case Kind::CapacitorCode: case Kind::Capacitor: case Kind::RcCharge:
        case Kind::CrystalLoad: case Kind::RcSnubber: case Kind::Reactance:
            stroke("#facc15");
            p.drawLine(0,0,7,0);
            p.drawLine(7,-7,7,7);
            p.drawLine(12,-7,12,7);
            p.drawLine(12,0,19,0);
            break;
        case Kind::Opamp: case Kind::DifferenceAmp: case Kind::OpampSpeed:
        case Kind::SchmittTrigger: case Kind::SallenKey: case Kind::LongTailPair:
            stroke("#56cceb");
            p.drawPolygon(QPolygonF{{4,-8},{17,0},{4,8}});
            p.drawLine(0,-4,4,-4);
            p.drawLine(0,4,4,4);
            p.drawLine(17,0,19,0);
            break;
        case Kind::Pwm: case Kind::Timer: case Kind::Uart: case Kind::Capture:
            stroke("#56cceb");
            p.drawPolyline(QPolygonF{{0,5},{4,5},{4,-5},{12,-5},{12,5},{19,5}});
            break;
        case Kind::StandingWave: case Kind::RfPower: case Kind::QuarterWave: case Kind::CoaxLine:
        case Kind::Enob: case Kind::Jitter: case Kind::Aliasing: case Kind::FftBins: case Kind::PhaseDelay:
        case Kind::SignalGenerator: case Kind::HighLowPass: case Kind::RcFilter:
        case Kind::RiseTime: case Kind::RmsCrest: case Kind::ElectronicFilter:
        case Kind::ImpedancePhase: case Kind::ReactiveNetwork: case Kind::Antenna:
        case Kind::Decibel: case Kind::Astable555: case Kind::Monostable555: {
            stroke("#56cceb");
            QPainterPath wave;
            wave.cubicTo(3,-9,6,-9,9.5,0);
            wave.cubicTo(13,9,16,9,19,0);
            p.drawPath(wave);
            break;
        }
        default:
            stroke("#fca5a5");
            p.drawRoundedRect(QRectF(3,-6,13,12),2,2);
            for (int x : {6,10,14}) {
                p.drawLine(x,-9,x,-6);
                p.drawLine(x,6,x,9);
            }
            p.drawPoint(7,-2);
        }
    }
};

QString tr(const char *text)
{
    return QCoreApplication::translate("Toolset", text);
}

QString number(double n)
{
    return QString::number(n, 'g', 6);
}

QString quantity(double n, const QString &unit)
{
    static const QStringList plain = {QStringLiteral("%"), QStringLiteral("×"),
        QStringLiteral("dB"), QStringLiteral("Vpp"), QStringLiteral("VA"), QStringLiteral("mm"),
        QStringLiteral("mm²"), QStringLiteral("cm²"), QStringLiteral("°C"), QStringLiteral("°C/W"),
        QStringLiteral("°"), QStringLiteral("mAh"), QStringLiteral("var"),
        QStringLiteral("A²·s"), QStringLiteral("dBm"), QStringLiteral("bit")};
    if (unit == "counts")
        return QString::number(n, 'f', 0);
    if (plain.contains(unit))
        return number(n) + " " + unit;
    const QStringList prefixes = {"a", "f", "p", "n", "µ", "m", "", "k", "M", "G", "T"};
    int i = 6;
    while (n >= 1000 && i < prefixes.size() - 1) {
        ++i;
        n /= 1000;
    }
    while (n > 0 && n < 1 && i > 0) {
        --i;
        n *= 1000;
    }
    return number(n) + " " + prefixes[i] + unit;
}

QLabel *label(const QString &text, bool display = false)
{
    auto *l = new QLabel(text);
    l->setAlignment(Qt::AlignCenter);
    if (display) {
        l->setProperty("toolDisplay", true);
        l->setFont(theme::monoFont());
        l->setTextInteractionFlags(Qt::TextSelectableByMouse);
    } else {
        l->setProperty("cls", QStringLiteral("cardTitle"));
    }
    return l;
}

QLineEdit *field(const QString &initial)
{
    auto *edit = new QLineEdit(initial);
    edit->setAlignment(Qt::AlignCenter);
    edit->setFont(theme::monoFont());
    return edit;
}

double parse(const QString &text, bool *ok)
{
    QString plain = text.trimmed();
    plain.replace(',', '.');
    return plain.toDouble(ok);
}

QLabel *fieldLabel(const QString &text)
{
    auto *l = new QLabel(text);
    l->setAlignment(Qt::AlignCenter);
    l->setProperty("toolField", true);
    return l;
}

QLabel *formulaLabel(const QString &text)
{
    auto *l = new QLabel(text);
    l->setProperty("toolFormula", true);
    l->setWordWrap(true);
    l->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    l->setFont(theme::monoFont());
    l->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return l;
}

QLabel *noteLabel()
{
    auto *l = new QLabel;
    l->setProperty("toolNote", true);
    l->setWordWrap(true);
    l->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    return l;
}

struct Block {
    QFrame *frame = nullptr;
    QVBoxLayout *layout = nullptr;
};

Block block(const QString &title)
{
    Block b;
    b.frame = new QFrame;
    b.frame->setProperty("toolBlock", true);
    b.layout = new QVBoxLayout(b.frame);
    b.layout->setContentsMargins(12, 9, 12, 11);
    b.layout->setSpacing(7);
    auto *head = new QLabel(title);
    head->setProperty("blockTitle", true);
    if (title == tr("Resultaat"))
        head->setProperty("resultTitle", true);
    head->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    b.layout->addWidget(head);
    return b;
}

void placeBlocks(QWidget *page, const Block &topLeft, const Block &topRight,
                 const Block &bottomLeft, const Block &bottomRight)
{
    auto *columns = new QHBoxLayout(page);
    columns->setContentsMargins(0, 0, 0, 0);
    columns->setSpacing(10);
    auto *left = new QVBoxLayout;
    left->setSpacing(10);
    left->addWidget(topLeft.frame, 1);
    left->addWidget(bottomLeft.frame);
    auto *right = new QVBoxLayout;
    right->setSpacing(10);
    right->addWidget(topRight.frame);
    right->addWidget(bottomRight.frame);
    right->addStretch(1);
    columns->addLayout(left, 3);
    columns->addLayout(right, 2);
}

Block schemaBlock(ToolDiagramKind kind)
{
    Block schema = block(tr("Schema"));
    auto *sketch = new ToolDiagram(kind);
    schema.layout->addWidget(sketch, 1);
    return schema;
}

// These are component markings, independent of the application palette.
const QColor inks[] = {QColor("#151519"), QColor("#85421f"), QColor("#ed3131"), QColor("#ff8616"),
    QColor("#ffda24"), QColor("#209854"), QColor("#2067df"), QColor("#963ac5"),
    QColor("#959595"), QColor("#f9f9f9"), QColor("#d8ad47"), QColor("#c1cbd4")};

class Resistor final : public QWidget {
public:
    QList<int> bands;
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.translate(width() / 2., height() / 2.);
        const auto scale = qMin(width() / 820., height() / 160.);
        p.scale(scale, scale);
        QList<QColor> colours;
        for (int band : bands)
            colours.append(inks[band]);
        p.scale(2.45, 2.45);
        drawAxialResistor(p, colours, 159);
    }
};

QWidget *decoder()
{
    auto *page = new QWidget;
    Block schema = schemaBlock(ToolDiagramKind::ColourCode);
    Block bodyBlock = block(tr("Weerstand"));
    auto *body = new Resistor;
    body->setMinimumHeight(110);
    body->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    bodyBlock.layout->addWidget(body, 1);
    auto *result = label("", true);
    result->setObjectName("resistorValue");
    auto *range = noteLabel();
    bodyBlock.layout->addWidget(result);
    bodyBlock.layout->addWidget(range);

    Block info = block(tr("Formule"));
    info.layout->addWidget(formulaLabel(tr("Weerstandskleurcode      ·      4 of 5 banden")));
    auto *hint = noteLabel();
    hint->setText(tr("Kies de banden rechts."));
    info.layout->addWidget(hint);
    info.layout->addStretch(1);

    Block sides = block(tr("Kies banden"));
    auto *top = new QHBoxLayout;
    top->addWidget(fieldLabel(tr("Aantal banden")));
    top->addStretch();
    auto *count = new QComboBox;
    count->setObjectName("bandCount");
    count->addItems({tr("4 banden"), tr("5 banden")});
    top->addWidget(count);
    sides.layout->addLayout(top);

    const QStringList names = {tr("Zwart"), tr("Bruin"), tr("Rood"), tr("Oranje"), tr("Geel"),
        tr("Groen"), tr("Blauw"), tr("Violet"), tr("Grijs"), tr("Wit"), tr("Goud"), tr("Zilver")};
    const QStringList titles = {tr("Cijfer 1"), tr("Cijfer 2"), tr("Cijfer 3"), tr("Factor"), tr("Tolerantie")};
    const double tolerance[] = {0,1,2,0,0,.5,.25,.1,.05,0,5,10};
    auto *grid = new QGridLayout;
    grid->setSpacing(6);
    sides.layout->addLayout(grid);
    QList<QComboBox *> boxes;
    QList<QLabel *> bandLabels;
    for (int i = 0; i < 5; ++i) {
        auto *box = new QComboBox;
        box->setObjectName(QStringLiteral("band%1").arg(i));
        box->setAccessibleName(titles[i]);
        boxes << box;
        auto *bandLabel = fieldLabel(titles[i]);
        bandLabels << bandLabel;
        grid->addWidget(bandLabel, i, 0);
        grid->addWidget(box, i, 1);
        grid->setColumnStretch(1, 1);
        for (int j = 0; j < names.size(); ++j) {
            if ((i == 0 && !j) || (i < 3 && j > 9) || (i == 4 && !tolerance[j]))
                continue;
            QPixmap swatch(18,18);
            swatch.fill(inks[j]);
            QString desc = names[j] + "  ";
            if (i < 3)
                desc += QString::number(j);
            else if (i == 3)
                desc += "×" + number(std::pow(10.,j < 10 ? j : 9-j));
            else
                desc += "±" + number(tolerance[j]) + "%";
            box->addItem(QIcon(swatch),desc,j);
        }
        box->setCurrentIndex(box->findData(QList<int>{4,7,0,2,10}[i]));
    }
    sides.layout->addStretch(1);
    placeBlocks(page, schema, bodyBlock, info, sides);
    auto refresh = [=] {
        const bool five = count->currentIndex() == 1;
        boxes[2]->setVisible(five);
        bandLabels[2]->setVisible(five);
        body->bands.clear();
        for (int i = 0; i < 5; ++i)
            if (five || i != 2)
                body->bands << boxes[i]->currentData().toInt();
        body->update();
        int digits = 0;
        for (int i = 0; i < body->bands.size()-2; ++i)
            digits = digits * 10 + body->bands[i];
        const int factor = boxes[3]->currentData().toInt();
        const double r = digits * std::pow(10.,factor < 10 ? factor : 9-factor);
        const double t = tolerance[body->bands.last()];
        result->setText(quantity(r,"Ω") + "   ±" + number(t) + "%");
        range->setText("MIN   " + quantity(r*(1-t/100),"Ω") + "      ·      MAX   " + quantity(r*(1+t/100),"Ω"));
    };
    for (auto *box : boxes + QList<QComboBox *>{count})
        QObject::connect(box, &QComboBox::currentTextChanged,page,refresh);
    refresh();
    return page;
}

struct Input {
    QString name;
    QString initial;
    bool allowZero = false;
};
using Values = QList<double>;
struct Calculator {
    QString title, formula;
    QList<Input> fields;
    QStringList outputs, units;
    Values (*solve)(const Values &);
    QString emptyMessage = {};
    QString help = {};
    QString (*note)(const Values &) = nullptr;
};

QWidget *calculator(const Calculator &spec, ToolDiagramKind diagram)
{
    auto *page = new QWidget;
    Block schema = schemaBlock(diagram);
    Block input = block(tr("Invoer"));
    auto *grid = new QGridLayout;
    grid->setSpacing(6);
    QList<QLineEdit *> edits;
    for (const auto &in : spec.fields) {
        const int i = edits.size();
        auto *edit = field(in.initial);
        edit->setAccessibleName(in.name);
        const int row = (i / 2) * 2;
        const int col = i % 2;
        const int span = i == spec.fields.size() - 1 && col == 0 ? 2 : 1;
        grid->addWidget(fieldLabel(in.name), row, col, 1, span);
        grid->addWidget(edit, row + 1, col, 1, span);
        edits << edit;
    }
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    input.layout->addLayout(grid);
    input.layout->addStretch(1);

    Block info = block(tr("Formule"));
    info.layout->addWidget(formulaLabel(spec.formula));
    if (!spec.help.isEmpty()) {
        auto *help = noteLabel();
        help->setProperty("toolHelp", true);
        help->setText(spec.help);
        info.layout->addWidget(help);
    }
    info.layout->addStretch(1);

    Block result = block(tr("Resultaat"));
    auto *results = new QGridLayout;
    results->setSpacing(6);
    result.layout->addLayout(results);
    QList<QLabel *> displays;
    const bool stacked = spec.outputs.size() <= 3 && spec.fields.size() <= 4;
    const bool compact = spec.outputs.size() > 4;
    for (const QString &title : spec.outputs) {
        const int i = displays.size();
        auto *output = label("", true);
        output->setObjectName(QStringLiteral("result%1").arg(i));
        auto *caption = fieldLabel(title);
        if (compact) {
            output->setProperty("toolCompact", true);
            caption->setProperty("toolCompact", true);
        }
        const int row = stacked ? i * 2 : (i / 2) * 2;
        const int col = stacked ? 0 : i % 2;
        const bool lastUnpaired = i == spec.outputs.size() - 1 && col == 0;
        const int span = stacked || lastUnpaired ? 2 : 1;
        results->addWidget(caption, row, col, 1, span);
        results->addWidget(output, row + 1, col, 1, span);
        displays << output;
    }
    results->setColumnStretch(0, 1);
    results->setColumnStretch(1, 1);
    auto *notice = noteLabel();
    notice->setObjectName("resultNote");
    result.layout->addWidget(notice);
    result.layout->addStretch(1);
    placeBlocks(page, schema, input, info, result);
    auto refresh = [=] {
        Values v;
        for (auto *edit : edits) {
            bool ok;
            const double n = parse(edit->text(), &ok);
            const bool zeroAllowed = spec.fields.at(v.size()).allowZero;
            if (!ok || !std::isfinite(n) || n < 0 || (n == 0 && !zeroAllowed))
                break;
            v << n;
        }
        Values answers;
        QString message;
        if (v.size() != edits.size())
            message = tr("Gebruik positieve getallen.");
        else {
            answers = spec.solve(v);
            if (answers.size() != displays.size())
                message = spec.emptyMessage.isEmpty()
                    ? tr("De voeding moet hoger zijn dan de ledspanning.") : spec.emptyMessage;
            else
                for (double n : answers)
                    if (!std::isfinite(n))
                        message = tr("Buiten bereik");
        }
        if (message.isEmpty() && spec.note)
            notice->setText(spec.note(v));
        else
            notice->setText(message);
        for (int i = 0; i < displays.size(); ++i)
            displays[i]->setText(message.isEmpty() ? quantity(answers[i],spec.units[i]) : "—");
    };
    for (auto *edit : edits)
        QObject::connect(edit,&QLineEdit::textChanged,page,refresh);
    refresh();
    return page;
}

QWidget *componentcode()
{
    auto *page = new QWidget;
    Block schema = block(tr("Schema"));
    auto *sketch = new ToolDiagram(ToolDiagramKind::CapacitorCode);
    schema.layout->addWidget(sketch, 1);
    Block input = block(tr("Invoer"));
    auto *mode = new QComboBox;
    mode->setObjectName("codeMode");
    mode->addItems({tr("Condensator"), tr("SMD-weerstand")});
    input.layout->addWidget(fieldLabel(tr("Soort")));
    input.layout->addWidget(mode);
    auto *edit = field("104");
    edit->setObjectName("codeInput");
    edit->setAccessibleName(tr("Code"));
    input.layout->addWidget(fieldLabel(tr("Code")));
    input.layout->addWidget(edit);
    input.layout->addStretch(1);

    Block info = block(tr("Formule"));
    auto *formula = formulaLabel(QStringLiteral("104 → 100 nF"));
    auto *hint = noteLabel();
    hint->setProperty("toolHelp", true);
    hint->setText(tr("Cijfercode: twee cijfers en een factor, bijvoorbeeld 104 of 103K."));
    info.layout->addWidget(formula);
    info.layout->addWidget(hint);
    info.layout->addStretch(1);

    Block result = block(tr("Resultaat"));
    auto *value = label("", true);
    value->setObjectName("result0");
    auto *detail = noteLabel();
    detail->setObjectName("codeDetail");
    result.layout->addWidget(fieldLabel(tr("Waarde")));
    result.layout->addWidget(value);
    result.layout->addWidget(detail);
    result.layout->addStretch(1);
    placeBlocks(page, schema, input, info, result);
    auto refresh = [=] {
        const bool smd = mode->currentIndex() == 1;
        sketch->setKind(smd ? ToolDiagramKind::SmdCode : ToolDiagramKind::CapacitorCode);
        formula->setText(smd ? QStringLiteral("472 → 4.7 kΩ") : QStringLiteral("104 → 100 nF"));
        hint->setText(smd ? tr("SMD: drie of vier cijfers, of R als decimaalteken.")
                          : tr("Cijfercode: twee cijfers en een factor, bijvoorbeeld 104 of 103K."));
        const QString code = edit->text().trimmed().toUpper();
        QString text = QStringLiteral("—");
        QString note;
        if (!smd) {
            static const QRegularExpression pattern(QStringLiteral("^(\\d{2})(\\d)([A-Z]?)$"));
            const auto match = pattern.match(code);
            if (match.hasMatch()) {
                const double pf = match.captured(1).toInt() * std::pow(10., match.captured(2).toInt());
                text = quantity(pf * 1e-12, "F");
                note = number(pf) + QStringLiteral(" pF");
                const QString tolerance = match.captured(3);
                if (tolerance == QLatin1String("J"))
                    note += " · ±5 %";
                else if (tolerance == QLatin1String("K"))
                    note += " · ±10 %";
                else if (tolerance == QLatin1String("M"))
                    note += " · ±20 %";
                else if (!tolerance.isEmpty()) {
                    text = QStringLiteral("—");
                    note = tr("Gebruik twee cijfers en een factor, bijvoorbeeld 104 of 103K.");
                } else
                    note += " · " + tr("geen tolerantie vermeld");
            } else if (!code.isEmpty())
                note = tr("Gebruik twee cijfers en een factor, bijvoorbeeld 104 of 103K.");
            else
                note = tr("Voer een code in, bijvoorbeeld 104.");
        } else {
            static const QRegularExpression plain(QStringLiteral("^\\d{1,4}$"));
            static const QRegularExpression decimal(QStringLiteral("^(\\d*)R(\\d*)$"));
            const auto decimalMatch = decimal.match(code);
            if (decimalMatch.hasMatch() && !(decimalMatch.captured(1).isEmpty()
                                             && decimalMatch.captured(2).isEmpty())) {
                QString decimalText = code;
                decimalText.replace('R', '.');
                bool ok = false;
                const double resistance = parse(decimalText, &ok);
                if (ok) {
                    text = quantity(resistance, "Ω");
                    note = tr("Decimale waarde");
                }
            } else if (plain.match(code).hasMatch()) {
                if (code.toInt() == 0) {
                    text = quantity(0.0, "Ω");
                    note = tr("Doorverbinding");
                } else if (code.size() < 3)
                    note = tr("Gebruik drie of vier cijfers, bijvoorbeeld 472.");
                else {
                    bool mantissaOk = false, multiplierOk = false;
                    const double mantissa = code.left(code.size() - 1).toDouble(&mantissaOk);
                    const int multiplier = code.right(1).toInt(&multiplierOk);
                    if (mantissaOk && multiplierOk) {
                        text = quantity(mantissa * std::pow(10., multiplier), "Ω");
                        note = code.size() == 3 ? tr("Meestal ±5 %") : tr("Meestal ±1 %");
                    }
                }
            } else if (!code.isEmpty())
                note = tr("Gebruik drie of vier cijfers, bijvoorbeeld 472.");
            else
                note = tr("Voer een code in, bijvoorbeeld 472.");
        }
        value->setText(text);
        detail->setText(note);
    };
    QObject::connect(edit, &QLineEdit::textChanged, page, refresh);
    QObject::connect(mode, &QComboBox::currentIndexChanged, page, [=](int index) {
        edit->setText(index == 1 ? QStringLiteral("472") : QStringLiteral("104"));
    });
    QObject::connect(mode, &QComboBox::currentTextChanged, page, refresh);
    refresh();
    return page;
}

QWidget *eseries()
{
    auto *page = new QWidget;
    Block schema = schemaBlock(ToolDiagramKind::ESeries);
    Block input = block(tr("Invoer"));
    auto *edit = field("500");
    edit->setObjectName("seriesValue");
    edit->setAccessibleName(tr("Waarde (Ω)"));
    input.layout->addWidget(fieldLabel(tr("Waarde (Ω)")));
    input.layout->addWidget(edit);
    auto *series = new QComboBox;
    series->setObjectName("seriesBox");
    series->addItems({QStringLiteral("E6"), QStringLiteral("E12"), QStringLiteral("E24"), QStringLiteral("E96")});
    series->setCurrentIndex(1);
    input.layout->addWidget(fieldLabel(tr("Reeks")));
    input.layout->addWidget(series);
    input.layout->addStretch(1);

    Block info = block(tr("Formule"));
    info.layout->addWidget(formulaLabel(tr("E-reeks      ·      kies een waarde en een reeks")));
    auto *detail = noteLabel();
    detail->setObjectName("seriesDetail");
    info.layout->addWidget(detail);
    info.layout->addStretch(1);

    Block result = block(tr("Resultaat"));
    auto *grid = new QGridLayout;
    grid->setSpacing(8);
    result.layout->addLayout(grid);
    const QStringList titles = {tr("Naar beneden"), tr("Naar boven"), tr("Dichtstbij")};
    QList<QLabel *> displays;
    for (int i = 0; i < titles.size(); ++i) {
        auto *output = label("", true);
        output->setObjectName(QStringLiteral("result%1").arg(i));
        auto *caption = fieldLabel(titles[i]);
        output->setProperty("toolCompact", true);
        caption->setProperty("toolCompact", true);
        grid->addWidget(caption, i, 0);
        grid->addWidget(output, i, 1);
        displays << output;
    }
    grid->setColumnStretch(1, 1);
    result.layout->addStretch(1);
    placeBlocks(page, schema, input, info, result);
    const QList<QList<double>> tables = {
        {1.0, 1.5, 2.2, 3.3, 4.7, 6.8},
        {1.0, 1.2, 1.5, 1.8, 2.2, 2.7, 3.3, 3.9, 4.7, 5.6, 6.8, 8.2},
        {1.0, 1.1, 1.2, 1.3, 1.5, 1.6, 1.8, 2.0, 2.2, 2.4, 2.7, 3.0, 3.3, 3.6, 3.9, 4.3,
         4.7, 5.1, 5.6, 6.2, 6.8, 7.5, 8.2, 9.1},
        {1.00, 1.02, 1.05, 1.07, 1.10, 1.13, 1.15, 1.18, 1.21, 1.24, 1.27, 1.30, 1.33, 1.37,
         1.40, 1.43, 1.47, 1.50, 1.54, 1.58, 1.62, 1.65, 1.69, 1.74, 1.78, 1.82, 1.87, 1.91,
         1.96, 2.00, 2.05, 2.10, 2.15, 2.21, 2.26, 2.32, 2.37, 2.43, 2.49, 2.55, 2.61, 2.67,
         2.74, 2.80, 2.87, 2.94, 3.01, 3.09, 3.16, 3.24, 3.32, 3.40, 3.48, 3.57, 3.65, 3.74,
         3.83, 3.92, 4.02, 4.12, 4.22, 4.32, 4.42, 4.53, 4.64, 4.75, 4.87, 4.99, 5.11, 5.23,
         5.36, 5.49, 5.62, 5.76, 5.90, 6.04, 6.19, 6.34, 6.49, 6.65, 6.81, 6.98, 7.15, 7.32,
         7.50, 7.68, 7.87, 8.06, 8.25, 8.45, 8.66, 8.87, 9.09, 9.31, 9.53, 9.76}
    };
    auto refresh = [=] {
        bool ok = false;
        const double value = parse(edit->text(), &ok);
        double below = 0, above = 0;
        if (ok && std::isfinite(value) && value > 0) {
            const int decade = int(std::floor(std::log10(value)));
            const auto &table = tables.at(series->currentIndex());
            for (int d = decade - 1; d <= decade + 1; ++d) {
                for (double mantissa : table) {
                    const double candidate = mantissa * std::pow(10., d);
                    if (candidate <= value * (1 + 1e-9) && candidate > below)
                        below = candidate;
                    if (candidate >= value * (1 - 1e-9) && (above == 0 || candidate < above))
                        above = candidate;
                }
            }
        }
        const bool valid = below > 0 && above > 0;
        displays[0]->setText(valid ? quantity(below, "Ω") : "—");
        displays[1]->setText(valid ? quantity(above, "Ω") : "—");
        displays[2]->setText(valid ? quantity(value - below <= above - value ? below : above, "Ω") : "—");
        if (!valid) {
            detail->setText(tr("Gebruik een positieve waarde."));
            return;
        }
        const double nearest = value - below <= above - value ? below : above;
        const double deviation = std::round((nearest - value) / value * 1000) / 10;
        detail->setText(tr("Dichtstbijzijnde waarde wijkt %1 % af.").arg(number(deviation)));
    };
    QObject::connect(edit, &QLineEdit::textChanged, page, refresh);
    QObject::connect(series, &QComboBox::currentTextChanged, page, refresh);
    refresh();
    return page;
}

QWidget *decibel()
{
    auto *page = new QWidget;
    Block schema = schemaBlock(ToolDiagramKind::Decibel);
    Block input = block(tr("Invoer"));
    auto *mode = new QComboBox;
    mode->setObjectName("decibelMode");
    mode->addItems({tr("Spanning"), tr("Vermogen")});
    input.layout->addWidget(fieldLabel(tr("Soort")));
    input.layout->addWidget(mode);
    auto *grid = new QGridLayout;
    grid->setSpacing(6);
    input.layout->addLayout(grid);
    const QStringList names = {tr("Waarde 1"), tr("Waarde 2")};
    const QStringList initials = {QStringLiteral("2"), QStringLiteral("1")};
    QList<QLineEdit *> edits;
    for (int i = 0; i < names.size(); ++i) {
        auto *edit = field(initials[i]);
        edit->setAccessibleName(names[i]);
        grid->addWidget(fieldLabel(names[i]), 0, i);
        grid->addWidget(edit, 1, i);
        edits << edit;
    }
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    input.layout->addStretch(1);

    Block info = block(tr("Formule"));
    info.layout->addWidget(formulaLabel(QStringLiteral("dB = 20 × log₁₀(U₁ / U₂)      ·      dB = 10 × log₁₀(P₁ / P₂)")));
    auto *hint = noteLabel();
    hint->setProperty("toolHelp", true);
    hint->setText(tr("Bij spanning of stroom: 20 × log. Bij vermogen: 10 × log."));
    info.layout->addWidget(hint);
    info.layout->addStretch(1);

    Block result = block(tr("Resultaat"));
    auto *results = new QGridLayout;
    results->setSpacing(6);
    result.layout->addLayout(results);
    const QStringList titles = {tr("Versterking"), tr("Verhouding")};
    QList<QLabel *> displays;
    for (int i = 0; i < titles.size(); ++i) {
        auto *output = label("", true);
        output->setObjectName(QStringLiteral("result%1").arg(i));
        results->addWidget(fieldLabel(titles[i]), 0, i);
        results->addWidget(output, 1, i);
        displays << output;
    }
    results->setColumnStretch(0, 1);
    results->setColumnStretch(1, 1);
    auto *notice = noteLabel();
    result.layout->addWidget(notice);
    result.layout->addStretch(1);
    placeBlocks(page, schema, input, info, result);
    auto refresh = [=] {
        bool okA = false, okB = false;
        const double a = parse(edits[0]->text(), &okA);
        const double b = parse(edits[1]->text(), &okB);
        const bool valid = okA && okB && std::isfinite(a) && std::isfinite(b) && a > 0 && b > 0;
        notice->setText(valid ? QString() : tr("Gebruik positieve getallen."));
        const double ratio = valid ? a / b : 0;
        const double gain = valid ? (mode->currentIndex() == 0 ? 20 : 10) * std::log10(ratio) : 0;
        displays[0]->setText(valid ? quantity(gain, "dB") : "—");
        displays[1]->setText(valid ? quantity(ratio, "×") : "—");
    };
    for (auto *edit : edits)
        QObject::connect(edit, &QLineEdit::textChanged, page, refresh);
    QObject::connect(mode, &QComboBox::currentTextChanged, page, refresh);
    refresh();
    return page;
}

QWidget *ladderdac()
{
    auto *page = new QWidget;
    Block schema = schemaBlock(ToolDiagramKind::LadderDac);
    Block input = block(tr("Invoer"));
    auto *grid = new QGridLayout;
    grid->setSpacing(6);
    const QList<Input> fields = {{QStringLiteral("Vref (V)"), QStringLiteral("5")},
        {QStringLiteral("R (kΩ)"), QStringLiteral("10")}, {QStringLiteral("Rf (kΩ)"), QStringLiteral("10")}};
    QList<QLineEdit *> edits;
    for (int i = 0; i < fields.size(); ++i) {
        auto *edit = field(fields[i].initial);
        edit->setAccessibleName(fields[i].name);
        grid->addWidget(fieldLabel(fields[i].name), (i / 2) * 2, i % 2);
        grid->addWidget(edit, (i / 2) * 2 + 1, i % 2);
        edits << edit;
    }
    auto *bits = field(QStringLiteral("1011"));
    bits->setObjectName("dacBits");
    bits->setAccessibleName(tr("Bits"));
    grid->addWidget(fieldLabel(tr("Bits (b₃b₂b₁b₀)")), 2, 1);
    grid->addWidget(bits, 3, 1);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    input.layout->addLayout(grid);
    input.layout->addStretch(1);

    Block info = block(tr("Formule"));
    info.layout->addWidget(formulaLabel(QStringLiteral("Uuit = −Vref × (Rf / R) × (b₃/2 + b₂/4 + b₁/8 + b₀/16)")));
    auto *hint = noteLabel();
    hint->setProperty("toolHelp", true);
    hint->setText(tr("Vier bits van links (MSB) naar rechts (LSB)."));
    info.layout->addWidget(hint);
    info.layout->addStretch(1);

    Block result = block(tr("Resultaat"));
    auto *output = label("", true);
    output->setObjectName("result0");
    auto *detail = noteLabel();
    result.layout->addWidget(fieldLabel(tr("Uitgang")));
    result.layout->addWidget(output);
    result.layout->addWidget(detail);
    result.layout->addStretch(1);
    placeBlocks(page, schema, input, info, result);
    auto refresh = [=] {
        Values v;
        for (int i = 0; i < 3; ++i) {
            bool ok = false;
            const double n = parse(edits[i]->text(), &ok);
            if (!ok || !std::isfinite(n) || n <= 0) {
                v.clear();
                break;
            }
            v << n;
        }
        const QString text = bits->text().trimmed();
        bool validBits = text.size() >= 1 && text.size() <= 4;
        for (QChar ch : text)
            if (ch != '0' && ch != '1')
                validBits = false;
        if (v.size() != 3 || !validBits) {
            output->setText("—");
            detail->setText(validBits && text.size() == 0 ? tr("Voer bits in, bijvoorbeeld 1011.")
                : (validBits ? tr("Gebruik positieve getallen.") : tr("Gebruik maximaal vier bits (0 of 1), bijvoorbeeld 1011.")));
            return;
        }
        double sum = 0;
        double weight = 0.5;
        for (QChar ch : text) {
            if (ch == '1')
                sum += weight;
            weight /= 2;
        }
        const double out = -v[0] * (v[2] / v[1]) * sum;
        output->setText(quantity(out, "V"));
        detail->setText(tr("Som van de bits: %1").arg(number(sum)));
    };
    for (auto *edit : edits + QList<QLineEdit *>{bits})
        QObject::connect(edit, &QLineEdit::textChanged, page, refresh);
    refresh();
    return page;
}

QWidget *logicgates()
{
    auto *page = new QWidget;
    Block schema = schemaBlock(ToolDiagramKind::LogicGates);
    Block input = block(tr("Invoer"));
    auto *grid = new QGridLayout;
    grid->setSpacing(6);
    auto *gate = new QComboBox;
    gate->setObjectName("logicGate");
    gate->addItems({QStringLiteral("AND"), QStringLiteral("OR"), QStringLiteral("NOT"),
        QStringLiteral("NAND"), QStringLiteral("NOR"), QStringLiteral("XOR"), QStringLiteral("XNOR")});
    auto *a = new QComboBox;
    a->setObjectName("logicA");
    a->addItems({QStringLiteral("0"), QStringLiteral("1")});
    a->setCurrentIndex(1);
    auto *b = new QComboBox;
    b->setObjectName("logicB");
    b->addItems({QStringLiteral("0"), QStringLiteral("1")});
    b->setCurrentIndex(0);
    grid->addWidget(fieldLabel(tr("Poort")), 0, 0);
    grid->addWidget(fieldLabel(QStringLiteral("A")), 0, 1);
    grid->addWidget(fieldLabel(QStringLiteral("B")), 0, 2);
    grid->addWidget(gate, 1, 0);
    grid->addWidget(a, 1, 1);
    grid->addWidget(b, 1, 2);
    grid->setColumnStretch(0, 2);
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(2, 1);
    input.layout->addLayout(grid);
    input.layout->addStretch(1);

    Block info = block(tr("Formule"));
    info.layout->addWidget(formulaLabel(tr("Y = f(A, B)")));
    auto *table = new QLabel;
    table->setObjectName("logicTable");
    table->setProperty("toolTable", true);
    table->setAlignment(Qt::AlignCenter);
    table->setFont(theme::monoFont());
    info.layout->addWidget(table, 1);

    Block result = block(tr("Resultaat"));
    auto *output = label("", true);
    output->setObjectName("result0");
    auto *detail = noteLabel();
    detail->setObjectName("logicDetail");
    result.layout->addWidget(fieldLabel(tr("Uitgang Y")));
    result.layout->addWidget(output);
    result.layout->addWidget(detail);
    result.layout->addStretch(1);
    placeBlocks(page, schema, input, info, result);
    auto eval = [](int g, int av, int bv) {
        switch (g) {
        case 0: return av & bv;
        case 1: return av | bv;
        case 2: return 1 - av;
        case 3: return 1 - (av & bv);
        case 4: return 1 - (av | bv);
        case 5: return av ^ bv;
        default: return 1 - (av ^ bv);
        }
    };
    auto tableText = [=](int g) {
        if (g == 2)
            return QStringLiteral("A | Y\n0 | 1\n1 | 0");
        QString text = QStringLiteral("A B | Y\n");
        for (int av = 0; av < 2; ++av)
            for (int bv = 0; bv < 2; ++bv)
                text += QStringLiteral("%1 %2 | %3\n").arg(av).arg(bv).arg(eval(g, av, bv));
        return text.trimmed();
    };
    auto refresh = [=] {
        const int g = gate->currentIndex();
        const int av = a->currentText().toInt();
        const int bv = b->currentText().toInt();
        const bool notGate = g == 2;
        b->setEnabled(!notGate);
        const int y = eval(g, av, bv);
        output->setText(QString::number(y));
        detail->setText(notGate ? QStringLiteral("Y = NOT %1 = %2").arg(av).arg(y)
            : QStringLiteral("%1 %2 %3 = %4").arg(av).arg(gate->currentText()).arg(bv).arg(y));
        table->setText(tableText(g));
    };
    QObject::connect(gate, &QComboBox::currentIndexChanged, page, refresh);
    QObject::connect(a, &QComboBox::currentIndexChanged, page, refresh);
    QObject::connect(b, &QComboBox::currentIndexChanged, page, refresh);
    refresh();
    return page;
}

QWidget *unitspage()
{
    struct UnitSet {
        QString name;
        QStringList names;
        QList<double> factors;
    };
    const QList<UnitSet> sets = {
        {tr("Weerstand"), {QStringLiteral("Ω"), QStringLiteral("kΩ"), QStringLiteral("MΩ"), QStringLiteral("mΩ")}, {1, 1e3, 1e6, 1e-3}},
        {tr("Spanning"), {QStringLiteral("V"), QStringLiteral("mV"), QStringLiteral("kV")}, {1, 1e-3, 1e3}},
        {tr("Stroom"), {QStringLiteral("A"), QStringLiteral("mA"), QStringLiteral("µA")}, {1, 1e-3, 1e-6}},
        {tr("Vermogen"), {QStringLiteral("W"), QStringLiteral("mW"), QStringLiteral("kW")}, {1, 1e-3, 1e3}},
        {tr("Capaciteit"), {QStringLiteral("F"), QStringLiteral("mF"), QStringLiteral("µF"), QStringLiteral("nF"), QStringLiteral("pF")}, {1, 1e-3, 1e-6, 1e-9, 1e-12}},
        {tr("Frequentie"), {QStringLiteral("Hz"), QStringLiteral("kHz"), QStringLiteral("MHz"), QStringLiteral("GHz")}, {1, 1e3, 1e6, 1e9}},
        {tr("Lengte"), {QStringLiteral("m"), QStringLiteral("cm"), QStringLiteral("mm"), QStringLiteral("km")}, {1, 1e-2, 1e-3, 1e3}},
        {tr("Tijd"), {QStringLiteral("s"), QStringLiteral("ms"), QStringLiteral("µs"), QStringLiteral("ns")}, {1, 1e-3, 1e-6, 1e-9}}
    };
    auto *page = new QWidget;
    Block schema = schemaBlock(ToolDiagramKind::Units);
    Block input = block(tr("Invoer"));
    auto *category = new QComboBox;
    category->setObjectName("unitCategory");
    for (const auto &set : sets)
        category->addItem(set.name);
    auto *from = new QComboBox;
    from->setObjectName("unitFrom");
    auto *to = new QComboBox;
    to->setObjectName("unitTo");
    auto *edit = field(QStringLiteral("1"));
    edit->setObjectName("unitValue");
    edit->setAccessibleName(tr("Waarde"));
    auto *grid = new QGridLayout;
    grid->setSpacing(6);
    grid->addWidget(fieldLabel(tr("Grootheid")), 0, 0);
    grid->addWidget(fieldLabel(tr("Waarde")), 0, 1);
    grid->addWidget(category, 1, 0);
    grid->addWidget(edit, 1, 1);
    grid->addWidget(fieldLabel(tr("Van")), 2, 0);
    grid->addWidget(fieldLabel(tr("Naar")), 2, 1);
    grid->addWidget(from, 3, 0);
    grid->addWidget(to, 3, 1);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    input.layout->addLayout(grid);
    input.layout->addStretch(1);

    Block info = block(tr("Formule"));
    info.layout->addWidget(formulaLabel(QStringLiteral("1 kΩ = 1000 Ω\n1 µF = 1000 nF\n1 k = 10³ · 1 m = 10⁻³")));
    auto *hint = noteLabel();
    hint->setProperty("toolHelp", true);
    hint->setText(tr("Kies een grootheid en twee eenheden."));
    info.layout->addWidget(hint);
    info.layout->addStretch(1);

    Block result = block(tr("Resultaat"));
    auto *output = label("", true);
    output->setObjectName("result0");
    auto *detail = noteLabel();
    detail->setObjectName("unitDetail");
    result.layout->addWidget(fieldLabel(tr("Uitkomst")));
    result.layout->addWidget(output);
    result.layout->addWidget(detail);
    result.layout->addStretch(1);
    placeBlocks(page, schema, input, info, result);
    auto fillUnits = [=](int cat, bool defaults) {
        const UnitSet &set = sets.at(cat);
        from->clear();
        to->clear();
        from->addItems(set.names);
        to->addItems(set.names);
        if (defaults) {
            if (cat == 0) {
                from->setCurrentIndex(1);
                to->setCurrentIndex(0);
            } else {
                from->setCurrentIndex(0);
                to->setCurrentIndex(1);
            }
        }
    };
    auto refresh = [=] {
        const int cat = category->currentIndex();
        const int fromIndex = from->currentIndex();
        const int toIndex = to->currentIndex();
        bool ok = false;
        const double value = parse(edit->text(), &ok);
        if (cat < 0 || cat >= sets.size() || fromIndex < 0 || toIndex < 0
            || fromIndex >= sets.at(cat).factors.size() || toIndex >= sets.at(cat).factors.size()
            || !ok || !std::isfinite(value) || value < 0) {
            output->setText("—");
            detail->setText(tr("Gebruik een getal."));
            return;
        }
        const UnitSet &set = sets.at(cat);
        const double converted = value * set.factors.at(fromIndex) / set.factors.at(toIndex);
        const QString text = number(converted) + " " + set.names.at(toIndex);
        output->setText(text);
        detail->setText(number(value) + " " + set.names.at(fromIndex) + " = " + text);
    };
    QObject::connect(category, &QComboBox::currentIndexChanged, page, [=] {
        fillUnits(category->currentIndex(), true);
        refresh();
    });
    QObject::connect(from, &QComboBox::currentIndexChanged, page, refresh);
    QObject::connect(to, &QComboBox::currentIndexChanged, page, refresh);
    QObject::connect(edit, &QLineEdit::textChanged, page, refresh);
    fillUnits(0, true);
    refresh();
    return page;
}

QWidget *sevensegment()
{
    auto *page = new QWidget;
    Block schema = block(tr("Schema"));
    auto *diagram = new ToolDiagram(ToolDiagramKind::SevenSegment);
    schema.layout->addWidget(diagram, 1);
    Block input = block(tr("Invoer"));
    auto *mode = new QComboBox;
    mode->setObjectName("segMode");
    mode->addItems({tr("Common cathode"), tr("Common anode")});
    auto *digit = new QComboBox;
    digit->setObjectName("segDigit");
    digit->addItems({QStringLiteral("0"), QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("3"),
        QStringLiteral("4"), QStringLiteral("5"), QStringLiteral("6"), QStringLiteral("7"),
        QStringLiteral("8"), QStringLiteral("9"), QStringLiteral("A"), QStringLiteral("b"),
        QStringLiteral("C"), QStringLiteral("d"), QStringLiteral("E"), QStringLiteral("F")});
    digit->setCurrentIndex(8);
    auto *dp = new QCheckBox(tr("Decimaalpunt"));
    dp->setObjectName("segDp");
    auto *grid = new QGridLayout;
    grid->setSpacing(6);
    grid->addWidget(fieldLabel(tr("Type")));
    grid->addWidget(mode);
    grid->addWidget(fieldLabel(tr("Teken")));
    grid->addWidget(digit);
    grid->addWidget(dp);
    input.layout->addLayout(grid);
    input.layout->addStretch(1);

    Block info = block(tr("Formule"));
    info.layout->addWidget(formulaLabel(QStringLiteral("a=bit0 … g=bit6 · dp=bit7\nCC: byte = segmentmask\nCA: byte = ~segmentmask")));
    auto *hint = noteLabel();
    hint->setProperty("toolHelp", true);
    hint->setText(tr("Elk segment is één bit in het byte."));
    info.layout->addWidget(hint);
    info.layout->addStretch(1);

    Block result = block(tr("Resultaat"));
    auto *output = label("", true);
    output->setObjectName("result0");
    auto *binary = label("", true);
    binary->setObjectName("result1");
    auto *detail = noteLabel();
    detail->setObjectName("segDetail");
    auto *results = new QGridLayout;
    results->setSpacing(6);
    results->addWidget(fieldLabel(tr("Byte")), 0, 0);
    results->addWidget(fieldLabel(tr("Binair")), 0, 1);
    results->addWidget(output, 1, 0);
    results->addWidget(binary, 1, 1);
    results->setColumnStretch(0, 1);
    results->setColumnStretch(1, 1);
    result.layout->addLayout(results);
    result.layout->addWidget(detail);
    result.layout->addStretch(1);
    placeBlocks(page, schema, input, info, result);
    auto refresh = [=] {
        static const int masks[16] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07,
            0x7F, 0x6F, 0x77, 0x7C, 0x39, 0x5E, 0x79, 0x71};
        const int lit = masks[digit->currentIndex()] | (dp->isChecked() ? 0x80 : 0);
        diagram->setSegments(lit);
        const int byte = mode->currentIndex() == 0 ? lit : ((~lit) & 0xFF);
        output->setText(QStringLiteral("0x") + QString::number(byte, 16).toUpper().rightJustified(2, '0'));
        binary->setText(QStringLiteral("0b") + QString::number(byte, 2).rightJustified(8, '0'));
        const QStringList names = {QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c"),
            QStringLiteral("d"), QStringLiteral("e"), QStringLiteral("f"), QStringLiteral("g"),
            QStringLiteral("dp")};
        QStringList litNames;
        for (int i = 0; i < names.size(); ++i)
            if (lit & (1 << i))
                litNames << names[i];
        detail->setText(litNames.isEmpty() ? tr("Geen segmenten")
            : tr("Segmenten: %1").arg(litNames.join(' ')));
    };
    QObject::connect(mode, &QComboBox::currentIndexChanged, page, refresh);
    QObject::connect(digit, &QComboBox::currentIndexChanged, page, refresh);
    QObject::connect(dp, &QCheckBox::toggled, page, refresh);
    refresh();
    return page;
}

QWidget *waveformpage()
{
    auto *page = new QWidget;
    Block schema = schemaBlock(ToolDiagramKind::RmsCrest);
    Block input = block(tr("Invoer"));
    auto *shape = new QComboBox;
    shape->setObjectName("waveShape");
    shape->addItems({tr("Sinus"), tr("Blok"), tr("Driehoek"), tr("Zaagtand")});
    input.layout->addWidget(fieldLabel(tr("Golfvorm")));
    input.layout->addWidget(shape);
    auto *value = field("10");
    value->setObjectName("waveValue");
    value->setAccessibleName(tr("Topwaarde (V)"));
    input.layout->addWidget(fieldLabel(tr("Topwaarde (V)")));
    input.layout->addWidget(value);
    input.layout->addStretch(1);

    Block info = block(tr("Formule"));
    info.layout->addWidget(formulaLabel(QStringLiteral("Vrms = Vpk / √2 · Vpk · Vpk / √3\nVgem = 2Vpk/π · Vpk · Vpk/2")));
    auto *hint = noteLabel();
    hint->setProperty("toolHelp", true);
    hint->setText(tr("Symmetrische golf om nul; het gemiddelde is gelijkgericht."));
    info.layout->addWidget(hint);
    info.layout->addStretch(1);

    Block result = block(tr("Resultaat"));
    auto *grid = new QGridLayout;
    grid->setSpacing(6);
    result.layout->addLayout(grid);
    const QStringList titles = {tr("RMS"), tr("Gem. gelijkgericht"), tr("Crestfactor"), tr("Vormfactor")};
    const QStringList units = {QStringLiteral("V"), QStringLiteral("V"), QStringLiteral("×"), QStringLiteral("×")};
    QList<QLabel *> displays;
    for (int i = 0; i < titles.size(); ++i) {
        auto *output = label("", true);
        output->setObjectName(QStringLiteral("result%1").arg(i));
        auto *caption = fieldLabel(titles[i]);
        grid->addWidget(caption, (i / 2) * 2, i % 2);
        grid->addWidget(output, (i / 2) * 2 + 1, i % 2);
        displays << output;
    }
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    auto *notice = noteLabel();
    notice->setObjectName("resultNote");
    result.layout->addWidget(notice);
    result.layout->addStretch(1);
    placeBlocks(page, schema, input, info, result);
    auto refresh = [=] {
        bool ok = false;
        const double peak = parse(value->text(), &ok);
        if (!ok || !std::isfinite(peak) || peak <= 0) {
            notice->setText(tr("Gebruik positieve getallen."));
            for (auto *display : displays)
                display->setText(QStringLiteral("—"));
            return;
        }
        double rms = peak, average = peak;
        if (shape->currentIndex() == 0) {
            rms = peak / std::sqrt(2.0);
            average = 2.0 * peak / std::acos(-1.0);
        } else if (shape->currentIndex() >= 2) {
            rms = peak / std::sqrt(3.0);
            average = peak / 2.0;
        }
        notice->setText(QString());
        displays[0]->setText(quantity(rms, units[0]));
        displays[1]->setText(quantity(average, units[1]));
        displays[2]->setText(quantity(peak / rms, units[2]));
        displays[3]->setText(quantity(rms / average, units[3]));
    };
    QObject::connect(shape, &QComboBox::currentTextChanged, page, refresh);
    QObject::connect(value, &QLineEdit::textChanged, page, refresh);
    refresh();
    return page;
}

QWidget *risetimepage()
{
    auto *page = new QWidget;
    Block schema = schemaBlock(ToolDiagramKind::RiseTime);
    Block input = block(tr("Invoer"));
    auto *mode = new QComboBox;
    mode->setObjectName("riseMode");
    mode->addItems({tr("Stijgtijd → bandbreedte"), tr("Bandbreedte → stijgtijd")});
    input.layout->addWidget(fieldLabel(tr("Richting")));
    input.layout->addWidget(mode);
    auto *valueLabel = fieldLabel(tr("Stijgtijd (ns)"));
    auto *value = field("3.5");
    value->setObjectName("riseValue");
    value->setAccessibleName(tr("Stijgtijd (ns)"));
    input.layout->addWidget(valueLabel);
    input.layout->addWidget(value);
    input.layout->addStretch(1);

    Block info = block(tr("Formule"));
    auto *formula = formulaLabel(QStringLiteral("BW = 0,35 / tr"));
    info.layout->addWidget(formula);
    auto *hint = noteLabel();
    hint->setProperty("toolHelp", true);
    hint->setText(QStringLiteral("10–90 % · BW × tr = 0,35"));
    info.layout->addWidget(hint);
    info.layout->addStretch(1);

    Block result = block(tr("Resultaat"));
    auto *caption = fieldLabel(tr("Bandbreedte"));
    auto *output = label("", true);
    output->setObjectName("result0");
    auto *notice = noteLabel();
    notice->setObjectName("resultNote");
    result.layout->addWidget(caption);
    result.layout->addWidget(output);
    result.layout->addWidget(notice);
    result.layout->addStretch(1);
    placeBlocks(page, schema, input, info, result);
    auto refresh = [=] {
        const bool toBandwidth = mode->currentIndex() == 0;
        valueLabel->setText(toBandwidth ? tr("Stijgtijd (ns)") : tr("Bandbreedte (MHz)"));
        caption->setText(toBandwidth ? tr("Bandbreedte") : tr("Stijgtijd"));
        formula->setText(toBandwidth ? QStringLiteral("BW = 0,35 / tr")
                                     : QStringLiteral("tr = 0,35 / BW"));
        bool ok = false;
        const double numberValue = parse(value->text(), &ok);
        if (!ok || !std::isfinite(numberValue) || numberValue <= 0) {
            output->setText(QStringLiteral("—"));
            notice->setText(tr("Gebruik positieve getallen."));
            return;
        }
        notice->setText(QString());
        if (toBandwidth)
            output->setText(quantity(0.35 / (numberValue * 1e-9), QStringLiteral("Hz")));
        else
            output->setText(quantity(0.35 / (numberValue * 1e6), QStringLiteral("s")));
    };
    QObject::connect(mode, &QComboBox::currentTextChanged, page, refresh);
    QObject::connect(value, &QLineEdit::textChanged, page, refresh);
    refresh();
    return page;
}

QWidget *eseriespair()
{
    auto *page = new QWidget;
    Block schema = schemaBlock(ToolDiagramKind::ESeriesPair);
    Block input = block(tr("Invoer"));
    auto *edit = field("1000");
    edit->setObjectName("pairTarget");
    edit->setAccessibleName(tr("Doelwaarde (Ω)"));
    input.layout->addWidget(fieldLabel(tr("Doelwaarde (Ω)")));
    input.layout->addWidget(edit);
    auto *series = new QComboBox;
    series->setObjectName("pairSeries");
    series->addItems({QStringLiteral("E6"), QStringLiteral("E12"), QStringLiteral("E24"), QStringLiteral("E96")});
    series->setCurrentIndex(2);
    input.layout->addWidget(fieldLabel(tr("Reeks")));
    input.layout->addWidget(series);
    input.layout->addStretch(1);

    Block info = block(tr("Formule"));
    info.layout->addWidget(formulaLabel(QStringLiteral("Rs = Ra + Rb · Rp = Ra × Rb / (Ra + Rb)")));
    auto *detail = noteLabel();
    detail->setObjectName("pairDetail");
    detail->setText(tr("Kies een reeks en een doelwaarde."));
    info.layout->addWidget(detail);
    info.layout->addStretch(1);

    Block result = block(tr("Resultaat"));
    auto *grid = new QGridLayout;
    grid->setSpacing(8);
    result.layout->addLayout(grid);
    const QStringList titles = {tr("Beste serie"), tr("Beste parallel"), tr("Afwijking serie"), tr("Afwijking parallel")};
    QList<QLabel *> displays;
    for (int i = 0; i < titles.size(); ++i) {
        auto *output = label("", true);
        output->setObjectName(QStringLiteral("result%1").arg(i));
        auto *caption = fieldLabel(titles[i]);
        output->setProperty("toolCompact", true);
        caption->setProperty("toolCompact", true);
        grid->addWidget(caption, i, 0);
        grid->addWidget(output, i, 1);
        displays << output;
    }
    grid->setColumnStretch(1, 1);
    result.layout->addStretch(1);
    placeBlocks(page, schema, input, info, result);
    const QList<QList<double>> tables = {
        {1.0, 1.5, 2.2, 3.3, 4.7, 6.8},
        {1.0, 1.2, 1.5, 1.8, 2.2, 2.7, 3.3, 3.9, 4.7, 5.6, 6.8, 8.2},
        {1.0, 1.1, 1.2, 1.3, 1.5, 1.6, 1.8, 2.0, 2.2, 2.4, 2.7, 3.0, 3.3, 3.6, 3.9, 4.3,
         4.7, 5.1, 5.6, 6.2, 6.8, 7.5, 8.2, 9.1},
        {1.00, 1.02, 1.05, 1.07, 1.10, 1.13, 1.15, 1.18, 1.21, 1.24, 1.27, 1.30, 1.33, 1.37,
         1.40, 1.43, 1.47, 1.50, 1.54, 1.58, 1.62, 1.65, 1.69, 1.74, 1.78, 1.82, 1.87, 1.91,
         1.96, 2.00, 2.05, 2.10, 2.15, 2.21, 2.26, 2.32, 2.37, 2.43, 2.49, 2.55, 2.61, 2.67,
         2.74, 2.80, 2.87, 2.94, 3.01, 3.09, 3.16, 3.24, 3.32, 3.40, 3.48, 3.57, 3.65, 3.74,
         3.83, 3.92, 4.02, 4.12, 4.22, 4.32, 4.42, 4.53, 4.64, 4.75, 4.87, 4.99, 5.11, 5.23,
         5.36, 5.49, 5.62, 5.76, 5.90, 6.04, 6.19, 6.34, 6.49, 6.65, 6.81, 6.98, 7.15, 7.32,
         7.50, 7.68, 7.87, 8.06, 8.25, 8.45, 8.66, 8.87, 9.09, 9.31, 9.53, 9.76}
    };
    auto refresh = [=] {
        bool ok = false;
        const double target = parse(edit->text(), &ok);
        if (!ok || !std::isfinite(target) || target <= 0) {
            for (auto *display : displays)
                display->setText(QStringLiteral("—"));
            detail->setText(tr("Gebruik een positieve waarde."));
            return;
        }
        const int decade = int(std::floor(std::log10(target)));
        QList<double> candidates;
        const auto &table = tables.at(series->currentIndex());
        for (int d = decade - 2; d <= decade + 2; ++d)
            for (double mantissa : table)
                candidates << mantissa * std::pow(10., d);
        double bestSeries = 0, bestParallel = 0, bestSeriesError = 1e9, bestParallelError = 1e9;
        double seriesA = 0, seriesB = 0, parallelA = 0, parallelB = 0;
        for (int i = 0; i < candidates.size(); ++i) {
            for (int j = i; j < candidates.size(); ++j) {
                const double a = candidates[i], b = candidates[j];
                const double seriesValue = a + b;
                const double parallelValue = a * b / (a + b);
                const double seriesError = std::abs(seriesValue - target) / target;
                const double parallelError = std::abs(parallelValue - target) / target;
                if (seriesError < bestSeriesError) {
                    bestSeriesError = seriesError; seriesA = a; seriesB = b; bestSeries = seriesValue;
                }
                if (parallelError < bestParallelError) {
                    bestParallelError = parallelError; parallelA = a; parallelB = b; bestParallel = parallelValue;
                }
            }
        }
        displays[0]->setText(quantity(seriesA, "Ω") + " + " + quantity(seriesB, "Ω"));
        displays[1]->setText(quantity(parallelA, "Ω") + " ∥ " + quantity(parallelB, "Ω"));
        const double seriesErrorPercent = std::abs(bestSeries - target) / target * 100;
        const double parallelErrorPercent = std::abs(bestParallel - target) / target * 100;
        displays[2]->setText(number(seriesErrorPercent < 1e-9 ? 0.0 : seriesErrorPercent) + " %");
        displays[3]->setText(number(parallelErrorPercent < 1e-9 ? 0.0 : parallelErrorPercent) + " %");
        detail->setText(tr("Combinatie van twee standaardwaarden."));
    };
    QObject::connect(edit, &QLineEdit::textChanged, page, refresh);
    QObject::connect(series, &QComboBox::currentTextChanged, page, refresh);
    refresh();
    return page;
}

QWidget *temperaturepage()
{
    auto *page = new QWidget;
    Block schema = schemaBlock(ToolDiagramKind::TemperatureSensor);
    Block input = block(tr("Invoer"));
    auto *type = new QComboBox;
    type->setObjectName("sensorType");
    type->addItems({QStringLiteral("PT100"), QStringLiteral("PT1000"), QStringLiteral("NTC 10k")});
    input.layout->addWidget(fieldLabel(tr("Soort")));
    input.layout->addWidget(type);
    auto *direction = new QComboBox;
    direction->setObjectName("sensorDir");
    direction->addItems({tr("Weerstand → temperatuur"), tr("Temperatuur → weerstand")});
    input.layout->addWidget(fieldLabel(tr("Richting")));
    input.layout->addWidget(direction);
    auto *valueLabel = fieldLabel(tr("Weerstand (Ω)"));
    auto *value = field("100");
    value->setObjectName("sensorValue");
    value->setAccessibleName(tr("Weerstand (Ω)"));
    input.layout->addWidget(valueLabel);
    input.layout->addWidget(value);
    input.layout->addStretch(1);

    Block info = block(tr("Formule"));
    auto *formula = formulaLabel(QStringLiteral("Pt: R = R0 × (1 + 0,00385 × T)\nT = (R / R0 − 1) / 0,00385"));
    info.layout->addWidget(formula);
    auto *hint = noteLabel();
    hint->setProperty("toolHelp", true);
    hint->setText(tr("Kies een sensor en een richting."));
    info.layout->addWidget(hint);
    info.layout->addStretch(1);

    Block result = block(tr("Resultaat"));
    auto *caption = fieldLabel(tr("Temperatuur"));
    auto *output = label("", true);
    output->setObjectName("result0");
    auto *detail = noteLabel();
    detail->setObjectName("resultNote");
    result.layout->addWidget(caption);
    result.layout->addWidget(output);
    result.layout->addWidget(detail);
    result.layout->addStretch(1);
    placeBlocks(page, schema, input, info, result);
    auto refresh = [=] {
        const int kind = type->currentIndex();
        const bool toTemperature = direction->currentIndex() == 0;
        const bool ntc = kind == 2;
        valueLabel->setText(toTemperature ? tr("Weerstand (Ω)") : tr("Temperatuur (°C)"));
        value->setAccessibleName(valueLabel->text());
        caption->setText(toTemperature ? tr("Temperatuur") : tr("Weerstand"));
        formula->setText(ntc
            ? QStringLiteral("R = R25 × e^(β × (1/T − 1/298,15))\nT = 1 / (1/298,15 + ln(R/R25)/β) − 273,15")
            : QStringLiteral("Pt: R = R0 × (1 + 0,00385 × T)\nT = (R / R0 − 1) / 0,00385"));
        bool ok = false;
        const double x = parse(value->text(), &ok);
        double answer = 0;
        bool valid = ok && std::isfinite(x);
        if (valid && ntc) {
            const double r25 = 10000.0, beta = 3950.0, t25 = 298.15;
            if (toTemperature) {
                valid = x > 0;
                if (valid) answer = 1.0 / (1.0 / t25 + std::log(x / r25) / beta) - 273.15;
            } else {
                valid = x > -273.15;
                if (valid) answer = r25 * std::exp(beta * (1.0 / (x + 273.15) - 1.0 / t25));
            }
        } else if (valid) {
            const double r0 = kind == 0 ? 100.0 : 1000.0;
            if (toTemperature) {
                valid = x > 0;
                if (valid) answer = (x / r0 - 1.0) / 0.00385;
            } else {
                valid = x > -273.15;
                if (valid) answer = r0 * (1.0 + 0.00385 * x);
            }
        }
        if (!valid) {
            output->setText(QStringLiteral("—"));
            detail->setText(tr("Gebruik een geldige waarde."));
            return;
        }
        detail->setText(ntc ? QStringLiteral("R25 = 10 kΩ · β = 3950 K")
            : (kind == 0 ? QStringLiteral("R0 = 100 Ω · α = 0,00385 /°C")
                         : QStringLiteral("R0 = 1000 Ω · α = 0,00385 /°C")));
        output->setText(quantity(answer, toTemperature ? QStringLiteral("°C") : QStringLiteral("Ω")));
    };
    QObject::connect(type, &QComboBox::currentTextChanged, page, refresh);
    QObject::connect(direction, &QComboBox::currentTextChanged, page, refresh);
    QObject::connect(value, &QLineEdit::textChanged, page, refresh);
    refresh();
    return page;
}

// Keep the menu order, calculator and schematic together.
struct BenchTool {
    ToolDiagramKind diagram;
    Calculator spec;
};

QList<BenchTool> benchTools()
{
    return {
        {ToolDiagramKind::TPad, {tr("T-verzwakker"), QStringLiteral("K = 10^(A/20) · Rs = Z₀(K−1)/(K+1)\nRp = 2Z₀K/(K²−1)"),
            {{"Z₀ (Ω)", "50"}, {"A (dB)", "6"}},
            {"Rs × 2", "Rp"}, {"Ω", "Ω"},
            [](const Values &v) -> Values {
                const double k = std::pow(10., v[1]/20);
                return {v[0]*(k-1)/(k+1), 2*v[0]*k/(k*k-1)};
            }, {},
            tr("Gelijke bron- en belastingsimpedantie. Rs is de waarde per serieweerstand.")}},
        {ToolDiagramKind::PiPad, {tr("π-verzwakker"), QStringLiteral("K = 10^(A/20) · Rp = Z₀(K+1)/(K−1)\nRs = Z₀(K²−1)/(2K)"),
            {{"Z₀ (Ω)", "50"}, {"A (dB)", "6"}},
            {"Rp × 2", "Rs"}, {"Ω", "Ω"},
            [](const Values &v) -> Values {
                const double k = std::pow(10., v[1]/20);
                return {v[0]*(k+1)/(k-1), v[0]*(k*k-1)/(2*k)};
            }, {},
            tr("Gelijke impedanties. Rp is de waarde per parallelweerstand.")}},
        {ToolDiagramKind::StandingWave, {tr("Reflectie / SWR"), QStringLiteral("ρ = |(RL − Z₀)/(RL + Z₀)|\nSWR = (1 + ρ)/(1 − ρ)"),
            {{"Z₀ (Ω)", "50"}, {"RL (Ω)", "75"}},
            {"|Γ|", "SWR", tr("Gereflecteerd")}, {"×", "×", "%"},
            [](const Values &v) -> Values {
                const double r = std::abs(v[1]-v[0])/(v[1]+v[0]);
                return {r, (1+r)/(1-r), 100*r*r};
            }, {},
            tr("Voor een zuiver ohmse belasting. Het percentage betreft het gereflecteerde vermogen.")}},
        {ToolDiagramKind::RfPower, {tr("RF-vermogen / dBm"), QStringLiteral("dBm = 10 log₁₀(P / 1 mW)\nUrms = √(P R) · Upp = 2√2 Urms"),
            {{"P (mW)", "10"}, {"R (Ω)", "50"}},
            {tr("Vermogensniveau"), "Urms", "Upp"}, {"dBm", "V", "V"},
            [](const Values &v) -> Values {
                const double u = std::sqrt(v[0]*v[1]/1000);
                return {10*std::log10(v[0]), u, 2*std::sqrt(2.)*u};
            }, {},
            tr("Sinusspanning over de opgegeven belasting.")}},
        {ToolDiagramKind::QuarterWave, {tr("λ/4-aanpassing"), QStringLiteral("Zt = √(Z₀ RL) · ℓ = c VF / (4f)"),
            {{"Z₀ (Ω)", "50"}, {"RL (Ω)", "100"}, {"f (MHz)", "100"}, {"VF", "0.66"}},
            {"Zt", "ℓ"}, {"Ω", "m"},
            [](const Values &v) -> Values {
                if (v[3] > 1) return {};
                return {std::sqrt(v[0]*v[1]), 299792458.*v[3]/(4e6*v[2])};
            }, tr("VF mag maximaal 1 zijn."),
            tr("Kwartgolftransformator voor een reële belasting. VF is de verkortingsfactor.")}},
        {ToolDiagramKind::CoaxLine, {tr("Coaxkabel"), QStringLiteral("Z₀ ≈ 60 ln(D/d) / √εr · VF = 1/√εr\nt = ℓ / (c VF)"),
            {{"d (mm)", "1"}, {"D (mm)", "3.5"}, {"εr", "2.25"}, {"ℓ (m)", "10"}},
            {"Z₀", "VF", tr("Looptijd")}, {"Ω", "×", "s"},
            [](const Values &v) -> Values {
                if (v[1] <= v[0] || v[2] < 1) return {};
                const double vf = 1/std::sqrt(v[2]);
                return {60*vf*std::log(v[1]/v[0]), vf, v[3]/(299792458.*vf)};
            }, tr("Kies D groter dan d en εr ≥ 1."),
            tr("d is de diameter van de binnenader en D de binnendiameter van de afscherming.")}},
        {ToolDiagramKind::CapPair, {tr("C-serie/parallel"), QStringLiteral("Cs = C₁C₂ / (C₁ + C₂) · Cp = C₁ + C₂"),
            {{"C₁ (nF)", "100"}, {"C₂ (nF)", "100"}},
            {tr("Serie"), "Parallel"}, {"F", "F"},
            [](const Values &v) -> Values {
                return {1e-9/(1/v[0]+1/v[1]), (v[0]+v[1])*1e-9};
            }, {},
            tr("Twee ideale condensatoren.")}},
        {ToolDiagramKind::CoilPair, {tr("L-serie/parallel"), QStringLiteral("Ls = L₁ + L₂ · Lp = L₁L₂ / (L₁ + L₂)"),
            {{"L₁ (µH)", "100"}, {"L₂ (µH)", "100"}},
            {tr("Serie"), "Parallel"}, {"H", "H"},
            [](const Values &v) -> Values {
                return {(v[0]+v[1])*1e-6, 1e-6/(1/v[0]+1/v[1])};
            }, {},
            tr("Voor spoelen zonder magnetische koppeling.")}},
        {ToolDiagramKind::StarDelta, {tr("Ster naar driehoek"), QStringLiteral("S = RA RB + RB RC + RC RA\nRAB = S / RC · RBC = S / RA · RCA = S / RB"),
            {{"RA (Ω)", "100"}, {"RB (Ω)", "200"}, {"RC (Ω)", "300"}},
            {"RAB", "RBC", "RCA"}, {"Ω", "Ω", "Ω"},
            [](const Values &v) -> Values {
                const double s = v[0]*v[1]+v[1]*v[2]+v[2]*v[0];
                return {s/v[2], s/v[0], s/v[1]};
            }, {},
            tr("De klemmen A, B en C blijven gelijk.")}},
        {ToolDiagramKind::DeltaStar, {tr("Driehoek naar ster"), QStringLiteral("S = RAB + RBC + RCA\nRA = RAB RCA / S · RB = RAB RBC / S · RC = RBC RCA / S"),
            {{"RAB (Ω)", "300"}, {"RBC (Ω)", "300"}, {"RCA (Ω)", "300"}},
            {"RA", "RB", "RC"}, {"Ω", "Ω", "Ω"},
            [](const Values &v) -> Values {
                const double s = v[0]+v[1]+v[2];
                return {v[0]*v[2]/s, v[0]*v[1]/s, v[1]*v[2]/s};
            }, {},
            tr("De klemmen A, B en C blijven gelijk.")}},
        {ToolDiagramKind::Drift, {tr("Weerstandsdrift"), QStringLiteral("δ = tol / 100 + |α ΔT| × 10⁻⁶\nRmin,max = R (1 ± δ)"),
            {{"R (Ω)", "1000"}, {"tol (%)", "1", true}, {"|α| (ppm/K)", "50", true}, {"|ΔT| (K)", "40", true}},
            {"Rmin", "Rmax", "± δ"}, {"Ω", "Ω", "%"},
            [](const Values &v) -> Values {
                const double d = v[1]/100 + v[2]*v[3]*1e-6;
                if (d >= 1) return {};
                return {v[0]*(1-d), v[0]*(1+d), 100*d};
            }, tr("De totale afwijking moet kleiner zijn dan 100%."),
            tr("Maximale afwijking door tolerantie en lineaire temperatuurdrift samen.")}},
        {ToolDiagramKind::Johnson, {tr("Thermische ruis"), QStringLiteral("Un = √(4 k T R B) · Pn = k T B"),
            {{"R (Ω)", "1000"}, {"T (K)", "300"}, {"B (kHz)", "20"}},
            {"Un (RMS)", "Pn"}, {"V", "W"},
            [](const Values &v) -> Values {
                const double p = 1.380649e-23*v[1]*v[2]*1e3;
                return {std::sqrt(4*v[0]*p), p};
            }, {},
            tr("Openklemspanning en beschikbaar ruisvermogen bij aanpassing. B is de ruisbandbreedte.")}},
        {ToolDiagramKind::Enob, {"ADC / ENOB", QStringLiteral("ENOB = (SINAD − 1,76) / 6,02\nSNRideal = 6,02 N + 1,76"),
            {{"SINAD (dB)", "62"}, {"N (bit)", "12"}},
            {"ENOB", "SNR (N)"}, {"bit", "dB"},
            [](const Values &v) -> Values {
                if (v[1] != std::floor(v[1])) return {};
                return {(v[0]-1.76)/6.02, 6.02*v[1]+1.76};
            }, tr("Gebruik een geheel aantal bits."),
            tr("Voor een sinus op volle schaal. N is de nominale ADC-resolutie.")}},
        {ToolDiagramKind::Jitter, {tr("Klokjitter"), QStringLiteral("SNRj = −20 log₁₀(2π f σt)\nσφ = 360° f σt"),
            {{"f (MHz)", "10"}, {"σt (ps)", "10"}},
            {"SNRj", "σφ"}, {"dB", "°"},
            [](const Values &v) -> Values {
                const double j = v[0]*v[1]*1e-6;
                return {-20*std::log10(2*std::acos(-1.)*j), 360*j};
            }, {},
            tr("SNR-limiet voor een sinus bij kleine RMS-tijdfouten.")}},
        {ToolDiagramKind::Aliasing, {tr("Aliasfrequentie"), QStringLiteral("fa = |f − round(f / fs) fs|"),
            {{"f (kHz)", "750"}, {"fs (kS/s)", "1000"}},
            {"Alias", "Nyquist"}, {"Hz", "Hz"},
            [](const Values &v) -> Values {
                return {std::abs(std::remainder(v[0],v[1]))*1000, v[1]*500};
            }, {},
            tr("Eerste Nyquistzone bij reële bemonstering.")}},
        {ToolDiagramKind::Pwm, {tr("PWM-puls"), QStringLiteral("D = D% / 100 · Ton = D / f · Toff = (1 − D) / f\nUgem = D U · Urms = U √D"),
            {{"f (kHz)", "10"}, {"D (%)", "25", true}, {"U (V)", "5"}},
            {"Ton", "Toff", tr("Ugem"), "Urms"}, {"s", "s", "V", "V"},
            [](const Values &v) -> Values {
                const double d = v[1]/100;
                if (d > 1) return {};
                return {d/(v[0]*1000), (1-d)/(v[0]*1000), d*v[2], std::sqrt(d)*v[2]};
            }, tr("D mag maximaal 100% zijn."),
            tr("Ideale pulsen tussen 0 V en U.")}},
        {ToolDiagramKind::Timer, {"Timer / ARR", QStringLiteral("N = round(fclk / (P f)) · ARR = N − 1\nf_out = fclk / (P N)"),
            {{"fclk (MHz)", "16"}, {"P", "8"}, {"f (Hz)", "1000"}},
            {"PSC", "ARR", "f_out", tr("Fout")}, {"counts", "counts", "Hz", "%"},
            [](const Values &v) -> Values {
                const double clock = v[0]*1e6/v[1];
                const double n = std::round(clock/v[2]);
                if (v[1] != std::floor(v[1]) || v[1] > 65536 || n < 1 || n > 65536) return {};
                return {v[1]-1, n-1, clock/n, 100*(clock/n-v[2])/v[2]};
            }, tr("Kies een gehele deler en 1 tot 65536 tellen."),
            tr("16-bit opteller met PSC = P − 1. P is de gehele klokdeler.")}},
        {ToolDiagramKind::Uart, {tr("UART-baudrate"), QStringLiteral("N = round(fclk / (16 baud))\nUBRR = N − 1 · baud′ = fclk / (16 N)"),
            {{"fclk (MHz)", "16"}, {"baud", "9600"}},
            {"UBRR", "baud′", tr("Fout")}, {"counts", "Bd", "%"},
            [](const Values &v) -> Values {
                const double clock = v[0]*1e6/16;
                const double n = std::round(clock/v[1]);
                if (n < 1 || n > 4096) return {};
                return {n-1, clock/n, 100*(clock/n-v[1])/v[1]};
            }, tr("UBRR valt buiten 0–4095."),
            tr("AVR in normale asynchrone modus met 16× oversampling en 12-bit UBRR.")}},
        {ToolDiagramKind::Capture, {tr("Opnameduur"), QStringLiteral("T = N / fs · Δt = 1 / fs"),
            {{"fs (MS/s)", "25"}, {"N", "65536"}},
            {tr("Opnameduur"), "Δt"}, {"s", "s"},
            [](const Values &v) -> Values {
                if (v[1] != std::floor(v[1])) return {};
                return {v[1]/(v[0]*1e6), 1/(v[0]*1e6)};
            }, tr("N moet een geheel getal zijn."),
            tr("N samples per kanaal, zonder dode tijd.")}},
        {ToolDiagramKind::FftBins, {tr("FFT-resolutie"), QStringLiteral("Δf = fs / N · k = round(f / Δf) · fk = k Δf"),
            {{"fs (kS/s)", "1024"}, {"N", "4096"}, {"f (kHz)", "10", true}},
            {"Δf", "k", "fk"}, {"Hz", "counts", "Hz"},
            [](const Values &v) -> Values {
                if (v[1] < 2 || v[1] != std::floor(v[1]) || v[2] > v[0]/2) return {};
                const double step = v[0]*1000/v[1];
                const double bin = std::min(std::floor(v[1]/2),std::round(v[2]*1000/step));
                return {step, bin, bin*step};
            }, tr("Gebruik een gehele N ≥ 2 en f ≤ fs/2."),
            tr("Dichtstbijzijnde FFT-bin zonder nulopvulling. Het venster bepaalt de piekbreedte.")}},
        {ToolDiagramKind::PhaseDelay, {tr("Fase uit tijd"), QStringLiteral("φ = 360° f Δt · T = 1 / f"),
            {{"f (kHz)", "1"}, {"Δt (µs)", "250", true}},
            {"φ", "T"}, {"°", "s"},
            [](const Values &v) -> Values {
                return {0.36*v[0]*v[1], 0.001/v[0]};
            }, {},
            tr("Faseachterstand zonder begrenzing tot één periode.")}},
        {ToolDiagramKind::RlStep, {tr("RL-staprespons"), QStringLiteral("τ = L / R · I(t) = U/R (1 − exp(−t/τ))"),
            {{"R (Ω)", "10"}, {"L (mH)", "10"}, {"U (V)", "5"}, {"t (ms)", "1", true}},
            {"τ", "I(t)", "I∞"}, {"s", "A", "A"},
            [](const Values &v) -> Values {
                const double tau = 1e-3*v[1]/v[0];
                const double i = v[2]/v[0];
                return {tau, -i*std::expm1(-0.001*v[3]/tau), i};
            }, {},
            tr("Spanningsstap bij nul beginstroom. R omvat de wikkelweerstand.")}},
        {ToolDiagramKind::MagneticEnergy, {tr("Spoelenergie"), QStringLiteral("E = ½ L I² · |U| = L |ΔI| / Δt"),
            {{"L (µH)", "100"}, {"I (A)", "2"}, {"Δt (µs)", "10"}},
            {"E", "|U|"}, {"J", "V"},
            [](const Values &v) -> Values {
                return {0.5e-6*v[0]*v[1]*v[1], v[0]*v[1]/v[2]};
            }, {},
            tr("Ideale spoel met lineaire stroomafname van I tot nul in Δt.")}},
        {ToolDiagramKind::Esr, {tr("Condensator-ESR"), QStringLiteral("P = Irms² ESR · Uesr = Irms ESR\n|Z| = √(ESR² + (1 / (2πfC))²)"),
            {{"C (µF)", "100"}, {"ESR (mΩ)", "50"}, {"Irms (A)", "2"}, {"f (kHz)", "100"}},
            {"P", "Uesr", "|Z|"}, {"W", "V", "Ω"},
            [](const Values &v) -> Values {
                const double r = v[1]*1e-3;
                return {v[2]*v[2]*r, v[2]*r, std::hypot(r, 1000/(2*std::acos(-1.)*v[0]*v[3]))};
            }, {},
            tr("Sinusvormige rimpelstroom. De parasitaire inductie is verwaarloosd.")}}
    };
}
} // namespace

QWidget *makeToolset(QWidget *parent, std::function<void()> closePage)
{
    auto *page = new QWidget(parent);
    page->setObjectName("toolsetPage");
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(kInstrumentMargins);
    layout->setSpacing(kInstrumentSpacing);
    auto *header = new InstrumentHeader("Toolset", "toolset", tr("Sluiten"), page);
    QObject::connect(header->closeButton(), &QPushButton::clicked, page, closePage);
    layout->addWidget(header);

    auto *viewStack = new QStackedWidget;
    viewStack->setObjectName("toolViews");
    layout->addWidget(viewStack, 1);

    auto *menuPage = new QWidget;
    menuPage->setObjectName("toolMenu");
    auto *menuLayout = new QVBoxLayout(menuPage);
    menuLayout->setContentsMargins(0, 0, 0, 0);
    auto *menuCard = new QFrame;
    menuCard->setProperty("instrumentCard", true);
    auto *menuCardLayout = new QVBoxLayout(menuCard);
    menuCardLayout->setContentsMargins(kInstrumentMargins);
    menuCardLayout->setSpacing(kInstrumentSpacing);
    auto *search = new QLineEdit;
    search->setObjectName("toolSearch");
    search->setPlaceholderText(tr("Zoek in de toolset…"));
    search->setClearButtonEnabled(true);
    auto *count = new QLabel;
    auto *filterRow = new QHBoxLayout;
    filterRow->addWidget(search, 1);
    filterRow->addWidget(count);
    menuCardLayout->addLayout(filterRow);
    auto *keys = new QGridLayout;
    keys->setHorizontalSpacing(8);
    keys->setVerticalSpacing(5);
    menuCardLayout->addLayout(keys);
    menuCardLayout->addStretch(1);
    menuLayout->addWidget(menuCard, 1);
    viewStack->addWidget(menuPage);

    auto *toolPage = new QWidget;
    toolPage->setObjectName("toolView");
    auto *toolLayout = new QVBoxLayout(toolPage);
    toolLayout->setContentsMargins(0, 0, 0, 0);
    toolLayout->setSpacing(6);
    auto *backRow = new QHBoxLayout;
    backRow->setSpacing(10);
    auto *back = new QPushButton(tr("Terug naar menu"));
    back->setObjectName("toolBack");
    back->setMinimumHeight(34);
    auto *title = new QLabel;
    title->setObjectName("toolTitle");
    title->setProperty("cls", "cardTitle");
    backRow->addWidget(back);
    backRow->addWidget(title);
    backRow->addStretch(1);
    toolLayout->addLayout(backRow);
    auto *contentCard = new QFrame;
    contentCard->setProperty("instrumentCard", true);
    contentCard->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    auto *contentLayout = new QVBoxLayout(contentCard);
    contentLayout->setContentsMargins(kInstrumentMargins);
    contentLayout->setSpacing(kInstrumentSpacing);
    auto *pages = new QStackedWidget;
    pages->setObjectName("toolPages");
    contentLayout->addWidget(pages);
    toolLayout->addWidget(contentCard);
    toolLayout->addStretch(1);
    viewStack->addWidget(toolPage);
    QObject::connect(back, &QPushButton::clicked, viewStack, [=] { viewStack->setCurrentWidget(menuPage); });
    // Only the active tool determines the preferred height of the card.
    auto fitPage = [pages] {
        if (auto *current = pages->currentWidget())
            pages->setMaximumHeight(qMax(600, current->sizeHint().height()));
    };
    QObject::connect(pages, &QStackedWidget::currentChanged, page, fitPage);
    auto add = [=](const QString &name, QWidget *widget) {
        const int i = pages->addWidget(widget);
        auto *diagram = static_cast<ToolDiagram *>(widget->findChild<QWidget *>("toolDiagram"));
        auto *key = new ToolKey(name, diagram->kind());
        key->setObjectName(QStringLiteral("toolKey%1").arg(i));
        key->setProperty("pageSelector", true);
        key->setProperty("searchName", name);
        keys->addWidget(key, i / 6, i % 6);
        QObject::connect(key, &QPushButton::clicked, page, [=] {
            title->setText(name);
            pages->setCurrentIndex(i);
            viewStack->setCurrentWidget(toolPage);
        });
    };
    const QList<Calculator> tools = {
        {tr("Wet van Ohm"),"I = U / R      ·      P = U × I",
            {{"U (V)","12"},{"R (Ω)","1000"}}, {tr("Stroom"),tr("Vermogen")}, {"A","W"},
            [](const Values &v) -> Values { return {v[0]/v[1],v[0]*v[0]/v[1]}; }},
        {tr("Spanningsdeler"),"U₂ = U × R₂ / (R₁ + R₂)",
            {{"U (V)","5"},{"R₁ (Ω)","1000"},{"R₂ (Ω)","2000"}}, {tr("Onbelaste uitgang"),tr("Stroom")}, {"V","A"},
            [](const Values &v) -> Values { double i = v[0]/(v[1]+v[2]); return {i*v[2],i}; }},
        {tr("Ledweerstand"),"R = (U − Vf) / I",
            {{tr("Voeding (V)"),"5"},{"Vf (V)","2"},{"I (mA)","10"}}, {tr("Weerstand"),tr("Vermogen in R")}, {"Ω","W"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1]) return {};
                double i = v[2]/1000;
                return {(v[0]-v[1])/i,(v[0]-v[1])*i};
            }},
        {tr("RC-filter"),"τ = R × C      ·      f = 1 / (2π × τ)",
            {{"R (Ω)","1000"},{"C (nF)","100"}}, {tr("Kantelfrequentie"),tr("Tijdconstante")}, {"Hz","s"},
            [](const Values &v) -> Values { double t = v[0]*v[1]*1e-9; return {1/(2*std::acos(-1.)*t),t}; }},
        {tr("Weerstanden"),"Rₛ = R₁ + R₂      ·      Rₚ = R₁ × R₂ / Rₛ",
            {{"R₁ (Ω)","1000"},{"R₂ (Ω)","1000"}}, {tr("Serie"),tr("Parallel")}, {"Ω","Ω"},
            [](const Values &v) -> Values { return {v[0]+v[1],1/(1/v[0]+1/v[1])}; }},
        {tr("LM317"),"Uuit = 1,25 × (1 + R₂ / R₁)",
            {{"R₁ (Ω)","240"},{"R₂ (Ω)","720"}}, {tr("Uitgang"),tr("Delersstroom")}, {"V","A"},
            [](const Values &v) -> Values { return {1.25*(1+v[1]/v[0]),1.25/v[0]}; }},
        {tr("555 astabiel"),"f = 1,44 / ((R₁ + 2 × R₂) × C)",
            {{"R₁ (kΩ)","10"},{"R₂ (kΩ)","10"},{"C (nF)","100"}}, {tr("Frequentie"),tr("Duty")}, {"Hz","%"},
            [](const Values &v) -> Values {
                double t = (v[0]+2*v[1])*1e3*v[2]*1e-9;
                return {1.44/t,(v[0]+v[1])/(v[0]+2*v[1])*100};
            }},
        {tr("555 monostabiel"),"t = 1,1 × R × C",
            {{"R (kΩ)","100"},{"C (nF)","10"}}, {tr("Puls")}, {"s"},
            [](const Values &v) -> Values { return {1.1*v[0]*1e3*v[1]*1e-9}; }},
        {tr("Zener"),"R = (Uin − Uz) / (Iz + Ilast)",
            {{tr("Ingang (V)"),"12"},{"Uz (V)","5.1"},{"Iz (mA)","5"},{"Ilast (mA)","10"}},
            {tr("Weerstand"),tr("Vermogen in R"),tr("Zenervermogen")}, {"Ω","W","W"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1]) return {};
                double i = (v[2]+v[3])/1000;
                return {(v[0]-v[1])/i,(v[0]-v[1])*i,v[1]*v[2]/1000};
            }, tr("De ingang moet hoger zijn dan de zenerspanning.")},
        {tr("78xx-koeling"),"P = (Uin − Uuit) × I      ·      η = Uuit / Uin",
            {{tr("Ingang (V)"),"12"},{"Uitgang (V)","5"},{"I (A)","0.5"}},
            {tr("Dissipatie"),tr("Rendement")}, {"W","%"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1]) return {};
                return {(v[0]-v[1])*v[2],v[1]/v[0]*100};
            }, tr("De ingang moet hoger zijn dan de uitgang.")},
        {tr("Transistorbasis"),"Ib = Ic / hFE      ·      Rb = (Uin − Ube) / Ib",
            {{tr("Ingang (V)"),"5"},{"Ube (V)","0.7"},{"Ic (mA)","100"},{"hFE","100"}},
            {tr("Basisstroom"),tr("Basisweerstand")}, {"A","Ω"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1]) return {};
                double ib = v[2]/1000/v[3];
                return {ib,(v[0]-v[1])/ib};
            }, tr("De ingang moet hoger zijn dan Ube.")},
        {tr("Reactantie"),"Xc = 1 / (2π × f × C)      ·      Xl = 2π × f × L",
            {{"f (Hz)","1000"},{"C (nF)","100"},{"L (mH)","10"}}, {tr("Xc"),tr("Xl")}, {"Ω","Ω"},
            [](const Values &v) -> Values {
                double w = 2*std::acos(-1.)*v[0];
                return {1/(w*v[1]*1e-9),w*v[2]*1e-3};
            }},
        {tr("Transformator"),"Us = Up × Ns / Np      ·      Is = Us / R\nS = Us × Is",
            {{tr("Primair (V)"),"230"},{"Np","1000"},{"Ns","100"},{"Belasting (Ω)","12"}},
            {tr("Secundair"),tr("Stroom"),tr("Vermogen")}, {"V","A","VA"},
            [](const Values &v) -> Values {
                double us = v[0]*v[2]/v[1];
                double is = us/v[3];
                return {us,is,us*is};
            }},
        {tr("Antenne"),"λ = 300 × vf / f      ·      λ/4 en λ/2",
            {{"f (MHz)","100"},{"Verkorting","0.95"}}, {tr("Kwartgolf"),tr("Halvegolf")}, {"m","m"},
            [](const Values &v) -> Values {
                double lambda = 300*v[1]/v[0];
                return {lambda/4,lambda/2};
            }},
        {tr("Accu"),"t = C / I / η",
            {{tr("Capaciteit (mAh)"),"2000"},{"I (mA)","500"},{"Rendement (%)","80"}},
            {tr("Laadtijd"),tr("Laadstroom")}, {"h","A"},
            [](const Values &v) -> Values { return {v[0]/v[1]/(v[2]/100),v[1]/1000}; }},
        {tr("Leds in serie"),"R = (U − n × Vf) / I",
            {{tr("Voeding (V)"),"12"},{"Vf (V)","2"},{"Aantal","3"},{"I (mA)","20"}},
            {tr("Weerstand"),tr("Vermogen in R")}, {"Ω","W"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1]*v[2]) return {};
                double i = v[3]/1000;
                return {(v[0]-v[1]*v[2])/i,(v[0]-v[1]*v[2])*i};
            }, tr("De voeding moet hoger zijn dan de leds samen.")},
        {tr("Wheatstone"),"Rx = R₂ × R₃ / R₁",
            {{"R₁ (Ω)","1000"},{"R₂ (Ω)","2000"},{"R₃ (Ω)","1000"}}, {tr("Onbekende"),tr("Verhouding")}, {"Ω","×"},
            [](const Values &v) -> Values { return {v[1]*v[2]/v[0],v[1]/v[0]}; }},
        {tr("Opamp"),"Ainv = −Rf / Rin      ·      Aniet = 1 + Rf / Rin",
            {{"Rin (kΩ)","10"},{"Rf (kΩ)","100"}}, {tr("Inverterend"),tr("Niet-inverterend")}, {"×","×"},
            [](const Values &v) -> Values { return {-v[1]/v[0],1+v[1]/v[0]}; }},
        {tr("Sporenbreedte"),"IPC-2221, buitenlaag: A = (I / (0,048 × ΔT^0,44))^(1/0,725)",
            {{"I (A)","1"},{"ΔT (°C)","10"},{"Koper (µm)","35"}}, {tr("Breedte")}, {"m"},
            [](const Values &v) -> Values {
                double area = std::pow(v[0]/(0.048*std::pow(v[1],0.44)),1/0.725);
                return {area/(v[2]/25.4)*2.54e-5};
            }},
        {tr("Kabelverlies"),"R = 0,0175 × L / A      ·      Uverlies = 2 × I × R",
            {{tr("Lengte (m)"),"10"},{"I (A)","2"},{"Doorsnede (mm²)","1.5"}},
            {tr("Spanningsval"),tr("Kabelweerstand"),tr("Verlies")}, {"V","Ω","W"},
            [](const Values &v) -> Values {
                double r = 2*0.0175*v[0]/v[2];
                double drop = v[1]*r;
                return {drop,r,drop*v[1]};
            }}
    };
    const QList<Calculator> more = {
        {tr("Kirchhoff"), QStringLiteral("KVL: I = U / (R₁ + R₂ + R₃)\nKCL: Itot = U/R₁ + U/R₂ + U/R₃"),
            {{"U (V)", "12"}, {"R₁ (Ω)", "100"}, {"R₂ (Ω)", "200"}, {"R₃ (Ω)", "300"}},
            {tr("KVL-stroom"), tr("KCL-stroom")}, {"A", "A"},
            [](const Values &v) -> Values {
                return {v[0] / (v[1] + v[2] + v[3]), v[0] / v[1] + v[0] / v[2] + v[0] / v[3]};
            }, {}, tr("De som van de spanningen in een kring is nul; de som van de stromen in een knooppunt is nul."), nullptr},
        {tr("Condensator"), QStringLiteral("Q = C × U      ·      E = ½ × C × U²"),
            {{"C (µF)", "100"}, {"U (V)", "12"}}, {tr("Lading"), tr("Energie")}, {"C", "J"},
            [](const Values &v) -> Values {
                const double c = v[0] * 1e-6;
                return {c * v[1], 0.5 * c * v[1] * v[1]};
            }, {}, tr("De lading en energie in een condensator bij een vaste spanning."), nullptr},
        {tr("Spoel"), QStringLiteral("L(µH) = µr × r² × N² / (9r + 10l)\nr = (D/2) / 25,4 · l in inch"),
            {{"N", "20"}, {"D (mm)", "10"}, {"l (mm)", "20"}, {"µr", "1"}},
            {tr("Inductie")}, {"H"},
            [](const Values &v) -> Values {
                const double r = (v[1] / 2) / 25.4;
                const double l = v[2] / 25.4;
                const double uh = v[3] * r * r * v[0] * v[0] / (9 * r + 10 * l);
                return {uh * 1e-6};
            }, {}, tr("Wheeler-formule voor een luchtkern; D en l in millimeter."), nullptr},
        {tr("Transformator VA"), QStringLiteral("P = S × cosφ × η      ·      I = S / U"),
            {{"U (V)", "230"}, {"S (VA)", "100"}, {"cosφ", "0.8"}, {"η (%)", "90"}},
            {tr("Actief vermogen"), tr("Stroom")}, {"W", "A"},
            [](const Values &v) -> Values {
                return {v[1] * v[2] * v[3] / 100, v[1] / v[0]};
            }, {}, tr("Schijnbaar vermogen omgerekend naar werkelijk vermogen en stroom."), nullptr},
        {tr("Led op hoogspanning"), QStringLiteral("Xc = √(Vac² − (n × Vf)²) / I\nC = 1 / (2π × f × Xc)"),
            {{"Vac (V)", "230"}, {"f (Hz)", "50"}, {"Vf (V)", "2"}, {"I (mA)", "20"}, {"n", "1"}},
            {tr("Capaciteit"), tr("Reactantie")}, {"F", "Ω"},
            [](const Values &v) -> Values {
                const double vled = v[4] * v[2];
                if (v[0] <= vled)
                    return {};
                const double xc = std::sqrt(v[0] * v[0] - vled * vled) / (v[3] / 1000);
                return {1 / (2 * std::acos(-1.) * v[1] * xc), xc};
            }, tr("De netspanning moet hoger zijn dan de ledspanning."), tr("Let op: de schakeling staat rechtstreeks aan de netspanning."), nullptr},
        {tr("Lading uit hoogspanning"), QStringLiteral("P = Unom × Cbatt × 0,1\nC = P × 26300 / (Uac − Uvol)  [nF]"),
            {{"Uac (V)", "230"}, {"Unom (V)", "12"}, {"Uvol (V)", "14.4"}, {"Cbatt (Ah)", "2"}},
            {tr("Laadvermogen"), tr("C normaal"), tr("C snel")}, {"W", "F", "F"},
            [](const Values &v) -> Values {
                if (v[0] <= v[2])
                    return {};
                const double p = v[1] * v[3] * 0.1;
                const double c = p * 26300 / (v[0] - v[2]) * 1e-9;
                return {p, c, 2 * c};
            }, tr("De netspanning moet hoger zijn dan de laadspanning."), tr("C normaal laadt met 0,1C; C snel is twee keer zo groot."), nullptr},
        {tr("Transformatorloos"), QStringLiteral("C1 = I / (2πf × √(Uin² − Uuit²))\nR2 = Uin × √2 / 3      ·      R3 = 3 / I"),
            {{"Uuit (V)", "12"}, {"Iuit (A)", "0.1"}, {"Uin (V)", "230"}, {"f (Hz)", "50"}},
            {tr("C1"), tr("R2"), tr("R3")}, {"F", "Ω", "Ω"},
            [](const Values &v) -> Values {
                if (v[2] <= v[0])
                    return {};
                const double c = v[1] / (2 * std::acos(-1.) * v[3] * std::sqrt(v[2] * v[2] - v[0] * v[0]));
                return {c, v[2] * std::sqrt(2.0) / 3, 3 / v[1]};
            }, tr("De ingangsspanning moet hoger zijn dan de uitgangsspanning."), tr("Alleen voor kleine stromen; het circuit staat aan de netspanning."), nullptr},
        {tr("Flipflop"), QStringLiteral("f = 1 / (1,38 × R × C)      ·      T = 1,38 × R × C"),
            {{"R (kΩ)", "10"}, {"C (nF)", "100"}},
            {tr("Frequentie"), tr("Periode")}, {"Hz", "s"},
            [](const Values &v) -> Values {
                const double rc = v[0] * 1e3 * v[1] * 1e-9;
                return {1 / (1.38 * rc), 1.38 * rc};
            }, {}, tr("Astabiele flipflop met twee transistoren."), nullptr},
        {tr("TL431"), QStringLiteral("Uuit = (1 + R₁ / R₂) × Vref\nR = (Vi − Uuit) / 10 mA"),
            {{"Vi (V)", "12"}, {"R₁ (kΩ)", "10"}, {"R₂ (kΩ)", "10"}, {"Vref (V)", "2.5"}},
            {tr("Uitgang"), tr("R bescherming")}, {"V", "Ω"},
            [](const Values &v) -> Values {
                const double vo = (1 + v[1] / v[2]) * v[3];
                if (v[0] <= vo)
                    return {};
                return {vo, (v[0] - vo) / 0.010};
            }, tr("De ingang moet hoger zijn dan de uitgang."), tr("De TL431 houdt de referentie op Vref."), nullptr},
        {tr("Stroombegrenzing"), QStringLiteral("Re = (Vz − 0,7) / I\nRb = (Vs − Vz) / (3 × I / hFE + 5 mA)"),
            {{"Vs (V)", "12"}, {"I (mA)", "100"}, {"Vz (V)", "5.1"}, {"hFE", "100"}},
            {"Re", tr("Rbias")}, {"Ω", "Ω"},
            [](const Values &v) -> Values {
                if (v[2] <= 0.7 || v[0] <= v[2])
                    return {};
                const double re = (v[2] - 0.7) / (v[1] / 1000);
                const double rb = (v[0] - v[2]) / ((3 * (v[1] / v[3]) + 5) / 1000);
                return {re, rb};
            }, tr("De zenerspanning moet boven 0,7 V en onder Vs liggen."), tr("De transistor begrenst de stroom door de belasting."), nullptr},
        {tr("Transistorregelaar"), QStringLiteral("Vz = Vo + 0,7 · Ib = Io / 50\nRbias = (Vs − Vz) / (Ib + 10 mA)\nPz = Vz × (Ib + 10 mA)"),
            {{"Vs (V)", "12"}, {"Vo (V)", "5"}, {"Io (mA)", "500"}},
            {"Vz", tr("Rbias"), tr("Zenervermogen")}, {"V", "Ω", "W"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1] + 0.7)
                    return {};
                const double vz = v[1] + 0.7;
                const double total = (v[2] / 50 + 10) / 1000;
                return {vz, (v[0] - vz) / total, vz * total};
            }, tr("De ingang moet hoger zijn dan Vz."), tr("Zener en transistor als emittervolger; de zener ligt 0,7 V boven de uitgang."), nullptr},
        {tr("Stroomspiegel"), QStringLiteral("Iref = (Vi − Ube) / Rbias\nIuit = Iref × β / (β + 2)"),
            {{"Vi (V)", "12"}, {"Ube (V)", "0.7"}, {"Rbias (kΩ)", "10"}, {"β", "100"}},
            {"Iref", "Iuit"}, {"A", "A"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1])
                    return {};
                const double iref = (v[0] - v[1]) / (v[2] * 1000);
                return {iref, iref * v[3] / (v[3] + 2)};
            }, tr("De voedingsspanning moet hoger zijn dan Ube."), tr("Twee transistoren met gelijke basis-emitterspanning."), nullptr},
        {tr("Acculader"), QStringLiteral("I = Cbatt / n\nR1 = (Vs − Vmax) / I\nP = (Vs − Vmax) × I"),
            {{"Vs (V)", "15"}, {"Vmax (V)", "13.8"}, {"Cbatt (Ah)", "2"}, {"n (C/n)", "10"}},
            {tr("Laadstroom"), tr("R1"), tr("Vermogen in R1")}, {"A", "Ω", "W"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1])
                    return {};
                const double i = v[2] / v[3];
                return {i, (v[0] - v[1]) / i, (v[0] - v[1]) * i};
            }, tr("De voedingsspanning moet hoger zijn dan de acculaadspanning."), tr("Eenvoudige laadweerstand met een laadstroom van C/n."), nullptr},
        {tr("LM3xx-acculader"), QStringLiteral("I = Cap / n · Rs = 1,25 / I\nR2 = 240 × (Uit / 1,25 − 1)\nVinmin = Uit + 2,5 + 1,25"),
            {{"Uit (V)", "14.4"}, {"Cap (Ah)", "2"}, {"n (C/n)", "10"}},
            {tr("Laadstroom"), tr("Rs"), tr("R2"), tr("Minimale ingang")}, {"A", "Ω", "Ω", "V"},
            [](const Values &v) -> Values {
                if (v[0] <= 1.25)
                    return {};
                const double i = v[1] / v[2];
                return {i, 1.25 / i, 240 * (v[0] / 1.25 - 1), v[0] + 2.5 + 1.25};
            }, tr("De uitgangsspanning moet hoger zijn dan 1,25 V."), tr("LM317 of LM338 als stroombron met 240 Ω tussen uitgang en ADJ."), nullptr},
        {tr("BJT-verzadiging"), QStringLiteral("Ic = Ib × β\nVce = Vcc − Ic × Rc"),
            {{"Vcc (V)", "12"}, {"Rc (Ω)", "1000"}, {"Ib (µA)", "100"}, {"β", "100"}},
            {"Ic", "Vce"}, {"A", "V"},
            [](const Values &v) -> Values {
                const double raw = v[2] * 1e-6 * v[3];
                const double vce = v[0] - raw * v[1];
                if (vce <= 0.2)
                    return {v[0] / v[1], 0.1};
                return {raw, vce};
            }, {}, tr("Bij Vce ≤ 0,2 V raakt de transistor in verzadiging."),
            [](const Values &v) -> QString {
                const double ic = v[2] * 1e-6 * v[3];
                if (ic <= 0)
                    return tr("Afgeknepen");
                return v[0] - ic * v[1] <= 0.2 ? tr("Verzadigd") : tr("Actief");
            }},
        {tr("MOSFET"), QStringLiteral("Vgs = Vctrl × Rp / (Rg + Rp)\nId = Vdd / (Rload + Rdson)\nP = Id² × Rdson"),
            {{"Vctrl (V)", "5"}, {"Rg (Ω)", "100"}, {"Rp (Ω)", "10000"}, {"Vth (V)", "2"}, {"Vgson (V)", "4.5"}, {"Rdson (mΩ)", "50"}, {"Vdd (V)", "12"}, {"Rload (Ω)", "10"}},
            {"Vgs", "Id", "Uload", tr("Verlies")}, {"V", "A", "V", "W"},
            [](const Values &v) -> Values {
                const double vgs = v[0] * v[2] / (v[1] + v[2]);
                if (vgs < v[3])
                    return {vgs, 0.0, 0.0, 0.0};
                double ron = v[5] / 1000;
                if (vgs < v[4]) {
                    const double k = (vgs - v[3]) / (v[4] - v[3]);
                    ron /= k * k;
                }
                const double id = v[6] / (v[7] + ron);
                return {vgs, id, id * v[7], id * id * ron};
            }, tr("Vgson moet hoger zijn dan Vth."), tr("Tussen Vth en Vgson schaalt de weerstand kwadratisch."),
            [](const Values &v) -> QString {
                const double vgs = v[0] * v[2] / (v[1] + v[2]);
                if (vgs < v[3])
                    return tr("Uit");
                if (vgs < v[4])
                    return tr("Lineair");
                return tr("Volledig aan");
            }},
        {tr("Hoog/laagdoorlaat"), QStringLiteral("fc = 1 / (2π × R × C)      ·      τ = R × C"),
            {{"R (Ω)", "1000"}, {"C (nF)", "100"}},
            {tr("Kantelfrequentie"), tr("Tijdconstante")}, {"Hz", "s"},
            [](const Values &v) -> Values {
                const double tau = v[0] * v[1] * 1e-9;
                return {1 / (2 * std::acos(-1.) * tau), tau};
            }, {}, tr("Laagdoorlaat: R in serie en C naar massa. Hoogdoorlaat: C in serie en R naar massa."), nullptr},
        {tr("Schmitt-trigger"), QStringLiteral("Vutp = +Uit × R₂ / (R₁ + R₂)\nVltp = −Uit × R₂ / (R₁ + R₂)\nH = Vutp − Vltp"),
            {{"Uit (V)", "5"}, {"R₁ (kΩ)", "10"}, {"R₂ (kΩ)", "10"}},
            {tr("Bovenste drempel"), tr("Onderste drempel"), tr("Hysterese")}, {"V", "V", "V"},
            [](const Values &v) -> Values {
                const double high = v[0] * v[2] / (v[1] + v[2]);
                return {high, -high, 2 * high};
            }, {}, tr("Positieve terugkoppeling maakt twee schakeldrempels."), nullptr},
        {tr("Signaalgenerator"), QStringLiteral("T = 1 / f      ·      tpuls = T × duty / 100"),
            {{"f (Hz)", "1000"}, {"Duty (%)", "50"}, {"Amplitude (Vpp)", "5"}},
            {tr("Periode"), tr("Pulsbreedte"), tr("Amplitude")}, {"s", "s", "Vpp"},
            [](const Values &v) -> Values {
                if (v[1] > 100)
                    return {};
                const double period = 1 / v[0];
                return {period, period * v[1] / 100, v[2]};
            }, tr("De duty moet tussen 0 en 100 % liggen."), tr("Blokgolf met instelbare frequentie, duty en amplitude."), nullptr},
        {tr("Darlington/Sziklai"), QStringLiteral("hFE,tot = hFE₁ × hFE₂\nIb(Darlington) = (Vin − 1,4) / R\nIb(Sziklai) = (Vin − 0,7) / R"),
            {{"hFE₁", "100"}, {"hFE₂", "50"}, {"Vin (V)", "5"}, {"R (Ω)", "1000"}},
            {tr("Versterking"), tr("Darlington Ib"), tr("Sziklai Ib")}, {"×", "A", "A"},
            [](const Values &v) -> Values {
                if (v[2] <= 1.4)
                    return {};
                return {v[0] * v[1], (v[2] - 1.4) / v[3], (v[2] - 0.7) / v[3]};
            }, tr("De ingangsspanning moet boven 1,4 V liggen."), tr("Darlington heeft twee Ube-overgangen; Sziklai één."), nullptr},
        {tr("Long-tailed pair"), QStringLiteral("Itail = (Vp − 0,7) / R₁ · Ic = Itail / 2\nVt = kT / q · gm = Ic / Vt · Ad = gm × R₂\nAc = R₂ / (2R₁) · CMRR = 20 log(Ad / Ac)\nUuit = ΔVin × Ad"),
            {{"Vp (V)", "12"}, {"R₁ (kΩ)", "10"}, {"R₂ (kΩ)", "10"}, {"ΔVin (mV)", "10"}, {"Temperatuur (°C)", "25"}},
            {tr("Tailstroom"), tr("Ic per helft"), tr("Steilheid gm"), "Ad", "Ac", "CMRR", tr("Uitgang")}, {"A", "A", "S", "×", "×", "dB", "V"},
            [](const Values &v) -> Values {
                if (v[0] <= 0.7)
                    return {};
                const double it = (v[0] - 0.7) / (v[1] * 1000);
                const double ic = it / 2;
                const double vt = 1.38e-23 * (v[4] + 273.15) / 1.6e-19;
                const double gm = ic / vt;
                const double ad = gm * v[2] * 1000;
                const double ac = v[2] / (2 * v[1]);
                return {it, ic, gm, ad, ac, 20 * std::log10(ad / ac), v[3] / 1000 * ad};
            }, tr("Vp moet hoger zijn dan 0,7 V."), tr("Differentiële trap; de temperatuur wordt omgerekend naar kelvin."), nullptr},
        {tr("Buck-boost"), QStringLiteral("D = Uuit / (Vin + Uuit)\nL = Vin × D / (0,3 × Iuit × f)\nC = Iuit × D / (f × 0,01 × Uuit)"),
            {{"Vin (V)", "12"}, {"Uuit (V)", "5"}, {"Iuit (A)", "1"}, {"f (kHz)", "100"}},
            {tr("Duty"), "L", "C"}, {"%", "H", "F"},
            [](const Values &v) -> Values {
                const double d = v[1] / (v[0] + v[1]);
                const double l = v[0] * d / (0.3 * v[2] * v[3] * 1000);
                const double c = v[2] * d / (v[3] * 1000 * 0.01 * v[1]);
                return {d * 100, l, c};
            }, {}, tr("Inverterende buck-boost; rimpel 30 % op de spoelstroom en 1 % op de uitgangsspanning."), nullptr},
        {tr("Kabeldiameter"), QStringLiteral("I = P / (U × cosφ)\nA = 2 × L × P / (56 × 0,03 × U² × cosφ)\nIzekering ≥ 1,25 × I"),
            {{"P (W)", "2000"}, {"U (V)", "230"}, {"L (m)", "20"}, {"cosφ", "1"}},
            {tr("Stroom"), tr("Doorsnede"), tr("Zekering")}, {"A", "mm²", "A"},
            [](const Values &v) -> Values {
                const double i = v[0] / (v[1] * v[3]);
                const double a = 2 * v[2] * v[0] / (56 * 0.03 * v[1] * v[1] * v[3]);
                static const double standard[] = {0.5, 1, 2, 3, 4, 5, 6, 8, 10, 16, 20, 25, 32, 40, 50, 63, 80, 100, 125, 160, 200};
                double fuse = standard[sizeof(standard) / sizeof(standard[0]) - 1];
                for (double f : standard)
                    if (f >= i * 1.25) {
                        fuse = f;
                        break;
                    }
                return {i, a, fuse};
            }, {}, tr("3 % spanningsval over koper (56 m/Ω·mm²); zekering is de eerstvolgende standaardwaarde."), nullptr},
        {tr("Elektronisch filter"), QStringLiteral("fc = 1 / (2π × R × C)\nfr = 1 / (2π × √(L × C))\nZ₀ = √(L / C)"),
            {{"R (Ω)", "100"}, {"L (mH)", "10"}, {"C (µF)", "100"}},
            {tr("Kantelfrequentie RC"), tr("Resonantie LC"), "Z₀"}, {"Hz", "Hz", "Ω"},
            [](const Values &v) -> Values {
                const double fc = 1 / (2 * std::acos(-1.) * v[0] * v[2] * 1e-6);
                const double l = v[1] * 1e-3;
                const double c = v[2] * 1e-6;
                const double fr = 1 / (2 * std::acos(-1.) * std::sqrt(l * c));
                return {fc, fr, std::sqrt(l / c)};
            }, {}, tr("RC-filter, LC-resonantie en karakteristieke impedantie."), nullptr},
        {tr("Toroidkern"), QStringLiteral("N = √(L / AL)  (afronden naar boven)\nAe = (OD − ID) × H / 2\nle = π × (OD + ID) / 2"),
            {{"L (µH)", "100"}, {"AL (nH/N²)", "100"}, {"OD (mm)", "25"}, {"ID (mm)", "14"}, {"H (mm)", "10"}},
            {tr("Windingen"), "Ae", "le"}, {"×", "mm²", "mm"},
            [](const Values &v) -> Values {
                if (v[2] <= v[3])
                    return {};
                const double n = std::ceil(std::sqrt(v[0] * 1000 / v[1]));
                return {n, (v[2] - v[3]) * v[4] / 2, std::acos(-1.) * (v[2] + v[3]) / 2};
            }, tr("De buitendiameter moet groter zijn dan de binnendiameter."), tr("L in µH en AL in nH/N²; afmetingen in mm."), nullptr},
        {tr("Koellichaam"), QStringLiteral("Rth = (Tj − Ta) / Pd − Rjc − Rcs\nOppervlak = (50 / Rth)²"),
            {{"Tj (°C)", "125"}, {"Ta (°C)", "25"}, {"Pd (W)", "20"}, {"Rjc (°C/W)", "1.5"}, {"Rcs (°C/W)", "0.5"}},
            {"Rth", tr("Oppervlak")}, {"°C/W", "cm²"},
            [](const Values &v) -> Values {
                const double rth = (v[0] - v[1]) / v[2] - v[3] - v[4];
                if (rth <= 0)
                    return {};
                return {rth, std::pow(50 / rth, 2)};
            }, tr("De gekozen koeling is niet voldoende."), tr("Rth is de maximaal toegestane thermische weerstand van het koellichaam."), nullptr}
    };
    const QList<Calculator> extra = {
        {tr("Impedantie/fase"), QStringLiteral("Z = √(R² + (Xl − Xc)²) · φ = atan((Xl − Xc) / R)\nXc = 1 / (2πfC) · Xl = 2πfL"),
            {{"R (Ω)","1000"},{"C (nF)","100"},{"L (mH)","10"},{"f (Hz)","1000"}},
            {tr("Impedantie"),QStringLiteral("φ"),QStringLiteral("Xc"),QStringLiteral("Xl")}, {"Ω","°","Ω","Ω"},
            [](const Values &v) -> Values {
                const double w = 2 * std::acos(-1.) * v[3];
                const double xc = 1 / (w * v[1] * 1e-9);
                const double xl = w * v[2] * 1e-3;
                const double x = xl - xc;
                return {std::hypot(v[0], x), std::atan2(x, v[0]) * 180 / std::acos(-1.), xc, xl};
            }, {}, tr("Serie R, C en L; hoek in graden.")},
        {tr("RC-laadcurve"), QStringLiteral("Uc = U × (1 − e^(−t/τ)) · τ = R × C · 5τ"),
            {{"U (V)","5"},{"R (Ω)","10000"},{"C (µF)","100"},{"t (ms)","500"}},
            {tr("Spanning"),tr("Geladen"),QStringLiteral("τ"),QStringLiteral("5τ")}, {"V","%","s","s"},
            [](const Values &v) -> Values {
                const double tau = v[1] * v[2] * 1e-6;
                const double uc = v[0] * (1 - std::exp(-v[3] * 1e-3 / tau));
                return {uc, uc / v[0] * 100, tau, 5 * tau};
            }, {}, tr("Eerste orde opladen vanaf 0 V.")},
        {tr("LC-kring"), QStringLiteral("fr = 1 / (2π√(LC)) · Q = (1/R)√(L/C)\nBW = fr / Q · ζ = R/2 × √(C/L)"),
            {{"R (Ω)","10"},{"L (mH)","10"},{"C (nF)","100"}},
            {QStringLiteral("fr"),QStringLiteral("Q"),QStringLiteral("BW"),QStringLiteral("ζ")}, {"Hz","×","Hz","×"},
            [](const Values &v) -> Values {
                const double l = v[1] * 1e-3, c = v[2] * 1e-9;
                const double fr = 1 / (2 * std::acos(-1.) * std::sqrt(l * c));
                const double q = std::sqrt(l / c) / v[0];
                return {fr, q, fr / q, v[0] / 2 * std::sqrt(c / l)};
            }, {}, tr("Serie-RLC; Q en bandbreedte gelden rond resonantie.")},
        {tr("C/L-netwerk"), QStringLiteral("Cs = 1 / (1/C₁ + 1/C₂ + 1/C₃) · Cp = C₁ + C₂ + C₃\nLs = L₁ + L₂ + L₃ · Lp = 1 / (1/L₁ + 1/L₂ + 1/L₃)"),
            {{"C₁ (nF)","100"},{"C₂ (nF)","100"},{"C₃ (nF)","100"},{"L₁ (mH)","10"},{"L₂ (mH)","10"},{"L₃ (mH)","10"}},
            {tr("C serie"),tr("C parallel"),tr("L serie"),tr("L parallel")}, {"F","F","H","H"},
            [](const Values &v) -> Values {
                const double c1 = v[0] * 1e-9, c2 = v[1] * 1e-9, c3 = v[2] * 1e-9;
                const double l1 = v[3] * 1e-3, l2 = v[4] * 1e-3, l3 = v[5] * 1e-3;
                return {1 / (1 / c1 + 1 / c2 + 1 / c3), c1 + c2 + c3,
                        l1 + l2 + l3, 1 / (1 / l1 + 1 / l2 + 1 / l3)};
            }, {}, tr("Drie condensatoren en drie spoelen tegelijk.")},
        {tr("Belaste deler"), QStringLiteral("R₂' = R₂ ∥ Rlast · Uuit = U × R₂' / (R₁ + R₂')\nI = U / (R₁ + R₂')"),
            {{"U (V)","12"},{"R₁ (Ω)","1000"},{"R₂ (Ω)","2000"},{"Rlast (Ω)","10000"}},
            {tr("Uitgang"),tr("Totaalstroom"),tr("Laststroom"),tr("Lastvermogen")}, {"V","A","A","W"},
            [](const Values &v) -> Values {
                const double rp = v[2] * v[3] / (v[2] + v[3]);
                const double uout = v[0] * rp / (v[1] + rp);
                return {uout, v[0] / (v[1] + rp), uout / v[3], uout * uout / v[3]};
            }, {}, tr("De belasting staat parallel aan R₂.")},
        {tr("Stroom-shunt"), QStringLiteral("Rsh = Vsh / I · P = Vsh × I · A = Vref / Vsh"),
            {{tr("Stroom (A)"),"2"},{tr("Shunt (mV)"),"100"},{"Vref (V)","3.3"}},
            {tr("Shuntweerstand"),tr("Vermogen"),tr("Versterking")}, {"Ω","W","×"},
            [](const Values &v) -> Values {
                const double vsh = v[1] / 1000;
                return {vsh / v[0], vsh * v[0], v[2] / vsh};
            }, {}, tr("Kies Vsh en Vref voor de ADC; de versterking is Vref / Vsh.")},
        {tr("Sallen-Key"), QStringLiteral("f = 1 / (2π × R × C) · Q = 1 / (3 − K) · K = 1 + Rf/Rg"),
            {{"R (kΩ)","10"},{"C (nF)","10"},{"K","1.5"}},
            {tr("Kantelfrequentie"),QStringLiteral("Q"),tr("Rf/Rg")}, {"Hz","×","×"},
            [](const Values &v) -> Values {
                if (v[2] < 1 || v[2] >= 3)
                    return {};
                return {1 / (2 * std::acos(-1.) * v[0] * 1e3 * v[1] * 1e-9), 1 / (3 - v[2]), v[2] - 1};
            }, tr("Kies een versterking tussen 1 en 3."), tr("Gelijke R en C; laagdoorlaat en hoogdoorlaat hebben dezelfde kantelfrequentie.")},
        {tr("Differentieversterker"), QStringLiteral("A = Rf / Rin · Zin ≈ 2 × Rin\nCMRR ≈ 20 log((1 + A) / (4 × tol))"),
            {{"Rin (kΩ)","10"},{"Rf (kΩ)","100"},{tr("Tolerantie (%)"),"1"}},
            {tr("Versterking"),tr("Ingangsimpedantie"),tr("CMRR (worst)")}, {"×","Ω","dB"},
            [](const Values &v) -> Values {
                const double gain = v[1] / v[0];
                const double tolerance = v[2] / 100;
                return {gain, 2 * v[0] * 1000, 20 * std::log10((1 + gain) / (4 * tolerance))};
            }, {}, tr("Ideale gelijke weerstandsparen; CMRR is het slechtste geval bij de gekozen tolerantie.")},
        {tr("Opamp-snelheid"), QStringLiteral("fBW = GBW / A · fFP = SR / (π × Upp)\nfmax = min(fBW, fFP)"),
            {{"GBW (MHz)","1"},{"Slew rate (V/µs)","0.5"},{"Uitgang (Vpp)","10"},{tr("Versterking"),"1"}},
            {tr("Klein-signaal BW"),tr("Full-power BW"),tr("Max frequentie")}, {"Hz","Hz","Hz"},
            [](const Values &v) -> Values {
                const double bw = v[0] * 1e6 / v[3];
                const double fp = v[1] * 1e6 / (std::acos(-1.) * v[2]);
                return {bw, fp, qMin(bw, fp)};
            }, {}, tr("Klein-signaalbandbreedte uit GBW; full-power-bandbreedte uit slew rate en Vpp.")},
        {tr("I²C-pull-up"), QStringLiteral("Rmin = (Vdd − VOL) / IOL · Rmax = tr / (0,8473 × Cb)"),
            {{"Vdd (V)","3.3"},{"VOL (V)","0.4"},{"IOL (mA)","3"},{"Cbus (pF)","100"},{"tr max (ns)","300"}},
            {tr("Min pull-up"),tr("Max pull-up"),tr("Middenwaarde")}, {"Ω","Ω","Ω"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1])
                    return {};
                const double rmin = (v[0] - v[1]) / (v[2] / 1000);
                const double rmax = v[4] * 1e-9 / (0.8473 * v[3] * 1e-12);
                return {rmin, rmax, std::sqrt(rmin * rmax)};
            }, tr("Vdd moet hoger zijn dan VOL."), {},
            [](const Values &v) -> QString {
                const double rmin = (v[0] - v[1]) / (v[2] / 1000);
                const double rmax = v[4] * 1e-9 / (0.8473 * v[3] * 1e-12);
                return rmin > rmax ? tr("Geen geldige pull-up: verlaag Cbus of tr.")
                                   : tr("Kies een waarde tussen Rmin en Rmax.");
            }},
        {tr("ADC-ingang"), QStringLiteral("LSB = Vref / 2^bits · Uin = Vin × R₂ / (R₁ + R₂)\nStappen = Uin / LSB · Iin = Vin / (R₁ + R₂)"),
            {{"Vref (V)","3.3"},{"Bits","12"},{"R₁ (kΩ)","10"},{"R₂ (kΩ)","10"},{"Vin (V)","5"}},
            {QStringLiteral("LSB"),tr("ADC-ingang"),tr("Stappen"),tr("Ingangsstroom")}, {"V","V","×","A"},
            [](const Values &v) -> Values {
                const double lsb = v[0] / std::pow(2.0, v[1]);
                const double uin = v[4] * v[3] / (v[2] + v[3]);
                return {lsb, uin, uin / lsb, v[4] / ((v[2] + v[3]) * 1000)};
            }, {}, tr("Spanningsdeler vóór de ADC; Bits is het aantal bits van de ADC.")},
        {tr("Buck-converter"), QStringLiteral("D = Uuit / Uin · L = (Uin − Uuit) × D / (0,3 × Iuit × f)\nC = Iuit × D / (f × 0,01 × Uuit) · P = Uuit × Iuit"),
            {{"Vin (V)","12"},{"Vout (V)","5"},{"Iout (A)","1"},{"f (kHz)","100"}},
            {QStringLiteral("Duty"),QStringLiteral("L"),QStringLiteral("C"),tr("Vermogen")}, {"%","H","F","W"},
            [](const Values &v) -> Values {
                if (v[1] >= v[0])
                    return {};
                const double d = v[1] / v[0];
                return {d * 100, (v[0] - v[1]) * d / (0.3 * v[2] * v[3] * 1000),
                        v[2] * d / (v[3] * 1000 * 0.01 * v[1]), v[1] * v[2]};
            }, tr("De uitgangsspanning moet lager zijn dan de ingangsspanning."),
            tr("Continue geleiding; 30 % spoelrimpel en 1 % uitgangsrimpel.")},
        {tr("Boost-converter"), QStringLiteral("D = 1 − Uin / Uuit · L = Uin × D / (0,3 × Iuit × f)\nC = Iuit × D / (f × 0,01 × Uuit) · P = Uuit × Iuit"),
            {{"Vin (V)","5"},{"Vout (V)","12"},{"Iout (A)","1"},{"f (kHz)","100"}},
            {QStringLiteral("Duty"),QStringLiteral("L"),QStringLiteral("C"),tr("Vermogen")}, {"%","H","F","W"},
            [](const Values &v) -> Values {
                if (v[1] <= v[0])
                    return {};
                const double d = 1 - v[0] / v[1];
                return {d * 100, v[0] * d / (0.3 * v[2] * v[3] * 1000),
                        v[2] * d / (v[3] * 1000 * 0.01 * v[1]), v[1] * v[2]};
            }, tr("De uitgangsspanning moet hoger zijn dan de ingangsspanning."),
            tr("Continue geleiding; 30 % spoelrimpel en 1 % uitgangsrimpel.")},
        {tr("Gelijkrichter"), QStringLiteral("Udc ≈ √2 × Urms − 1,4 · ΔU = I / (2fC)\nPIV = √2 × Urms · P = Udc × I"),
            {{tr("Secundair (Vrms)"),"12"},{"f (Hz)","50"},{tr("Belasting (A)"),"1"},{"C (µF)","2200"}},
            {tr("Gelijkspanning"),tr("Rimpel"),tr("Brug-PIV"),tr("Vermogen")}, {"V","V","V","W"},
            [](const Values &v) -> Values {
                const double udc = std::sqrt(2.0) * v[0] - 1.4;
                if (udc <= 0)
                    return {};
                return {udc, v[2] / (2 * v[1] * v[3] * 1e-6), std::sqrt(2.0) * v[0], udc * v[2]};
            }, tr("De secundaire spanning is te laag voor de brugcel."),
            tr("Brugcel met 1,4 V diodeverlies; rimpel bij volledige belasting.")},
        {tr("MOSFET-gate"), QStringLiteral("Igem = Qg × f · P = Qg × Vgs × f\nIgpiek = Vgs / Rg · τ = Rg × Ciss"),
            {{"Qg (nC)","20"},{"Vgs (V)","10"},{"Rg (Ω)","10"},{"f (kHz)","100"},{"Ciss (nF)","1"}},
            {tr("Gem. stroom"),tr("Gateverlies"),tr("Piekstroom"),tr("RC-tijd")}, {"A","W","A","s"},
            [](const Values &v) -> Values {
                const double f = v[3] * 1000;
                return {v[0] * 1e-9 * f, v[0] * 1e-9 * v[1] * f, v[1] / v[2], v[2] * v[4] * 1e-9};
            }, {}, tr("Gemiddelde stroom en vermogen; piekstroom via Rg.")},
        {tr("Spoelverzadiging"), QStringLiteral("Bmax = L × I / (N × Ae) · Imax = Bsat × N × Ae / L\nVulling = Bmax / Bsat"),
            {{"L (µH)","100"},{"Ipiek (A)","2"},{"N","20"},{"Ae (mm²)","50"},{"Bsat (T)","0.3"}},
            {QStringLiteral("Bmax"),tr("Max stroom"),tr("Vulling")}, {"T","A","%"},
            [](const Values &v) -> Values {
                const double l = v[0] * 1e-6, ae = v[3] * 1e-6;
                const double b = l * v[1] / (v[2] * ae);
                return {b, v[4] * v[2] * ae / l, b / v[4] * 100};
            }, {}, tr("Ae is het effectieve kerndoorsnede-oppervlak; Bsat de verzadigingsinductie.")},
        {tr("RC-snubber"), QStringLiteral("R = √(L/C) · Csnub = 3 × C · P ≈ Csnub × U² × f"),
            {{"L (µH)","100"},{"C (pF)","100"},{"U (V)","24"},{"f (kHz)","100"}},
            {tr("Weerstand"),tr("Condensator"),tr("Vermogen")}, {"Ω","F","W"},
            [](const Values &v) -> Values {
                const double c = 3 * v[1] * 1e-12;
                return {std::sqrt(v[0] * 1e-6 / (v[1] * 1e-12)), c, c * v[2] * v[2] * v[3] * 1000};
            }, {}, tr("Benadering voor een RC-snubber over een schakelaar of diode.")},
        {tr("TVS-beveiliging"), QStringLiteral("Ppp = Vc × Ipp · Vbr ≈ 1,1 × Vwm · marge = Vc / Vwm"),
            {{tr("Werkspanning (V)"),"12"},{tr("Klemspanning (V)"),"20"},{tr("Piekstroom (A)"),"5"}},
            {tr("Piekvermogen"),tr("Marge Vwm → Vc"),tr("Vbr-richtwaarde")}, {"W","×","V"},
            [](const Values &v) -> Values {
                if (v[1] <= v[0])
                    return {};
                return {v[1] * v[2], v[1] / v[0], 1.1 * v[0]};
            }, tr("De klemspanning moet hoger zijn dan de werkspanning."),
            tr("Vwm is de maximale bedrijfsspanning; Vbr is een richtwaarde.")},
        {tr("Inschakelstroom"), QStringLiteral("Ipk = U / Rcold · I²t ≈ ½ × C × U² / Rcold\nE = ½ × C × U² · Ppk = U² / Rcold"),
            {{"U (V)","12"},{"C (µF)","1000"},{"Rcold (Ω)","10"}},
            {tr("Piekstroom"),QStringLiteral("I²t"),tr("Energie"),tr("Piekvermogen")}, {"A","A²·s","J","W"},
            [](const Values &v) -> Values {
                const double c = v[1] * 1e-6;
                return {v[0] / v[2], 0.5 * c * v[0] * v[0] / v[2], 0.5 * c * v[0] * v[0], v[0] * v[0] / v[2]};
            }, {}, tr("Vergelijk I²t met de waarde van de zekering of PTC.")},
        {tr("Accuduur"), QStringLiteral("t = C × (1 − rest) / I · E = C × U × η"),
            {{tr("Capaciteit (mAh)"),"2000"},{tr("Belasting (mA)"),"500"},{"U (V)","3.7"},{tr("Rendement (%)"),"85"},{tr("Rest (%)"),"10"}},
            {tr("Looptijd"),tr("Bruikbare lading"),tr("Energie")}, {"h","mAh","Wh"},
            [](const Values &v) -> Values {
                const double usable = v[0] * (1 - v[4] / 100);
                if (usable <= 0)
                    return {};
                return {usable / v[1], usable, usable / 1000 * v[2] * v[3] / 100};
            }, tr("De restlading moet onder 100 % liggen."),
            tr("Bruikbare capaciteit boven de ontlaaddrempel; rendement van de omzetter.")},
        {tr("Wisselvermogen"), QStringLiteral("P = U × I × cosφ · S = U × I · Q = √(S² − P²)\nDriefasen: × √3"),
            {{"U (V)","230"},{"I (A)","10"},{"cosφ","0.8"},{tr("Fasen (1/3)"),"1"}},
            {tr("Werkzaam"),tr("Blind"),tr("Schijnbaar")}, {"W","var","VA"},
            [](const Values &v) -> Values {
                if (v[2] <= 0 || v[2] > 1)
                    return {};
                double factor = 0;
                if (std::abs(v[3] - 1) < 1e-9)
                    factor = 1;
                else if (std::abs(v[3] - 3) < 1e-9)
                    factor = std::sqrt(3.0);
                else
                    return {};
                const double s = v[0] * v[1] * factor;
                const double p = s * v[2];
                return {p, std::sqrt(std::max(0.0, s * s - p * p)), s};
            }, tr("Gebruik cosφ tussen 0 en 1 en 1 of 3 fasen."),
            tr("Enkelfasig of driefasig; Q volgt uit P en S.")},
        {tr("Transformatorrendement"), QStringLiteral("η = Pout / Pin × 100 · Pverlies = Pin − Pout\nRegulatie = (Unl − Ufl) / Ufl × 100"),
            {{"Pin (W)","110"},{"Pout (W)","100"},{"Unl (V)","12"},{"Ufl (V)","11.5"}},
            {tr("Rendement"),tr("Verlies"),tr("Regulatie")}, {"%","W","%"},
            [](const Values &v) -> Values {
                if (v[1] > v[0] || v[2] < v[3])
                    return {};
                return {v[1] / v[0] * 100, v[0] - v[1], (v[2] - v[3]) / v[3] * 100};
            }, tr("Controleer of Pin groter is dan Pout en Unl groter dan Ufl."),
            tr("Nullast- en belastspanning gemeten bij dezelfde ingangsspanning.")},
        {tr("AWG-draad"), QStringLiteral("d = 0,127 × 92^((36 − AWG) / 39) mm\nA = πd² / 4 · R = 0,0175 / A"),
            {{"AWG","20"}},
            {tr("Diameter"),tr("Doorsnede"),tr("Weerstand")}, {"mm","mm²","Ω/m"},
            [](const Values &v) -> Values {
                const double d = 0.127 * std::pow(92.0, (36 - v[0]) / 39);
                const double a = std::acos(-1.) * d * d / 4;
                return {d, a, 0.0175 / a};
            }, {}, tr("Koper bij 20 °C; weerstand in Ω per meter.")},
        {tr("Spoorimpedantie"), QStringLiteral("Zo ≈ 87 / √(εr + 1,41) × ln(5,98H / (0,8W + T))\nεeff ≈ (εr + 1)/2 + (εr − 1)/(2√(1 + 12H/W))"),
            {{"W (mm)","0.3"},{"H (mm)","0.2"},{"T (mm)","0.035"},{"εr","4.6"}},
            {QStringLiteral("Zo"),QStringLiteral("εeff"),tr("Looptijd"),QStringLiteral("L'"),QStringLiteral("C'")},
            {"Ω","×","s/m","H/m","F/m"},
            [](const Values &v) -> Values {
                if (v[3] <= 1)
                    return {};
                const double denominator = 0.8 * v[0] + v[2];
                const double argument = 5.98 * v[1] / denominator;
                if (denominator <= 0 || argument <= 0)
                    return {};
                const double zo = 87 / std::sqrt(v[3] + 1.41) * std::log(argument);
                const double eeff = (v[3] + 1) / 2 + (v[3] - 1) / (2 * std::sqrt(1 + 12 * v[1] / v[0]));
                const double c = 299792458.0;
                const double root = std::sqrt(eeff);
                return {zo, eeff, root / c, zo * root / c, root / (c * zo)};
            }, tr("Gebruik εr > 1 en geldige afmetingen."),
            tr("Microstrip op buitenlaag, IPC-2141A-benadering; quasi-statisch.")},
        {tr("Spoor/smeltstroom"), QStringLiteral("R = 0,0175 × l / (w × t) · ΔU = I × R · P = I² × R\nOnderdonk: Ifuse = A_cmil × √(log10(1 + (Tm − Ta)/(234 + Ta)) / (33 × t_s))"),
            {{"l (mm)","50"},{"w (mm)","1"},{"t (µm)","35"},{"I (A)","2"},{tr("Tijd (s)"),"1"}},
            {tr("Weerstand"),tr("Spanningsval"),tr("Vermogen"),tr("Smeltstroom")}, {"Ω","V","W","A"},
            [](const Values &v) -> Values {
                const double length = v[0] / 1000;
                const double area = v[1] * v[2] * 1e-3;
                const double r = 0.0175 * length / area;
                const double areaMil = (v[1] * 39.3701) * (v[2] * 0.0393701);
                const double areaCmil = areaMil * 4 / std::acos(-1.);
                const double logarithm = std::log10(1 + (1083.0 - 25.0) / (234.0 + 25.0));
                return {r, v[3] * r, v[3] * v[3] * r, areaCmil * std::sqrt(logarithm / (33 * v[4]))};
            }, {}, tr("Onderdonk voor koper: smelt bij 1083 °C, omgeving 25 °C.")},
        {tr("Kristal/CL"), QStringLiteral("C₁ = C₂ = 2 × (CL − Cstray)\nΔf = f × ppm × 10⁻⁶ · fout = f + Δf"),
            {{"f (MHz)","16"},{"ppm","20"},{"CL (pF)","12"},{"Cstray (pF)","3"}},
            {QStringLiteral("C₁ = C₂"),tr("Afwijking"),tr("Frequentie")}, {"F","Hz","Hz"},
            [](const Values &v) -> Values {
                if (v[2] <= v[3])
                    return {};
                const double frequency = v[0] * 1e6;
                const double error = frequency * v[1] * 1e-6;
                return {2 * (v[2] - v[3]) * 1e-12, error, frequency + error};
            }, tr("CL moet groter zijn dan Cstray."),
            tr("Cstray is de strooicapaciteit op de print; ppm is de opgegeven afwijking.")}
    };
    add(tr("Kleurcode"), decoder());
    add(tr("Wet van Ohm"), calculator(tools[0], ToolDiagramKind::Ohm));
    add(tr("Spanningsdeler"), calculator(tools[1], ToolDiagramKind::Divider));
    add(tr("Ledweerstand"), calculator(tools[2], ToolDiagramKind::LedResistor));
    add(tr("RC-filter"), calculator(tools[3], ToolDiagramKind::RcFilter));
    add(tr("Weerstanden"), calculator(tools[4], ToolDiagramKind::Resistors));
    add(tr("LM317"), calculator(tools[5], ToolDiagramKind::Lm317));
    add(tr("555 astabiel"), calculator(tools[6], ToolDiagramKind::Astable555));
    add(tr("555 monostabiel"), calculator(tools[7], ToolDiagramKind::Monostable555));
    add(tr("Zener"), calculator(tools[8], ToolDiagramKind::Zener));
    add(tr("78xx"), calculator(tools[9], ToolDiagramKind::Regulator78xx));
    add(tr("Transistorbasis"), calculator(tools[10], ToolDiagramKind::Transistor));
    add(tr("Componentcode"), componentcode());
    add(tr("E-reeks"), eseries());
    add(tr("Reactantie"), calculator(tools[11], ToolDiagramKind::Reactance));
    add(tr("Transformator"), calculator(tools[12], ToolDiagramKind::Transformer));
    add(tr("Antenne"), calculator(tools[13], ToolDiagramKind::Antenna));
    add(tr("Decibel"), decibel());
    add(tr("Accu"), calculator(tools[14], ToolDiagramKind::Battery));
    add(tr("Leds in serie"), calculator(tools[15], ToolDiagramKind::LedsSeries));
    add(tr("Wheatstone"), calculator(tools[16], ToolDiagramKind::Wheatstone));
    add(tr("Opamp"), calculator(tools[17], ToolDiagramKind::Opamp));
    add(tr("Sporenbreedte"), calculator(tools[18], ToolDiagramKind::TraceWidth));
    add(tr("Kabelverlies"), calculator(tools[19], ToolDiagramKind::CableLoss));
    add(tr("Kirchhoff"), calculator(more[0], ToolDiagramKind::Kirchhoff));
    add(tr("Condensator"), calculator(more[1], ToolDiagramKind::Capacitor));
    add(tr("Spoel"), calculator(more[2], ToolDiagramKind::Inductor));
    add(tr("Transformator VA"), calculator(more[3], ToolDiagramKind::TransformerVa));
    add(tr("Led op hoogspanning"), calculator(more[4], ToolDiagramKind::LedHv));
    add(tr("Lading uit hoogspanning"), calculator(more[5], ToolDiagramKind::ChargeHv));
    add(tr("Transformatorloos"), calculator(more[6], ToolDiagramKind::Transformerless));
    add(tr("Flipflop"), calculator(more[7], ToolDiagramKind::Flipflop));
    add(tr("TL431"), calculator(more[8], ToolDiagramKind::Tl431));
    add(tr("Stroombegrenzing"), calculator(more[9], ToolDiagramKind::CurrentLimit));
    add(tr("Transistorregelaar"), calculator(more[10], ToolDiagramKind::TransistorRegulator));
    add(tr("Stroomspiegel"), calculator(more[11], ToolDiagramKind::CurrentMirror));
    add(tr("Acculader"), calculator(more[12], ToolDiagramKind::BatteryCharger));
    add(tr("LM3xx-acculader"), calculator(more[13], ToolDiagramKind::Lm3xxCharger));
    add(tr("BJT-verzadiging"), calculator(more[14], ToolDiagramKind::BjtSaturation));
    add(tr("MOSFET"), calculator(more[15], ToolDiagramKind::Mosfet));
    add(tr("Hoog/laagdoorlaat"), calculator(more[16], ToolDiagramKind::HighLowPass));
    add(tr("Schmitt-trigger"), calculator(more[17], ToolDiagramKind::SchmittTrigger));
    add(tr("Signaalgenerator"), calculator(more[18], ToolDiagramKind::SignalGenerator));
    add(tr("Darlington/Sziklai"), calculator(more[19], ToolDiagramKind::Darlington));
    add(tr("Ladder-DAC"), ladderdac());
    add(tr("Long-tailed pair"), calculator(more[20], ToolDiagramKind::LongTailPair));
    add(tr("Buck-boost"), calculator(more[21], ToolDiagramKind::BuckBoost));
    add(tr("Logische poorten"), logicgates());
    add(tr("Eenheden"), unitspage());
    add(tr("Kabeldiameter"), calculator(more[22], ToolDiagramKind::CableDiameter));
    add(tr("Elektronisch filter"), calculator(more[23], ToolDiagramKind::ElectronicFilter));
    add(tr("7-segment"), sevensegment());
    add(tr("Toroidkern"), calculator(more[24], ToolDiagramKind::ToroidCore));
    add(tr("Koellichaam"), calculator(more[25], ToolDiagramKind::Heatsink));
    add(tr("Impedantie/fase"), calculator(extra[0], ToolDiagramKind::ImpedancePhase));
    add(tr("RC-laadcurve"), calculator(extra[1], ToolDiagramKind::RcCharge));
    add(tr("LC-kring"), calculator(extra[2], ToolDiagramKind::LcCircuit));
    add(tr("RMS/crestfactor"), waveformpage());
    add(tr("Stijgtijd/BW"), risetimepage());
    add(tr("C/L-netwerk"), calculator(extra[3], ToolDiagramKind::ReactiveNetwork));
    add(tr("E-reekscombinatie"), eseriespair());
    add(tr("Belaste deler"), calculator(extra[4], ToolDiagramKind::LoadedDivider));
    add(tr("Stroom-shunt"), calculator(extra[5], ToolDiagramKind::CurrentShunt));
    add(tr("NTC / PT100"), temperaturepage());
    add(tr("Sallen-Key"), calculator(extra[6], ToolDiagramKind::SallenKey));
    add(tr("Differentieversterker"), calculator(extra[7], ToolDiagramKind::DifferenceAmp));
    add(tr("Opamp-snelheid"), calculator(extra[8], ToolDiagramKind::OpampSpeed));
    add(tr("I²C-pull-up"), calculator(extra[9], ToolDiagramKind::I2cPullup));
    add(tr("ADC-ingang"), calculator(extra[10], ToolDiagramKind::AdcInput));
    add(tr("Buck-converter"), calculator(extra[11], ToolDiagramKind::BuckConverter));
    add(tr("Boost-converter"), calculator(extra[12], ToolDiagramKind::BoostConverter));
    add(tr("Gelijkrichter"), calculator(extra[13], ToolDiagramKind::RectifierSmoothing));
    add(tr("MOSFET-gate"), calculator(extra[14], ToolDiagramKind::MosfetGate));
    add(tr("Spoelverzadiging"), calculator(extra[15], ToolDiagramKind::InductorSaturation));
    add(tr("RC-snubber"), calculator(extra[16], ToolDiagramKind::RcSnubber));
    add(tr("TVS-beveiliging"), calculator(extra[17], ToolDiagramKind::TvsProtection));
    add(tr("Inschakelstroom"), calculator(extra[18], ToolDiagramKind::Inrush));
    add(tr("Accuduur"), calculator(extra[19], ToolDiagramKind::BatteryRuntime));
    add(tr("Wisselvermogen"), calculator(extra[20], ToolDiagramKind::AcPower));
    add(tr("Transformatorrendement"), calculator(extra[21], ToolDiagramKind::TransformerEfficiency));
    add(tr("AWG-draad"), calculator(extra[22], ToolDiagramKind::WireAwg));
    add(tr("Spoorimpedantie"), calculator(extra[23], ToolDiagramKind::TraceImpedance));
    add(tr("Spoor/smeltstroom"), calculator(extra[24], ToolDiagramKind::TraceResistance));
    add(tr("Kristal/CL"), calculator(extra[25], ToolDiagramKind::CrystalLoad));
    for (const auto &tool : benchTools())
        add(tool.spec.title, calculator(tool.spec, tool.diagram));
    for (int i = 0; i < 6; ++i)
        keys->setColumnStretch(i,1);
    QList<QPushButton *> buttons;
    for (int i = 0; i < keys->count(); ++i)
        buttons << qobject_cast<QPushButton *>(keys->itemAt(i)->widget());
    auto filter = [=](const QString &text) {
        int n = 0;
        for (auto *button : buttons) {
            keys->removeWidget(button);
            const bool hit = button->property("searchName").toString().contains(text.trimmed(), Qt::CaseInsensitive);
            button->setVisible(hit);
            if (hit) {
                keys->addWidget(button, n / 6, n % 6);
                ++n;
            }
        }
        count->setText(QStringLiteral("%1 / %2").arg(n).arg(buttons.size()));
    };
    filter({});
    QObject::connect(search, &QLineEdit::textChanged, menuPage, filter);
    QObject::connect(search, &QLineEdit::returnPressed, menuPage, [buttons] {
        for (auto *b : buttons)
            if (!b->isHidden()) { b->click(); break; }
    });
    auto *escape = new QShortcut(QKeySequence(Qt::Key_Escape), search);
    escape->setContext(Qt::WidgetShortcut);
    QObject::connect(escape, &QShortcut::activated, search, &QLineEdit::clear);
    return page;
}
