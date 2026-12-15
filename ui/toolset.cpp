#include "toolset.h"
#include "instrumentchrome.h"
#include "theme.h"
#include "toolschematics.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QLineEdit>
#include <QPainter>
#include <QRegularExpression>
#include <QStackedWidget>
#include <cmath>

namespace {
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
        QStringLiteral("mm²"), QStringLiteral("cm²"), QStringLiteral("°C"), QStringLiteral("°C/W")};
    if (plain.contains(unit))
        return number(n) + " " + unit;
    const QStringList prefixes = {"p", "n", "µ", "m", "", "k", "M", "G", "T"};
    int i = 4;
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
    b.layout->setContentsMargins(8, 4, 8, 6);
    b.layout->setSpacing(4);
    auto *head = new QLabel(title);
    head->setProperty("blockTitle", true);
    head->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    b.layout->addWidget(head);
    return b;
}

void placeBlocks(QWidget *page, const Block &topLeft, const Block &topRight,
                 const Block &bottomLeft, const Block &bottomRight)
{
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);
    auto *host = new QWidget;
    host->setObjectName(QStringLiteral("toolContent"));
    host->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    auto *grid = new QGridLayout(host);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(6);
    grid->addWidget(topLeft.frame, 0, 0);
    grid->addWidget(bottomLeft.frame, 1, 0);
    const int leftHeight = topLeft.frame->sizeHint().height();
    const int rightHeight = topRight.frame->sizeHint().height()
                          + bottomRight.frame->sizeHint().height();
    if (rightHeight <= leftHeight) {
        auto *rightCell = new QWidget;
        auto *rightLayout = new QVBoxLayout(rightCell);
        rightLayout->setContentsMargins(0, 0, 0, 0);
        rightLayout->setSpacing(0);
        rightLayout->addWidget(topRight.frame);
        rightLayout->addWidget(bottomRight.frame);
        rightLayout->addStretch(1);
        grid->addWidget(rightCell, 0, 1);
    } else {
        grid->addWidget(topRight.frame, 0, 1);
        grid->addWidget(bottomRight.frame, 1, 1);
    }
    grid->setColumnStretch(0, 3);
    grid->setColumnStretch(1, 2);
    outer->addStretch(1);
    outer->addWidget(host);
    outer->addStretch(1);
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
        QLinearGradient wire(0,-6,0,6);
        wire.setColorAt(0, QColor("#727d88"));
        wire.setColorAt(.4, Qt::white);
        wire.setColorAt(1, QColor("#55616a"));
        p.fillRect(-390,-6,780,12,wire);
        p.setPen(Qt::NoPen);
        p.setBrush(bands.size() == 4 ? QColor("#e6cca2") : QColor("#91bed9"));
        p.drawRoundedRect(QRectF(-238,-58,476,116), 38, 38);
        for (int i = 0; i < bands.size(); ++i) {
            const int x = i == bands.size()-1 ? 165 : -165 + i * (bands.size() == 4 ? 106 : 76);
            p.fillRect(x-14,-58,28,116,inks[bands[i]]);
        }
        QLinearGradient finish(0,-58,0,58);
        finish.setColorAt(0,QColor(0,0,0,85));
        finish.setColorAt(.22,QColor(255,255,255,90));
        finish.setColorAt(.54,Qt::transparent);
        finish.setColorAt(1,QColor(0,0,0,135));
        p.setBrush(finish);
        p.drawRoundedRect(QRectF(-238,-58,476,116), 38, 38);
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
        grid->addWidget(fieldLabel(in.name), row, col);
        grid->addWidget(edit, row + 1, col);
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
    const bool singleOutput = spec.outputs.size() == 1;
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
        const int row = singleOutput ? 0 : (i / 2) * 2;
        const int col = singleOutput ? 0 : i % 2;
        results->addWidget(caption, row, col, 1, singleOutput ? 2 : 1);
        results->addWidget(output, row + 1, col, 1, singleOutput ? 2 : 1);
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
            if (!ok || !std::isfinite(n) || n <= 0)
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
    edit->setAccessibleName(tr("Waarde"));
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
    auto *keys = new QGridLayout;
    keys->setSpacing(8);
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
    toolLayout->addWidget(contentCard, 0);
    toolLayout->addStretch(1);
    viewStack->addWidget(toolPage);
    QObject::connect(back, &QPushButton::clicked, viewStack, [=] { viewStack->setCurrentWidget(menuPage); });
    auto fitCurrentPage = [=] {
        QWidget *current = pages->currentWidget();
        if (!current)
            return;
        const int height = qBound(240, current->sizeHint().height(), 680);
        pages->setFixedHeight(height);
    };
    QObject::connect(pages, &QStackedWidget::currentChanged, page,
                     [=](int) { fitCurrentPage(); });

    auto makeKey = [=](const QString &name, int i) {
        auto *key = new QPushButton(name);
        key->setObjectName(QStringLiteral("toolKey%1").arg(i));
        key->setProperty("pageSelector", true);
        key->setMinimumHeight(40);
        keys->addWidget(key, i / 6, i % 6);
        return key;
    };
    auto add = [=](const QString &name, QWidget *widget) {
        const int i = pages->addWidget(widget);
        auto *key = makeKey(name, i);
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
    for (int i = 0; i < 6; ++i)
        keys->setColumnStretch(i,1);
    fitCurrentPage();
    return page;
}
