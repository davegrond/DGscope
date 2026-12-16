#include "videolab.h"
#include <QLabel>
#include <QVBoxLayout>
#include "theme.h"
#include <QPainter>
#include "instrumentchrome.h"
#include <QScreen>
#include <cmath>

namespace {
enum Kind { Wave, Vector, Parade };
const QColor phosphor("#45f3c1"), text("#c1d9e8"), grid("#253d50");
const QColor rgb[] = {QColor("#ff626d"), QColor("#45ef9c"), QColor("#589aff")};

// BT.601 colour differences, centred on neutral grey. Cr points up.
QPointF vectorPoint(QRgb pixel)
{
    const double r = qRed(pixel), g = qGreen(pixel), b = qBlue(pixel);
    const double y = .299*r + .587*g + .114*b;
    return {(b-y)/(1.772*255.), (y-r)/(1.402*255.)};
}

class Monitor final : public QWidget {
public:
    explicit Monitor(Kind kind, QWidget *parent) : QWidget(parent), kind(kind) {
        setAccessibleName(title());
    }
    void setFrame(const composite::Picture &frame, const QImage &image) {
        lines = frame.lines;
        pixels = image;
        rate = frame.rate;
        trace = {};
        update();
    }
private:
    Kind kind;
    QVector<QVector<float>> lines;
    QImage pixels, trace;
    double rate = 0;
    QString title() const {
        return kind == Wave ? "WAVEFORM" : kind == Vector ? "VECTORSCOPE" : "RGB PARADE";
    }
    void buildTrace(int w, int h) {
        trace = QImage(w,h,QImage::Format_ARGB32_Premultiplied);
        trace.fill(Qt::transparent);
        if (pixels.isNull() || rate <= 0) return;
        QVector<int> hits(w*h);
        auto hit = [&](int x, int y) {
            if (x>=0 && x<w && y>=0 && y<h) ++hits[y*w+x];
        };
        for (int row = 0; row < pixels.height(); ++row) {
            const auto &line = lines.at(row);
            if (line.isEmpty()) continue;
            if (kind == Wave) {
                // Use the back porch after burst as zero. Keep the nominal
                // 700 mV reference so changes in signal level remain visible.
                const int a = qRound(rate*8.35e-6), b = qRound(rate*9.25e-6);
                if (b > line.size() || b <= a) continue;
                double black = 0;
                for (int i=a; i<b; ++i) black += line[i];
                black /= b-a;
                int lastX = 0, lastY = 0;
                for (int i=0; i<line.size(); ++i) {
                    const double ire = (line[i]-black)/.007;
                    const int x = qRound(i*double(w-1)/(line.size()-1));
                    const int y = qRound((150-ire)*(h-1)/200);
                    // Fill horizontal gaps only when magnifying the raw samples.
                    for (int k = lastX+1; k < x; ++k)
                        hit(k,lastY+(y-lastY)*(k-lastX)/(x-lastX));
                    hit(x,y);
                    lastX = x;
                    lastY = y;
                }
                continue;
            }
            const auto *src = reinterpret_cast<const QRgb *>(pixels.constScanLine(row));
            for (int x=0; x<pixels.width(); ++x) {
                const QRgb c = src[x];
                if (kind == Vector) {
                    const auto v = vectorPoint(c);
                    hit(qRound((.5+v.x()*.8)*(w-1)), qRound((.5+v.y()*.8)*(h-1)));
                } else {
                    const int x0 = x*(w/3)/pixels.width();
                    hit(x0, qRound((255-qRed(c))*(h-1)/255.));
                    hit(x0+w/3, qRound((255-qGreen(c))*(h-1)/255.));
                    hit(x0+2*(w/3), qRound((255-qBlue(c))*(h-1)/255.));
                }
            }
        }
        // Logarithmic density keeps infrequent excursions visible.
        for (int y=0; y<h; ++y) {
            auto *dst = reinterpret_cast<QRgb *>(trace.scanLine(y));
            for (int x=0; x<w; ++x) {
                const int n = hits[y*w+x];
                if (!n) continue;
                QColor ink = kind == Parade ? rgb[qMin(2,x/(w/3))] : phosphor;
                ink.setAlpha(qMin(255, 54+int(37*std::log1p(n))));
                dst[x] = qPremultiply(ink.rgba());
            }
        }
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.fillRect(rect(), QColor("#040b12"));
        auto font = theme::monoFont();
        font.setPixelSize(height() < 200 ? 10 : 12);
        p.setFont(font);
        QRect area = rect().adjusted(38,10,-12,-12);
        if (area.height()<32 || area.width()<55) return;
        if (kind == Vector) {
            const int d = qMin(width()-44,height()-8);
            area = QRect((width()-d)/2, (height()-d)/2, d,d);
            p.setRenderHint(QPainter::Antialiasing);
            const QPointF center = QRectF(area).center();
            p.setPen(grid);
            for (double fraction : {.25,.5,.75,1.})
                p.drawEllipse(center, d*.49*fraction,d*.49*fraction);
            for (int i=0; i<12; ++i) {
                const double angle = i*3.14159265359/6;
                p.drawLine(center, center+QPointF(std::cos(angle),std::sin(angle))*(d*.49));
            }
        } else {
            if (kind == Parade) area.setWidth(area.width()/3*3);
            const int divisions = kind == Wave ? 10 : 3;
            for (int i=0; i<=divisions; ++i) {
                const int x = area.left()+i*(area.width()-1)/divisions;
                p.setPen(grid);
                p.drawLine(x,area.top(),x,area.bottom());
            }
            for (int i=0; i<=4; ++i) {
                const int y = area.top()+i*(area.height()-1)/4;
                const int level = kind == Wave ? 150-i*50 : 100-i*25;
                p.setPen(level == 0 || level == 100 ? QColor("#476175") : grid);
                p.drawLine(area.left(),y,area.right(),y);
                p.setPen(text);
                p.drawText(QRect(1,y-8,31,16),Qt::AlignVCenter|Qt::AlignRight,QString::number(level));
            }
        }
        if (trace.size() != area.size()) buildTrace(area.width(),area.height());
        p.drawImage(area.topLeft(),trace);
        if (kind == Vector) {
            static const QRgb targets[] = {0xff0000,0xff00ff,0x0000ff,0x00ffff,0x00ff00,0xffff00};
            static const char *names[] = {"R","Mg","B","Cy","G","Yl"};
            for (int i=0; i<6; ++i) {
                const auto v = vectorPoint(targets[i]);
                const QPointF center = QRectF(area).center();
                const QPointF pos = center+v*(area.width()*.6);
                p.setPen(i == 2 ? rgb[2] : QColor::fromRgb(targets[i]));
                p.drawRect(QRectF(pos.x()-3,pos.y()-3,6,6));
                const QPointF label = pos + v*24;
                p.drawText(QRectF(label.x()-10,label.y()-7,20,14),Qt::AlignCenter,names[i]);
            }
        }
    }
};
}

