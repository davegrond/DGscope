#include "icbrowser.h"
#include "icdiagram.h"
#include "iccontroller.h"
#include "icboards.h"
#include "icsignal.h"
#include <QDialogButtonBox>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <algorithm>
#include <QSettings>
#include "core/componentcheck.h"
#include "theme.h"

#include <QComboBox>
#include <QDesktopServices>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFormLayout>
#include <QGridLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QTabWidget>
#include <QTabBar>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QTextBrowser>
#include <QTextLayout>
#include <QTimer>
#include <QUrlQuery>
#include <QVBoxLayout>

namespace {
const QJsonArray &library()
{
    static const auto data=[] {
        QFile file(":/displays/chips.json");
        if (!file.open(QIODevice::ReadOnly)) return QJsonArray{};
        auto rows=QJsonDocument::fromJson(file.readAll()).array();
        QFile boards(":/displays/controllers.json");
        if (boards.open(QIODevice::ReadOnly))
            for (auto v:QJsonDocument::fromJson(boards.readAll()).array()) rows.append(v);
        return rows;
    }();
    return data;
}

const QVector<component::Profile> &profiles()
{
    static const auto data=[] {
        QVector<component::Profile> result;
        for (auto v:library()) {
            const auto row=v.toArray();
            if (row.size()==8) {
                component::Profile board;
                board.family=row[5].toString();
                result.append(board);
            } else result.append(component::profile(row));
        }
        return result;
    }();
    return data;
}

// Reusable logic symbols. The package supplies pin positions and
// routing, so this painter can also be used off the chip.
struct GateSymbol {
    QString name, mark;
    bool inverted;
};
GateSymbol symbol(const component::Circuit &c)
{
    using component::Gate;
    switch (c.type) {
    case Gate::And: return {"AND", "&", false};
    case Gate::Nand: return {"NAND", "&", true};
    case Gate::Or: return {"OR", "≥1", false};
    case Gate::Nor: return {"NOR", "≥1", true};
    case Gate::Xor: return {"XOR", "=1", false};
    case Gate::Xnor: return {"XNOR", "=1", true};
    case Gate::Buffer: return {c.schmitt ? "Schmitt BUF" : "BUF", "1", false};
    case Gate::Invert: return {c.schmitt ? "Schmitt NOT" : "NOT", "1", true};
    default: return {};
    }
}

// Draw in local coordinates so the same gate can face either package edge.
void drawGate(QPainter &p, const QRectF &box, const GateSymbol &s, int direction,
              const component::Circuit &c, bool active, QColor output, bool iec)
{
    using component::Gate;
    p.save();
    p.translate(box.center());
    p.scale(direction,1);
    const QColor ink(active ? "#ecf9ff" : "#b3c9d6");
    p.setBrush(QColor(active ? "#17425a" : "#1d2b35"));
    p.setPen(QPen(active ? QColor("#74e2ff") : QColor("#91aab9"), 1.8,
                  Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    if (iec) {
        p.drawRect(QRectF(-21,-18,42,36));
    } else if (component::unary(c.type)) {
        p.drawPolygon(QPolygonF{{-21,-21},{21,0},{-21,21}});
    } else {
        QPainterPath shape;
        if (c.type==Gate::And || c.type==Gate::Nand) {
            shape.moveTo(-21,-18);
            shape.lineTo(3,-18);
            shape.arcTo(-15,-18,36,36,90,-180);
            shape.lineTo(-21,18);
        } else {
            shape.moveTo(-21,-18);
            shape.cubicTo(-4,-18,11,-16,21,0);
            shape.cubicTo(11,16,-4,18,-21,18);
            shape.quadTo(-7,0,-21,-18);
            if (c.type==Gate::Xor || c.type==Gate::Xnor) {
                QPainterPath extra;
                extra.moveTo(-26,-18);
                extra.quadTo(-12,0,-26,18);
                p.strokePath(extra,p.pen());
            }
        }
        shape.closeSubpath();
        p.drawPath(shape);
    }
    // Mirror only the outline. Text must read left-to-right on both pin rows.
    const bool triangle = !iec && component::unary(c.type);
    const bool curved = !iec && (c.type==Gate::Or || c.type==Gate::Nor || c.type==Gate::Xor || c.type==Gate::Xnor);
    p.save();
    p.translate(triangle ? -8 : iec ? 0 : -2, 0);
    p.scale(direction,1);
    auto font = theme::sansFont();
    font.setBold(true);
    font.setPixelSize(triangle ? (c.schmitt ? 8 : 11) : 16);
    p.setFont(font);
    p.setPen(ink);
    const bool showName = !iec && !triangle;
    const int center = triangle ? -4 : (showName || c.schmitt) ? -6 : 0;
    p.drawText(QRectF(-18,center-10,36,20),Qt::AlignCenter,
               triangle && c.schmitt ? s.inverted ? QStringLiteral("NOT") : QStringLiteral("BUF") : s.mark);
    if (showName || (triangle && !c.schmitt)) {
        font.setPixelSize(triangle || curved ? 8 : 9);
        p.setFont(font);
        p.drawText(QRectF(-17,triangle ? -1 : curved ? 1 : 2,34,13),Qt::AlignCenter,s.name.section(' ',-1));
    }
    p.restore();
    if (s.inverted) {
        p.setPen(QPen(output, 1.8));
        p.setBrush(QColor("#111b22"));
        p.drawEllipse(QPointF(25,0),4,4);
    }
    if (c.schmitt && !component::unary(c.type)) {
        p.setPen(QPen(ink,1.4));
        p.drawPolyline(QPolygonF{{-20,-24},{-10,-24},{-8,-31},{-2,-31}});
        p.drawPolyline(QPolygonF{{-15,-24},{-13,-31},{-8,-31}});
    }
    if (c.schmitt && component::unary(c.type)) {
        p.translate(iec ? QPointF(0,9) : QPointF(-8,6));
        if (!iec) p.scale(0.75,0.75);
        p.setPen(QPen(ink,1.5));
        p.drawPolyline(QPolygonF{{-9,4},{1,4},{4,-4},{9,-4}});
        p.drawPolyline(QPolygonF{{-4,4},{-1,-4},{4,-4}});
    }
    p.restore();
}

class Package final : public QWidget {
public:
    component::Circuit circuit;
    component::Profile profile;
    icdiagram::Hits hits;
    controller::Layout layout;
    int functionFilter=-1;
    int inputCount() const
    {
        if (profile.multi()) return profile.units.first().size()-1;
        return circuit.gates.isEmpty() ? 0 : component::unary(circuit.type) ? 1 : 2;
    }
    int gateIndex(int n) const { return profile.multi() ? numberedUnit(n) : circuit.indexForPin(n); }
    bool diagram() const { return mode && circuit.gates.isEmpty(); }
    int numberedUnit(int n) const
    {
        for (int i=0;i<profile.units.size();++i)
            if (profile.units[i].contains(n)) return i;
        return -1;
    }
    int unitForPin(int n) const
    {
        for (int i=0;i<profile.amplifiers.size();++i)
            if (profile.amplifiers[i].contains(n)) return i;
        return -1;
    }
    int mode = 0, active = 0;
    bool iec = false;
    bool mismatch = false, observed = false, evaluated = false;
    std::function<void(int)> selectGate;
    // Paint and hit-test in the same logical coordinates, preserving DIP proportions.
    bool plcc() const { return package.startsWith("PLCC-") && pins.size()%4==0 && !pins.isEmpty(); }
    qreal zoom() const
    {
        if (layout.valid()) {
            const auto s=layout.size();
            return qBound(.85,qMin(width()/qreal(s.width()),height()/qreal(s.height())),1.6);
        }
        if (plcc()) return qBound(0.8,qMin(width(),height())/600.,2.5);
        const int baseWidth = !mode && circuit.gates.isEmpty() ? 420 : 480;
        return qBound(0.86, qMin(width()/qreal(baseWidth), height()/qreal(pitch*pins.size()/2+112)), 2.5);
    }
    int drawingWidth() const { return qRound(width()/zoom()); }
    int drawingHeight() const { return qRound(height()/zoom()); }
    QPoint logical(QPoint pixel) const { return (QPointF(pixel)/zoom()).toPoint(); }
    int halfWidth() const { return !mode && circuit.gates.isEmpty() ? 82 : 96; }
    int pinY(int n) const { return top()+pitch*(n<=pins.size()/2 ? n-1 : pins.size()-n)+pitch/2; }
    QRectF gateBox(component::GatePins pins) const
    {
        const int cy = pins.b ? (pinY(pins.a)+pinY(pins.b))/2 :
                       this->pins.size()==8 ? (pinY(pins.a)+pinY(pins.y))/2 : pinY(pins.a);
        const int x = drawingWidth()/2+(pins.a<=this->pins.size()/2 ? -1 : 1)*(this->pins.size()==8 ? 0 : halfWidth()/2+6);
        return QRectF(x-21,cy-21,42,42);
    }
    QColor wire(int n) const
    {
        const auto gate = circuit.gates[active];
        if (n == gate.a) return QColor("#ffcf51");
        if (n == gate.b) return QColor("#52cfff");
        if (mismatch) return QColor("#ff646c");
        return QColor(mode == 2 && !observed ? "#a4b4be" : "#64e8aa");
    }
    void drawCircuit(QPainter &p)
    {
        const auto s = symbol(circuit);
        for (int i=0; i<circuit.gates.size(); ++i) {
            const auto pins = circuit.gates[i];
            const bool focus = i == active;
            const int d = pins.a<=this->pins.size()/2 ? 1 : -1;
            const int edge = drawingWidth()/2-d*halfWidth();
            const auto box = gateBox(pins);
            const auto center = box.center();
            auto route = [&](int n, int dy, bool out) {
                const QColor color = focus ? wire(n) : QColor("#7993a2");
                const qreal bend = out ? center.x()+d*40 : edge+d*10;
                const qreal end = center.x()+d*(out ? 21 : -14);
                const qreal y = pinY(n);
                p.setPen(QPen(color,focus ? 2.4 : 1.6,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
                p.drawPolyline(QPolygonF{QPointF(out && this->pins.size()==8 ? edge+2*d*halfWidth() : edge,y),QPointF(bend,y),
                                         QPointF(bend,center.y()+dy),QPointF(end,center.y()+dy)});
                p.setBrush(color);
                p.drawEllipse(QPointF(out && this->pins.size()==8 ? edge+2*d*halfWidth() : edge,y),2.2,2.2);
            };
            route(pins.a,pins.b ? (pinY(pins.a)<pinY(pins.b) ? -10 : 10) : 0,false);
            if (pins.b) route(pins.b,pinY(pins.b)<pinY(pins.a) ? -10 : 10,false);
            route(pins.y,0,true);
            drawGate(p,box,s,d,circuit,focus,focus ? wire(pins.y) : QColor("#7993a2"),iec);
        }
        if (top()<54) return; // The side panel already shows the part and gate.
        p.setPen(QColor("#dbeaf2"));
        auto font = theme::sansFont();
        font.setPixelSize(16);
        font.setBold(true);
        p.setFont(font);
        p.drawText(QRect(0,drawingHeight()-40,drawingWidth(),32),Qt::AlignCenter,
                   id+"    ·    "+s.name+"    ·    "+tr("Poort %1").arg(active+1));
    }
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
    void load(const QJsonArray &row,const component::Profile &part)
    {
        layout.load(row);
        profile=part;
        id=row.at(0).toString();
        package=row.at(1).toString();
        pins.clear();
        for (auto v:row.at(4).toArray()) pins<<v.toString();
        circuit=layout.valid() ? component::Circuit{} : component::circuit(id,pins);
        if (profile.multi()) {
            using component::Gate;
            circuit.type=profile.function=="NAND" ? Gate::Nand : profile.function=="NOR" ? Gate::Nor :
                         profile.function=="AND" ? Gate::And : Gate::Or;
        }
        // TI original parts. The voltage is across the rails, including split supplies.
        const bool opamp=id=="LM358" || id=="LM324";
        if (opamp || id=="LM393" || id=="LM339") {
            const int positive=id=="LM324" ? 4 : id=="LM339" ? 3 : 8;
            const int negative=id=="LM324" ? 11 : id=="LM339" ? 12 : 4;
            if (pins.value(positive-1).toUpper()==(id=="LM393" ? "VCC" : "V+") &&
                pins.value(negative-1)==(opamp ? "V-" : "GND")) {
                circuit.power=positive;
                circuit.ground=negative;
                circuit.supply=opamp ? "3–30 V" : "2–30 V";
            }
        }
        const bool timer=id=="NE555P" || id=="NE555D" || id=="NE556";
        if ((profile.multi() || timer) && pins.last().toUpper()=="VCC") {
            const int ground=pins.indexOf("GND")+1;
            if (ground && ground==(pins.size()==8 ? 1 : pins.size()/2)) {
                circuit.ground=ground;
                circuit.power=pins.size();
                circuit.supply=timer ? "4.5–16 V" : id=="4068" ? QString() : id.startsWith("4") ? "3–18 V" : "4.75–5.25 V";
            }
        }
        active=0;
        selected=1;
        adjustDrawing();
    }
    void adjustDrawing()
    {
        hits.clear();
        if (layout.valid()) { setMinimumSize(layout.size()*.85); update(); return; }
        if (plcc()) { setMinimumSize(480,480); update(); return; }
        pitch=(!mode && circuit.gates.isEmpty()) ? qBound(30,770/qMax(1,int(pins.size())),54)
            : pins.size()<=8 ? 78 : pins.size()<=16 ? 70 : qBound(30,1100/qMax(1,int(pins.size())),54);
        const bool driver=diagram() && profile.drawing==component::Drawing::Darlington;
        if (driver) pitch=82;
        const int margin=driver ? 30 : circuit.gates.isEmpty() ? 112 : 48;
        setMinimumSize(!mode && circuit.gates.isEmpty() ? 362 : 414, qCeil((pitch*pins.size()/2+margin)*0.86));
        update();
    }
    int top() const { return (drawingHeight()-pitch*pins.size()/2)/2; }
    int pin(QPoint pos) const
    {
        if (plcc() || layout.valid()) {
            for (const auto &hit:hits) if (hit.area.contains(pos)) return hit.pin;
            return 0;
        }
        if (diagram() && qAbs(pos.x()-drawingWidth()/2)<halfWidth()) {
            const QPoint local=pos-QPoint(drawingWidth()/2,top());
            for (auto it=hits.crbegin();it!=hits.crend();++it)
                if (it->area.contains(local)) return it->pin;
            return 0;
        }
        if (pos.y()<top() || pos.y()>=drawingHeight()-top() || qAbs(pos.x()-drawingWidth()/2)<halfWidth()) return 0;
        int n=(pos.y()-top())/pitch;
        if (n>=pins.size()/2) return 0;
        return pos.x()<drawingWidth()/2 ? n+1 : pins.size()-n;
    }
    void mouseMoveEvent(QMouseEvent *e) override
    {
        const int n=pin(logical(e->pos()));
        setToolTip(n ? QString::number(n)+"  ·  "+pins[n-1] : QString());
    }
    void mousePressEvent(QMouseEvent *e) override
    {
        if (mode && selectGate) {
            for (int i=0; i<circuit.gates.size(); ++i)
                if (gateBox(circuit.gates[i]).adjusted(-8,-5,8,5).contains(logical(e->pos()))) {
                    selectGate(i);
                    return;
                }
        }
        int n=pin(logical(e->pos()));
        if (n && choose) choose(n);
    }
    void drawPlcc(QPainter &p)
    {
        hits.clear();
        const QPointF center(drawingWidth()/2,drawingHeight()/2);
        p.translate(center);
        QLinearGradient body(-204,0,204,0);
        body.setColorAt(0,QColor("#536271"));
        body.setColorAt(.05,QColor("#202730"));
        body.setColorAt(1,QColor("#10141b"));
        p.setBrush(body);
        p.setPen(QPen(Qt::black,3));
        p.drawRoundedRect(QRectF(-204,-204,408,408),14,14);
        auto font=theme::sansFont();
        font.setBold(true);
        font.setPixelSize(12);
        p.setFont(font);
        const QColor gold("#ffcf51"),blue("#7cd3ea");
        auto hit=[&](QRectF rect,int pin) {
            QPainterPath path;
            path.addRect(rect.translated(center));
            hits.append({path,pin});
        };
        // Top view. Pin 1 is centred on the top edge, numbering counterclockwise.
        const int count=pins.size(), perSide=count/4;
        for (int n=1;n<=count;++n) {
            const int k=(n-1+perSide/2)%count;
            const int side=k/perSide;
            const int offset=360*(perSide/2-k%perSide)/(perSide-1);
            auto at=[=](int radius) {
                switch (side) {
                case 0: return QPointF(offset,-radius);
                case 1: return QPointF(-radius,-offset);
                case 2: return QPointF(-offset,radius);
                default: return QPointF(radius,offset);
                }
            };
            const QColor ink=n==selected ? gold : QColor("#cedeea");
            p.setPen(Qt::NoPen);
            p.setBrush(ink);
            p.drawRoundedRect(QRectF(-6,-6,12,12).translated(at(210)),2,2);
            p.setPen(ink);
            p.drawText(QRectF(-9,-9,18,18).translated(at(190)),Qt::AlignCenter,QString::number(n));
            p.save();
            p.translate(at(220));
            if (!(side%2)) p.rotate(-90);
            const bool right=side==0 || side==3;
            p.drawText(QRectF(right?0:-78,-9,78,18),Qt::AlignVCenter|(right?Qt::AlignLeft:Qt::AlignRight),pins[n-1]);
            p.restore();
            hit((side%2 ? QRectF(-59,-9,118,18) : QRectF(-9,-59,18,118)).translated(at(240)),n);
        }
        p.setBrush(gold);
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPoint(0,-172),4,4);
        p.setPen(blue);
        p.drawText(QRect(-160,-156,320,22),Qt::AlignCenter,tr("BOVENAANZICHT")+" · "+package);
        font.setPixelSize(19);
        p.setFont(font);
        const auto title=id==profile.function ? id : id+" · "+profile.function;
        p.drawText(QRect(-160,-128,320,28),Qt::AlignCenter,title);
        font.setPixelSize(13);
        p.setFont(font);
        if (mode) {
            const int step=206/qMax(1,int(profile.units.size()));
            for (int i=0;i<profile.units.size();++i) {
                const auto &unit=profile.units[i];
                const QRectF box(-132,-89+i*step,264,step-3);
                p.setPen(unit.contains(selected)?gold:blue);
                p.setBrush(QColor("#0c1925"));
                p.drawRoundedRect(box,4,4);
                p.drawText(box,Qt::AlignCenter,profile.stages[i]+"   ·   "+QString::number(unit.size()));
                hit(box,unit.first());
            }
        }
        p.setPen(gold);
        p.drawText(QRect(-160,125,320,28),Qt::AlignCenter,QString::number(selected)+"  ·  "+pins[selected-1]);
    }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.scale(zoom(),zoom());
        const int w=drawingWidth(), h=drawingHeight(), mid=w/2;
        QRadialGradient bg(mid,h/2,qMax(w,h)*0.72);
        bg.setColorAt(0,QColor("#21394a")); bg.setColorAt(1,QColor("#09131d"));
        p.fillRect(QRect(0,0,w+1,h+1),bg);
        p.setPen(QColor("#263f4e"));
        for (int x=mid%18;x<w;x+=18)
            for (int y=9;y<h;y+=18) p.drawPoint(x,y);
        if (pins.isEmpty()) return;
        if (layout.valid()) {
            layout.draw(p,w,h,id,pins,selected,mode==1,functionFilter,hits);
            return;
        }
        if (plcc()) { drawPlcc(p); return; }
        auto font=theme::sansFont();
        font.setPixelSize(11);
        font.setBold(true);
        p.setFont(font);
        p.setPen(QColor("#9db9ca"));
        if (top()>=44)
            p.drawText(QRect(0,6,w,22),Qt::AlignCenter,tr("BOVENAANZICHT")+"    ·    "+package);
        const int body=halfWidth(), lead=body+32;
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
            QString caption=s;
            if (circuit.power) {
                if (n==circuit.ground && s=="GND") caption="GND  ·  0 V";
                if (n==circuit.power && !circuit.supply.isEmpty()) caption=s.toUpper()+"  ·  "+circuit.supply;
            }
            const bool selectedPin=diagram() ? selected==n || (numberedUnit(n)>=0 && profile.units[numberedUnit(n)].contains(selected)) || (numberedUnit(selected)>=0 && profile.units[numberedUnit(selected)].contains(n)) || (unitForPin(n)>=0 && unitForPin(n)==unitForPin(selected))
                                   : mode ? circuit.indexForPin(n)==active : selected==n;
            const QString u=s.toUpper();
            QColor c= u=="VCC" || u=="VDD" || u=="V+" || u=="AVCC" ? QColor("#ff946e")
                : u.contains("GND") || u=="VSS" || u=="V-" ? QColor("#5dc5ff")
                : u=="NC" ? QColor("#8294a0") : QColor("#e1eef6");
            if (selectedPin) {
                c=mode && !diagram() ? wire(n) : QColor("#ffd35c");
                if (profile.drawing==component::Drawing::MultiGate && numberedUnit(n)>=0)
                    c=profile.units[numberedUnit(n)].last()==n ?
                        (evaluated && mismatch ? QColor("#ff6868") : QColor("#64e8aa")) : QColor("#52cfff");
                if (diagram() && unitForPin(n)>=0) {
                    const auto amp=profile.amplifiers.at(unitForPin(n));
                    if (amp.b==n) c=QColor("#52cfff");
                    if (amp.y==n) c=QColor("#64e8aa");
                }
            }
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
            if (n==circuit.power && !circuit.supply.isEmpty() && span<140) {
                font.setPixelSize(11);
                while (font.pixelSize()>9 && QFontMetrics(font).horizontalAdvance(circuit.supply)>span)
                    font.setPixelSize(font.pixelSize()-1);
                p.setFont(font);
                p.setPen(c);
                p.drawText(label,Qt::AlignVCenter|(left ? Qt::AlignRight : Qt::AlignLeft),s.toUpper()+"\n"+circuit.supply);
                continue;
            }
            while (font.pixelSize()>10 && QFontMetrics(font).horizontalAdvance(caption)>span) font.setPixelSize(font.pixelSize()-1);
            p.setFont(font); p.setPen(c);
            p.drawText(label,Qt::AlignVCenter|(left?Qt::AlignRight:Qt::AlignLeft),
                       p.fontMetrics().elidedText(caption,Qt::ElideRight,span));
        }
        QLinearGradient plastic(die.topLeft(),die.topRight());
        plastic.setColorAt(0,QColor("#111417"));plastic.setColorAt(.05,QColor("#44494e"));
        plastic.setColorAt(.09,QColor("#282d32"));plastic.setColorAt(.88,QColor("#1a1e22"));
        plastic.setColorAt(.96,QColor("#101317"));plastic.setColorAt(1,QColor("#303539"));
        p.setBrush(plastic);p.setPen(QPen(QColor("#07090b"),2));p.drawRoundedRect(die,7,7);
        p.setPen(QColor(255,255,255,7));
        for (int i=0;i<die.height()*4;i++)
            p.drawPoint(int(die.left())+5+(i*83%(body*2-10)),int(die.top())+4+(i*i%int(die.height()-9)));
        p.setBrush(QColor("#0a0e12"));p.setPen(QColor("#515961"));
        p.drawChord(QRectF(mid-17,die.top()-16,34,32),180*16,180*16);
        p.drawEllipse(QPointF(die.left()+21,mode ? top()+3 : top()+pitch/2),6,6);
        if (diagram()) {
            icdiagram::draw(p,profile,pins,die,top(),pitch,selected,hits);
            if (top()>=54) {
                p.setPen(QColor("#dbeaf2"));
                font.setPixelSize(14);
                p.setFont(font);
                p.drawText(QRect(0,h-40,w,32),Qt::AlignCenter,id+"   ·   "+profile.function);
            }
            return;
        }
        if (mode && !circuit.gates.isEmpty()) {
            const int dir=circuit.power==1 ? -1 : 1;
            const int ground=mid-body+33, power=mid+dir*(body-33);
            const int gy=pinY(circuit.ground), vy=pinY(circuit.power);
            p.setPen(QPen(QColor("#66c9ff"),2));
            p.drawPolyline(QPolygonF{QPointF(mid-body,gy),QPointF(ground,gy),QPointF(ground,gy+9)});
            for (int i=0;i<3;++i)
                p.drawLine(ground-11+4*i,gy+9+4*i,ground+11-4*i,gy+9+4*i);
            p.setPen(QPen(QColor("#ff946e"),2));
            p.drawLine(mid+dir*body,vy,power,vy);
            p.drawLine(power,vy,power,vy-15);
            p.drawLine(power-7,vy-15,power+7,vy-15);
            drawCircuit(p);
            return;
        }
        p.setPen(QColor("#cad1cf"));
        font.setPixelSize(20);
        while(font.pixelSize()>10 && QFontMetrics(font).horizontalAdvance(id)>142)font.setPixelSize(font.pixelSize()-1);
        p.setFont(font);
        p.drawText(die.adjusted(8,0,-8,0),Qt::AlignCenter|Qt::TextWrapAnywhere,id);
        p.setPen(QColor("#859197"));font.setPixelSize(11);p.setFont(font);
        p.drawText(die.adjusted(0,0,0,-14),Qt::AlignHCenter|Qt::AlignBottom,package);
        if (top()<48) return;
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
    : InstrumentWindow(parent, "icBrowser", "ic", tr("DGscope · IC-database en componenttester"),
                       QSize(1250, 840))
{
    setMinimumSize(980,620);
    auto *root=contentLayout;
    auto *header=new QHBoxLayout;
    root->addLayout(header);
    auto *search=new QLineEdit;
    search->setObjectName("icSearch");
    search->setPlaceholderText(tr("Zoek op type, familie of functie…"));
    search->setClearButtonEnabled(true);
    enum Category { All, Retro, RetroPC, Logic, Chips, Boards, Modules, Functions, Series };
    auto *categoryBox=new QComboBox;
    categoryBox->setObjectName("icCategory");
    categoryBox->addItem(tr("Alle categorieën"),All);
    categoryBox->addItem(tr("Retrocomputers"),Retro);
    categoryBox->addItem(tr("Retro-pc’s"),RetroPC);
    const QStringList quick{"74LS","74HC","74HCT","74xx","4000 CMOS"};
    auto seriesLabel=[](const QString &name) {
        return name.startsWith("74") && name!="74xx" ? name+"xxx" : name;
    };
    for (const auto &name:quick) {
        categoryBox->addItem(seriesLabel(name),Series);
        categoryBox->setItemData(categoryBox->count()-1,name,Qt::UserRole+1);
    }
    categoryBox->addItem(tr("Digitale logica"),Logic);
    categoryBox->addItem(tr("Microcontrollers"),Chips);
    categoryBox->addItem(tr("Ontwikkelborden"),Boards);
    categoryBox->addItem(tr("Radiomodules"),Modules);
    categoryBox->addItem(tr("IC-functies"),Functions);
    categoryBox->setFixedWidth(188);
    header->addWidget(categoryBox);
    auto *filter=new QComboBox;
    filter->setObjectName("icFamily");
    filter->setFixedWidth(188);
    header->addWidget(filter);
    auto groupOf=[](const QJsonArray &row, const QString &family) {
        if (row.size()!=8) return family=="MCU" ? Chips : Functions;
        const auto package=row[1].toString().section('-',0,0);
        if (package=="Module") return Modules;
        return package.endsWith("FP") || package.endsWith("FN") ? Chips : Boards;
    };
    // Build immutable search fields once per browser, in library order.
    struct SearchEntry {
        QString id, series, package, fields;
        QList<int> boards;
        int pins, category;
        bool mapped;
    };
    QVector<SearchEntry> searchIndex;
    searchIndex.reserve(library().size());
    QStringList boardTerms;
    QHash<int,QStringList> groups;
    for (const auto &board:icboards::boards()) {
        boardTerms<<board.keywords().toUpper();
        groups[Retro]<<board.family;
        if (icboards::retroPc(board.family)) groups[RetroPC]<<board.family;
    }
    for (int i=0;i<library().size();++i) {
        const auto row=library().at(i).toArray();
        const auto &part=profiles().at(i);
        const auto &family=part.family;
        const auto id=row[0].toString();
        const auto series=icboards::series(id);
        const auto package=row[1].toString();
        const auto pins=row[4].toArray();
        const int category=groupOf(row,family);
        auto fields=QStringList{id,part.function,family,row[2].toString(),package,
            series,icboards::aliases(id),part.retro ? tr("Retrocomputers") : QString()}.join(' ');
        if (row.size()==8) {
            fields+=" "+QString(id).remove('-').remove(' ');
            for (auto pin:pins) {
                const auto label=pin.toString();
                fields+=" "+label;
                if (label.startsWith("IO")) fields+=" GP"+label;
            }
        }
        searchIndex.append(SearchEntry{id,series,package.section('-',0,-2),fields.toUpper(),
            icboards::membership().value(id),int(pins.size()),category,row.size()==8});
        if (!series.isEmpty()) groups[Logic]<<series;
        if (!family.isEmpty()) groups[category]<<family;
    }
    for (auto &names:groups) {
        names.removeDuplicates();
        names.sort(Qt::CaseInsensitive);
    }
    auto updateFamilies=[=] {
        const QSignalBlocker block(filter);
        const int group=categoryBox->currentData().toInt();
        filter->clear();
        filter->addItem(group==Retro || group==RetroPC ? tr("Alle systemen") : tr("Alle families"));
        for (const auto &name:groups.value(group))
            filter->addItem(group==Logic ? seriesLabel(name) : name,name);
        filter->setVisible(filter->count()>1);
    };
    updateFamilies();
    auto *revision=new QComboBox;
    revision->setObjectName("icRevision");
    revision->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    revision->setFixedWidth(188);
    auto updateRevisions=[=] {
        const QSignalBlocker block(revision);
        revision->clear();
        revision->addItem(tr("Alle modellen"),-1);
        for (int i=0;i<icboards::boards().size();++i) {
            const auto &board=icboards::boards()[i];
            if (board.family==filter->currentData().toString())
                revision->addItem(board.model,i);
        }
        revision->setVisible(revision->count()>1);
    };
    updateRevisions();
    header->addWidget(search,1);
    auto *count=new QLabel;
    header->addWidget(count);
    auto *style=new QComboBox;
    style->setObjectName("icSymbols");
    style->addItems({tr("Poortvormen"),"IEC 60617"});
    header->addWidget(style);
    style->hide();
    auto *sheet=new QPushButton("Datasheet ↗");
    sheet->setObjectName("icSheet");
    auto *shop=new QPushButton("Mouser ↗");
    auto *credits=new QPushButton(tr("Bronnen"));
    for(auto *key:{sheet,shop,credits}) header->addWidget(key);
    auto *body=new QHBoxLayout;
    root->addLayout(body,1);
    auto *list=new QListWidget;
    list->setObjectName("icList");
    list->setFixedWidth(188);
    list->setUniformItemSizes(true);
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    list->setTextElideMode(Qt::ElideMiddle);

    auto *coverage=new QComboBox;
    coverage->setObjectName("icCoverage");
    coverage->addItems({tr("Alle weergaven"),tr("Met intern schema"),tr("Met live test"),tr("Functieblokken"),tr("Bord- en chipindeling")});
    auto *left=new QVBoxLayout;
    body->insertLayout(0,left);
    auto *searchScope=new QComboBox;
    searchScope->setObjectName("icScope");
    searchScope->addItems({tr("In categorie"),tr("Hele database")});
    auto *collection=new QComboBox;
    collection->setObjectName("icCollection");
    collection->addItems({tr("Alle onderdelen"),tr("Favorieten"),tr("Recent gebruikt")});
    collection->addItem(tr("Met notities"));
    auto *packageFilter=new QComboBox;
    auto *pinFilter=new QComboBox;
    packageFilter->setObjectName("icPackageFilter");
    pinFilter->setObjectName("icPinFilter");
    packageFilter->addItem(tr("Alle behuizingen"));
    pinFilter->addItem(tr("Pinnen"),0);
    QStringList packages;
    QList<int> counts;
    for (const auto &entry:std::as_const(searchIndex)) {
        const auto &type=entry.package;
        const int n=entry.pins;
        if (!packages.contains(type)) packages<<type;
        if (!counts.contains(n)) counts<<n;
    }
    packages.sort();
    std::sort(counts.begin(),counts.end());
    packageFilter->addItems(packages);
    for (int n:counts) pinFilter->addItem(tr("Pinnen")+" · "+QString::number(n),n);
    auto *notes=new QPushButton;
    notes->setObjectName("icNotes");
    auto *favorite=new QPushButton;
    favorite->setObjectName("icFavorite");
    left->addWidget(searchScope);
    left->addWidget(revision);
    left->addWidget(collection);
    left->addWidget(coverage);
    left->addWidget(packageFilter);
    left->addWidget(pinFilter);
    auto *clearFilters=new QPushButton(tr("Filters wissen"));
    clearFilters->setObjectName("icClearFilters");
    left->addWidget(clearFilters);
    left->addWidget(favorite);
    left->addWidget(notes);
    left->addWidget(list,1);
    auto *canvas=new Package;
    connect(style,&QComboBox::currentIndexChanged,canvas,[canvas](int index) {
        canvas->iec=index==1;
        canvas->update();
    });
    auto *scroll=new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(canvas);
    auto *diagram=new QVBoxLayout;
    body->addLayout(diagram,1);
    auto *mode=new QTabBar;
    mode->setObjectName("icView");
    mode->addTab("Pinout");
    mode->addTab(tr("Intern schema"));
    mode->addTab(tr("Live test"));
    diagram->addWidget(mode);
    diagram->addWidget(scroll,1);
    auto *side=new QWidget;
    side->setFixedWidth(320);
    body->addWidget(side);
    auto *right=new QVBoxLayout(side);
    right->setContentsMargins(3,0,3,0);
    auto *title=note();
    title->setStyleSheet("font-size:20px;font-weight:bold");
    auto *desc=note();
    desc->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    right->addWidget(title);
    right->addWidget(desc);
    auto *tabs=new QTabWidget;
    tabs->setObjectName("icDetails");
    tabs->tabBar()->setStyleSheet("QTabBar::tab {padding: 6px 7px; font-size:14px;}");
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
    auto *function=new QComboBox;
    function->setObjectName("icFunction");
    function->addItem(tr("Alle pinfuncties"),-1);
    measure->addWidget(function);
    measure->addWidget(selector);
    connect(function,&QComboBox::currentIndexChanged,this,[=](int index){
        canvas->functionFilter=function->itemData(index).toInt();
        canvas->update();
        if (index>0) {
            for (int i=0;i<canvas->layout.masks.size();++i)
                if (canvas->layout.masks[i]&(1<<canvas->functionFilter)) {
                    selector->setCurrentIndex(i);
                    break;
                }
        }
    });
    auto *boardInfo=new QTextBrowser;
    boardInfo->setObjectName("icBoardInfo");
    auto *pinInfo=note();
    measure->addWidget(pinInfo);
    auto *channel=new QComboBox;
    channel->setObjectName("icProbe");
    channel->addItems({"CH1","CH2"});
    for (int i=0;i<8;i++) channel->addItem("Ulegqin · D"+QString::number(i));
    measure->addWidget(channel);
    auto *reading=note();
    reading->setObjectName("icReading");
    measure->addWidget(reading);
    auto *busOpen=new QPushButton("Ulegqin");
    busOpen->hide();
    measure->addWidget(busOpen);
    connect(busOpen,&QPushButton::clicked,this,[this]{if(analyzer)analyzer();});
    connect(channel,&QComboBox::currentIndexChanged,this,[busOpen](int i){busOpen->setVisible(i>=2);});
    measure->addStretch();
    measure->addWidget(note(tr("Plaats de probe zelf op de gekozen pin. Controleer eerst de massa en de toegestane spanning. De app schakelt geen uitgangen in.")));
    auto *gatePage=page(tr("Logica"));
    auto *mapping=note();
    gatePage->addWidget(mapping);
    auto *group=new QComboBox;
    group->setObjectName("icGate");
    gatePage->addWidget(group);
    auto *inputs=new QGridLayout;
    gatePage->addLayout(inputs);
    auto channelBox=[inputs](QString name,int index) {
        auto *box=new QComboBox;
        for(int i=0;i<8;i++)box->addItem(name+" · D"+QString::number(i));
        box->setCurrentIndex(index);
        inputs->addWidget(box,name=="Y" ? 0 : index/2,name=="Y" ? 2 : index%2);
        return box;
    };
    const QList<QComboBox*> channels{channelBox("A",0),channelBox("B",1),channelBox("C",2),channelBox("D",3)};
    auto *y=channelBox("Y",2);
    auto *delay=new QSpinBox;
    delay->setRange(1,10000);
    delay->setValue(2);
    delay->setPrefix(tr("Wachttijd in samples  "));
    gatePage->addWidget(delay);
    auto *truth=new QTableWidget(16,6);
    truth->setObjectName("icTruth");
    truth->setHorizontalHeaderLabels({"A","B",tr("Verwacht"),tr("Gemeten"),"C","D"});
    truth->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    truth->horizontalHeader()->setMinimumSectionSize(24);
    truth->horizontalHeader()->moveSection(4,2);
    truth->horizontalHeader()->moveSection(5,3);
    for (int col : {0,1,4,5}) {
        truth->horizontalHeader()->setSectionResizeMode(col,QHeaderView::Fixed);
        truth->setColumnWidth(col,26);
    }
    truth->verticalHeader()->hide();
    truth->verticalHeader()->setDefaultSectionSize(28);
    truth->setEditTriggers(QAbstractItemView::NoEditTriggers);
    truth->setSelectionMode(QAbstractItemView::NoSelection);
    truth->setFocusPolicy(Qt::NoFocus);
    truth->setFixedHeight(154);
    for (int row=0; row<16; ++row)
        for (int col=0; col<6; ++col) {
            auto *cell=new QTableWidgetItem;
            cell->setTextAlignment(Qt::AlignCenter);
            truth->setItem(row,col,cell);
        }
    gatePage->addWidget(truth);
    auto *logicOpen=new QPushButton("Ulegqin");
    gatePage->addWidget(logicOpen);
    auto *check=new QPushButton(tr("Controleer laatste opname"));
    check->setObjectName("icCheck");
    gatePage->addWidget(check);
    auto *verdict=note();
    verdict->setObjectName("icVerdict");
    gatePage->addWidget(verdict);
    gatePage->addStretch();
    connect(logicOpen,&QPushButton::clicked,this,[this]{if(analyzer)analyzer();});

    auto refreshGate=[=] {
        verdict->clear();
        canvas->mismatch=canvas->observed=canvas->evaluated=false;
        canvas->update();
        const auto g=canvas->circuit.type;
        const int count=canvas->inputCount();
        const bool supported=canvas->profile.live();
        for (int i=0;i<4;++i) {
            channels[i]->setVisible(supported && i<count);
            truth->setColumnHidden(i<2 ? i : i+2,i>=count);
        }
        for (QWidget *w : QList<QWidget*>{y,truth,delay,check,logicOpen})
            w->setVisible(supported);
        if (!supported) {
            mapping->setText(count>4 ? tr("NAND met %1 ingangen. Alle ingangen 1 → 0. Anders → 1. Voor live meten zijn %2 kanalen nodig.").arg(count).arg(count+1)
                                     : tr("Geen testprofiel voor dit IC. Gebruik de pinout en de datasheet."));
            return;
        }
        canvas->active=qMax(0,group->currentIndex());
        QVector<int> numbers;
        if (canvas->profile.multi()) numbers=canvas->profile.units[canvas->active];
        else {
            const auto pins=canvas->circuit.gates[canvas->active];
            numbers.append(pins.a);
            if (pins.b) numbers.append(pins.b);
            numbers.append(pins.y);
        }
        QStringList labels;
        for (int i=0;i<count;++i) labels<<QString("ABCD").mid(i,1)+" → "+QString::number(numbers[i]);
        labels<<"Y → "+QString::number(numbers.last());
        mapping->setText(symbol(canvas->circuit).name+(count>2 ? "\n" : "    ·    ")+labels.join(count>2 ? "  " : "    "));
        truth->setFixedHeight(count==1 ? 96 : 154);
        for (int i=0;i<16;++i) {
            truth->setRowHidden(i,i>=(1<<count));
            for (int j=0;j<count;++j) truth->item(i,j<2 ? j : j+2)->setText(QString::number((i>>j)&1));
            truth->item(i,2)->setText(QString::number(component::expectedRow(g,i,count)));
            truth->item(i,3)->setText("—");
            truth->item(i,3)->setBackground(QBrush());
        }
        if (canvas->mode==2) verdict->setText(tr("Start Continu via USB in Ulegqin."));
    };
    for(auto *box:channels+QList<QComboBox*>{group,y}) connect(box,&QComboBox::currentIndexChanged,this,refreshGate);
    connect(delay,&QSpinBox::valueChanged,this,refreshGate);
    auto evaluate=[=](const logic::Capture &data) {
        const auto g=canvas->circuit.type;
        if (!canvas->profile.live()) return;
        if (!data.valid()) { verdict->setText(tr("Maak eerst een Ulegqin-opname.")); return; }
        QVector<int> selected;
        const int count=canvas->inputCount();
        for (int i=0;i<count;++i) {
            int channel=channels[i]->currentIndex();
            if (selected.contains(channel) || channel==y->currentIndex()) {
                verdict->setText(tr("Kies verschillende digitale ingangen."));
                return;
            }
            selected.append(channel);
        }
        const auto o=component::check(data,g,selected,y->currentIndex(),delay->value());
        int covered=0, errors=0, total=1<<count;
        for(int i=0;i<total;i++) {
            const bool seen=o.good[i]+o.bad[i]>0;
            if (seen) ++covered;
            errors+=o.bad[i];
            auto *cell=truth->item(i,3);
            const bool expected=component::expectedRow(g,i,count);
            cell->setText(!seen ? QStringLiteral("—") : o.bad[i] && o.good[i] ? QStringLiteral("0 / 1")
                               : QString::number(expected != bool(o.bad[i])));
            cell->setBackground(!seen ? QBrush() : QBrush(o.bad[i] ? QColor(240,62,70,100) : QColor(41,193,128,85)));
        }
        canvas->evaluated=true;
        canvas->observed=covered>0;
        canvas->mismatch=errors>0;
        canvas->update();
        verdict->setText(data.source+" · "+canvas->id+" · "+group->currentText()+"\n"+
            tr("%1/%2 combinaties gezien. %3 afwijkende samples.").arg(covered).arg(total).arg(errors)
            +"\n"+tr("Controleer kanaalkeuze en timing. Geen volledige IC-test."));
    };
    connect(check,&QPushButton::clicked,this,[=] {
        if (mode->currentIndex()==2) mode->setCurrentIndex(1);
        evaluate(digital ? digital() : logic::Capture{});
    });
    connect(mode,&QTabBar::currentChanged,this,[=](int index) {
        canvas->mode=index;
        canvas->adjustDrawing();
        style->setVisible(!canvas->layout.valid() && index!=0 && !canvas->diagram());
        if (canvas->layout.valid()) return;
        tabs->setCurrentIndex(index && canvas->inputCount() ? 1 : 0);
        refreshGate();
    });
    connect(tabs,&QTabWidget::currentChanged,this,[=](int index) {
        if (index==1 && !canvas->mode && canvas->inputCount()) mode->setCurrentIndex(1);
        if (index!=1 && canvas->mode && canvas->inputCount()) {
            const QSignalBlocker block(mode);
            mode->setCurrentIndex(0);
            canvas->mode=0;
            canvas->adjustDrawing();
            style->hide();
            refreshGate();
        }
    });
    connect(group,&QComboBox::currentIndexChanged,this,[=](int index) {
        if (index>=0 && canvas->profile.multi() && index<canvas->profile.units.size())
            selector->setCurrentIndex(canvas->profile.units[index].last()-1);
        else if (index>=0 && index<canvas->circuit.gates.size())
            selector->setCurrentIndex(canvas->circuit.gates[index].y-1);
    });
    canvas->selectGate=[group](int index) { group->setCurrentIndex(index); };
    auto *liveTimer=new QTimer(this);
    connect(liveTimer,&QTimer::timeout,this,[=] {
        if (!isVisible() || canvas->mode!=2 || !preview) return;
        const auto block=preview();
        if (block.valid()) evaluate(block);
        else if (canvas->evaluated) refreshGate();
    });
    liveTimer->start(300);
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
        if (!isVisible() || tabs->currentIndex()!=0 || canvas->id.isEmpty()) return;
        if (channel->currentIndex()>=2) {
            auto capture=preview ? preview() : logic::Capture{};
            const bool live=capture.valid();
            if (!live && digital) capture=digital();
            if (!capture.valid()) {
                reading->setText(tr("Maak eerst een Ulegqin-opname."));
                return;
            }
            const int mask=1<<(channel->currentIndex()-2);
            int high=0, edges=0;
            bool previous=capture.data.front() & mask;
            for (unsigned char sample:capture.data) {
                const bool level=sample & mask;
                high+=level;
                edges+=level!=previous;
                previous=level;
            }
            const QString status=live ? tr("Live") : tr("Laatste opname");
            reading->setText(status+" · "+capture.source+"\n"+
                tr("%1 flanken · %2% hoog").arg(edges).arg(high*100./capture.data.size(),0,'f',1)+"\n"+
                tr("Laatste niveau: %1").arg(int(previous))+" · "+
                QString::number(capture.data.size()*1000./capture.rate,'g',4)+" ms");
            return;
        }
        if (!scope || !source) return;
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
        if(index<0){pinInfo->clear();boardInfo->clear();return;}
        canvas->selected=index+1;
        const int gate=canvas->gateIndex(index+1);
        if (gate>=0 && gate!=group->currentIndex() && gate<group->count()) {
            const QSignalBlocker block(group);
            group->setCurrentIndex(gate);
            refreshGate();
        }
        canvas->update();
        const int row=qMin(index,int(canvas->pins.size())-index-1);
        if (canvas->layout.valid()) {
            const auto pt=canvas->layout.pad(index,canvas->drawingWidth(),canvas->drawingHeight(),canvas->mode==1)*canvas->zoom();
            scroll->ensureVisible(qRound(pt.x()),qRound(pt.y()),110,80);
        } else if (!canvas->plcc()) scroll->ensureVisible(canvas->width()/2,qRound(canvas->zoom()*(canvas->top()+row*canvas->pitch+canvas->pitch/2)),0,40);
        const auto s=canvas->pins.value(index);
        const auto u=s.toUpper();
        QString text=tr("Controleer de functie in de datasheet.");
        if(u.contains("GND")) text=tr("Referentiepin. Controleer eerst de massaverbinding.");
        else if(u=="VCC" || u=="VDD" || u=="V+") text=tr("Meet de voedingsspanning en rimpel ten opzichte van de juiste referentie.");
        else if(u=="NC" || u=="DNC") text=tr("Niet aansluiten.");
        else if(s.endsWith("OUT") || s.endsWith("Y")) text=tr("Uitgang. Controleer amplitude, frequentie en pulsbreedte.");
        else if(s.contains("CLK") || s=="TRIG") text=tr("Controleer flanken, frequentie en dutycycle.");
        else if(s.startsWith("/")) text=tr("Actief laag. Controleer het lage niveau en de pulsduur.");
        const auto drawing=canvas->profile.drawing;
        if (drawing==component::Drawing::Bus485) {
            if (index==0) text=tr("Ontvangstuitgang. Vergelijk met A en B terwijl /RE laag is.");
            if (index==1) text=tr("Ontvanger actief bij laag niveau.");
            if (index==2) text=tr("Zender actief bij hoog niveau.");
            if (index==3) text=tr("Zendingang. Vergelijk met A en B terwijl DE hoog is.");
            if (index==5 || index==6) text=tr("Differentieel paar A en B. Controleer het verschil A − B.");
        } else if (drawing==component::Drawing::PicGpio && u.startsWith("GP")) {
            text=index==3 ? tr("GP3 is in GPIO-modus alleen een ingang.") :
                            tr("Controleer de ingestelde pinfunctie en de I/O-richting.");
        } else if (drawing==component::Drawing::VoltageReference) {
            if (index==1) text=tr("Meet de voedingsspanning ten opzichte van pin 4.");
            if (index==5) text=tr("Meet de referentiespanning tussen pin 6 en pin 4.");
        }
        if (!canvas->circuit.supply.isEmpty() && index==canvas->circuit.power-1)
            text=tr("Referentiebereik voeding")+"  "+canvas->circuit.supply+"  ·  "+canvas->pins[canvas->circuit.ground-1]+" "+QString::number(canvas->circuit.ground);
        const int amp=canvas->unitForPin(index+1);
        if (amp>=0) {
            const auto pins=canvas->profile.amplifiers.at(amp);
            text=QString("%1 %2\n+ → %3    − → %4    OUT → %5").arg(canvas->profile.function)
                .arg(amp+1).arg(pins.a).arg(pins.b).arg(pins.y);
        }
        const int unit=canvas->numberedUnit(index+1);
        if (unit>=0) {
            auto numbers=canvas->profile.units[unit];
            const bool multi=canvas->profile.drawing==component::Drawing::MultiGate;
            const QString output=multi ? " → "+QString::number(numbers.takeLast()) : QString();
            QStringList inputs;
            for (int n:numbers) inputs<<QString::number(n);
            text=(multi ? canvas->profile.function : canvas->profile.stages[unit])+"  ·  "+
                inputs.join(", ")+output+"\n"+tr("De nummers in het schema zijn pinnummers.");
        }
        if (unit>=0 && (drawing==component::Drawing::BufferBank || drawing==component::Drawing::SwitchBank)) {
            QStringList lines;
            for (int i=0;i<canvas->profile.units.size();++i) {
                const auto &u=canvas->profile.units[i];
                if (u.contains(index+1)) lines<<QString("%1 %2 %3    ·    %4 %5").arg(u[0])
                    .arg(drawing==component::Drawing::SwitchBank ? "↔" : "→").arg(u[1])
                    .arg(canvas->profile.stages[i].section(' ',2)).arg(u[2]);
            }
            text=canvas->profile.function+"\n"+lines.join("\n");
        }
        if (unit>=0 && drawing==component::Drawing::Blocks) {
            const auto stage=canvas->profile.stages[unit];
            QString tip;
            if (stage=="UP · DOWN") tip=tr("Controleer de telpulsen. De andere klokingang moet hoog blijven.");
            if (stage=="SUPPLY") tip=tr("Controleer de voeding per pin in de datasheet.");
            if (stage=="ADDR") tip=tr("Controleer de adreslijnen tijdens een buscyclus.");
            if (stage=="DATA") tip=tr("Vergelijk de datalijnen met de lees- en schrijfsignalen.");
            if (stage=="CLK") tip=tr("Controleer frequentie, flanken en dutycycle van de klok.");
            if (stage=="RESET") tip=tr("Controleer of reset na het inschakelen wordt vrijgegeven.");
            if (stage=="IRQ") tip=tr("Controleer op een blijvend actieve interrupt.");
            if (stage=="SPI DATA") tip=tr("Vergelijk de data met de klok en chipselectie.");
            if (stage=="FB · COMP") tip=tr("Vergelijk de terugkoppeling met de referentie in de datasheet.");
            if (stage=="ADC IN") tip=tr("Vergelijk het ingangssignaal met het bereik van de omzetter.");
            if (stage=="DAC OUT") tip=tr("Controleer de uitgang na het laden van een nieuwe code.");
            if (stage.startsWith("Q0") && canvas->profile.function=="BIN" &&
                canvas->profile.stages.contains("TC"))
                tip=tr("Bij vrij tellen deelt Q0 de klok door 2 en Q3 door 16.");
            if (!tip.isEmpty()) text=stage+"  ·  "+s+"\n"+tip;
        }
        if (drawing==component::Drawing::Darlington) {
            if (unit>=0)
                text+=QStringLiteral("\n")+tr("Controleer of de uitgang laag wordt bij een actieve ingang.");
            else if (u=="COM")
                text=tr("COM is de gemeenschappelijke kathode van de vrijloopdiodes.");
            else
                text=tr("E is de gemeenschappelijke emitter van de uitgangstransistoren.");
        }
        if (canvas->layout.valid()) {
            boardInfo->setHtml(controller::reference(canvas->id,s,desc->toolTip()));
            text=pinInfo->fontMetrics().elidedText(s,Qt::ElideRight,277)+"\n"+tr("Meer pinfuncties en grenzen bij Bordinfo.");
            if (!canvas->layout.chip && canvas->layout.kind!="Module" && canvas->layout.kind!="GPIO")
                text+="\n"+tr("De nummers zijn posities in de tekening. Volg de opdruk op de print.");
        }
        pinInfo->setText(text);
    });
    auto remember=[canvas] {
        if (canvas->id.isEmpty()) return;
        QSettings settings;
        auto ids=settings.value("ic/recent").toStringList();
        ids.removeAll(canvas->id);
        ids.prepend(canvas->id);
        settings.setValue("ic/recent",ids.mid(0,20));
    };
    connect(list,&QListWidget::itemClicked,this,remember);
    connect(list,&QListWidget::itemActivated,this,remember);
    connect(selector,&QComboBox::activated,this,remember);
    connect(search,&QLineEdit::returnPressed,this,remember);
    canvas->choose=[=](int n) {
        remember();
        const int gate=canvas->gateIndex(n);
        if (canvas->mode && !canvas->layout.valid() && !canvas->diagram() && gate<0) mode->setCurrentIndex(0);
        if (gate>=0 && canvas->mode) group->setCurrentIndex(gate);
        selector->setCurrentIndex(n-1);
    };
    auto current=[list] {
        return list->currentItem()?library().at(list->currentItem()->data(Qt::UserRole).toInt()).toArray():QJsonArray{};
    };
    auto *planPage=page(tr("Meetplan"));
    tabs->addTab(boardInfo,tr("Bordinfo"));
    planPage->setContentsMargins(0,0,0,0);
    auto *planScroll=new QScrollArea;
    planScroll->setFrameShape(QFrame::NoFrame);
    planScroll->setWidgetResizable(true);
    auto *planBody=new QWidget;
    auto *layoutPlan=new QVBoxLayout(planBody);
    planScroll->setWidget(planBody);
    planPage->addWidget(planScroll);
    auto *model=new QComboBox;
    model->setObjectName("icModel");
    model->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    layoutPlan->addWidget(model);
    auto *compare=new QPushButton;
    compare->setObjectName("icCompare");
    layoutPlan->addWidget(compare);
    auto *guide=new QWidget;
    auto *plan=new QVBoxLayout(guide);
    plan->setContentsMargins(0,0,0,0);
    layoutPlan->addWidget(guide);
    auto *panel=new iccheck::SignalPanel(this);
    layoutPlan->addWidget(panel);
    layoutPlan->addStretch();
    panel->hide();
    panel->selectPin=[selector](int n) { selector->setCurrentIndex(n-1); };
    auto *position=note();
    position->setObjectName("icPosition");
    plan->addWidget(position);
    auto *clock=note(), *reset=note(), *signal=note();
    clock->setObjectName("icClock");
    auto section=[plan](QString heading,QLabel *label) {
        auto *caption=note(heading);
        caption->setStyleSheet("font-weight:bold");
        plan->addWidget(caption);
        label->setTextInteractionFlags(Qt::TextSelectableByMouse);
        plan->addWidget(label);
        plan->addSpacing(6);
    };
    section(tr("Klok"),clock);
    section("Reset",reset);
    section(tr("Verwacht signaal"),signal);
    auto *symptom=new QComboBox;
    symptom->setObjectName("icSymptom");
    symptom->addItems({tr("Diagnose kiezen"),tr("Start niet"),tr("Beeld of geheugen"),tr("Geen geluid"),tr("Geen schijfactiviteit")});
    plan->addWidget(symptom);
    auto *advice=note();
    plan->addWidget(advice);
    auto *substitute=note();
    plan->addWidget(substitute);
    auto *reference=new QPushButton(tr("Systeemdocumentatie"));
    reference->setObjectName("icBoardReference");
    plan->addWidget(reference);
    connect(reference,&QPushButton::clicked,this,[model] {
        if (model->currentIndex()<0) return;
        const QUrl url(icboards::boards().at(model->currentData().toInt()).reference());
        if (url.isValid() && url.scheme()=="https" && !url.host().isEmpty())
            QDesktopServices::openUrl(url);
    });
    plan->addStretch();
    auto showBoard=[=] {
        if (model->currentIndex()<0) return;
        const auto &board=icboards::boards().at(model->currentData().toInt());
        panel->hide();
        guide->show();
        compare->setText(tr("Meetpunten · %1").arg(board.clockPart));
        compare->setToolTip(tr("Open de referentiechip en de bijbehorende meetpunten."));
        const bool shortBoard=board.positions.value("8500")=="U6";
        const bool drive=board.family=="Commodore 1541" || board.family=="Commodore 1571" ||
                         board.family=="Commodore 1581";
        auto loc=board.positions.value(canvas->id);
        position->setText(loc.isEmpty() ? QString() : canvas->id+"   ·   "+loc.replace(",",", "));
        position->setVisible(!loc.isEmpty());
        symptom->setItemText(2,drive ? tr("Geheugen") : tr("Beeld of geheugen"));
        symptom->setItemText(3,drive ? tr("Motor stil") : tr("Geen geluid"));
        QString hint;
        switch (symptom->currentIndex()) {
        case 1:
            hint=shortBoard ? tr("Zwart scherm? Controleer klok en reset op U6, daarna /CS op U4 (22) en /CASRAM op U8 (22).")
                : board.family=="Commodore 64" && board.positions.contains("6510") ? tr("Zwart scherm? Controleer de 6510-klok en reset, daarna de KERNAL-selectie (U4, pin 20) en de PLA (U17).")
                : tr("Controleer eerst voeding, klok en reset. Zoek daarna busactiviteit en ROM-selectie.");
            break;
        case 2:
            hint=drive ? tr("Controleer bij geheugenfouten RAM-selectie en busactiviteit van de drive.")
                : board.family=="ZX Spectrum" && board.model.startsWith("48K") ? tr("Controleer bij blokken in beeld eerst het lage RAM (IC6–IC13), daarna het hoge RAM. Let op de 4532-bankvariant.")
                : board.family=="Commodore Amiga" ? tr("Controleer de videosynchronisatie en de RAS- en CAS-pulsen van Agnus of Alice vóór je RAM vervangt.")
                : tr("Controleer bij beeldfouten de adreslijnen en RAM-selectie. Vergelijk datalijnen bij dezelfde geheugentoegang.");
            break;
        case 3:
            hint=drive ? tr("Controleer de motorsturing bij een leesopdracht.")
                : shortBoard ? tr("SID stil? Controleer U9 op klok (6), /CS (8) en audio (27) tijdens afspelen.")
                : board.family=="Commodore 64" && board.positions.contains("6581") ? tr("SID stil? Controleer op U18 de klok (6), /CS (8) tijdens afspelen en audio (27). Controleer daarna de uitgangstrap.")
                : tr("Controleer klok en schrijfactiviteit op de geluidschip tijdens afspelen. Volg het audiosignaal naar de versterker.");
            break;
        case 4:
            hint=tr("Controleer de reset en klok van de drive. Zoek bij een leesopdracht activiteit op STEP, TRACK 0 en de datalijnen.");
            break;
        }
        advice->setText(hint);
        advice->setVisible(!hint.isEmpty());
        const auto id=canvas->id;
        QString replacement;
        if (board.model.contains("250425") && (id=="7701" || id=="8701")) replacement=tr("U31 op 250425-01 kan een 7701 of 8701 zijn. Controleer de printrevisie.");
        if (board.family=="Commodore 1581" && (id=="WD1770" || id=="WD1772")) replacement=tr("1581 U4 accepteert WD1770 of WD1772. J1 hoort alleen bij WD1770.");
        if (id=="6581" || id=="8580") replacement=tr("6581 en 8580 gebruiken verschillende voedingsspanningen. Niet rechtstreeks uitwisselen.");
        if (id=="4532") replacement=tr("Kies dezelfde H/L-bankvariant. Controleer de geheugenlinks van de print.");
        if (id=="8375" || id=="8372A" || id=="8372B" || id=="8371" || id=="8370")
            replacement=tr("Vergelijk het volledige Agnus-nummer en de printrevisie. Dezelfde PLCC-84 past mechanisch bij verschillende pinouts.");
        if (id=="4464" || id=="41464") replacement=tr("4464 en 41464 zijn kandidaten bij dezelfde DIP-18-pinout. Vergelijk snelheid, refresh en voedingsspanning.");
        substitute->setText(replacement);
        substitute->setVisible(!replacement.isEmpty());
        reference->setVisible(!board.reference().isEmpty());
        reference->setToolTip(board.reference());
        clock->setText(tr(board.clock));
        reset->setText(tr(board.reset));
        signal->setText(tr(board.signal));
    };
    connect(model,&QComboBox::currentIndexChanged,this,showBoard);
    connect(symptom,&QComboBox::currentIndexChanged,this,showBoard);
    auto selectedBoard=[=] { return searchScope->currentIndex() ? -1 : revision->currentData().toInt(); };
    auto noteKey=[](QString id) { return QString::fromLatin1(id.toUtf8().toHex()); };
    auto updateNotes=[=] {
        notes->setEnabled(!canvas->id.isEmpty());
        notes->setText(QSettings().contains("ic/notes/"+noteKey(canvas->id)) ?
                       tr("Notitie bekijken") : tr("Notitie toevoegen"));
    };
    auto updatePart=[=] {
        const auto row=current();
        const int rowIndex=list->currentItem() ? list->currentItem()->data(Qt::UserRole).toInt() : -1;
        const int previousCount=canvas->inputCount();
        const bool previousLayout=canvas->layout.valid();
        canvas->load(row, profiles().value(rowIndex));
        const bool mapped=canvas->layout.valid();
        if (mapped!=previousLayout) mode->setCurrentIndex(0);
        const QSignalBlocker updatingFunction(function);
        function->setVisible(mapped);
        function->clear();
        function->addItem(tr("Alle pinfuncties"),-1);
        canvas->functionFilter=-1;
        int available=0;
        for (auto mask:canvas->layout.masks) available|=mask;
        for (int i=0;i<controller::functions.size();++i)
            if (available&(1<<i)) function->addItem(controller::functions[i],i);
        updateNotes();
        favorite->setEnabled(!row.isEmpty());
        favorite->setText(QSettings().value("ic/favorites").toStringList().contains(canvas->id)
                          ? tr("★ Favoriet") : tr("☆ Favoriet"));
        const bool readingPlan=tabs->currentIndex()==3;
        const QSignalBlocker changing(model);
        const auto previous=model->currentData();
        model->clear();
        int preferred=0, priority=0;
        const auto query=search->text().trimmed();
        const auto tokens=query.split(' ',Qt::SkipEmptyParts);
        const auto boardIds=icboards::membership().value(canvas->id);
        for (int i:boardIds) {
            const auto &board=icboards::boards()[i];
            model->addItem(board.family+" · "+board.model,i);
            const bool familyMatch=!searchScope->currentIndex() && (filter->currentData().toString()==board.family
                || (categoryBox->currentData().toInt()==RetroPC && !filter->currentIndex() && icboards::retroPc(board.family)));
            int rank=0;
            if (query.contains(board.family,Qt::CaseInsensitive)) ++rank;
            if (query.contains(board.model,Qt::CaseInsensitive)) rank+=5;
            for (const auto &token:tokens)
                if (token.size()>=2 && boardTerms.at(i).contains(token,Qt::CaseInsensitive)) rank+=4;
            for (const auto &loc:board.positions.value(canvas->id).split(',',Qt::SkipEmptyParts))
                if (tokens.contains(loc,Qt::CaseInsensitive)) rank+=6;
            if (familyMatch) rank+=100;
            if (i==selectedBoard()) rank+=200;
            if (rank>priority) { preferred=model->count(); priority=rank; }
        }
        if (priority>0) model->setCurrentIndex(preferred-1);
        else if (previous.isValid() && model->findData(previous)>=0) model->setCurrentIndex(model->findData(previous));
        tabs->setTabVisible(1,!mapped && (model->count()==0 || canvas->profile.live()));
        tabs->setTabVisible(4,mapped);
        tabs->setTabVisible(3,model->count()>0);
        showBoard();
        if (previousCount!=canvas->inputCount() && canvas->profile.live()) {
            const QSignalBlocker block(y);
            y->setCurrentIndex(qMax(2,canvas->inputCount()));
        }
        reading->clear();
        side->setEnabled(!row.isEmpty());
        title->setText(canvas->id+"   "+canvas->package);
        const auto description=row.at(2).toString();
        desc->setToolTip(description);
        QTextLayout layout(description,desc->font());
        layout.beginLayout();
        QString summary=description;
        for (int i=0;i<3;++i) {
            auto line=layout.createLine();
            if (!line.isValid()) break;
            line.setLineWidth(310);
            if (i==2 && line.textStart()+line.textLength()<description.size())
                summary=description.left(line.textStart())+desc->fontMetrics().elidedText(
                    description.mid(line.textStart()),Qt::ElideRight,310);
        }
        layout.endLayout();
        desc->setText(summary);
        const QSignalBlocker block(group);
        group->clear();
        selector->clear();
        QStringList pinLabels;
        pinLabels.reserve(canvas->pins.size());
        for(int i=0;i<canvas->pins.size();++i)
            pinLabels.append(QStringLiteral("Pin %1    %2").arg(i+1).arg(canvas->pins[i]));
        selector->addItems(pinLabels);
        const auto url=QUrl(row.at(3).toString());
        sheet->setEnabled(!row.isEmpty());
        sheet->setText(url.isEmpty() ? tr("Zoek PDF ↗") : QString("Datasheet ↗"));
        sheet->setToolTip(url.toString());
        shop->setEnabled(!row.isEmpty());
        const int gates=canvas->profile.multi() ? canvas->profile.units.size() : canvas->circuit.gates.size();
        if (row.isEmpty() || (!canvas->profile.live() && mode->currentIndex()==2)) mode->setCurrentIndex(0);
        mode->setTabText(0,mapped ? tr("Bovenkant") : QString("Pinout"));
        mode->setTabText(1,mapped ? tr("Onderkant") : canvas->profile.drawing==component::Drawing::Ports ? tr("Functieblok") : tr("Intern schema"));
        mode->setTabEnabled(1,!row.isEmpty());
        tabs->setTabEnabled(1,gates>0);
        if (readingPlan && model->count()) tabs->setCurrentIndex(3);
        else if ((!mapped && canvas->mode==1) || tabs->currentIndex()==3) tabs->setCurrentIndex(gates ? 1 : 0);
        style->setVisible(canvas->mode && gates && !canvas->profile.multi());
        mode->setTabEnabled(2,canvas->profile.live());
        group->setVisible(gates>0);
        for (int i=1;i<=gates;++i) group->addItem(tr("Poort %1").arg(i));
        if (canvas->profile.multi()) selector->setCurrentIndex(canvas->profile.units.first().first()-1);
        refreshGate();
    };
    connect(list,&QListWidget::currentRowChanged,this,updatePart);
    connect(sheet,&QPushButton::clicked,this,[current]{
        QUrl url(current().at(3).toString());
        if (url.isEmpty()) {
            url=QUrl("https://www.alldatasheet.com/view.jsp");
            QUrlQuery args;
            args.addQueryItem("Searchword",current().at(0).toString());
            url.setQuery(args);
        }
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
        // Preserve the exact manufacturer match ahead of a generic family hit.
        static const QRegularExpression maker(
            R"(\b(?:(?:MOS|CSG)\s*(?=\d)|(?:SN|DM|HD|MC|TC|MM|F|M|GD|KM|IDT|CD)\s*-?\s*(?=74[0-9A-Z])|(?:CD|HEF|HCF|MC1)\s*(?=4\d)|MC(?=68)|(?:ZILOG|INTEL)\s+(?=[A-Z0-9])))");
        key.remove(maker);
        // Keep the full logic family, gate count and A revision.
        // Remove package codes only at the end of a complete part token.
        static const QRegularExpression suffix(R"(\b(74[A-Z]{0,6}(?:[1-4]G)?\d{2,5}A?|4[05]\d\d)B?(?:N|P|D|E|J|M|PW|DR|DTR|PWR|NSR|DBR|DGGR|DGV|DGG|DL|SO|DIP)\b)");
        key.replace(suffix,"\\1");
        const auto &data=library();
        // Avoid switching back to Pinout while replacing the search results.
        const QSignalBlocker rebuilding(list);
        list->setUpdatesEnabled(false);
        list->clear();
        int best=0, score=-1;
        const int category=searchScope->currentIndex() ? All : categoryBox->currentData().toInt();
        const auto family=category==Series ? categoryBox->currentData(Qt::UserRole+1).toString()
                                           : filter->currentData().toString();
        const int chosen=selectedBoard();
        revision->setEnabled(!searchScope->currentIndex());
        static const QRegularExpression location(R"(^(?:U[A-Z]?|UAB|IC|A20)\d+$)");
        const auto words=key.split(' ',Qt::SkipEmptyParts);
        const bool apple=key.contains("APPLE") || (category!=All && family=="Apple II");
        const auto isLocation=[apple](const QString &word) {
            static const QRegularExpression socket(R"(^[A-K](?:[1-9]|1[0-4])$)");
            return location.match(word).hasMatch() || (apple && socket.match(word).hasMatch());
        };
        QStringList positions, terms;
        for (const auto &word:words)
            (isLocation(word) ? positions : terms).append(word);
        const bool positionQuery=!positions.isEmpty();
        const int subset=collection->currentIndex();
        QStringList ids, annotated;
        if (subset==1 || subset==2)
            ids=QSettings().value(subset==1?"ic/favorites":"ic/recent").toStringList();
        if (subset==3) {
            QSettings settings;
            settings.beginGroup("ic/notes");
            annotated=settings.childKeys();
        }
        const int pinCount=pinFilter->currentData().toInt();
        const auto package=packageFilter->currentIndex() ? packageFilter->currentText() : QString();
        const int show=coverage->currentIndex();
        const auto mcKey="MC"+key;
        for(int i=0;i<searchIndex.size();++i) {
            const auto &entry=searchIndex.at(i);
            const auto &id=entry.id;
            const auto &part=profiles().at(i);
            if ((subset==1 || subset==2) && !ids.contains(id)) continue;
            if (subset==3 && !annotated.contains(noteKey(id))) continue;
            if (pinCount && entry.pins!=pinCount) continue;
            if (!package.isEmpty() && entry.package!=package) continue;
            const auto &series=entry.series;
            const auto &memberships=entry.boards;
            if (chosen>=0 && !memberships.contains(chosen)) continue;
            const bool mapped=entry.mapped;
            const bool retro=category==Retro || category==RetroPC;
            if (retro && !part.retro && memberships.isEmpty()) continue;
            if (category==Logic || category==Series) {
                if (family.isEmpty() ? (part.family!="Logic" && series.isEmpty()) : series!=family) continue;
            } else if (category!=All && !retro) {
                if (entry.category!=category || (!family.isEmpty() && family!=part.family)) continue;
            }
            QList<int> systems;
            for (int index:memberships) {
                if (chosen>=0 && index!=chosen) continue;
                const auto &system=icboards::boards()[index].family;
                if (category==RetroPC && !icboards::retroPc(system)) continue;
                if (retro && !family.isEmpty() && system!=family) continue;
                systems<<index;
            }
            if (retro && (category==RetroPC || !family.isEmpty()) && systems.isEmpty()) continue;
            const bool ports=part.drawing==component::Drawing::Ports;
            if ((show==1 && ports) || (show==2 && !part.live()) ||
                (show==3 && (!ports || mapped)) || (show==4 && !mapped)) continue;
            int rank=id.compare(query,Qt::CaseInsensitive)==0?4:id.compare(key,Qt::CaseInsensitive)==0?3:
                id.startsWith(key,Qt::CaseInsensitive)?2:id.contains(key,Qt::CaseInsensitive)?1:0;
            if (!key.isEmpty() && id.compare(mcKey,Qt::CaseInsensitive)==0) rank=3;
            if (positionQuery || (!rank && !key.isEmpty())) {
                auto matches=[&](int board) {
                    if (positionQuery) {
                        if (board<0) return false;
                        const auto refs=icboards::boards()[board].positions.value(id).split(',');
                        for (const auto &pos:positions) if (!refs.contains(pos)) return false;
                    }
                    for (const auto &term:terms)
                        if (!entry.fields.contains(term) && (board<0 || !boardTerms.at(board).contains(term))) return false;
                    return true;
                };
                bool match=!positionQuery && matches(-1);
                for (int j:systems) if (!match && matches(j)) match=true;
                if (!match) continue;
            }
            if(query.isEmpty() && id=="74HC00" && subset!=2) rank=5;
            if (subset==2) rank=0;
            if(rank>score){best=list->count();score=rank;}
            auto *item=new QListWidgetItem(id);
            int position=list->count();
            if (subset==2) while (position && ids.indexOf(list->item(position-1)->text())>ids.indexOf(id)) --position;
            list->insertItem(position,item);
            item->setData(Qt::UserRole,i);
            const auto row=data.at(i).toArray();
            item->setToolTip(id+" · "+row.at(1).toString()+" · "+row.at(2).toString());
        }
        count->setText(QString::number(list->count())+" / "+QString::number(data.size()));
        list->setCurrentRow(list->count()?best:-1);
        updatePart();
        list->setUpdatesEnabled(true);
        if(list->currentItem())list->scrollToItem(list->currentItem(),QAbstractItemView::PositionAtCenter);
    };
    connect(compare,&QPushButton::clicked,this,[=] {
        if (model->currentIndex()<0) return;
        if (!panel->isHidden()) { showBoard(); return; }
        const int chosen=model->currentData().toInt();
        const auto &board=icboards::boards()[chosen];
        if (canvas->id!=board.clockPart) {
            // Navigate to the actual reference package before highlighting a physical pin.
            const QSignalBlocker a(search),b(filter),c(revision),d(collection),e(packageFilter),
                f(pinFilter),g(coverage),h(searchScope);
            const QSignalBlocker categoryBlock(categoryBox);
            categoryBox->setCurrentIndex(categoryBox->findData(Retro));
            updateFamilies();
            filter->setCurrentIndex(filter->findData(board.family));
            updateRevisions();
            revision->setCurrentIndex(revision->findData(chosen));
            for (auto *option:{searchScope,collection,packageFilter,pinFilter,coverage})
                option->setCurrentIndex(0);
            search->setText(board.clockPart);
            searchNow();
        }
        if (canvas->id!=board.clockPart || model->findData(chosen)<0) return;
        model->setCurrentIndex(model->findData(chosen));
        tabs->setCurrentIndex(3);
        guide->hide();
        panel->show();
        compare->setText(tr("Terug naar meetplan"));
        compare->setToolTip({});
        panel->prepare(board,canvas->pins,channel->currentIndex());
        remember();
    });
    connect(selector,&QComboBox::currentIndexChanged,this,[=](int index) {
        if (index>=0 && panel->isVisible() && !panel->follow(index+1)) showBoard();
    });
    connect(clearFilters,&QPushButton::clicked,this,[=] {
        const QSignalBlocker blockSearch(search);
        search->clear();
        for (auto *option:{categoryBox,searchScope,collection,packageFilter,pinFilter,coverage}) {
            const QSignalBlocker block(option);
            option->setCurrentIndex(0);
        }
        updateFamilies();
        updateRevisions();
        searchNow();
    });
    connect(search,&QLineEdit::textChanged,this,searchNow);
    connect(searchScope,&QComboBox::currentIndexChanged,this,searchNow);
    connect(collection,&QComboBox::currentIndexChanged,this,searchNow);
    connect(revision,&QComboBox::currentIndexChanged,this,searchNow);
    for (auto *box:{categoryBox,filter}) {
        connect(box,&QComboBox::currentIndexChanged,this,[=] {
            if (box==categoryBox) updateFamilies();
            updateRevisions();
            const QSignalBlocker changing(searchScope);
            searchScope->setCurrentIndex(0);
            searchNow();
        });
        connect(box,&QComboBox::activated,this,[searchScope] { searchScope->setCurrentIndex(0); });
    }
    connect(favorite,&QPushButton::clicked,this,[=] {
        QSettings settings;
        auto ids=settings.value("ic/favorites").toStringList();
        if (!ids.removeAll(canvas->id)) ids<<canvas->id;
        settings.setValue("ic/favorites",ids);
        if (collection->currentIndex()==1) searchNow();
        else favorite->setText(ids.contains(canvas->id) ? tr("★ Favoriet") : tr("☆ Favoriet"));
    });
    connect(packageFilter,&QComboBox::currentIndexChanged,this,searchNow);
    connect(pinFilter,&QComboBox::currentIndexChanged,this,searchNow);
    connect(notes,&QPushButton::clicked,this,[=] {
        const auto key="ic/notes/"+noteKey(canvas->id);
        QSettings settings;
        QDialog dialog(notes);
        dialog.setWindowTitle(tr("Reparatienotitie")+" · "+canvas->id);
        auto *layout=new QVBoxLayout(&dialog);
        auto *editor=new QPlainTextEdit(settings.value(key).toString());
        editor->setObjectName("icNoteEditor");
        layout->addWidget(editor);
        layout->addWidget(note(tr("Alleen lokaal opgeslagen. Maak de tekst leeg en sla op om de notitie te verwijderen.")));
        auto *buttons=new QDialogButtonBox;
        buttons->addButton(tr("Opslaan"),QDialogButtonBox::AcceptRole);
        buttons->addButton(tr("Annuleren"),QDialogButtonBox::RejectRole);
        layout->addWidget(buttons);
        connect(buttons,&QDialogButtonBox::accepted,&dialog,[&] {
            const auto body=editor->toPlainText();
            if (body.trimmed().isEmpty()) settings.remove(key);
            else settings.setValue(key,body);
            settings.sync();
            if (settings.status()!=QSettings::NoError) QMessageBox::warning(&dialog,canvas->id,tr("Notitie opslaan mislukt."));
            else dialog.accept();
        });
        connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        dialog.resize(510,330);
        if (dialog.exec()==QDialog::Accepted) {
            remember();
            updateNotes();
            if (collection->currentIndex()==3) searchNow();
        }
    });
    connect(coverage,&QComboBox::currentIndexChanged,this,searchNow);
    root->addWidget(note(tr("Controleer typenummer, behuizing en pinaanduiding altijd in de fabrikantdatasheet. De tekening is schematisch.")));
    searchNow();
}
