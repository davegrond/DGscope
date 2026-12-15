#include "toolset.h"
#include "instrumentchrome.h"
#include "theme.h"
#include "toolschematics.h"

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
    if (unit == "%" || unit == "×")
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
        if (height() > width() * 0.85) {
            p.rotate(90);
            const auto scale = qMin(height() / 820., width() / 160.);
            p.scale(scale, scale);
        } else {
            const auto scale = qMin(width() / 820., height() / 160.);
            p.scale(scale, scale);
        }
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
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    auto *formula = label(tr("Weerstandskleurcode      ·      4 of 5 banden"), true);
    formula->setWordWrap(true);
    layout->addWidget(formula);

    auto *bodyLayout = new QHBoxLayout;
    bodyLayout->setSpacing(18);
    auto *left = new QFrame;
    left->setProperty("instrumentCard", true);
    auto *leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(16, 16, 16, 16);
    leftLayout->setSpacing(8);
    auto *body = new Resistor;
    body->setMinimumHeight(200);
    body->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    leftLayout->addWidget(body, 1);
    leftLayout->addWidget(label(tr("Kies de banden rechts.")));
    bodyLayout->addWidget(left, 3);

    auto *side = new QVBoxLayout;
    side->setSpacing(8);
    bodyLayout->addLayout(side, 2);
    side->addStretch(1);
    auto *top = new QHBoxLayout;
    top->addWidget(label(tr("Aantal banden")));
    top->addStretch();
    auto *count = new QComboBox;
    count->setObjectName("bandCount");
    count->addItems({tr("4 banden"), tr("5 banden")});
    top->addWidget(count);
    side->addLayout(top);

    const QStringList names = {tr("Zwart"), tr("Bruin"), tr("Rood"), tr("Oranje"), tr("Geel"),
        tr("Groen"), tr("Blauw"), tr("Violet"), tr("Grijs"), tr("Wit"), tr("Goud"), tr("Zilver")};
    const QStringList titles = {tr("Cijfer 1"), tr("Cijfer 2"), tr("Cijfer 3"), tr("Factor"), tr("Tolerantie")};
    const double tolerance[] = {0,1,2,0,0,.5,.25,.1,.05,0,5,10};
    auto *grid = new QGridLayout;
    grid->setSpacing(8);
    side->addLayout(grid);
    QList<QComboBox *> boxes;
    for (int i = 0; i < 5; ++i) {
        auto *box = new QComboBox;
        box->setObjectName(QStringLiteral("band%1").arg(i));
        box->setAccessibleName(titles[i]);
        boxes << box;
        grid->addWidget(label(titles[i]), i, 0);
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
    side->addSpacing(8);
    auto *result = label("",true);
    result->setObjectName("resistorValue");
    auto *range = label("");
    side->addWidget(result);
    side->addWidget(range);
    side->addStretch(1);
    layout->addLayout(bodyLayout, 1);
    auto refresh = [=] {
        const bool five = count->currentIndex() == 1;
        boxes[2]->setVisible(five);
        grid->itemAtPosition(2,0)->widget()->setVisible(five);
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
};

QWidget *calculator(const Calculator &spec, ToolDiagramKind diagram)
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    auto *formula = label(spec.formula, true);
    formula->setWordWrap(true);
    layout->addWidget(formula);

    auto *body = new QHBoxLayout;
    body->setSpacing(18);
    auto *sketch = new ToolDiagram(diagram);
    sketch->setMinimumWidth(420);
    body->addWidget(sketch, 3);

    auto *side = new QVBoxLayout;
    side->setSpacing(10);
    body->addLayout(side, 2);
    side->addStretch(1);
    auto *grid = new QGridLayout;
    grid->setSpacing(10);
    side->addLayout(grid);
    QList<QLineEdit *> edits;
    for (const auto &input : spec.fields) {
        const int i = edits.size();
        auto *edit = field(input.initial);
        edit->setAccessibleName(input.name);
        const int row = (i / 2) * 2;
        const int col = i % 2;
        grid->addWidget(label(input.name), row, col);
        grid->addWidget(edit, row + 1, col);
        edits << edit;
    }
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    auto *notice = label("");
    notice->setWordWrap(true);
    side->addWidget(notice);
    auto *results = new QGridLayout;
    results->setSpacing(10);
    side->addLayout(results);
    QList<QLabel *> displays;
    const bool singleOutput = spec.outputs.size() == 1;
    for (const QString &title : spec.outputs) {
        const int i = displays.size();
        auto *output = label("", true);
        output->setObjectName(QStringLiteral("result%1").arg(i));
        const int row = singleOutput ? 0 : (i / 2) * 2;
        const int col = singleOutput ? 0 : i % 2;
        results->addWidget(label(title), row, col, 1, singleOutput ? 2 : 1);
        results->addWidget(output, row + 1, col, 1, singleOutput ? 2 : 1);
        displays << output;
    }
    results->setColumnStretch(0, 1);
    results->setColumnStretch(1, 1);
    side->addStretch(1);
    layout->addLayout(body, 1);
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
            if (answers.isEmpty())
                message = spec.emptyMessage.isEmpty()
                    ? tr("De voeding moet hoger zijn dan de ledspanning.") : spec.emptyMessage;
            else
                for (double n : answers)
                    if (!std::isfinite(n))
                        message = tr("Buiten bereik");
        }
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
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    auto *formula = label(tr("104 → 100 nF      ·      472 → 4.7 kΩ"), true);
    formula->setWordWrap(true);
    layout->addWidget(formula);

    auto *body = new QHBoxLayout;
    body->setSpacing(18);
    auto *sketch = new ToolDiagram(ToolDiagramKind::ComponentCode);
    sketch->setMinimumWidth(420);
    body->addWidget(sketch, 3);

    auto *side = new QVBoxLayout;
    side->setSpacing(10);
    body->addLayout(side, 2);
    side->addStretch(1);
    auto *mode = new QComboBox;
    mode->setObjectName("codeMode");
    mode->addItems({tr("Condensator"), tr("SMD-weerstand")});
    side->addWidget(label(tr("Soort")));
    side->addWidget(mode);
    auto *edit = field("104");
    edit->setObjectName("codeInput");
    edit->setAccessibleName(tr("Code"));
    side->addWidget(label(tr("Code")));
    side->addWidget(edit);
    auto *value = label("", true);
    value->setObjectName("result0");
    side->addWidget(value);
    auto *detail = label("");
    detail->setObjectName("codeDetail");
    detail->setWordWrap(true);
    side->addWidget(detail);
    side->addStretch(1);
    layout->addLayout(body, 1);
    auto refresh = [=] {
        const QString code = edit->text().trimmed().toUpper();
        QString text = QStringLiteral("—");
        QString note;
        if (mode->currentIndex() == 0) {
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
    QObject::connect(mode, &QComboBox::currentTextChanged, page, refresh);
    refresh();
    return page;
}

QWidget *eseries()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    auto *formula = label(tr("E-reeks      ·      kies een waarde en een reeks"), true);
    formula->setWordWrap(true);
    layout->addWidget(formula);

    auto *body = new QHBoxLayout;
    body->setSpacing(18);
    auto *sketch = new ToolDiagram(ToolDiagramKind::ESeries);
    sketch->setMinimumWidth(420);
    body->addWidget(sketch, 3);

    auto *side = new QVBoxLayout;
    side->setSpacing(10);
    body->addLayout(side, 2);
    side->addStretch(1);
    auto *edit = field("500");
    edit->setObjectName("seriesValue");
    edit->setAccessibleName(tr("Waarde"));
    side->addWidget(label(tr("Waarde (Ω)")));
    side->addWidget(edit);
    auto *series = new QComboBox;
    series->setObjectName("seriesBox");
    series->addItems({QStringLiteral("E6"), QStringLiteral("E12"), QStringLiteral("E24"), QStringLiteral("E96")});
    series->setCurrentIndex(1);
    side->addWidget(label(tr("Reeks")));
    side->addWidget(series);
    auto *grid = new QGridLayout;
    grid->setSpacing(10);
    side->addLayout(grid);
    const QStringList titles = {tr("Naar beneden"), tr("Naar boven"), tr("Dichtstbij")};
    QList<QLabel *> displays;
    for (int i = 0; i < titles.size(); ++i) {
        auto *output = label("", true);
        output->setObjectName(QStringLiteral("result%1").arg(i));
        grid->addWidget(label(titles[i]), i, 0);
        grid->addWidget(output, i, 1);
        displays << output;
    }
    grid->setColumnStretch(1, 1);
    auto *detail = label("");
    detail->setObjectName("seriesDetail");
    detail->setWordWrap(true);
    side->addWidget(detail);
    side->addStretch(1);
    layout->addLayout(body, 1);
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
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    auto *formula = label(QStringLiteral("dB = 20 × log₁₀(U₁ / U₂)      ·      dB = 10 × log₁₀(P₁ / P₂)"), true);
    formula->setWordWrap(true);
    layout->addWidget(formula);

    auto *body = new QHBoxLayout;
    body->setSpacing(18);
    auto *sketch = new ToolDiagram(ToolDiagramKind::Decibel);
    sketch->setMinimumWidth(420);
    body->addWidget(sketch, 3);

    auto *side = new QVBoxLayout;
    side->setSpacing(10);
    body->addLayout(side, 2);
    side->addStretch(1);
    auto *mode = new QComboBox;
    mode->setObjectName("decibelMode");
    mode->addItems({tr("Spanning"), tr("Vermogen")});
    side->addWidget(label(tr("Soort")));
    side->addWidget(mode);
    auto *grid = new QGridLayout;
    grid->setSpacing(10);
    side->addLayout(grid);
    const QStringList names = {tr("Waarde 1"), tr("Waarde 2")};
    const QStringList initials = {QStringLiteral("2"), QStringLiteral("1")};
    QList<QLineEdit *> edits;
    for (int i = 0; i < names.size(); ++i) {
        auto *edit = field(initials[i]);
        edit->setAccessibleName(names[i]);
        grid->addWidget(label(names[i]), 0, i);
        grid->addWidget(edit, 1, i);
        edits << edit;
    }
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    auto *notice = label("");
    notice->setWordWrap(true);
    side->addWidget(notice);
    auto *results = new QGridLayout;
    results->setSpacing(10);
    side->addLayout(results);
    const QStringList titles = {tr("Versterking"), tr("Verhouding")};
    QList<QLabel *> displays;
    for (int i = 0; i < titles.size(); ++i) {
        auto *output = label("", true);
        output->setObjectName(QStringLiteral("result%1").arg(i));
        results->addWidget(label(titles[i]), 0, i);
        results->addWidget(output, 1, i);
        displays << output;
    }
    results->setColumnStretch(0, 1);
    results->setColumnStretch(1, 1);
    side->addStretch(1);
    layout->addLayout(body, 1);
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
    auto *menuNote = label(tr("Grijze knoppen volgen in een volgende ronde."));
    menuCardLayout->addWidget(menuNote);
    menuCardLayout->addStretch(1);
    menuLayout->addWidget(menuCard, 1);
    viewStack->addWidget(menuPage);

    auto *toolPage = new QWidget;
    toolPage->setObjectName("toolView");
    auto *toolLayout = new QVBoxLayout(toolPage);
    toolLayout->setContentsMargins(0, 0, 0, 0);
    toolLayout->setSpacing(8);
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
    auto *contentLayout = new QVBoxLayout(contentCard);
    contentLayout->setContentsMargins(kInstrumentMargins);
    contentLayout->setSpacing(kInstrumentSpacing);
    auto *pages = new QStackedWidget;
    pages->setObjectName("toolPages");
    contentLayout->addWidget(pages);
    toolLayout->addWidget(contentCard, 1);
    viewStack->addWidget(toolPage);
    QObject::connect(back, &QPushButton::clicked, viewStack, [=] { viewStack->setCurrentWidget(menuPage); });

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
    const QStringList reserved = {
        tr("Kirchhoff"), tr("Condensator"), tr("Spoel"), tr("Transformator VA"),
        tr("Led op hoogspanning"), tr("Lading uit hoogspanning"), tr("Transformatorloos"),
        tr("Flipflop"), tr("TL431"), tr("Stroombegrenzing"), tr("Transistorregelaar"),
        tr("Stroomspiegel"), tr("Acculader"), tr("3× acculader"), tr("BJT-verzadiging"),
        tr("MOSFET"), tr("Hoog/laagdoorlaat"), tr("Schmitt-trigger"), tr("Signaalgenerator"),
        tr("Darlington/Sziklai"), tr("Ladder-DAC"), tr("Long-tailed pair"), tr("Buck-boost"),
        tr("Logische poorten"), tr("Eenheden"), tr("Kabeldiameter"), tr("Elektronisch filter"),
        tr("7-segment"), tr("Toroidkern"), tr("Koellichaam")
    };
    for (int i = 0; i < reserved.size(); ++i) {
        auto *key = new QPushButton(reserved[i]);
        key->setObjectName(QStringLiteral("toolReserved%1").arg(i));
        key->setProperty("reservedTool", true);
        key->setMinimumHeight(40);
        key->setEnabled(false);
        key->setToolTip(tr("Volgt in een volgende ronde."));
        keys->addWidget(key, (24 + i) / 6, (24 + i) % 6);
    }
    for (int i = 0; i < 6; ++i)
        keys->setColumnStretch(i,1);
    return page;
}
