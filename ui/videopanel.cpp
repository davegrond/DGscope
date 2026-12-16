#include "videopanel.h"
#include "videolab.h"
#include "theme.h"

#include <QBuffer>
#include <QComboBox>
#include <QDialog>
#include <QFileDialog>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QSlider>
#include <QTimer>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <cmath>

using namespace composite;

class VideoCanvas final : public QWidget {
public:
    using QWidget::QWidget;
    QImage picture;
    QVector<float> samples;
    double rate = 0, zoom = 1, aspect = 4./3.;
    int row = 0;
    bool showLine = false;
    int pictureHeight() const { return height() - (showLine ? qMin(106,height()/4) : 0); }
    QPoint pan, anchor;
    QRectF imageRect;
    std::function<void(int)> select;
    std::function<void()> expand;
    QImage exportImage() const {
        if (picture.isNull()) return {};
        const int h = qMax(480, picture.height());
        return picture.scaled(qRound(aspect*h), h, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
    void reset() { zoom = 1; pan = {}; update(); }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.fillRect(rect(), QColor("#05080c"));
        if (picture.isNull()) return;
        const int area = pictureHeight();
        const double h = qMin(double(area), width()/aspect)*zoom;
        const double w = h*aspect;
        const int dx = qMax(0, int((w-width())/2)), dy = qMax(0, int((h-area)/2));
        pan = {qBound(-dx,pan.x(),dx), qBound(-dy,pan.y(),dy)};
        imageRect = QRectF((width()-w)/2+pan.x(), (area-h)/2+pan.y(), w, h);
        p.save();
        p.setClipRect(0,0,width(),area);
        p.setRenderHint(QPainter::SmoothPixmapTransform, zoom <= 1);
        p.drawImage(imageRect, picture);
        if (!showLine) { p.restore(); return; }
        const double y = imageRect.top() + h*(row+.5)/picture.height();
        p.setPen(QPen(Qt::black, 2));
        p.drawLine(QPointF(imageRect.left(),y), QPointF(imageRect.right(),y));
        p.setPen(QPen(QColor("#00fff3"), 1, Qt::DashLine));
        p.drawLine(QPointF(imageRect.left(),y), QPointF(imageRect.right(),y));
        p.restore();
        auto font = theme::monoFont();
        font.setPixelSize(12);
        p.setFont(font);
        const int axis = p.fontMetrics().horizontalAdvance("-999.99 V")+6;
        const QRectF box(axis,area+10,width()-axis-17,height()-area-31);
        p.fillRect(QRect(0, area, width(), height()-area), theme::color("#0b1120"));
        if (samples.isEmpty()) {
            p.setPen(theme::color("#eef8ff"));
            p.drawText(box, Qt::AlignCenter, tr("Geen lijngegevens"));
            return;
        }
        const auto bounds = std::minmax_element(samples.cbegin(), samples.cend());
        const double lo = *bounds.first - .04, hi = *bounds.second + .04;
        for (int i = 0; i <= 4; i += box.height() < 70 ? 2 : 1) {
            const double y = box.top()+i*box.height()/4.;
            p.setPen(theme::color("#334651"));
            p.drawLine(QPointF(box.left(),y), QPointF(box.right(),y));
            p.setPen(theme::color("#c9dde9"));
            p.drawText(QRectF(0,y-9,axis-5,18),Qt::AlignVCenter|Qt::AlignRight,
                       QString::number(hi-(hi-lo)*i/4.,'f',2)+" V");
        }
        for (int i = 0; i <= 60; i+=10) {
            const double x = box.left()+box.width()*i*rate*1e-6/samples.size();
            p.setPen(theme::color("#334651"));
            p.drawLine(QPointF(x,box.top()),QPointF(x,box.bottom()));
            p.setPen(theme::color("#c9dde9"));
            p.drawText(QRectF(x-24,box.bottom()+1,48,18),Qt::AlignCenter,QString::number(i)+" µs");
        }
        QPolygonF trace;
        for (int i=0; i<samples.size(); ++i)
            trace << QPointF(box.left()+box.width()*i/samples.size(), box.bottom()-box.height()*(samples[i]-lo)/(hi-lo));
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(theme::channel(0),1.4));
        p.drawPolyline(trace);
    }
    void mousePressEvent(QMouseEvent *e) override {
        anchor = e->pos()-pan;
        if (!picture.isNull() && e->button()==Qt::LeftButton && select && imageRect.contains(e->pos()) &&
            e->pos().y() < pictureHeight())
            select(int((e->pos().y()-imageRect.top())*picture.height()/imageRect.height()));
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if (zoom>1 && e->buttons()!=Qt::NoButton) { pan=e->pos()-anchor; update(); }
    }
    void mouseDoubleClickEvent(QMouseEvent *) override { if (expand) expand(); }
    void wheelEvent(QWheelEvent *e) override {
        zoom=qBound(1.,zoom*std::pow(1.2,e->angleDelta().y()/120.),10.);
        update();
    }
};

