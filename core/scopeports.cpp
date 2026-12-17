#include "scopeports.h"
#include <QSerialPortInfo>

scopeports::List scopeports::enumerate()
{
    List list;
    QStringList other;
    for (const auto &info : QSerialPortInfo::availablePorts()) {
        const auto name = info.portName();
        if (info.vendorIdentifier() == 0x0483 && info.productIdentifier() == 0x572a) {
            list.names << name;
            list.preferred = name;
            const auto serial = info.serialNumber().trimmed();
            if (!serial.isEmpty())
                list.serials.insert(name, serial);
        } else {
            other << name;
            if (info.description().contains(QLatin1String("Bluetooth"), Qt::CaseInsensitive))
                list.wireless.insert(name);
        }
    }
    list.names += other;
    return list;
}
