// Slapland (Шлепляндия) — octopus slapping arcade
// Copyright (C) 2026 dyadyabuzyaka
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.





#include "audio.h"
#include "game_core.h"

#include <QAudioSink>
#include <QMediaDevices>
#include <QAudio>
#include <QDebug>
#include <QRandomGenerator>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <cstring>
#include <mutex>
#include <algorithm>
#include <cmath>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/avutil.h>
#include <libavutil/opt.h>
#include <libavutil/channel_layout.h>
#include <libavutil/samplefmt.h>
#include <libswresample/swresample.h>
}

#if defined(Q_OS_WIN)
#include <windows.h>
#include <timeapi.h>
#pragma comment(lib, "winmm.lib")
#endif

#if defined(Q_OS_UNIX)
#include <pthread.h>
#include <sched.h>
#include <cstdlib>
#endif

namespace {

constexpr int kSampleRate = 44100;
constexpr qint64 kChunkSize = 8192;
constexpr int kPumpIntervalMs = 40;

#if defined(Q_OS_WIN)
struct TimerResolutionGuard {
    explicit TimerResolutionGuard(UINT periodMs)
        : m_period(periodMs)
    {
        timeBeginPeriod(m_period);
    }
    ~TimerResolutionGuard()
    {
        timeEndPeriod(m_period);
    }
    UINT m_period;
};

TimerResolutionGuard g_timerResolutionGuard(1);
#endif

#if defined(Q_OS_UNIX)
void tryRaiseAudioPriority()
{
    const char *env = std::getenv("OCTOPUS_ICE_RT_AUDIO");
    if (!env || env[0] == '\0' || env[0] == '0')
        return;

    sched_param sp{};
    sp.sched_priority = sched_get_priority_min(SCHED_FIFO);
    pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp);
}
#endif

QStringList audioSearchDirs()
{
    const QString appDir = QCoreApplication::applicationDirPath();
    QStringList dirs = {
        appDir,
        appDir + "/..",
        appDir + "/resources",
        appDir + "/../resources",
        QDir::currentPath(),
        QDir::currentPath() + "/resources",
#if defined(Q_OS_MAC)
        appDir + "/../Resources",
#endif
#if defined(Q_OS_WIN)
        appDir + "/data",
#endif
#ifdef SOURCE_DIR
        QString(SOURCE_DIR),
#endif
    };
    dirs.removeAll(QString());
    return dirs;
}

QString resolveAudioFile(const QString &name)
{
    static const QStringList dirs = audioSearchDirs();
    for (const QString &dir : dirs) {
        const QString path = dir + "/" + name;
        if (QFile::exists(path))
            return path;
    }
    return QString();
}

}

MusicFeed::MusicFeed(QObject *parent)
    : QIODevice(parent)
{
}

MusicFeed::~MusicFeed()
{
    closeFile();
}

bool MusicFeed::openFile(const QString &path)
{
    closeFile();

    const QByteArray raw = path.toUtf8();
    if (avformat_open_input(&m_fmt, raw.constData(), nullptr, nullptr) < 0)
        return false;

    if (avformat_find_stream_info(m_fmt, nullptr) < 0) {
        closeFile();
        return false;
    }

    const AVCodec *codec = nullptr;
    m_streamIndex = av_find_best_stream(m_fmt, AVMEDIA_TYPE_AUDIO, -1, -1, &codec, 0);
    if (m_streamIndex < 0 || !codec) {
        closeFile();
        return false;
    }

    m_codecCtx = avcodec_alloc_context3(codec);
    if (!m_codecCtx) {
        closeFile();
        return false;
    }

    if (avcodec_parameters_to_context(m_codecCtx,
                                      m_fmt->streams[m_streamIndex]->codecpar) < 0) {
        closeFile();
        return false;
    }

    if (avcodec_open2(m_codecCtx, codec, nullptr) < 0) {
        closeFile();
        return false;
    }

    m_frame = av_frame_alloc();
    m_packet = av_packet_alloc();
    if (!m_frame || !m_packet) {
        closeFile();
        return false;
    }
    return true;
}