VideoPanel::VideoPanel(QWidget *parent) : QWidget(parent)
{
    setObjectName("videoPanel");
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(8,6,8,6);
    auto *top = new QHBoxLayout;
    layout->addLayout(top);
    top->addWidget(new QLabel("VIDEO",this));
    const auto combo = [this,top](const QStringList &items) {
        auto *box = new QComboBox(this);
        box->addItems(items);
        top->addWidget(box);
        return box;
    };
    source = combo({"TEST", "CH1", "CH2"});
    source->setObjectName("videoSource");
    format = combo({"AUTO","PAL 576i","NTSC 480i","PAL-60","288p","240p"});
    format->setObjectName("videoFormat");
    pattern = combo({"Philips PM5544",tr("Kleurbalken"),tr("Grijstrap"),tr("Schaakbord"),tr("Afbeelding…")});
    pattern->setToolTip("Philips PM5544 · Ebnz · CC BY 2.5 · Wikimedia Commons");
    quality = combo({"1×","4×","16×","64×"});
    quality->setToolTip(tr("Aantal opnamen per beeldlijn"));
    auto *ratio = combo({"4:3","16:9"});
    top->addStretch();
    const auto key = [this,top](const QString &name) {
        auto *b = new QPushButton(name,this);
        top->addWidget(b);
        return b;
    };
    capture = key(tr("Opnemen"));
    capture->setObjectName("videoCapture");
    save = key("PNG");
    save->setEnabled(false);
    auto *expand = key(tr("Volledig"));
    auto *close = key(tr("Sluiten"));
    notice = new QLabel(this);
    notice->setObjectName("videoStatus");
    notice->setMinimumWidth(0);
    notice->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    auto *statusRow = new QHBoxLayout;
    statusRow->addWidget(notice,1);
    layout->addLayout(statusRow);
    lab = new VideoLab(statusRow,this);
    canvas = new VideoCanvas(this);
    canvas->setToolTip(tr("Klik op een lijn. Zoom met het wiel, sleep om te verschuiven. Dubbelklik voor volledig scherm."));
    diagnosis = new QLabel(this);
    diagnosis->setObjectName("videoDiagnosis");
    diagnosis->setWordWrap(true);
    layout->addWidget(diagnosis);
    auto *displayRow = new QHBoxLayout;
    displayRow->addWidget(canvas, 2);
    lab->addTiles(statusRow, displayRow, this);
    layout->addLayout(displayRow, 1);
    auto *lineButton = new QPushButton(tr("Beeldlijn"),this);
    lineButton->setObjectName("videoLine");
    lineButton->setCheckable(true);
    lineButton->setToolTip(tr("Toon of verberg de golfvorm van de gekozen beeldlijn."));
    auto *controls = new QHBoxLayout;
    layout->addLayout(controls);
    const auto slider = [this,controls](const QString &text,int min,int max,int value) {
        controls->addWidget(new QLabel(text,this));
        auto *s = new QSlider(Qt::Horizontal,this);
        s->setAccessibleName(text);
        s->setRange(min,max);
        s->setValue(value);
        controls->addWidget(s,1);
        return s;
    };
    controls->addWidget(lineButton);
    line = new QSlider(Qt::Horizontal,this);
    line->setAccessibleName(tr("Beeldlijn"));
    line->setRange(1,576);
    line->setValue(215);
    controls->addWidget(line,1);
    connect(lineButton,&QPushButton::toggled,this,[this](bool on) {
        canvas->showLine = on;
        canvas->update();
    });
    connect(line,&QSlider::sliderPressed,this,[lineButton] { lineButton->setChecked(true); });
    auto *number = new QLabel("215",this);
    number->setMinimumWidth(30);
    controls->addWidget(number);
    light = slider(tr("Licht"),-100,100,0);
    contrast = slider(tr("Contrast"),0,200,100);
    sat = slider(tr("Kleur"),0,200,100);
    auto *effects = new QHBoxLayout;
    effects->addWidget(new QLabel("TEST",this));
    fault = new QComboBox(this);
    fault->setObjectName("videoFault");
    fault->addItems({tr("Geen storing"),tr("Reflectie"),tr("Brom"),tr("Kleurverlies"),tr("Zwakke sync")});
    effects->addWidget(fault);
    strength = new QSlider(Qt::Horizontal,this);
    strength->setRange(0,100);
    strength->setValue(65);
    strength->setAccessibleName(tr("Sterkte"));
    strength->setEnabled(false);
    effects->addWidget(strength,1);
    auto *percent = new QLabel("—",this);
    percent->setMinimumWidth(48);
    effects->addWidget(percent);
    effects->addWidget(new QLabel(tr("Ruis"),this));
    noise = new QSlider(Qt::Horizontal,this);
    noise->setAccessibleName(tr("Ruis"));
    noise->setRange(0,50);
    effects->addWidget(noise,1);
    auto *mv = new QLabel("0 mV",this);
    mv->setMinimumWidth(55);
    effects->addWidget(mv);
    connect(strength,&QSlider::valueChanged,percent,[this,percent](int v){if (fault->currentIndex()) percent->setText(QString::number(v)+"%");});
    connect(noise,&QSlider::valueChanged,mv,[mv](int v){mv->setText(QString::number(v)+" mV");});
    connect(fault,&QComboBox::currentIndexChanged,this,[this,percent](int index) {
        percent->setText(index ? QString::number(strength->value())+"%" : QStringLiteral("—"));
        start();
    });
    auto *applyTest = new QTimer(this);
    applyTest->setSingleShot(true);
    connect(applyTest,&QTimer::timeout,this,[this] {
        if (isVisible() && !capturing && !source->currentIndex()) start();
    });
    for (auto *s : {strength,noise}) {
        connect(s,&QSlider::valueChanged,this,[s,applyTest] {
            if (!s->isSliderDown()) applyTest->start(200);
        });
        connect(s,&QSlider::sliderReleased,this,[applyTest] { applyTest->start(0); });
        connect(s,&QSlider::sliderPressed,applyTest,&QTimer::stop);
    }
    connect(capture,&QPushButton::clicked,applyTest,&QTimer::stop);
    connect(source,&QComboBox::currentIndexChanged,applyTest,&QTimer::stop);
    auto *effectRow = new QWidget(this);
    effects->setContentsMargins(0,0,0,0);
    effectRow->setLayout(effects);
    layout->addWidget(effectRow);
    noise->setToolTip(tr("Testruis in mV. Maak een nieuwe opname om toe te passen."));
    auto *mono = new QPushButton("MONO",this);
    mono->setCheckable(true);
    controls->addWidget(mono);
    auto *reset = new QPushButton("Reset",this);
    controls->addWidget(reset);
    connect(reset,&QPushButton::clicked,this,[=] {
        light->setValue(0); contrast->setValue(100); sat->setValue(100);
        mono->setChecked(false); canvas->reset();
        if (!source->currentIndex() && !capturing) {
            strength->setValue(65);
            noise->setValue(0);
            applyTest->stop();
            if (fault->currentIndex()) fault->setCurrentIndex(0);
            else start();
        }
    });
    connect(mono,&QPushButton::toggled,this,[this](bool on) { sat->setDisabled(on); render(); });
    for (auto *s : {light,contrast,sat})
        connect(s,&QSlider::valueChanged,this,[this] { render(); });
    connect(line,&QSlider::valueChanged,this,[this,number](int value) {
        number->setText(QString::number(value));
        canvas->row = value-1;
        canvas->samples = stack.picture().lines.value(value-1);
        canvas->update();
    });
    canvas->select = [this,lineButton](int y) {
        lineButton->setChecked(true);
        line->setValue(y+1);
    };
    canvas->expand = [this] { full(); };
    connect(ratio,&QComboBox::currentIndexChanged,this,[this](int i) {
        canvas->aspect = i ? 16./9. : 4./3.;
        canvas->reset();
    });
    connect(pattern,&QComboBox::activated,this,[this](int i) {
        if (i==4) {
            const QString file=QFileDialog::getOpenFileName(this,tr("Afbeelding"),{}, "PNG / JPEG (*.png *.jpg *.jpeg)");
            custom = QImage(file);
            if (custom.isNull()) { pattern->setCurrentIndex(0); return; }
        }
        start();
    });
    connect(source,&QComboBox::currentIndexChanged,this,[this,effectRow](int i) {
        effectRow->setVisible(!i);
        lab->setFrame({},{});
        diagnosis->clear();
        pattern->setEnabled(!i);
        noise->setEnabled(!i);
        canvas->picture = {};
        canvas->update();
        stack = {};
        save->setEnabled(false);
        notice->setText(i ? tr("Gebruik RUN, één kanaal en 512K. Richtwaarde 12,5 MS/s. Sluit composietvideo aan en kies Opnemen.") :
                            QString());
        if (!i) start();
    });
    connect(format,&QComboBox::currentIndexChanged,this,[this] {
        if (!source->currentIndex()) start();
    });
    connect(capture,&QPushButton::clicked,this,[this] { if (capturing) cancel(); else start(); });
    connect(save,&QPushButton::clicked,this,[this] {
        const auto file = QFileDialog::getSaveFileName(this,tr("Opslaan"),"DGscope-video.png","PNG (*.png)");
        if (!file.isEmpty() && !canvas->exportImage().save(file,"PNG"))
            notice->setText(tr("Opslaan mislukt"));
    });
    connect(close,&QPushButton::clicked,this,[this] {
        if (auto *stacked = qobject_cast<QStackedWidget *>(parentWidget())) stacked->setCurrentIndex(0);
    });
    connect(expand,&QPushButton::clicked,this,[this] { full(); });
    resume = new QTimer(this);
    resume->setSingleShot(true);
    connect(resume,&QTimer::timeout,this,&VideoPanel::next);
    timeout = new QTimer(this);
    timeout->setSingleShot(true);
    connect(timeout,&QTimer::timeout,this,[this] { finish(tr("Geen ruwe opname. Controleer RUN, buffer en verbinding.")); });
}

