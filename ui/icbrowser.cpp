#include "icbrowser.h"
#include "core/componentcheck.h"
#include "theme.h"

#include <QComboBox>
#include <QDesktopServices>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFormLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextBrowser>
#include <QTimer>
#include <QUrlQuery>
#include <QVBoxLayout>

namespace {
const QJsonArray &library()
{
    static const auto data=[] {
        QFile file(":/displays/chips.json");
        if (!file.open(QIODevice::ReadOnly)) return QJsonArray{};
        return QJsonDocument::fromJson(file.readAll()).array();
    }();
    return data;
}

class Package final : public QWidget {
public:
    QString id, package;
    QStringList pins;
    int selected=1;
    int pitch=44;
    std::function<void(int)> choose;
    explicit Package(QWidget *parent=nullptr) : QWidget(parent)
    {
        setObjectName("icPackage");
        setMouseTracking(true);
        setCursor(Qt::PointingHandCursor);
    }
    void load(const QJsonArray &row)
    {
        id=row.at(0).toString();
        package=row.at(1).toString();
        pins.clear();
        for (auto v:row.at(4).toArray()) pins<<v.toString();
        selected=1;
        pitch=qBound(30, 770/qMax(1,int(pins.size())), 54);
        setMinimumSize(420, pitch*pins.size()/2+112);
        update();
    }
    int top() const { return (height()-pitch*pins.size()/2)/2; }
    int pin(QPoint pos) const
    {
        if (pos.y()<top() || pos.y()>=height()-top() || qAbs(pos.x()-width()/2)<84) return 0;
        int n=(pos.y()-top())/pitch;
        if (n>=pins.size()/2) return 0;
        return pos.x()<width()/2 ? n+1 : pins.size()-n;
    }
    void mouseMoveEvent(QMouseEvent *e) override
    {
        const int n=pin(e->pos());
        setToolTip(n ? QString::number(n)+"  ·  "+pins[n-1] : QString());
    }
    void mousePressEvent(QMouseEvent *e) override
    {
        int n=pin(e->pos());
        if (n && choose) choose(n);
    }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const int w=width(), h=height(), mid=w/2;
        QRadialGradient bg(mid,h/2,qMax(w,h)*0.72);
        bg.setColorAt(0,QColor("#21394a")); bg.setColorAt(1,QColor("#09131d"));
        p.fillRect(rect(),bg);
        p.setPen(QColor("#263f4e"));
        for (int x=mid%18;x<w;x+=18)
            for (int y=9;y<h;y+=18) p.drawPoint(x,y);
        if (pins.isEmpty()) return;
        auto font=theme::sansFont();
        font.setPixelSize(11);
        font.setBold(true);
        p.setFont(font);
        p.setPen(QColor("#9db9ca"));
        p.drawText(QRect(0,6,w,22),Qt::AlignCenter,tr("BOVENAANZICHT")+"    ·    "+package);
        const int body=82, lead=body+32;
        const QRectF die(mid-body,top()-12,body*2,pitch*pins.size()/2+24);
        p.setPen(Qt::NoPen);
        for (int i=9;i>0;--i) {
            p.setBrush(QColor(0,0,0,24));
            p.drawRoundedRect(die.adjusted(-i,3-i,i,5+i),9,9);
        }
        for (int n=1;n<=pins.size();++n) {
            const bool left=n<=pins.size()/2;
            const int d=left?-1:1;
            const int y=top()+pitch*(left?n-1:pins.size()-n)+pitch/2;
            const auto &s=pins[n-1];
            const bool selectedPin=selected==n;
            const QString u=s.toUpper();
            QColor c= u=="VCC" || u=="VDD" || u=="V+" || u=="AVCC" ? QColor("#ff946e")
                : u.contains("GND") || u=="VSS" || u=="V-" ? QColor("#5dc5ff")
                : u=="NC" ? QColor("#8294a0") : QColor("#e1eef6");
            if (selectedPin) c=QColor("#ffd35c");
            QRectF metal(left?mid-lead:mid+body-5,y-8,37,16);
            QLinearGradient g(0,y-8,0,y+8);
            g.setColorAt(0,QColor("#536271"));g.setColorAt(.21,QColor("#f5faff"));
            g.setColorAt(.52,selectedPin?c:QColor("#a6b4c0"));g.setColorAt(1,QColor("#445160"));
            p.setPen(QColor("#030b12")); p.setBrush(g);
            p.drawRoundedRect(metal,2,2);
            p.setPen(QColor("#627989"));
            p.drawLine(mid+d*(lead-7),y-6,mid+d*(lead-7),y+6);
            const int x=mid+d*(lead+20);
            p.setPen(QPen(selectedPin?c:QColor("#577380"),1));
            p.drawLine(mid+d*lead,y,x,y);
            p.setBrush(selectedPin?c:QColor("#0a1a25"));
            p.drawRoundedRect(QRectF(x-13,y-11,26,22),5,5);
            font.setPixelSize(12);p.setFont(font);
            p.setPen(selectedPin?QColor("#171a1c"):c);
            p.drawText(QRect(x-13,y-11,26,22),Qt::AlignCenter,QString::number(n));
            const int span=mid-lead-50;
            const QRect label(left?8:x+22,y-pitch/2,span,pitch);
            font.setPixelSize(14);
            while (font.pixelSize()>10 && QFontMetrics(font).horizontalAdvance(s)>span) font.setPixelSize(font.pixelSize()-1);
            p.setFont(font); p.setPen(c);
            p.drawText(label,Qt::AlignVCenter|(left?Qt::AlignRight:Qt::AlignLeft),
                       p.fontMetrics().elidedText(s,Qt::ElideRight,span));
        }
        QLinearGradient plastic(die.topLeft(),die.topRight());
        plastic.setColorAt(0,QColor("#111417"));plastic.setColorAt(.05,QColor("#44494e"));
        plastic.setColorAt(.09,QColor("#282d32"));plastic.setColorAt(.88,QColor("#1a1e22"));
        plastic.setColorAt(.96,QColor("#101317"));plastic.setColorAt(1,QColor("#303539"));
        p.setBrush(plastic);p.setPen(QPen(QColor("#07090b"),2));p.drawRoundedRect(die,7,7);
        p.setPen(QColor(255,255,255,7));
        for (int i=0;i<die.height()*4;i++)
            p.drawPoint(int(die.left())+5+(i*83%153),int(die.top())+4+(i*i%int(die.height()-9)));
        p.setBrush(QColor("#0a0e12"));p.setPen(QColor("#515961"));
        p.drawChord(QRectF(mid-17,die.top()-16,34,32),180*16,180*16);
        p.drawEllipse(QPointF(die.left()+21,top()+pitch/2),6,6);
        p.setPen(QColor("#cad1cf"));
        font.setPixelSize(20);
        while(font.pixelSize()>10 && QFontMetrics(font).horizontalAdvance(id)>142)font.setPixelSize(font.pixelSize()-1);
        p.setFont(font);
        p.drawText(die.adjusted(8,0,-8,0),Qt::AlignCenter|Qt::TextWrapAnywhere,id);
        p.setPen(QColor("#859197"));font.setPixelSize(11);p.setFont(font);
        p.drawText(die.adjusted(0,0,0,-14),Qt::AlignHCenter|Qt::AlignBottom,package);
        p.setPen(QColor("#ffd35c"));
        p.drawText(QRect(0,h-34,w,26),Qt::AlignCenter,QStringLiteral("PIN %1    ·    %2").arg(selected).arg(pins.value(selected-1)));
    }
};