void MusicFeed::closeFile()
{
    if (m_swr)
        swr_free(&m_swr);
    if (m_frame)
        av_frame_free(&m_frame);
    if (m_packet)
        av_packet_free(&m_packet);
    if (m_codecCtx)
        avcodec_free_context(&m_codecCtx);
    if (m_fmt)
        avformat_close_input(&m_fmt);

    m_streamIndex = -1;
    m_flushing = false;
    m_eof = false;
    m_drained = false;
    m_buffer.clear();
}

void MusicFeed::requestStop()
{
    m_stop = true;
}

void MusicFeed::resetStop()
{
    m_stop = false;
}

bool MusicFeed::isSequential() const
{
    return true;
}

qint64 MusicFeed::readData(char *data, qint64 maxlen)
{
    if (maxlen <= 0)
        return 0;
    if (m_stop)
        return -1;

    while (!m_eof && m_buffer.size() < int(maxlen)) {
        if (!decodeNext())
            break;
    }

    if (m_buffer.isEmpty())
        return m_eof ? -1 : 0;

    const int n = int(std::min<qint64>(maxlen, m_buffer.size()));
    std::memcpy(data, m_buffer.constData(), size_t(n));
    m_buffer.remove(0, n);
    return n;
}

qint64 MusicFeed::writeData(const char *, qint64)
{
    return -1;
}

bool MusicFeed::decodeNext()
{
    if (m_eof)
        return false;

    for (;;) {
        int rc = avcodec_receive_frame(m_codecCtx, m_frame);
        if (rc == 0) {
            const bool ok = convertFrame(m_frame);
            av_frame_unref(m_frame);
            if (!ok)
                endOfStream();
            return ok;
        }

        if (rc != AVERROR(EAGAIN)) {
            endOfStream();
            return false;
        }

        if (m_flushing) {
            endOfStream();
            return false;
        }

        rc = av_read_frame(m_fmt, m_packet);
        if (rc == 0) {
            if (m_packet->stream_index == m_streamIndex) {
                if (avcodec_send_packet(m_codecCtx, m_packet) < 0) {
                    av_packet_unref(m_packet);
                    endOfStream();
                    return false;
                }
            }
            av_packet_unref(m_packet);
            continue;
        }

        av_packet_unref(m_packet);

        if (rc == AVERROR_EOF) {
            m_flushing = true;
            if (avcodec_send_packet(m_codecCtx, nullptr) < 0) {
                endOfStream();
                return false;
            }
            continue;
        }

        endOfStream();
        return false;
    }
}

bool MusicFeed::convertFrame(const AVFrame *frame)
{
    if (frame->nb_samples <= 0)
        return true;

    if (!m_swr) {
        AVChannelLayout outLayout;
        av_channel_layout_default(&outLayout, 2);

        const int rc = swr_alloc_set_opts2(&m_swr,
                                           &outLayout, AV_SAMPLE_FMT_S16, kSampleRate,
                                           &frame->ch_layout,
                                           static_cast<enum AVSampleFormat>(frame->format),
                                           frame->sample_rate,
                                           0, nullptr);
        av_channel_layout_uninit(&outLayout);
        if (rc < 0 || swr_init(m_swr) < 0)
            return false;
    }

    const int outSamples = int(av_rescale_rnd(
        swr_get_delay(m_swr, frame->sample_rate) + frame->nb_samples,
        kSampleRate, frame->sample_rate, AV_ROUND_UP));

    QByteArray out;
    out.resize(outSamples * 4);

    uint8_t *outPtr[1] = {reinterpret_cast<uint8_t *>(out.data())};
    const int got = swr_convert(m_swr, outPtr, outSamples,
                                const_cast<const uint8_t **>(frame->extended_data),
                                frame->nb_samples);
    if (got < 0)
        return false;

    out.resize(got * 4);
    m_buffer.append(out);
    return true;
}

void MusicFeed::drainSwr()
{
    if (!m_swr)
        return;

    for (;;) {
        constexpr int outSamples = 4096;
        QByteArray out;
        out.resize(outSamples * 4);

        uint8_t *outPtr[1] = {reinterpret_cast<uint8_t *>(out.data())};
        const int got = swr_convert(m_swr, outPtr, outSamples, nullptr, 0);
        if (got <= 0)
            break;

        out.resize(got * 4);
        m_buffer.append(out);
        if (got < outSamples)
            break;
    }
}