void VideoPanel::full()
{
    if (canvas->picture.isNull()) return;
    QDialog d(this);
    auto *layout = new QVBoxLayout(&d);
    auto *screen = new VideoCanvas(&d);
    screen->picture = canvas->picture;
    screen->aspect = canvas->aspect;
    screen->showLine = false;
    screen->expand = [&d] { d.close(); };
    layout->addWidget(screen);
    d.showFullScreen();
    d.exec();
}

void VideoPanel::hideEvent(QHideEvent *event)
{
    lab->closeAll();
    if (capturing) cancel();
    QWidget::hideEvent(event);
}

void VideoPanel::cancel() { finish(tr("Opname gestopt")); }
QString VideoPanel::status() const { return notice->text(); }

QByteArray VideoPanel::png() const
{
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    if (!canvas->picture.isNull()) canvas->exportImage().save(&buffer,"PNG");
    return bytes;
}

void VideoPanel::openProbe(int channel)
{
    if (capturing) cancel();
    source->setCurrentIndex(channel);
    format->setCurrentIndex(0);
    start();
}

void VideoPanel::start()
{
    if (capturing) return;
    capturing = true;
    attempts = 0;
    sequence = -1;
    target = 1 << (2*quality->currentIndex());
    for (auto *w : {source,pattern,quality,format}) w->setEnabled(false);
    noise->setEnabled(false);
    fault->setEnabled(false);
    strength->setEnabled(false);
    lab->setFrame({},{});
    diagnosis->clear();
    capture->setText(tr("Stop"));
    save->setEnabled(false);
    stack = {};
    canvas->picture = {};
    canvas->reset();
    notice->setText(tr("Synchronisatie zoeken…"));
    next();
}

