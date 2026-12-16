#pragma once
#include <QImage>
#include <QVector>

namespace composite {
enum Standard { Auto, Pal, Ntsc, Pal60, P288, P240 };
enum Fault { Clean, Echo, Hum, ColourLoss, WeakSync };
enum Pattern { Bars, Grey, Checker, Card, Custom };
struct Signal {
    QVector<float> volts;
    double rate = 0;
};
struct Picture {
    Standard standard = Auto;
    QImage image;
    QVector<QVector<float>> lines;
    double rate = 0;
    double lineUs = 0;
    double burstPeakMv = 0;
    int colourLines = 0;
    int validLines = 0;
};
Signal simulate(Standard standard, Pattern pattern, const QImage &custom = {}, int noise = 0,
                unsigned seed = 1, double rate = 12.5e6, Fault fault = Clean, int strength = 0);
Picture decode(const Signal &signal, Standard forced = Auto);
class Stack {
    Picture result;
    QVector<int> counts, sums;
public:
    bool add(const Picture &frame, int target);
    const Picture &picture() const { return result; }
    int progress(int target) const;
};
}