void GameAudio::pauseForPhoto()
{
    if (!m_musicPlayer)
        return;
    if (m_musicMode != MusicMode::Playlist && m_musicMode != MusicMode::Menu)
        return;
    m_musicPlayer->pause();
    pauseGapTimer();
}

void GameAudio::resumeForPhoto()
{
    if (!m_musicPlayer || !m_musicPlayer->paused())
        return;
    m_musicPlayer->resume();
    resumeGapTimer();
}

void MusicFeed::endOfStream()
{
    if (!m_drained) {
        m_drained = true;
        drainSwr();
    }
    m_eof = true;
}

MusicPlayer::MusicPlayer(QObject *parent)
    : QObject(parent)
{
    m_feed = new MusicFeed(this);
    m_feed->open(QIODevice::ReadOnly);

    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.setInterval(kPumpIntervalMs);
    connect(&m_timer, &QTimer::timeout, this, &MusicPlayer::pump);

    m_rampTimer.setTimerType(Qt::PreciseTimer);
    m_rampTimer.setInterval(kRampTickMs);
    connect(&m_rampTimer, &QTimer::timeout, this, &MusicPlayer::rampTick);
}

MusicPlayer::~MusicPlayer()
{
    m_onFinished = nullptr;
    m_timer.stop();
    m_rampTimer.stop();
    stopNow();
    if (m_sink) {
        m_sink->disconnect();
        m_sink->stop();
        delete m_sink;
        m_sink = nullptr;
    }
}

void MusicPlayer::setOnFinished(std::function<void()> cb)
{
    m_onFinished = std::move(cb);
}

void MusicPlayer::setVolume(double v)
{
    m_userVolume = std::clamp(v, 0.0, 1.0);
    m_volume = m_userVolume;
}

bool MusicPlayer::playing() const
{
    return m_running;
}

void MusicPlayer::beginRampUp()
{
    m_rampTimer.stop();
    m_ramping = true;
    m_rampUp = true;
    m_rampToPause = false;
    m_playAfterStop.clear();
    m_rampStep = 0;
    if (m_sink)
        m_sink->setVolume(0.0);
    m_rampTimer.start();
}

void MusicPlayer::beginRampDown(bool toPause, const QString &nextPath)
{
    const bool wasRampingDown = m_ramping && !m_rampUp;
    m_rampTimer.stop();
    m_ramping = true;
    m_rampUp = false;
    m_rampToPause = toPause;
    m_playAfterStop = nextPath;
    if (!wasRampingDown)
        m_rampStep = 0;
    m_rampTimer.start();
}

void MusicPlayer::stopNow()
{
    m_rampTimer.stop();
    m_ramping = false;
    m_playAfterStop.clear();

    m_timer.stop();
    m_running = false;
    m_paused = false;
    m_eos = false;
    m_pending.clear();
    m_pushDevice = nullptr;
    m_feed->requestStop();

    if (m_sink) {
        m_sink->setVolume(1.0);
        if (m_sink->state() != QAudio::StoppedState)
            m_sink->stop();
    }
}

void MusicPlayer::rampTick()
{
    if (!m_ramping) {
        m_rampTimer.stop();
        return;
    }

    ++m_rampStep;
    const double frac = double(m_rampStep) / double(kRampSteps);

    if (m_rampUp) {
        if (m_sink)
            m_sink->setVolume(frac);
        if (m_rampStep >= kRampSteps) {
            m_rampTimer.stop();
            m_ramping = false;
            if (m_sink)
                m_sink->setVolume(1.0);
        }
        return;
    }

    if (m_sink)
        m_sink->setVolume(1.0 - frac);

    if (m_rampStep < kRampSteps)
        return;

    m_rampTimer.stop();
    m_ramping = false;

    const bool toPause = m_rampToPause;
    const QString next = m_playAfterStop;
    m_playAfterStop.clear();
    m_rampToPause = false;

    if (toPause) {
        m_timer.stop();
        if (m_sink) {
            m_sink->suspend();
            m_sink->setVolume(1.0);
        }
        m_paused = true;
        return;
    }

    stopNow();
    if (!next.isEmpty())
        play(next);
}