VideoLab::VideoLab(QHBoxLayout *controls, QWidget *parent) : QObject(parent)
{
    const QStringList labels = {"WAVEFORM", "VECTORSCOPE", "RGB PARADE"};
    const QStringList units = {"IRE · 700 mV", "Cb / Cr · 75%", "R G B · %"};
    for (int i=0; i<3; ++i) {
        const auto id = QString::number(i);
        auto *button = new QPushButton(labels[i],parent);
        button->setProperty("cls",QStringLiteral("measMath"));
        button->setObjectName("videoMonitor"+id);
        button->setCheckable(true);
        controls->addWidget(button);
        auto *dialog = new InstrumentDialog(labels[i]+"   ·   "+units[i],"videoPlot"+id,parent);
        windows[i] = dialog;
        dialog->setMinimumSize(348,216);
        dialog->layout()->setContentsMargins(6,6,6,6);
        dialog->layout()->setSpacing(4);
        dialog->contentLayout()->setContentsMargins(3,3,3,3);
        dialog->setAttribute(Qt::WA_DontShowOnScreen,parent->window()->testAttribute(Qt::WA_DontShowOnScreen));
        plots[i] = new Monitor(Kind(i),dialog);
        dialog->contentLayout()->addWidget(plots[i]);
        connect(dialog,&QDialog::finished,button,[button] { button->setChecked(false); });
        connect(button,&QPushButton::toggled,dialog,[dialog,parent,i](bool on) {
            if (!on) { dialog->hide(); return; }
            if (!dialog->testAttribute(Qt::WA_Moved)) {
                // Place monitors over the instrument controls, clear of the picture.
                const QRect bounds = parent->window()->frameGeometry();
                const int slot = (bounds.height()-56)/3;
                dialog->resize(qBound(360,bounds.width()/4,520),qBound(216,slot-6,410));
                const QRect screen = parent->screen()->availableGeometry();
                int x = bounds.right()-dialog->width()-10;
                int y = bounds.top()+42+i*slot;
                dialog->move(qBound(screen.left(),x,qMax(screen.left(),screen.right()-dialog->width())),
                             qBound(screen.top(),y,qMax(screen.top(),screen.bottom()-dialog->height())));
            }
            dialog->show();
            dialog->raise();
        });
    }
}

void VideoLab::addTiles(QHBoxLayout *controls, QHBoxLayout *row, QWidget *parent)
{
    auto *button = new QPushButton(tr("Tegels"), parent);
    button->setObjectName("videoTiles");
    button->setCheckable(true);
    controls->addWidget(button);
    auto *column = new QWidget(parent);
    auto *stack = new QVBoxLayout(column);
    stack->setContentsMargins(0,0,0,0);
    const QStringList labels = {"WAVEFORM", "VECTORSCOPE", "RGB PARADE"};
    for (int i = 0; i < 3; ++i) {
        stack->addWidget(new QLabel(labels[i], column));
        tiles[i] = new Monitor(Kind(i), column);
        stack->addWidget(tiles[i], 1);
    }
    row->addWidget(column, 1);
    column->hide();
    connect(button, &QPushButton::toggled, column, [this, column, parent](bool on) {
        if (on) closeAll();
        for (int i = 0; i < 3; ++i)
            parent->findChild<QPushButton *>("videoMonitor"+QString::number(i))->setEnabled(!on);
        column->setVisible(on);
    });
}

void VideoLab::setFrame(const composite::Picture &frame, const QImage &display)
{
    for (auto *tile : tiles) if (tile) static_cast<Monitor *>(tile)->setFrame(frame, display);
    for (auto *plot : plots) static_cast<Monitor *>(plot)->setFrame(frame, display);
}

void VideoLab::closeAll()
{
    for (auto *dialog : windows)
        if (!dialog->isHidden()) dialog->reject();
}
