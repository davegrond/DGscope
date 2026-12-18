#pragma once
#include "core/iccheck.h"
#include "icbrowser.h"
#include "icboards.h"
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

namespace iccheck {
// A nominal timing sketch. Never render it as a measured trace.
class ReferenceTrace final : public QWidget {
public:
    Point point{Clock,0,1.};
    ReferenceTrace() { setFixedHeight(76); }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.fillRect(rect(),QColor("#091720"));
        p.setPen(QPen(QColor("#264153"),1,Qt::DotLine));
        for (int i=1;i<10;++i) p.drawLine(width()*i/10,0,width()*i/10,height());
        for (int y=14;y<height();y+=16) p.drawLine(0,y,width(),y);
        p.setRenderHint(QPainter::Antialiasing);
        const int hi=14,lo=62;
        p.setPen(QPen(QColor("#65dafa"),2));
        if (point.kind==Clock) {
            const double half=width()/(20*point.secondsPerDivision()*point.target);
            QPolygonF path;
            path<<QPointF(0,lo);
            for (int i=1;i*half<width()+half && i<100;++i)
                path<<QPointF(i*half,i%2 ? lo : hi)<<QPointF(i*half,i%2 ? hi : lo);
            p.drawPolyline(path);
        } else if (point.kind==Supply) p.drawLine(0,hi,width(),hi);
        else {
            const int a=point.kind==ResetLow?lo:hi, b=point.kind==ResetLow?hi:lo;
            p.drawPolyline(QPolygon({{0,a},{width()/3,a},{width()/3,b},{width(),b}}));
        }
    }
};