bool MusicPlayer::play(const QString &path)
{
    stopNow();
    m_feed->resetStop();

    if (!m_feed->openFile(path)) {
        DIAG_ERROR(QStringLiteral("audio: cannot open %1").arg(path));
        return false;
    }

    createSink();
    m_pushDevice = m_sink->start();
    if (!m_pushDevice)
        return false;

    m_level = 0.0;
    m_mean = 0.0;
    m_running = true;
    m_paused = false;
    m_eos = false;

    beginRampUp();

    m_timer.start();
    pump();
    return true;
}

void MusicPlayer::stop()
{
    if (m_running && m_sink && m_sink->state() == QAudio::ActiveState) {
        beginRampDown(false, QString());
        return;
    }
    stopNow();
}

void MusicPlayer::pause()
{
    if (!m_running || m_paused)
        return;

    if (m_sink && m_sink->state() == QAudio::ActiveState) {
        beginRampDown(true, QString());
        return;
    }
    m_timer.stop();
    if (m_sink && m_sink->state() == QAudio::ActiveState)
        m_sink->suspend();
    m_paused = true;
}

void MusicPlayer::resume()
{
    if (!m_running || !m_paused)
        return;

    if (m_sink && m_sink->state() == QAudio::SuspendedState) {
        m_sink->resume();
        beginRampUp();
    }
    m_paused = false;
    m_timer.start();
}

void MusicPlayer::transitionTo(const QString &path)
{
    if (m_running && m_sink && m_sink->state() == QAudio::ActiveState) {
        beginRampDown(false, path);
        return;
    }
    if (m_paused)
        stopNow();
    play(path);
}

void MusicPlayer::createSink()
{
    if (m_sink) {
        m_sink->disconnect();
        if (m_sink->state() != QAudio::StoppedState)
            m_sink->stop();
        delete m_sink;
        m_sink = nullptr;
        m_pushDevice = nullptr;
    }

    QAudioFormat fmt;
    fmt.setSampleRate(kSampleRate);
    fmt.setChannelCount(2);
    fmt.setSampleFormat(QAudioFormat::Int16);

    m_sink = new QAudioSink(QMediaDevices::defaultAudioOutput(), fmt, this);
    m_sink->setBufferSize(kSampleRate * 4 * 3 / 10);
    m_sink->setVolume(1.0);

    connect(m_sink, &QAudioSink::stateChanged, this, [this](QAudio::State st) {
        if (st == QAudio::IdleState && !m_eos && m_running && !m_paused)
            DIAG_WARN(QStringLiteral("audio: output underrun"));
        if (st != QAudio::StoppedState || !m_running || m_eos || m_paused)
            return;
        m_timer.stop();
        m_running = false;
        if (m_onFinished)
            m_onFinished();
    });
}

void MusicPlayer::pump()
{
    if (!m_running || !m_pushDevice)
        return;

    if (m_eos) {
        const qint64 bufSize = m_sink->bufferSize();
        if (bufSize <= 0 || m_sink->bytesFree() >= bufSize) {
            stopNow();
            if (m_onFinished)
                m_onFinished();
        }
        return;
    }

    qint64 available = m_sink->bytesFree();
    if (available > kWriteAheadBytes)
        available = kWriteAheadBytes;
    while (available > 0 && !m_eos) {
        const bool fresh = m_pending.isEmpty();
        QByteArray chunk;
        if (fresh) {
            chunk.resize(int(std::min<qint64>(available, kChunkSize)));
            const qint64 got = m_feed->read(chunk.data(), chunk.size());
            if (got < 0) {
                m_eos = true;
                break;
            }
            if (got == 0)
                break;
            chunk.resize(int(got));
        } else {
            chunk = m_pending;
            m_pending.clear();
        }

        if (fresh)
            processChunk(chunk);

        const qint64 written = m_pushDevice->write(chunk);
        if (written < 0)
            break;
        if (written < chunk.size()) {
            m_pending = chunk.mid(int(written));
            break;
        }
        available -= written;
    }
}

void MusicPlayer::processChunk(QByteArray &chunk)
{
    qint16 *s = reinterpret_cast<qint16 *>(chunk.data());
    const int n = chunk.size() / int(sizeof(qint16));
    if (n <= 0)
        return;

    constexpr int kBlock = 512;
    double peakRms = 0.0;
    for (int base = 0; base < n; base += kBlock) {
        const int m = std::min(kBlock, n - base);
        double sum = 0.0;
        for (int i = 0; i < m; ++i)
            sum += double(s[base + i]) * s[base + i];
        peakRms = std::max(peakRms, std::sqrt(sum / double(m)));
    }

    const double rms = peakRms / 32768.0;
    m_level = rms;
    m_mean = m_mean * 0.94 + rms * 0.06;

    if (m_volume < 0.999) {
        for (int i = 0; i < n; ++i) {
            const double x = s[i] * m_volume;
            s[i] = qint16(std::clamp(int(x >= 0.0 ? x + 0.5 : x - 0.5),
                                     int(-32768), int(32767)));
        }
    }
}

