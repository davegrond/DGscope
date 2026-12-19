#pragma once
#include <QObject>
#include <QString>
#include <functional>

class QWidget;

class UsbTools final : public QObject {
public:
    enum Device { Programmer, Analyzer };
    enum Result { Ready, Missing, Driver, Busy, NoCli, Failed, Timeout };
    struct Services {
        std::function<QString()> discover;
        std::function<Result(Device)> probe;
        std::function<bool(const QString &)> launch;
    };
    static Services systemServices();
    static Result scanResult(const QByteArray &output, const QByteArray &error, bool success);
    static QString sigrok();
    static QString chooseSigrok(QWidget *parent);

    explicit UsbTools(QWidget *parent, Services services = systemServices());
    void settings();
    void open(Device device);
    std::function<void(bool)> showAnalyzer;
    std::function<void()> idle;
private:
    void resolveProgram();
    void configure(bool resume);
    void scan(Device device);
    void prompt(Device device, Result result);
    void proceed(Device device, bool demo);
    void finish();
    QWidget *window;
    Services services;
    bool pending = false;
    QString program;
};
