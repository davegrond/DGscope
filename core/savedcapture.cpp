#include "savedcapture.h"

#include <QBuffer>
#include <QRegularExpression>

#include <cmath>
#include <cstring>
#include <limits>
#include <zlib.h>

namespace savedCapture {
namespace {

quint32 crc(const char *data, qsizetype size)
{
    return quint32(crc32(0, reinterpret_cast<const Bytef *>(data), uInt(size)));
}

template<class T> T little(const QByteArray &bytes, int offset)
{
    if (offset < 0 || bytes.size() - offset < qsizetype(sizeof(T)))
        return 0;
    quint64 value = 0;
    for (unsigned byte = 0; byte < sizeof(T); ++byte)
        value |= quint64(quint8(bytes.at(offset + byte))) << (8 * byte);
    return T(value);
}

double real64(const QByteArray &bytes, int offset)
{
    const quint64 bits = little<quint64>(bytes, offset);
    double value;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

void fit(WaveFrame &frame)
{
    frame.recT0 = std::numeric_limits<double>::infinity();
    frame.recT1 = -frame.recT0;
    for (auto &ch : frame.ch) {
        if (!ch.valid)
            continue;
        ch.count = ch.v.size();
        frame.recN = qMax(frame.recN, ch.count);
        frame.baseInt = frame.baseInt > 0 ? qMin(frame.baseInt, ch.xinc) : ch.xinc;
        frame.recT0 = qMin(frame.recT0, ch.xorig);
        frame.recT1 = qMax(frame.recT1, ch.xorig + (ch.count - 1) * ch.xinc);
        float low = std::numeric_limits<float>::infinity(), high = -low;
        for (const auto value : ch.v)
            if (std::isfinite(value))
                low = qMin(low, value);
        for (const auto value : ch.isPeak() ? ch.vHi : ch.v)
            if (std::isfinite(value))
                high = qMax(high, value);
        ch.vdiv = qMax(qMax(ch.vdiv, 1e-6), (double(high) - low) / 7.0);
        ch.offs = -(double(high) + low) / 2.0;
        if (ch.yinc <= 0.0)
            ch.yinc = ch.vdiv / kCodesPerDiv;
    }
    frame.scal = (frame.recT1 - frame.recT0) / 10.0;
    frame.running = false;
    frame.full = true;
}

bool raw(const QByteArray &data, WaveFrame &frame)
{
    if (data.size() < 160 || !data.startsWith(QByteArray("OSCRAW1\0", 8))
        || little<quint16>(data, 8) != 160 || little<quint16>(data, 10) < 1
        || little<quint16>(data, 10) > 4 || little<quint32>(data, 156) != crc(data.constData(), 156))
        return false;
    const auto count = little<quint32>(data, 16);
    const int mask = quint8(data.at(50));
    const auto rateNum = little<quint32>(data, 40), rateDen = little<quint32>(data, 44);
    const int stride = (mask & 1) + ((mask >> 1) & 1);
    const auto size = little<quint32>(data, 12);
    if (!mask || mask > 3 || count < 2 || count > 524288 || size != count * stride
        || data.size() != 160 + size || !rateNum || !rateDen
        || little<quint32>(data, 152) != crc(data.constData() + 160, size))
        return false;
    const auto trigger = (data.at(49) & 2) ? little<quint32>(data, 132) : 0;
    if (trigger >= count)
        return false;
    int lane = 0;
    for (int c = 0; c < 2; ++c) {
        if (!(mask & (1 << c)))
            continue;
        const int base = 52 + 40 * c;
        const auto numerator = little<quint32>(data, base + 4), denominator = little<quint32>(data, base + 8);
        const double zero = real64(data, base + 20);
        const double gain = denominator ? real64(data, base + 12) * numerator / denominator : 0.0;
        if (data.at(base + 31) != 1 || !std::isfinite(gain) || gain <= 0.0 || !std::isfinite(zero)) {
            ++lane;
            continue;
        }
        auto &ch = frame.ch[c];
        ch.xinc = double(rateDen) / rateNum;
        ch.yinc = gain;
        ch.xorig = -double(trigger) * ch.xinc;
        ch.vdiv = double(little<quint32>(data, base)) * 0.001 * numerator / denominator;
        ch.v.reserve(count);
        for (quint32 i = 0; i < count; ++i) {
            const int sample = quint8(data.at(160 + i * stride + lane));
            const float volts = float(((sample < 128 ? sample : sample - 256) - zero) * gain);
            if (!std::isfinite(volts))
                return false;
            ch.v.append(volts);
        }
        ch.valid = true;
        ++lane;
    }
    return frame.ch[0].valid || frame.ch[1].valid;
}

bool csv(const QByteArray &data, WaveFrame &frame)
{
    QBuffer reader;
    reader.setData(data);
    reader.open(QIODevice::ReadOnly);
    QList<QByteArray> header;
    int trigger = 0;
    static const QRegularExpression triggerField(QStringLiteral("(?:^|,)trigger_index=(\\d+)"));
    while (!reader.atEnd()) {
        const auto line = reader.readLine(65536).trimmed();
        if (line.isEmpty())
            continue;
        if (line.startsWith('#')) {
            const auto match = triggerField.match(QString::fromLatin1(line));
            if (match.hasMatch() && line.contains("triggered=1,"))
                trigger = match.captured(1).toInt();
            continue;
        }
        header = line.toLower().split(',');
        break;
    }
    int time[2], volts[2], peaks[2];
    double last[2]{};
    bool recognized = false;
    for (int c = 0; c < 2; ++c) {
        const auto channel = QByteArray("ch") + QByteArray::number(c + 1);
        time[c] = header.indexOf("time_s");
        if (time[c] < 0)
            time[c] = header.indexOf("time_seconds");
        if (time[c] < 0)
            time[c] = header.indexOf("time" + QByteArray::number(c + 1) + "_s");
        volts[c] = header.indexOf(channel + "_v");
        if (volts[c] < 0)
            volts[c] = header.indexOf(channel + "_volts");
        peaks[c] = -1;
        if (volts[c] < 0) {
            volts[c] = header.indexOf(channel + "_min_v");
            peaks[c] = header.indexOf(channel + "_max_v");
            if (peaks[c] < 0)
                volts[c] = -1;
        }
        recognized |= time[c] >= 0 && volts[c] >= 0;
    }
    if (!recognized)
        return false;
    while (!reader.atEnd()) {
        const auto line = reader.readLine(65536).trimmed();
        if (line.isEmpty())
            continue;
        const auto cells = line.split(',');
        for (int c = 0; c < 2; ++c) {
            if (time[c] < 0 || volts[c] < 0 || cells.value(volts[c]).isEmpty())
                continue;
            bool okT = false, okV = false, okHi = true;
            const double t = cells.value(time[c]).toDouble(&okT);
            const float v = cells.value(volts[c]).toFloat(&okV);
            const float hi = peaks[c] < 0 ? v : cells.value(peaks[c]).toFloat(&okHi);
            auto &ch = frame.ch[c];
            if (!okT || !okV || !okHi || !std::isfinite(t) || !std::isfinite(v) || !std::isfinite(hi)
                || (!ch.v.isEmpty() && t <= last[c]) || ch.v.size() >= 1048576)
                return false;
            if (ch.v.isEmpty())
                ch.xorig = t;
            last[c] = t;
            ch.v.append(v);
            if (peaks[c] >= 0)
                ch.vHi.append(hi);
        }
    }
    for (int c = 0; c < 2; ++c) {
        auto &ch = frame.ch[c];
        if (ch.v.size() < 2)
            continue;
        ch.xinc = (last[c] - ch.xorig) / (ch.v.size() - 1);
        if (!std::isfinite(ch.xinc) || ch.xinc <= 0.0)
            return false;
        if (trigger > 0 && trigger < ch.v.size())
            ch.xorig -= trigger * ch.xinc;
        ch.valid = true;
    }
    return frame.ch[0].valid || frame.ch[1].valid;
}

} // namespace

quint32 checksum(const QByteArray &data)
{
    return crc(data.constData(), data.size());
}

bool unpack(const QByteArray &input, QByteArray &output)
{
    if (!input.startsWith(QByteArray("\x1f\x8b", 2))) {
        output = input;
        return true;
    }
    z_stream stream{};
    if (input.size() > MaxBytes || inflateInit2(&stream, 16 + MAX_WBITS) != Z_OK)
        return false;
    stream.next_in = reinterpret_cast<Bytef *>(const_cast<char *>(input.constData()));
    stream.avail_in = uInt(input.size());
    QByteArray result;
    char chunk[65536];
    int status;
    do {
        stream.next_out = reinterpret_cast<Bytef *>(chunk);
        stream.avail_out = sizeof(chunk);
        status = inflate(&stream, Z_NO_FLUSH);
        result.append(chunk, int(sizeof(chunk) - stream.avail_out));
    } while (status == Z_OK && result.size() <= MaxBytes);
    const bool ok = status == Z_STREAM_END && !stream.avail_in && result.size() <= MaxBytes;
    inflateEnd(&stream);
    if (ok)
        output = std::move(result);
    return ok;
}

bool waveform(const QByteArray &data, WaveFrame &frame)
{
    WaveFrame capture;
    if (!(data.startsWith("OSCRAW") ? raw(data, capture) : csv(data, capture)))
        return false;
    fit(capture);
    if (!std::isfinite(capture.scal) || capture.scal <= 0)
        return false;
    frame = std::move(capture);
    return true;
}

QString firmwareVersion(const QByteArray &data, const QString &model)
{
    const quint32 board = model == QLatin1String("ZT703S") ? 0x37303353
                        : model == QLatin1String("ZT706S") ? 0x37303653 : 0;
    if (!board || data.size() < 1032 || data.size() > 8 * 1024 * 1024
        || little<quint32>(data, 16) != board)
        return {};
    QByteArray image = data;
    if (data.startsWith("OPENOSC2")) {
        const auto offset = little<quint32>(data, 20);
        const auto size = little<quint32>(data, 24);
        if (little<quint32>(data, 8) != 2 || little<quint32>(data, 12) != 256
            || offset != 256 || size < 1032 || offset + quint64(size) > quint64(data.size())
            || little<quint32>(data, 252) != crc(data.constData(), 252)
            || little<quint32>(data, 28) != crc(data.constData() + offset, size))
            return {};
        const auto count = little<quint32>(data, 32);
        quint64 end = offset + size;
        if (count > 4)
            return {};
        for (quint32 i = 0; i < count; ++i) {
            const int entry = int(36 + 16 * i);
            const auto start = little<quint32>(data, entry + 4);
            const auto length = little<quint32>(data, entry + 8);
            if (start != end || !length || end + length > quint64(data.size())
                || little<quint32>(data, entry + 12) != crc(data.constData() + start, length))
                return {};
            end += length;
        }
        if (end != quint64(data.size()))
            return {};
        image = data.mid(offset, size);
    }
    if (!image.startsWith("OPENOSC1") || little<quint32>(image, 8) != 1
        || little<quint32>(image, 12) != 1024 || little<quint32>(image, 16) != board
        || little<quint32>(image, 20) != 0x08040400
        || little<quint32>(image, 24) != quint32(image.size() - 1024)
        || little<quint32>(image, 28) != crc(image.constData() + 1024, image.size() - 1024))
        return {};
    const auto stack = little<quint32>(image, 1024);
    const auto reset = little<quint32>(image, 1028);
    if ((stack & 3) || stack < 0x20000000 || stack >= 0x40000000 || !(reset & 1)
        || (reset & ~1U) < 0x08040400 || (reset & ~1U) - 0x08040400 >= quint32(image.size() - 1024))
        return {};
    auto header = image.left(1024);
    header.replace(64, 4, QByteArray(4, '\0'));
    if (little<quint32>(image, 64) != checksum(header))
        return {};
    auto version = image.mid(32, 32);
    const auto terminator = version.indexOf('\0');
    if (terminator <= 0)
        return {};
    version.truncate(terminator);
    static const QRegularExpression valid(QStringLiteral("^[0-9][A-Za-z0-9._+\\-]*$"));
    const QString text = QString::fromLatin1(version);
    return valid.match(text).hasMatch() ? text : QString();
}

} // namespace savedCapture