qint64 MusicPlayer::bufferedMs() const
{
    if (!m_sink)
        return 0;
    const qint64 buffered = qint64(m_sink->bufferSize()) - m_sink->bytesFree();
    return buffered * 1000 / (kSampleRate * 4);
}

FxMixer::FxMixer(QObject *parent)
    : QIODevice(parent)
{
    m_voices.resize(16);
    open(QIODevice::ReadOnly);
}

FxMixer::~FxMixer()
{
    stopAll();
    if (m_sink) {
        m_sink->disconnect();
        m_sink->stop();
        delete m_sink;
        m_sink = nullptr;
    }
}

void FxMixer::setMasterVolume(double v)
{
    m_master = int(std::clamp(v, 0.0, 1.0) * 65536.0);
}

bool FxMixer::ensureSink()
{
    if (m_sink)
        return true;

    QAudioFormat fmt;
    fmt.setSampleRate(kRate);
    fmt.setChannelCount(kChannels);
    fmt.setSampleFormat(QAudioFormat::Int16);

    m_sink = new QAudioSink(QMediaDevices::defaultAudioOutput(), fmt, this);
    m_sink->setBufferSize(kRate * kBytesPerFrame / 10);
    m_sink->start(this);
    return true;
}

bool FxMixer::decodeFile(const QString &path, QByteArray &pcm, int &frames)
{
    frames = 0;
    pcm.clear();

    AVFormatContext *fmt = nullptr;
    const QByteArray raw = path.toUtf8();
    if (avformat_open_input(&fmt, raw.constData(), nullptr, nullptr) < 0)
        return false;
    if (avformat_find_stream_info(fmt, nullptr) < 0) {
        avformat_close_input(&fmt);
        return false;
    }
    const AVCodec *codec = nullptr;
    const int stream = av_find_best_stream(fmt, AVMEDIA_TYPE_AUDIO, -1, -1, &codec, 0);
    if (stream < 0 || !codec) {
        avformat_close_input(&fmt);
        return false;
    }
    AVCodecContext *ctx = avcodec_alloc_context3(codec);
    if (!ctx) {
        avformat_close_input(&fmt);
        return false;
    }
    if (avcodec_parameters_to_context(ctx, fmt->streams[stream]->codecpar) < 0 ||
        avcodec_open2(ctx, codec, nullptr) < 0) {
        avcodec_free_context(&ctx);
        avformat_close_input(&fmt);
        return false;
    }

    SwrContext *swr = nullptr;
    AVPacket *pkt = av_packet_alloc();
    AVFrame *frame = av_frame_alloc();
    bool ok = true;

    auto convertFrame = [&](const AVFrame *f) -> bool {
        if (f->nb_samples <= 0)
            return true;
        if (!swr) {
            AVChannelLayout outLayout;
            AVChannelLayout inLayout;
            av_channel_layout_default(&outLayout, kChannels);
            av_channel_layout_copy(&inLayout, &f->ch_layout);
            const int rc = swr_alloc_set_opts2(&swr,
                                               &outLayout, AV_SAMPLE_FMT_S16, kRate,
                                               &inLayout, static_cast<enum AVSampleFormat>(f->format), f->sample_rate,
                                               0, nullptr);
            av_channel_layout_uninit(&outLayout);
            av_channel_layout_uninit(&inLayout);
            if (rc < 0 || swr_init(swr) < 0)
                return false;
        }
        const int outMax = int(av_rescale_rnd(
            swr_get_delay(swr, f->sample_rate) + f->nb_samples,
            kRate, f->sample_rate, AV_ROUND_UP));
        const int oldSize = pcm.size();
        pcm.resize(oldSize + outMax * kBytesPerFrame);
        uint8_t *outPtr[1] = { reinterpret_cast<uint8_t *>(pcm.data() + oldSize) };
        int got = swr_convert(swr, outPtr, outMax,
                              const_cast<const uint8_t **>(f->extended_data),
                              f->nb_samples);
        if (got < 0)
            got = 0;
        pcm.resize(oldSize + got * kBytesPerFrame);
        return true;
    };

    while (ok && av_read_frame(fmt, pkt) >= 0) {
        if (pkt->stream_index != stream) {
            av_packet_unref(pkt);
            continue;
        }
        if (avcodec_send_packet(ctx, pkt) < 0) {
            av_packet_unref(pkt);
            ok = false;
            break;
        }
        av_packet_unref(pkt);
        while (ok && avcodec_receive_frame(ctx, frame) == 0) {
            ok = convertFrame(frame);
            av_frame_unref(frame);
        }
    }
    av_packet_unref(pkt);

    if (ok) {
        avcodec_send_packet(ctx, nullptr);
        for (;;) {
            const int rc = avcodec_receive_frame(ctx, frame);
            if (rc == 0) {
                ok = convertFrame(frame);
                av_frame_unref(frame);
                continue;
            }
            break;
        }
    }
    if (ok && swr) {
        for (;;) {
            constexpr int kFlush = 4096;
            const int oldSize = pcm.size();
            pcm.resize(oldSize + kFlush * kBytesPerFrame);
            uint8_t *outPtr[1] = { reinterpret_cast<uint8_t *>(pcm.data() + oldSize) };
            const int got = swr_convert(swr, outPtr, kFlush, nullptr, 0);
            if (got <= 0) {
                pcm.resize(oldSize);
                break;
            }
            pcm.resize(oldSize + got * kBytesPerFrame);
            if (got < kFlush)
                break;
        }
    }
    frames = int(pcm.size() / kBytesPerFrame);

    if (swr)
        swr_free(&swr);
    av_frame_free(&frame);
    av_packet_free(&pkt);
    avcodec_free_context(&ctx);
    avformat_close_input(&fmt);
    return ok && frames > 0;
}