void VideoPanel::next()
{
    if (!capturing) return;
    if (source->currentIndex()) {
        if (!live || !live()) { finish(tr("Verbind de oscilloscoop voor CH1 of CH2.")); return; }
        if (stopped.full && !stopped.running) { receive(stopped); return; }
        timeout->start(8500);
        request(true);
        return;
    }
    const int i = pattern->currentIndex();
    static const QImage card(":/displays/pm5544.png");
    consume(simulate(Standard(format->currentIndex()), i==0 || i==4 ? Custom : Pattern(i-1),
                     i==0 ? card : custom, noise->value(), attempts+1, 12.5e6,
                     Fault(fault->currentIndex()),strength->value()));
}

void VideoPanel::receive(const WaveFrame &record)
{
    if (!capturing || !source->currentIndex()) return;
    const auto &ch = record.ch[source->currentIndex()-1];
    if (!ch.valid || ch.isPeak() || ch.stride != 1 || !(ch.xinc>0)) {
        finish(tr("Kies een actief kanaal met ruwe samples.")); return;
    }
    if (record.seq>=0 && sequence==record.seq) {
        request(true);
        return;
    }
    sequence = record.seq;
    timeout->stop();
    consume({ch.v,1./ch.xinc});
}

void VideoPanel::consume(const Signal &signal)
{
    ++attempts;
    const auto frame = decode(signal, source->currentIndex() ? Standard(format->currentIndex()) : Auto);
    if (!stack.add(frame,target)) {
        finish(tr("Geen stabiele videosync. Controleer standaard, ingang en opnameduur."));
        return;
    }
    const auto &result = stack.picture();
    line->setMaximum(result.image.height());
    render();
    const int pct = stack.progress(target);
    const QString info = QStringLiteral("%1   ·   %2   ·   %3/%4   ·   %5%   ·   %6 MS/s   ·   %7")
        .arg(source->currentText(),format->itemText(result.standard)).arg(result.validLines)
        .arg(result.image.height()).arg(pct).arg(result.rate/1e6,0,'g',5)
        .arg(result.colourLines ? tr("Kleur") : "MONO");
    const int missing = result.image.height() - result.validLines;
    QString advice;
    if (missing) advice = tr("Gebruik één kanaal en een langere opname.");
    else if (!frame.colourLines) advice = tr("Geen kleur. Controleer burst, standaard en samplefrequentie.");
    diagnosis->setText(tr("Laatste opname · regel %1 µs · burst ≈ %2 mV piek · ontbrekende lijnen in beeld %3")
        .arg(frame.lineUs, 0, 'f', 2).arg(frame.burstPeakMv, 0, 'f', 1).arg(missing)
        + QStringLiteral("   ") + advice);
    notice->setText(info);
    if (pct==100 || attempts >= (source->currentIndex() ? target*6 : target) || (source->currentIndex() && stopped.full)) {
        finish(info + (pct==100 ? "   LOCK" : tr("   Onvolledig")));
    } else {
        resume->start(15);
    }
}

