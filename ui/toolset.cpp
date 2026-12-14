#include "toolset.h"
#include "instrumentchrome.h"
#include "theme.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QGridLayout>
#include <QLineEdit>
#include <QPainter>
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

QVBoxLayout *card(QBoxLayout *parent, int stretch = 0)
{
    auto *frame = new QFrame;
    frame->setProperty("instrumentCard", true);
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(kInstrumentMargins);
    layout->setSpacing(kInstrumentSpacing);
    parent->addWidget(frame, stretch);
    return layout;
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
    auto *layout = new QVBoxLayout(page);
    auto *top = new QHBoxLayout;
    layout->addLayout(top);
    top->addWidget(label(tr("Weerstandskleurcode")));
    top->addStretch();
    auto *count = new QComboBox;
    count->setObjectName("bandCount");
    count->addItems({tr("4 banden"),tr("5 banden")});
    top->addWidget(count);
    auto *body = new Resistor;
    body->setFixedHeight(96);
    layout->addWidget(body);
    layout->addSpacing(14);

    const QStringList names = {tr("Zwart"), tr("Bruin"), tr("Rood"), tr("Oranje"), tr("Geel"),
        tr("Groen"), tr("Blauw"), tr("Violet"), tr("Grijs"), tr("Wit"), tr("Goud"), tr("Zilver")};
    const QStringList titles = {tr("Cijfer 1"), tr("Cijfer 2"), tr("Cijfer 3"), tr("Factor"), tr("Tolerantie")};
    const double tolerance[] = {0,1,2,0,0,.5,.25,.1,.05,0,5,10};
    auto *grid = new QGridLayout;
    grid->setSpacing(10);
    layout->addLayout(grid);
    QList<QComboBox *> boxes;
    for (int i = 0; i < 5; ++i) {
        auto *box = new QComboBox;
        box->setObjectName(QStringLiteral("band%1").arg(i));
        box->setAccessibleName(titles[i]);
        boxes << box;
        grid->addWidget(label(titles[i]),0,i);
        grid->addWidget(box,1,i);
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
    layout->addSpacing(16);
    auto *result = label("",true);
    result->setObjectName("resistorValue");
    auto *range = label("");
    layout->addWidget(result);
    layout->addWidget(range);
    layout->addStretch(1);
    auto refresh = [=] {
        const bool five = count->currentIndex() == 1;
        boxes[2]->setVisible(five);
        grid->itemAtPosition(0,2)->widget()->setVisible(five);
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
};

QWidget *calculator(const Calculator &spec)
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->addStretch(1);
    layout->addWidget(label(spec.title));
    layout->addWidget(label(spec.formula,true));
    layout->addStretch(1);
    auto *grid = new QGridLayout;
    grid->setSpacing(12);
    layout->addLayout(grid);
    QList<QLineEdit *> edits;
    for (const auto &field : spec.fields) {
        auto *edit = new QLineEdit(field.initial);
        edit->setAlignment(Qt::AlignCenter);
        edit->setAccessibleName(field.name);
        edit->setFont(theme::monoFont());
        grid->addWidget(label(field.name),0,edits.size());
        grid->addWidget(edit,1,edits.size());
        edits << edit;
    }
    auto *notice = label("");
    layout->addWidget(notice);
    auto *results = new QGridLayout;
    layout->addLayout(results);
    QList<QLabel *> displays;
    for (const QString &title : spec.outputs) {
        auto *output = label("",true);
        output->setObjectName(QStringLiteral("result%1").arg(displays.size()));
        results->addWidget(label(title),0,displays.size());
        results->addWidget(output,1,displays.size());
        displays << output;
    }
    layout->addStretch(1);
    auto refresh = [=] {
        Values v;
        for (auto *edit : edits) {
            bool ok;
            const double n = edit->text().trimmed().replace(',', '.').toDouble(&ok);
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
                message = tr("De voeding moet hoger zijn dan de ledspanning.");
            for (double n : answers)
                if (!std::isfinite(n) || n <= 0)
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
    auto *keys = new QGridLayout;
    card(layout)->addLayout(keys);
    auto *pages = new QStackedWidget;
    pages->setObjectName("toolPages");
    card(layout,1)->addWidget(pages);
    auto *group = new QButtonGroup(page);
    auto makeKey = [=](const QString &name, int i) {
        auto *key = new QPushButton(name);
        key->setObjectName(QStringLiteral("toolKey%1").arg(i));
        key->setProperty("pageSelector",true);
        key->setMinimumHeight(40);
        keys->addWidget(key,i/6,i%6);
        return key;
    };
    auto add = [=](const QString &name, QWidget *widget) {
        const int i = pages->addWidget(widget);
        auto *key = makeKey(name, i);
        key->setCheckable(true);
        group->addButton(key);
        key->setChecked(!i);
        QObject::connect(key,&QPushButton::clicked,pages,[=] { pages->setCurrentIndex(i); });
    };
    add(tr("Kleurcode"),decoder());
    const QList<Calculator> tools = {
        {tr("Wet van Ohm"),"I = U / R      ·      P = U × I",
            {{"U (V)","12"},{"R (Ω)","1000"}}, {tr("Stroom"),tr("Vermogen")},{"A","W"},
            [](const Values &v) -> Values { return {v[0]/v[1],v[0]*v[0]/v[1]}; }},
        {tr("Spanningsdeler"),"U₂ = U × R₂ / (R₁ + R₂)",
            {{"U (V)","5"},{"R₁ (Ω)","1000"},{"R₂ (Ω)","2000"}}, {tr("Onbelaste uitgang"),tr("Stroom")},{"V","A"},
            [](const Values &v) -> Values { double i = v[0]/(v[1]+v[2]); return {i*v[2],i}; }},
        {tr("Ledweerstand"),"R = (U − Vf) / I",
            {{tr("Voeding (V)"),"5"},{"Vf (V)","2"},{"I (mA)","10"}}, {tr("Weerstand"),tr("Vermogen in R")},{"Ω","W"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1]) return {};
                double i = v[2]/1000;
                return {(v[0]-v[1])/i,(v[0]-v[1])*i};
            }},
        {tr("RC-filter"),"τ = R × C      ·      f = 1 / (2π × τ)",
            {{"R (Ω)","1000"},{"C (nF)","100"}}, {tr("Kantelfrequentie"),tr("Tijdconstante")},{"Hz","s"},
            [](const Values &v) -> Values { double t = v[0]*v[1]*1e-9; return {1/(2*std::acos(-1.)*t),t}; }},
        {tr("Weerstanden"),"Rₛ = R₁ + R₂      ·      Rₚ = R₁ × R₂ / Rₛ",
            {{"R₁ (Ω)","1000"},{"R₂ (Ω)","1000"}}, {tr("Serie"),tr("Parallel")},{"Ω","Ω"},
            [](const Values &v) -> Values { return {v[0]+v[1],1/(1/v[0]+1/v[1])}; }}
    };
    for (const auto &tool : tools)
        add(tool.title,calculator(tool));
    for (int i = pages->count(); i < 24; ++i) {
        auto *slot = makeKey(QString(QChar('A'+i)), i);
        slot->setProperty("reservedTool", true);
        slot->setToolTip(tr("Gereserveerd voor uitbreiding"));
        slot->setEnabled(false);
    }
    for (int i = 0; i < 6; ++i)
        keys->setColumnStretch(i,1);
    return page;
}
