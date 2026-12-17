#include "logiccsv.h"
#include <QSaveFile>

bool logic::writeCsv(const QString &path, const Capture &capture, const std::function<bool(int)> &progress)
{
    QSaveFile file(path);
    if (!capture.valid() || !file.open(QIODevice::WriteOnly))
        return false;
    const QByteArray prefix = capture.source.toUtf8() + ',' + QByteArray::number(capture.rate) + ',';
    QByteArray chunk("source,samplerate_hz,sample,time_s,D0,D1,D2,D3,D4,D5,D6,D7\n");
    chunk.reserve(128 * 1024);
    const int count = int(capture.data.size());
    for (int i = 0; i < count;) {
        if (!progress(i * 100 / count))
            return false;
        const int end = qMin(i + 2048, count);
        for (; i < end; ++i) {
            chunk += prefix;
            chunk += QByteArray::number(i);
            chunk += ',';
            chunk += QByteArray::number(capture.time(i), 'g', 14);
            for (int c = 0; c < 8; ++c) {
                chunk += ',';
                chunk += char('0' + ((quint8(capture.data[i]) >> c) & 1));
            }
            chunk += '\n';
        }
        if (file.write(chunk) != chunk.size())
            return false;
        chunk.resize(0);
    }
    return progress(100) && file.commit();
}