void VideoPanel::finish(const QString &message)
{
    timeout->stop();
    resume->stop();
    if (request && source->currentIndex()) request(false);
    capturing = false;
    for (auto *w : {source,quality,format}) w->setEnabled(true);
    pattern->setEnabled(!source->currentIndex());
    noise->setEnabled(!source->currentIndex());
    fault->setEnabled(!source->currentIndex());
    strength->setEnabled(!source->currentIndex() && fault->currentIndex());
    capture->setText(tr("Opnemen"));
    save->setEnabled(!canvas->picture.isNull());
    notice->setText(message);
}

void VideoPanel::render()
{
    const auto &result=stack.picture();
    if (result.image.isNull()) return;
    QImage image = result.image;
    const double saturation = sat->isEnabled() ? sat->value()/100. : 0;
    const double gain = contrast->value()/100.;
    const int offset = light->value();
    if (gain != 1 || saturation != 1 || offset) {
        for (int y=0;y<image.height();++y) {
            auto *row=reinterpret_cast<QRgb *>(image.scanLine(y));
            for (int x=0;x<image.width();++x) {
                const auto rgb=row[x];
                const double gray=.299*qRed(rgb)+.587*qGreen(rgb)+.114*qBlue(rgb);
                const auto adjust=[&](int c) {
                    return qBound(0,qRound((gray+saturation*(c-gray)-128)*gain+128+offset),255);
                };
                row[x]=qRgb(adjust(qRed(rgb)),adjust(qGreen(rgb)),adjust(qBlue(rgb)));
            }
        }
    }
    canvas->picture=image;
    lab->setFrame(result,image);
    canvas->samples=result.lines.value(line->value()-1);
    canvas->row=line->value()-1;
    canvas->rate=result.rate;
    canvas->update();
}