bool FxMixer::preload(const QString &name, const QString &path)
{
    if (m_named.contains(name))
        return true;
    if (!ensureSink())
        return false;

    Sample s;
    if (!decodeFile(path, s.pcm, s.frames))
        return false;

    std::lock_guard<std::mutex> lock(m_mutex);
    m_named.insert(name, int(m_samples.size()));
    m_samples.push_back(std::move(s));
    return true;
}

bool FxMixer::isLoaded(const QString &name) const
{
    return m_named.contains(name);
}

void FxMixer::play(const QString &name)
{
    if (m_master <= 0)
        return;
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto it = m_named.constFind(name);
    if (it == m_named.constEnd())
        return;
    if (m_samples[size_t(it.value())].frames <= 0)
        return;

    Voice *slot = nullptr;
    for (Voice &v : m_voices) {
        if (!v.active) {
            slot = &v;
            break;
        }
    }
    if (!slot) {
        slot = &m_voices.front();
        for (Voice &v : m_voices)
            if (v.offset > slot->offset)
                slot = &v;
    }
    slot->sample = it.value();
    slot->offset = 0;
    slot->active = true;
}

void FxMixer::stopAll()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    for (Voice &v : m_voices)
        v.active = false;
}

qint64 FxMixer::readData(char *data, qint64 maxlen)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (maxlen <= 0)
        return 0;
    const int frames = int(maxlen / kBytesPerFrame);
    if (frames <= 0)
        return 0;

    qint16 *out = reinterpret_cast<qint16 *>(data);
    std::memset(data, 0, size_t(frames) * kBytesPerFrame);

    for (Voice &v : m_voices) {
        if (!v.active)
            continue;
        const Sample &s = m_samples[size_t(v.sample)];
        const int n = std::min(frames, s.frames - v.offset);
        const qint16 *src = reinterpret_cast<const qint16 *>(s.pcm.constData())
                            + size_t(v.offset) * kChannels;
        for (int i = 0; i < n; ++i) {
            for (int c = 0; c < kChannels; ++c) {
                const int32_t scaled =
                    int32_t((int64_t(src[i * kChannels + c]) * m_master) >> 16);
                const int acc = std::clamp(int(out[i * kChannels + c]) + scaled,
                                           int(-32768), int(32767));
                out[i * kChannels + c] = qint16(acc);
            }
        }
        v.offset += n;
        if (v.offset >= s.frames)
            v.active = false;
    }
    return qint64(frames) * kBytesPerFrame;
}