class SignalPanel final : public QWidget {
    IcBrowser *browser;
    QComboBox *pointBox=new QComboBox, *speed=new QComboBox, *input=new QComboBox;
    QDoubleSpinBox *tolerance=new QDoubleSpinBox;
    ReferenceTrace *trace=new ReferenceTrace;
    QLabel *target=new QLabel, *reading=new QLabel, *result=new QLabel, *config=new QLabel;
    QPushButton *apply=new QPushButton;
    QVector<Point> points;
    const icboards::Board *board=nullptr;
    QElapsedTimer settle;
    Point selected() const {
        auto p=points.at(pointBox->currentIndex());
        if (p.kind==Clock && speed->currentIndex()==1) p.target=board->alternate*1e6;
        return p;
    }
    void render()
    {
        if (!board || pointBox->currentIndex()<0) return;
        const auto p=selected();
        const bool reset=p.kind==ResetLow || p.kind==ResetHigh;
        speed->setVisible(p.kind==Clock && board->alternate>0);
        tolerance->setVisible(!reset);
        trace->point=p;
        trace->update();
        QString ref;
        if (reset) ref=p.kind==ResetLow ? tr("Na reset hoog · ≥ 2,0 V") : tr("Na reset laag · ≤ 0,8 V");
        else if (p.kind==Supply) ref=tr("Voeding · 5 V gemiddeld");
        else ref=QString("%1 MHz  ·  %2 ns").arg(p.target/1e6,0,'g',7).arg(1e9/p.target,0,'f',1);
        target->setText(ref);
        const double div=p.secondsPerDivision();
        const QString time=div<1e-6 ? QString::number(qRound(div*1e9))+" ns" :
            div<1e-3 ? QString::number(div*1e6,'g',3)+" µs" : QString::number(div*1e3,'g',3)+" ms";
        config->setText(time+"/div · 2 V/div · DC · 0 V");
        refresh();
    }
    void refresh()
    {
        if (!isVisible() || !board || pointBox->currentIndex()<0) return;
        const int ch=input->currentIndex();
        const auto blocked=browser->scopeGuard ? browser->scopeGuard(ch,false) : tr("Offline");
        const auto why=browser->scopeGuard ? browser->scopeGuard(ch,true) : tr("Offline");
        apply->setEnabled(why.isEmpty() && bool(browser->scopePreset));
        apply->setToolTip(why);
        const auto p=selected();
        QString line=browser->source ? browser->source() : tr("Offline");
        QString verdict;
        if (!blocked.isEmpty()) verdict=blocked;
        else if (settle.isValid() && settle.elapsed()<2100) verdict=tr("Wachten op nieuwe meting…");
        else {
            const auto r=browser->scope ? browser->scope(ch) : meas::Result{};
            const auto status=compare(p,r,tolerance->value());
            if (status!=Missing && status!=Clipped) {
                line+=" · "+meas::text(r,p.quantity());
                if (p.kind==Clock || p.kind==Supply)
                    line+=QString(" (%1%)").arg((r.v[p.quantity()]/p.target-1)*100,0,'f',2);
            }
            switch (status) {
            case Missing: verdict=tr("Geen geldige meting"); break;
            case Clipped: verdict=tr("Signaal afgekapt"); break;
            case Uncertain: verdict=tr("Onzeker · controleer het signaal"); break;
            case Within: verdict=tr("Binnen referentie"); break;
            case Outside: verdict=tr("Buiten referentie"); break;
            }
        }
        reading->setText(line);
        result->setText(verdict);
    }
public:
    std::function<void(int)> selectPin;
    explicit SignalPanel(IcBrowser *owner):browser(owner)
    {
        setObjectName("icSignals");
        auto *box=new QVBoxLayout(this);
        box->setContentsMargins(0,0,0,0);
        pointBox->setObjectName("icPoint");
        pointBox->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        box->addWidget(pointBox);
        speed->setObjectName("icSpeed");
        box->addWidget(speed);
        auto *caption=new QLabel(tr("Referentievorm · schematisch"));
        auto *warning=new QLabel(tr("Plaats de probe op de aangegeven pin en controleer massa en probeverhouding. Een afwijking kan ook door de bedrijfsmodus komen."));
        for (auto *l:{target,reading,result,config,warning,caption}) {
            l->setWordWrap(true);
            l->setTextFormat(Qt::PlainText);
            l->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
        }
        box->addWidget(target);
        box->addWidget(trace);
        box->addWidget(caption);
        auto *row=new QHBoxLayout;
        input->addItems({"CH1","CH2"});
        input->setObjectName("icSignalChannel");
        row->addWidget(input);
        tolerance->setObjectName("icTolerance");
        tolerance->setPrefix("± ");
        tolerance->setSuffix(" %");
        tolerance->setRange(.1,20.);
        tolerance->setDecimals(1);
        tolerance->setSingleStep(.5);
        row->addWidget(tolerance);
        box->addLayout(row);
        result->setObjectName("icComparison");
        result->setStyleSheet("font-weight:bold");
        box->addWidget(reading);
        box->addWidget(result);
        box->addWidget(config);
        apply->setObjectName("icPreset");
        apply->setText(tr("Scope instellen"));
        box->addWidget(apply);
        box->addWidget(warning);
        connect(pointBox,&QComboBox::currentIndexChanged,this,[this](int i) {
            if (i<0 || !board) return;
            tolerance->setValue(points[i].kind==Clock ? 2. : 5.);
            if (selectPin) selectPin(points[i].pin);
            render();
        });
        connect(speed,&QComboBox::currentIndexChanged,this,[this]{ render(); });
        connect(input,&QComboBox::currentIndexChanged,this,[this]{ refresh(); });
        connect(tolerance,&QDoubleSpinBox::valueChanged,this,[this]{ refresh(); });
        connect(apply,&QPushButton::clicked,this,[this] {
            const int ch=input->currentIndex();
            if (board && browser->scopeGuard && browser->scopeGuard(ch,true).isEmpty() && browser->scopePreset) {
                browser->scopePreset(ch,selected().secondsPerDivision());
                settle.start();
            }
            refresh();
        });
        auto *timer=new QTimer(this);
        connect(timer,&QTimer::timeout,this,[this]{refresh();});
        timer->start(300);
    }
    void prepare(const icboards::Board &b,const QStringList &pins,int channel)
    {
        board=nullptr;
        points=iccheck::points(b.clockPart,b.clockPin,b.mhz,pins);
        speed->clear();
        const bool region=(b.alternate>0 && b.clockPart=="6510") || b.clockPart=="8500" || b.clockPart=="6502C SALLY" ||
            b.family=="Commodore Amiga" || b.family=="Commodore VIC-20";
        for (double rate:{b.mhz,b.alternate}) if (rate>0) {
            QString title=QString::number(rate,'g',7)+" MHz";
            if (region) title+=rate==b.mhz ? " · PAL" : " · NTSC";
            speed->addItem(title);
        }
        input->setCurrentIndex(channel==1 ? 1 : 0);
        pointBox->clear();
        board=&b;
        for (auto p:points)
            pointBox->addItem(b.clockPart+" · "+QString::number(p.pin)+" · "+pins.at(p.pin-1),p.pin);
        render();
    }
    bool follow(int pin)
    {
        const int i=pointBox->findData(pin);
        if (i>=0 && pointBox->currentIndex()!=i) pointBox->setCurrentIndex(i);
        return i>=0;
    }
};
}
