#include "toolset.h"
#include "toolcatalog.h"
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

using namespace toolcatalog;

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

} // namespace

QWidget *makeToolset(QWidget *parent, std::function<void()> closePage,
                     std::function<void(QWidget *)> preparePage)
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
    // Preserve the original card height before the tallest tool is loaded.
    pages->setMinimumHeight(551);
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
    // Keep a stable menu index for every tool, but only allocate controls,
    // diagrams and measurement actions for pages the user actually opens.
    auto add = [=](const QString &name, ToolDiagramKind kind, std::function<QWidget *()> create) {
        const int i = pages->addWidget(new QWidget);
        auto *key = new ToolKey(name, kind);
        key->setObjectName(QStringLiteral("toolKey%1").arg(i));
        key->setProperty("pageSelector", true);
        key->setProperty("searchName", name);
        keys->addWidget(key, i / 6, i % 6);
        QObject::connect(key, &QPushButton::clicked, page, [=]() mutable {
            if (create) {
                auto *widget = create();
                create = {};
                preparePage(widget);
                auto *placeholder = pages->widget(i);
                pages->removeWidget(placeholder);
                delete placeholder;
                pages->insertWidget(i, widget);
            }
            title->setText(name);
            pages->setCurrentIndex(i);
            viewStack->setCurrentWidget(toolPage);
        });
    };
    auto addCalculator = [&](const QString &name, const Calculator &spec, ToolDiagramKind kind) {
        add(name, kind, [spec, kind] { return calculator(spec, kind); });
    };
    const auto tools = basicCalculators();
    const auto more = circuitCalculators();
    const auto extra = measurementCalculators();
    add(tr("Kleurcode"), ToolDiagramKind::ColourCode, decoder);
    addCalculator(tr("Wet van Ohm"), tools[0], ToolDiagramKind::Ohm);
    addCalculator(tr("Spanningsdeler"), tools[1], ToolDiagramKind::Divider);
    addCalculator(tr("Ledweerstand"), tools[2], ToolDiagramKind::LedResistor);
    addCalculator(tr("RC-filter"), tools[3], ToolDiagramKind::RcFilter);
    addCalculator(tr("Weerstanden"), tools[4], ToolDiagramKind::Resistors);
    addCalculator(tr("LM317"), tools[5], ToolDiagramKind::Lm317);
    addCalculator(tr("555 astabiel"), tools[6], ToolDiagramKind::Astable555);
    addCalculator(tr("555 monostabiel"), tools[7], ToolDiagramKind::Monostable555);
    addCalculator(tr("Zener"), tools[8], ToolDiagramKind::Zener);
    addCalculator(tr("78xx"), tools[9], ToolDiagramKind::Regulator78xx);
    addCalculator(tr("Transistorbasis"), tools[10], ToolDiagramKind::Transistor);
    add(tr("Componentcode"), ToolDiagramKind::CapacitorCode, componentcode);
    add(tr("E-reeks"), ToolDiagramKind::ESeries, eseries);
    addCalculator(tr("Reactantie"), tools[11], ToolDiagramKind::Reactance);
    addCalculator(tr("Transformator"), tools[12], ToolDiagramKind::Transformer);
    addCalculator(tr("Antenne"), tools[13], ToolDiagramKind::Antenna);
    add(tr("Decibel"), ToolDiagramKind::Decibel, decibel);
    addCalculator(tr("Accu"), tools[14], ToolDiagramKind::Battery);
    addCalculator(tr("Leds in serie"), tools[15], ToolDiagramKind::LedsSeries);
    addCalculator(tr("Wheatstone"), tools[16], ToolDiagramKind::Wheatstone);
    addCalculator(tr("Opamp"), tools[17], ToolDiagramKind::Opamp);
    addCalculator(tr("Sporenbreedte"), tools[18], ToolDiagramKind::TraceWidth);
    addCalculator(tr("Kabelverlies"), tools[19], ToolDiagramKind::CableLoss);
    addCalculator(tr("Kirchhoff"), more[0], ToolDiagramKind::Kirchhoff);
    addCalculator(tr("Condensator"), more[1], ToolDiagramKind::Capacitor);
    addCalculator(tr("Spoel"), more[2], ToolDiagramKind::Inductor);
    addCalculator(tr("Transformator VA"), more[3], ToolDiagramKind::TransformerVa);
    addCalculator(tr("Led op hoogspanning"), more[4], ToolDiagramKind::LedHv);
    addCalculator(tr("Lading uit hoogspanning"), more[5], ToolDiagramKind::ChargeHv);
    addCalculator(tr("Transformatorloos"), more[6], ToolDiagramKind::Transformerless);
    addCalculator(tr("Flipflop"), more[7], ToolDiagramKind::Flipflop);
    addCalculator(tr("TL431"), more[8], ToolDiagramKind::Tl431);
    addCalculator(tr("Stroombegrenzing"), more[9], ToolDiagramKind::CurrentLimit);
    addCalculator(tr("Transistorregelaar"), more[10], ToolDiagramKind::TransistorRegulator);
    addCalculator(tr("Stroomspiegel"), more[11], ToolDiagramKind::CurrentMirror);
    addCalculator(tr("Acculader"), more[12], ToolDiagramKind::BatteryCharger);
    addCalculator(tr("LM3xx-acculader"), more[13], ToolDiagramKind::Lm3xxCharger);
    addCalculator(tr("BJT-verzadiging"), more[14], ToolDiagramKind::BjtSaturation);
    addCalculator(tr("MOSFET"), more[15], ToolDiagramKind::Mosfet);
    addCalculator(tr("Hoog/laagdoorlaat"), more[16], ToolDiagramKind::HighLowPass);
    addCalculator(tr("Schmitt-trigger"), more[17], ToolDiagramKind::SchmittTrigger);
    addCalculator(tr("Signaalgenerator"), more[18], ToolDiagramKind::SignalGenerator);
    addCalculator(tr("Darlington/Sziklai"), more[19], ToolDiagramKind::Darlington);
    add(tr("Ladder-DAC"), ToolDiagramKind::LadderDac, ladderdac);
    addCalculator(tr("Long-tailed pair"), more[20], ToolDiagramKind::LongTailPair);
    addCalculator(tr("Buck-boost"), more[21], ToolDiagramKind::BuckBoost);
    add(tr("Logische poorten"), ToolDiagramKind::LogicGates, logicgates);
    add(tr("Eenheden"), ToolDiagramKind::Units, unitspage);
    addCalculator(tr("Kabeldiameter"), more[22], ToolDiagramKind::CableDiameter);
    addCalculator(tr("Elektronisch filter"), more[23], ToolDiagramKind::ElectronicFilter);
    add(tr("7-segment"), ToolDiagramKind::SevenSegment, sevensegment);
    addCalculator(tr("Toroidkern"), more[24], ToolDiagramKind::ToroidCore);
    addCalculator(tr("Koellichaam"), more[25], ToolDiagramKind::Heatsink);
    addCalculator(tr("Impedantie/fase"), extra[0], ToolDiagramKind::ImpedancePhase);
    addCalculator(tr("RC-laadcurve"), extra[1], ToolDiagramKind::RcCharge);
    addCalculator(tr("LC-kring"), extra[2], ToolDiagramKind::LcCircuit);
    add(tr("RMS/crestfactor"), ToolDiagramKind::RmsCrest, waveformpage);
    add(tr("Stijgtijd/BW"), ToolDiagramKind::RiseTime, risetimepage);
    addCalculator(tr("C/L-netwerk"), extra[3], ToolDiagramKind::ReactiveNetwork);
    add(tr("E-reekscombinatie"), ToolDiagramKind::ESeriesPair, eseriespair);
    addCalculator(tr("Belaste deler"), extra[4], ToolDiagramKind::LoadedDivider);
    addCalculator(tr("Stroom-shunt"), extra[5], ToolDiagramKind::CurrentShunt);
    add(tr("NTC / PT100"), ToolDiagramKind::TemperatureSensor, temperaturepage);
    addCalculator(tr("Sallen-Key"), extra[6], ToolDiagramKind::SallenKey);
    addCalculator(tr("Differentieversterker"), extra[7], ToolDiagramKind::DifferenceAmp);
    addCalculator(tr("Opamp-snelheid"), extra[8], ToolDiagramKind::OpampSpeed);
    addCalculator(tr("I²C-pull-up"), extra[9], ToolDiagramKind::I2cPullup);
    addCalculator(tr("ADC-ingang"), extra[10], ToolDiagramKind::AdcInput);
    addCalculator(tr("Buck-converter"), extra[11], ToolDiagramKind::BuckConverter);
    addCalculator(tr("Boost-converter"), extra[12], ToolDiagramKind::BoostConverter);
    addCalculator(tr("Gelijkrichter"), extra[13], ToolDiagramKind::RectifierSmoothing);
    addCalculator(tr("MOSFET-gate"), extra[14], ToolDiagramKind::MosfetGate);
    addCalculator(tr("Spoelverzadiging"), extra[15], ToolDiagramKind::InductorSaturation);
    addCalculator(tr("RC-snubber"), extra[16], ToolDiagramKind::RcSnubber);
    addCalculator(tr("TVS-beveiliging"), extra[17], ToolDiagramKind::TvsProtection);
    addCalculator(tr("Inschakelstroom"), extra[18], ToolDiagramKind::Inrush);
    addCalculator(tr("Accuduur"), extra[19], ToolDiagramKind::BatteryRuntime);
    addCalculator(tr("Wisselvermogen"), extra[20], ToolDiagramKind::AcPower);
    addCalculator(tr("Transformatorrendement"), extra[21], ToolDiagramKind::TransformerEfficiency);
    addCalculator(tr("AWG-draad"), extra[22], ToolDiagramKind::WireAwg);
    addCalculator(tr("Spoorimpedantie"), extra[23], ToolDiagramKind::TraceImpedance);
    addCalculator(tr("Spoor/smeltstroom"), extra[24], ToolDiagramKind::TraceResistance);
    addCalculator(tr("Kristal/CL"), extra[25], ToolDiagramKind::CrystalLoad);
    for (const auto &tool : benchTools())
        addCalculator(tool.spec.title, tool.spec, tool.diagram);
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