GameAudio::GameAudio(QObject *parent)
    : QObject(parent)
{
#if defined(Q_OS_UNIX)
    static std::once_flag rtOnce;
    std::call_once(rtOnce, tryRaiseAudioPriority);
#endif

    m_musicPlayer = new MusicPlayer(this);
    m_musicPlayer->setOnFinished([this]() { onTrackFinished(); });
    m_fxMixer = new FxMixer(this);
    buildMusicPlaylist();
    m_beatClock.start();

    m_gapTimer.setSingleShot(true);
    connect(&m_gapTimer, &QTimer::timeout, this, [this]() {
        if (m_shuttingDown)
            return;
        if (m_musicMode == MusicMode::Menu)
            smoothSwitch(MusicMode::Menu);
        else if (m_musicMode == MusicMode::Playlist)
            smoothSwitch(MusicMode::Playlist);
    });
}

GameAudio::~GameAudio()
{
    m_shuttingDown = true;

    m_gapTimer.stop();
    m_gapTimer.disconnect();

    if (m_musicPlayer) {
        m_musicPlayer->setOnFinished(nullptr);
        m_musicPlayer->stop();
        delete m_musicPlayer;
        m_musicPlayer = nullptr;
    }
    if (m_fxMixer) {
        m_fxMixer->stopAll();
        delete m_fxMixer;
        m_fxMixer = nullptr;
    }
}

void GameAudio::smoothSwitch(MusicMode mode, const QString &oneShotTrack)
{
    if (!m_musicPlayer)
        return;

    cancelGapTimer();
    m_lastBeatMs = -10000;
    m_beatPendingMs = -1;

    QString nextPath;
    if (mode == MusicMode::Menu) {
        nextPath = findAudioFile(QStringLiteral("menu1.mp3"));
        m_musicCurrent = -1;
    } else if (mode == MusicMode::Playlist) {
        if (!m_musicPlaylist.isEmpty()) {
            if (m_musicOrderPos >= int(m_musicOrder.size())) {
                reshuffleMusicOrder();
                m_musicOrderPos = 0;
            }
            m_musicCurrent = m_musicOrder[size_t(m_musicOrderPos)];
            ++m_musicOrderPos;
            nextPath = m_musicPlaylist.at(m_musicCurrent);
        }
    } else if (mode == MusicMode::OneShot) {
        nextPath = findAudioFile(oneShotTrack);
        m_musicCurrent = -1;
    }

    m_musicMode = mode;
    m_playingOneShotTrack = (mode == MusicMode::OneShot);

    if (nextPath.isEmpty()) {
        if (mode == MusicMode::OneShot) {
            m_musicMode = MusicMode::None;
            m_playingOneShotTrack = false;
        }
        DIAG_WARN(QStringLiteral("audio: track not found for mode %1").arg(int(mode)));
        m_musicPlayer->stop();
        return;
    }

    m_musicPlayer->transitionTo(nextPath);
}

void GameAudio::startMenuMusic()
{
    smoothSwitch(MusicMode::Menu);
}

void GameAudio::startOrResumeMusic()
{
    if (!m_musicPlayer)
        return;

    if (m_musicMode == MusicMode::Playlist && m_musicPlayer->paused()) {
        m_musicPlayer->resume();
        resumeGapTimer();
        return;
    }

    smoothSwitch(MusicMode::Playlist);
}

void GameAudio::restartRunMusic()
{
    if (!m_musicPlayer || m_musicPlaylist.isEmpty())
        return;

    m_playingOneShotTrack = false;
    reshuffleMusicOrder();
    m_musicOrderPos = 0;
    smoothSwitch(MusicMode::Playlist);
}

void GameAudio::pauseMusic()
{
    if (!m_musicPlayer)
        return;
    if (m_musicMode != MusicMode::Playlist)
        return;
    m_musicPlayer->pause();
    pauseGapTimer();
}

void GameAudio::stopMusic()
{
    if (!m_musicPlayer)
        return;
    m_musicPlayer->stop();
    m_musicMode = MusicMode::None;
    cancelGapTimer();
    m_playingOneShotTrack = false;
}

