#include "audiotracer.h"

#include <QMutex>
#include <QMutexLocker>

#ifdef Q_OS_WIN
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>

#include <atomic>
#include <thread>
#endif

namespace audio {
namespace {

constexpr int kRate = 48000;
constexpr int kBlock = 960; // 20 ms

#ifdef Q_OS_WIN
QString waveError(MMRESULT result)
{
    wchar_t text[MAXERRORLENGTH]{};
    if (waveOutGetErrorTextW(result, text, MAXERRORLENGTH) == MMSYSERR_NOERROR)
        return QString::fromWCharArray(text);
    return QString::number(unsigned(result));
}
#endif

} // namespace

struct Output::Impl {
    mutable QMutex mutex;
    Ring ring{kRate * 2};
    int volume = 40;
    int channel = 0;
    QString error;
#ifdef Q_OS_WIN
    HWAVEOUT handle = nullptr;
    HANDLE event = nullptr;
    WAVEHDR headers[4]{};
    QVector<short> blocks[4];
    std::thread worker;
    std::atomic<bool> stop{false};
    std::atomic<bool> ready{false};

    void fill(int index)
    {
        float samples[kBlock];
        int volumeNow = 40;
        {
            QMutexLocker lock(&mutex);
            ring.read(samples, kBlock);
            volumeNow = volume;
        }
        for (int i = 0; i < kBlock; ++i) {
            const float value = std::clamp(samples[i] * volumeNow / 100.0f, -1.0f, 1.0f);
            blocks[index][i] = short(value * 32767.0f);
        }
    }

    void run()
    {
        while (!stop.load()) {
            WaitForSingleObject(event, 20);
            for (int i = 0; i < 4 && !stop.load(); ++i) {
                if (!(headers[i].dwFlags & WHDR_DONE))
                    continue;
                headers[i].dwFlags &= ~WHDR_DONE;
                fill(i);
                waveOutWrite(handle, &headers[i], sizeof(WAVEHDR));
            }
        }
    }
#endif
};

Output::Output() : d(new Impl) {}

Output::~Output()
{
    stop();
    delete d;
}

bool Output::running() const
{
#ifdef Q_OS_WIN
    return d->ready.load();
#else
    return false;
#endif
}

bool Output::start()
{
#ifdef Q_OS_WIN
    if (running())
        return true;
    WAVEFORMATEX format{};
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 1;
    format.nSamplesPerSec = kRate;
    format.wBitsPerSample = 16;
    format.nBlockAlign = format.nChannels * format.wBitsPerSample / 8;
    format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;
    d->event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!d->event) {
        d->error = QStringLiteral("Geen audio-event.");
        return false;
    }
    const MMRESULT opened = waveOutOpen(&d->handle, WAVE_MAPPER, &format,
                                        reinterpret_cast<DWORD_PTR>(d->event), 0, CALLBACK_EVENT);
    if (opened != MMSYSERR_NOERROR || !d->handle) {
        d->error = waveError(opened);
        CloseHandle(d->event);
        d->event = nullptr;
        d->handle = nullptr;
        return false;
    }
    for (int i = 0; i < 4; ++i) {
        d->blocks[i] = QVector<short>(kBlock, 0);
        d->headers[i] = WAVEHDR{};
        d->headers[i].lpData = reinterpret_cast<LPSTR>(d->blocks[i].data());
        d->headers[i].dwBufferLength = DWORD(kBlock * sizeof(short));
        if (waveOutPrepareHeader(d->handle, &d->headers[i], sizeof(WAVEHDR)) != MMSYSERR_NOERROR
            || waveOutWrite(d->handle, &d->headers[i], sizeof(WAVEHDR)) != MMSYSERR_NOERROR) {
            d->error = QStringLiteral("Audio-buffer kon niet worden gestart.");
            waveOutReset(d->handle);
            waveOutClose(d->handle);
            d->handle = nullptr;
            CloseHandle(d->event);
            d->event = nullptr;
            return false;
        }
    }
    d->stop.store(false);
    d->ready.store(true);
    d->worker = std::thread([this] { d->run(); });
    return true;
#else
    d->error = QStringLiteral("Audio is alleen op Windows beschikbaar.");
    return false;
#endif
}

void Output::stop()
{
#ifdef Q_OS_WIN
    if (!d->handle)
        return;
    d->ready.store(false);
    d->stop.store(true);
    if (d->event)
        SetEvent(d->event);
    if (d->worker.joinable())
        d->worker.join();
    waveOutReset(d->handle);
    for (auto &header : d->headers) {
        if (header.dwFlags & WHDR_PREPARED)
            waveOutUnprepareHeader(d->handle, &header, sizeof(WAVEHDR));
    }
    waveOutClose(d->handle);
    d->handle = nullptr;
    if (d->event) {
        CloseHandle(d->event);
        d->event = nullptr;
    }
#endif
}

void Output::setVolume(int percent)
{
    QMutexLocker lock(&d->mutex);
    d->volume = std::clamp(percent, 0, 100);
}

int Output::volume() const
{
    QMutexLocker lock(&d->mutex);
    return d->volume;
}

void Output::setChannel(int channel)
{
    QMutexLocker lock(&d->mutex);
    d->channel = std::clamp(channel, 0, 1);
}

int Output::channel() const
{
    QMutexLocker lock(&d->mutex);
    return d->channel;
}

QString Output::error() const
{
    QMutexLocker lock(&d->mutex);
    return d->error;
}

void Output::push(const WaveFrame &frame)
{
    if (!running())
        return;
    int channelNow = 0;
    {
        QMutexLocker lock(&d->mutex);
        channelNow = d->channel;
    }
    const ChannelFrame &ch = frame.ch[channelNow];
    if (!ch.valid || ch.v.size() < 4 || !(ch.xinc > 0) || !std::isfinite(ch.xinc))
        return;
    const double seconds = 0.08;
    const int count = std::min(int(ch.v.size()), int(seconds / ch.xinc) + 1);
    if (count < 4)
        return;
    const QVector<float> tail = ch.v.mid(ch.v.size() - count);
    const QVector<float> pcm =
        resample(tail, 1.0 / ch.xinc, kRate, int(kRate * seconds) + 1);
    if (pcm.size() < 2)
        return;
    QMutexLocker lock(&d->mutex);
    d->ring.append(pcm.constData(), pcm.size());
}

} // namespace audio