QLabel *note(const QString &text={})
{
    auto *l=new QLabel(text);
    l->setTextFormat(Qt::PlainText);
    l->setWordWrap(true);
    l->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    return l;
}
} // namespace

IcBrowser::IcBrowser(QWidget *parent)
    : QDialog(parent, Qt::Window | Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint)
{
    setObjectName("icBrowser");
    setAttribute(Qt::WA_DontShowOnScreen, parent->testAttribute(Qt::WA_DontShowOnScreen));
    setWindowTitle(tr("DGscope · IC-database en componenttester"));
    resize(1250,785);
    setMinimumSize(980,620);
    auto *root=new QVBoxLayout(this);
    auto *header=new QHBoxLayout;
    root->addLayout(header);
    auto *search=new QLineEdit;
    search->setObjectName("icSearch");
    search->setPlaceholderText(tr("Zoek op typenummer of functie…"));
    search->setClearButtonEnabled(true);
    header->addWidget(search,2);
    auto *filter=new QComboBox;
    filter->addItem(tr("Alle groepen"));
    QStringList groups;
    for (auto v:library()) {
        auto group=v.toArray().at(5).toString().section('_',0,0);
        if (!groups.contains(group)) groups<<group;
    }
    groups.sort();
    filter->addItems(groups);
    header->addWidget(filter);
    auto *count=new QLabel;
    header->addWidget(count);
    header->addStretch();
    auto *sheet=new QPushButton("Datasheet ↗");
    sheet->setObjectName("icSheet");
    auto *shop=new QPushButton("Mouser ↗");
    auto *credits=new QPushButton(tr("Bronnen"));
    for(auto *key:{sheet,shop,credits}) header->addWidget(key);
    auto *body=new QHBoxLayout;
    root->addLayout(body,1);
    auto *list=new QListWidget;
    list->setObjectName("icList");
    list->setFixedWidth(202);
    list->setUniformItemSizes(true);
    body->addWidget(list);
    auto *canvas=new Package;
    auto *scroll=new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(canvas);
    body->addWidget(scroll,1);
    auto *side=new QWidget;
    side->setFixedWidth(320);
    body->addWidget(side);
    auto *right=new QVBoxLayout(side);
    right->setContentsMargins(3,0,3,0);
    auto *title=note();
    title->setStyleSheet("font-size:20px;font-weight:bold");
    auto *desc=note();
    desc->setMaximumHeight(74);
    right->addWidget(title);
    right->addWidget(desc);
    auto *tabs=new QTabWidget;
    right->addWidget(tabs,1);
    auto page=[tabs](const QString &name) {
        auto *w=new QWidget;
        tabs->addTab(w,name);
        return new QVBoxLayout(w);
    };
    auto *measure=page(tr("Meten"));
    auto *selector=new QComboBox;
    selector->setObjectName("icPin");
    selector->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    measure->addWidget(selector);
    auto *pinInfo=note();
    measure->addWidget(pinInfo);
    auto *channel=new QComboBox;
    channel->addItems({"CH1","CH2"});
    measure->addWidget(channel);
    auto *reading=note();
    measure->addWidget(reading);
    measure->addStretch();
    measure->addWidget(note(tr("Plaats de probe zelf op de gekozen pin. Controleer eerst de massa en de toegestane spanning. De app schakelt geen uitgangen in.")));
    auto *gatePage=page(tr("Logica"));
    auto *mapping=note();
    gatePage->addWidget(mapping);
    auto *group=new QComboBox;
    gatePage->addWidget(group);
    auto *inputs=new QHBoxLayout;
    gatePage->addLayout(inputs);
    auto channelBox=[inputs](int index) {
        auto *box=new QComboBox;
        for(int i=0;i<8;i++)box->addItem("D"+QString::number(i));
        box->setCurrentIndex(index);
        inputs->addWidget(box);
        return box;
    };
    auto *a=channelBox(0), *b=channelBox(1), *y=channelBox(2);
    auto *delay=new QSpinBox;
    delay->setRange(1,10000);
    delay->setValue(2);
    delay->setPrefix(tr("Wachttijd in samples  "));
    gatePage->addWidget(delay);
    auto *truth=note();
    gatePage->addWidget(truth);
    auto *logicOpen=new QPushButton("Ulegqin");
    gatePage->addWidget(logicOpen);
    auto *check=new QPushButton(tr("Controleer laatste opname"));
    gatePage->addWidget(check);
    auto *verdict=note();
    gatePage->addWidget(verdict);
    gatePage->addStretch();
    connect(logicOpen,&QPushButton::clicked,this,[this]{if(analyzer)analyzer();});
    auto refreshGate=[=] {
        verdict->clear();
        const auto g=component::gate(canvas->id);
        const bool inv=g==component::Gate::Invert;
        b->setVisible(!inv);
        check->setEnabled(g!=component::Gate::None);
        if (g==component::Gate::None) {
            mapping->setText(tr("Geen testprofiel voor dit IC. Gebruik de pinout en de datasheet."));
            truth->clear();
            return;
        }
        QString n=QString::number(group->currentIndex()+1);
        auto p=[=](QString suffix){return QString::number(canvas->pins.indexOf(n+suffix)+1);};
        mapping->setText(tr("Verbind in deze volgorde")+"\nA → "+p("A")+(inv?"":"    B → "+p("B"))+"    Y → "+p("Y"));
        QString rows;
        for(int i=0;i<(inv?2:4);++i)
            rows+=QString::number(i&1)+(inv?"":"     "+QString::number(i>>1))+"    →    "+QString::number(component::expected(g,i&1,i&2))+"\n";
        truth->setText(rows.trimmed());
    };
    for(auto *box:{group,a,b,y}) connect(box,&QComboBox::currentIndexChanged,this,refreshGate);
    connect(delay,&QSpinBox::valueChanged,this,refreshGate);
    connect(check,&QPushButton::clicked,this,[=] {
        const auto data=digital?digital():logic::Capture{};
        if (!data.valid()) { verdict->setText(tr("Maak eerst een Ulegqin-opname.")); return; }
        auto g=component::gate(canvas->id);
        if (a->currentIndex()==y->currentIndex() || (g!=component::Gate::Invert &&
            (a->currentIndex()==b->currentIndex() || b->currentIndex()==y->currentIndex()))) {
            verdict->setText(tr("Kies verschillende digitale ingangen."));
            return;
        }
        const auto o=component::check(data,g,a->currentIndex(),b->currentIndex(),y->currentIndex(),delay->value());
        int covered=0, errors=0, total=g==component::Gate::Invert?2:4;
        for(int i=0;i<total;i++) {
            if (o.good[i]+o.bad[i]) ++covered;
            errors+=o.bad[i];
        }
        verdict->setText(data.source+" · "+canvas->id+" · "+group->currentText()+"\n"+
            tr("%1/%2 combinaties gezien. %3 afwijkende samples.").arg(covered).arg(total).arg(errors)
            +"\n"+tr("Controleer kanaalkeuze en timing. Geen volledige IC-test."));
    });
    auto *rlc=page("R / L / C");
    auto *type=new QComboBox;
    type->addItems({tr("Weerstand"),tr("Condensator"),tr("Spoel")});
    rlc->addWidget(type);
    auto *ref=new QDoubleSpinBox;
    ref->setRange(.01,1e9);ref->setValue(1000);ref->setPrefix("Rref  ");ref->setSuffix(" Ω");
    rlc->addWidget(ref);
    rlc->addWidget(note(tr("Alleen voor een los, spanningsvrij en ontladen onderdeel. Gebruik een kleine sinus via Rref in serie met het onderdeel naar massa. CH1 vóór Rref, CH2 over het onderdeel. Beide massa’s op hetzelfde massapunt.")));
    auto *gen=new QPushButton(tr("Generator openen"));
    rlc->addWidget(gen);
    connect(gen,&QPushButton::clicked,this,[this]{if(generator)generator();});
    auto *estimate=new QPushButton(tr("Bereken met CH1 en CH2"));
    rlc->addWidget(estimate);
    auto *value=note();
    rlc->addWidget(value);
    rlc->addStretch();
    connect(type,&QComboBox::currentIndexChanged,value,&QLabel::clear);
    connect(ref,&QDoubleSpinBox::valueChanged,value,&QLabel::clear);
    connect(estimate,&QPushButton::clicked,this,[=]{
        if(!scope)return;
        auto one=scope(0),two=scope(1);
        const double f=one.has(meas::Freq)?one.v[meas::Freq]:0;
        double result=0;
        if(one.has(meas::AcRms) && two.has(meas::AcRms) && !one.clipHigh && !one.clipLow && !two.clipHigh && !two.clipLow)
            result=component::estimate(type->currentIndex(),ref->value(),one.v[meas::AcRms],two.v[meas::AcRms],f);
        value->setText(result>0 && std::isfinite(result) ? source()+"\n"+tr("Schatting bij ideale componenten")+
            "\n"+QString::number(result,'g',5)+QStringList{" Ω"," F"," H"}.at(type->currentIndex())+
            "\n"+QString::number(f,'g',6)+" Hz" : tr("Controleer sinus, frequentie en bereik. Vereist CH1 > CH2 > 0 V AC."));
    });
    auto updateReading=[=] {
        if (!isVisible() || tabs->currentIndex()!=0 || !scope || !source || canvas->id.isEmpty()) return;
        const auto m=scope(channel->currentIndex());
        QStringList lines{source()+"  ·  "+channel->currentText()};
        if (m.clipHigh || m.clipLow) lines<<tr("Signaal afgekapt");
        else for(auto k:{meas::Min,meas::Max,meas::Mean,meas::Vpp,meas::Freq,meas::Duty})
            if(m.has(k)) lines<<tr(meas::tag(k))+"    "+meas::text(m,k);
        if(meter) lines<<meter();
        reading->setText(lines.join("\n"));
    };
    auto *timer=new QTimer(this);
    connect(timer,&QTimer::timeout,this,updateReading);
    timer->start(300);
    connect(channel,&QComboBox::currentIndexChanged,this,updateReading);
    connect(selector,&QComboBox::currentIndexChanged,this,[=](int index){
        if(index<0){pinInfo->clear();return;}
        canvas->selected=index+1;
        canvas->update();
        const int row=qMin(index,int(canvas->pins.size())-index-1);
        scroll->ensureVisible(canvas->width()/2,canvas->top()+row*canvas->pitch+canvas->pitch/2,0,40);
        const auto s=canvas->pins.value(index);
        const auto u=s.toUpper();
        QString text=tr("Controleer de functie in de datasheet.");
        if(u.contains("GND") || u=="VSS") text=tr("Referentiepin. Controleer eerst de massaverbinding.");
        else if(u=="VCC" || u=="VDD" || u=="V+") text=tr("Meet de voedingsspanning en rimpel ten opzichte van de juiste referentie.");
        else if(u=="NC") text=tr("Niet aansluiten.");
        else if(s.endsWith("OUT") || s.endsWith("Y")) text=tr("Uitgang. Controleer amplitude, frequentie en pulsbreedte.");
        else if(s.contains("CLK") || s=="TRIG") text=tr("Controleer flanken, frequentie en dutycycle.");
        else if(s.startsWith("/")) text=tr("Actief laag. Controleer het lage niveau en de pulsduur.");
        pinInfo->setText(text);
    });
    canvas->choose=[selector](int n){selector->setCurrentIndex(n-1);};
    auto current=[list] {
        return list->currentItem()?library().at(list->currentItem()->data(Qt::UserRole).toInt()).toArray():QJsonArray{};
    };
    connect(list,&QListWidget::currentRowChanged,this,[=] {
        const auto row=current();
        canvas->load(row);
        reading->clear();
        side->setEnabled(!row.isEmpty());
        title->setText(canvas->id+"   "+canvas->package);
        desc->setText(row.at(2).toString());
        desc->setToolTip(desc->text());
        selector->clear();
        for(int i=0;i<canvas->pins.size();++i)
            selector->addItem(QStringLiteral("Pin %1    %2").arg(i+1).arg(canvas->pins[i]));
        const auto url=QUrl(row.at(3).toString());
        sheet->setEnabled(url.isValid() && url.scheme()=="https" && !url.host().isEmpty());
        sheet->setToolTip(url.toString());
        shop->setEnabled(!row.isEmpty());
        group->clear();
        auto g=component::gate(canvas->id);
        group->setVisible(g!=component::Gate::None);
        if(g!=component::Gate::None)
            for(int i=1;i<=(g==component::Gate::Invert?6:4);++i)group->addItem(tr("Poort %1").arg(i));
        refreshGate();
    });
    connect(sheet,&QPushButton::clicked,this,[current]{
        QUrl url(current().at(3).toString());
        if(url.isValid() && url.scheme()=="https" && !url.host().isEmpty())QDesktopServices::openUrl(url);
    });
    connect(shop,&QPushButton::clicked,this,[canvas] {
        QUrl url("https://www.mouser.com/c/");
        QUrlQuery args;args.addQueryItem("q",canvas->id);url.setQuery(args);
        QDesktopServices::openUrl(url);
    });
    connect(credits,&QPushButton::clicked,this,[this] {
        QDialog dialog(this);
        dialog.setWindowTitle(tr("Bronnen en licenties"));
        auto *layout=new QVBoxLayout(&dialog);
        auto *text=new QTextBrowser;
        QFile file(":/displays/ic-license.txt");
        if(file.open(QIODevice::ReadOnly))text->setPlainText(QString::fromUtf8(file.readAll()));
        layout->addWidget(text);
        dialog.resize(720,520);dialog.exec();
    });
    auto searchNow=[=] {
        const QString query=search->text().trimmed().toUpper();
        QString key=query;
        if(key.startsWith("SN74"))key.remove(0,2);
        if(key.startsWith("CD4"))key.remove(0,2);
        const auto &data=library();
        list->setUpdatesEnabled(false);
        list->clear();
        int best=0, score=-1;
        for(int i=0;i<data.size();++i) {
            const auto row=data.at(i).toArray();
            const auto id=row.at(0).toString();
            if(filter->currentIndex() && row.at(5).toString().section('_',0,0)!=filter->currentText())continue;
            int rank=id.compare(query,Qt::CaseInsensitive)==0?4:id.compare(key,Qt::CaseInsensitive)==0?3:
                id.startsWith(key,Qt::CaseInsensitive)?2:id.contains(key,Qt::CaseInsensitive)?1:0;
            if(!rank && !row.at(2).toString().contains(query,Qt::CaseInsensitive))continue;
            if(query.isEmpty() && id=="74HC00") rank=5;
            if(rank>score){best=list->count();score=rank;}
            auto *item=new QListWidgetItem(id,list);
            item->setData(Qt::UserRole,i);
            item->setToolTip(row.at(1).toString()+" · "+row.at(2).toString());
        }
        count->setText(QString::number(list->count())+" / "+QString::number(data.size()));
        list->setCurrentRow(list->count()?best:-1);
        list->setUpdatesEnabled(true);
        if(list->currentItem())list->scrollToItem(list->currentItem(),QAbstractItemView::PositionAtCenter);
    };
    connect(search,&QLineEdit::textChanged,this,searchNow);
    connect(filter,&QComboBox::currentIndexChanged,this,searchNow);
    root->addWidget(note(tr("Controleer typenummer, behuizing en pinaanduiding altijd in de fabrikantdatasheet. De tekening is schematisch.")));
    searchNow();
}