void GameAudio::playOneShotTrack(const QString &name)
{
    if (name.isEmpty())
        return;
    smoothSwitch(MusicMode::OneShot, name);
}

void GameAudio::setMusicVolume(double v)
{
    m_musicVolume = std::clamp(v, 0.0, 1.0);
    if (m_musicPlayer)
        m_musicPlayer->setVolume(m_musicVolume);
}

void GameAudio::setSoundVolume(double v)
{
    m_soundVolume = std::clamp(v, 0.0, 1.0);
    if (m_fxMixer)
        m_fxMixer->setMasterVolume(m_soundVolume);
}

void GameAudio::setFxFrameBudget(int budget)
{
    m_fxFrameBudget = std::max(0, budget);
    m_fxBudgetRemaining = m_fxFrameBudget;
}

bool GameAudio::consumeBeat()
{
    if (!m_musicPlayer || !m_musicPlayer->playing() || m_musicPlayer->paused())
        return false;
    if (m_musicMode == MusicMode::None)
        return false;

    const qint64 now = m_beatClock.elapsed();

    if (m_beatPendingMs >= 0) {
        if (now < m_beatPendingMs)
            return false;
        m_beatPendingMs = -1;
        if (now - m_lastBeatMs < 180)
            return false;
        m_lastBeatMs = now;
        return true;
    }

    const double level = m_musicPlayer->level();
    if (level < 0.008 || level < m_musicPlayer->meanLevel() * 1.15)
        return false;

    m_beatPendingMs = now + m_musicPlayer->bufferedMs();
    return false;
}

void GameAudio::onTrackFinished()
{
    if (m_playingOneShotTrack) {
        m_playingOneShotTrack = false;
        m_musicMode = MusicMode::None;
        return;
    }
    if (m_musicMode != MusicMode::None)
        startGapTimer();
}

void GameAudio::startGapTimer()
{
    m_gapRemainingMs = 0;
    m_gapClock.start();
    m_gapTimer.start(kGapMs);
}

void GameAudio::pauseGapTimer()
{
    if (!m_gapTimer.isActive()) {
        m_gapRemainingMs = 0;
        return;
    }
    m_gapRemainingMs = std::max(1, kGapMs - int(m_gapClock.elapsed()));
    m_gapTimer.stop();
}

void GameAudio::resumeGapTimer()
{
    if (m_gapRemainingMs <= 0)
        return;
    m_gapClock.restart();
    m_gapTimer.start(m_gapRemainingMs);
    m_gapRemainingMs = 0;
}

void GameAudio::cancelGapTimer()
{
    m_gapTimer.stop();
    m_gapRemainingMs = 0;
}

QString GameAudio::findAudioFile(const QString &name) const
{
    return resolveAudioFile(name);
}

void GameAudio::buildMusicPlaylist()
{
    m_musicPlaylist.clear();
    for (int i = 1; i <= 5; ++i) {
        const QString path = findAudioFile(QString("music%1.mp3").arg(i));
        if (!path.isEmpty())
            m_musicPlaylist.append(path);
    }
}

void GameAudio::reshuffleMusicOrder()
{
    m_musicOrder.resize(size_t(m_musicPlaylist.size()));
    for (int i = 0; i < m_musicPlaylist.size(); ++i)
        m_musicOrder[size_t(i)] = i;

    std::shuffle(m_musicOrder.begin(), m_musicOrder.end(),
                 *QRandomGenerator::global());

    if (m_musicOrder.size() > 1 && m_musicOrder.front() == m_musicCurrent)
        std::swap(m_musicOrder.front(), m_musicOrder.back());
}

void GameAudio::preloadFx(const QString &name)
{
    const QString path = findAudioFile(name);
    if (!path.isEmpty())
        m_fxMixer->preload(name, path);
}

void GameAudio::warmUpFx(const QStringList &names)
{
    for (const QString &name : names)
        preloadFx(name);
}

void GameAudio::playSound(const QString &name)
{
    if (m_soundVolume <= 0.0)
        return;

    if (!m_fxMixer->isLoaded(name)) {
        preloadFx(name);
        if (!m_fxMixer->isLoaded(name))
            return;
    }

    if (m_fxBudgetRemaining <= 0)
        return;
    --m_fxBudgetRemaining;

    m_fxMixer->play(name);
}
