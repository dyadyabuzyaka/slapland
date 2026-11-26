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





#pragma once

#include <QObject>
#include <QIODevice>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QHash>
#include <QElapsedTimer>
#include <functional>
#include <atomic>
#include <vector>
#include <mutex>

struct AVFormatContext;
struct AVCodecContext;
struct AVPacket;
struct AVFrame;
typedef struct SwrContext SwrContext;

class QAudioSink;

class MusicFeed : public QIODevice
{
public:
    explicit MusicFeed(QObject *parent = nullptr);
    ~MusicFeed() override;

    bool openFile(const QString &path);
    void closeFile();

    void requestStop();
    void resetStop();

    bool isSequential() const override;
    qint64 readData(char *data, qint64 maxlen) override;
    qint64 writeData(const char *, qint64) override;

private:
    bool decodeNext();
    bool convertFrame(const AVFrame *frame);
    void drainSwr();
    void endOfStream();

    AVFormatContext *m_fmt = nullptr;
    AVCodecContext *m_codecCtx = nullptr;
    AVPacket *m_packet = nullptr;
    AVFrame *m_frame = nullptr;
    SwrContext *m_swr = nullptr;
    int m_streamIndex = -1;
    QByteArray m_buffer;
    bool m_flushing = false;
    std::atomic<bool> m_stop{false};
    bool m_eof = false;
    bool m_drained = false;
};

class MusicPlayer : public QObject
{
public:
    explicit MusicPlayer(QObject *parent = nullptr);
    ~MusicPlayer() override;

    void setOnFinished(std::function<void()> cb);
    void setVolume(double v);
    bool playing() const;

    bool play(const QString &path);
    void stop();
    void pause();
    void resume();
    void transitionTo(const QString &path);

    double level() const { return m_level; }
    double meanLevel() const { return m_mean; }
    qint64 bufferedMs() const;
    bool paused() const { return m_paused; }

private:
    void createSink();
    void pump();
    void processChunk(QByteArray &chunk);
    void beginRampUp();
    void beginRampDown(bool toPause, const QString &nextPath);
    void rampTick();
    void stopNow();

    double m_level = 0.0;
    double m_mean = 0.0;

    static constexpr int kPumpIntervalMs = 40;
    static constexpr qint64 kChunkSize = 8192;
    static constexpr int kSampleRate = 44100;
    static constexpr qint64 kWriteAheadBytes = kSampleRate * 4 * 120 / 1000;
    static constexpr int kRampSteps = 5;
    static constexpr int kRampTickMs = 4;

    QAudioSink *m_sink = nullptr;
    QIODevice *m_pushDevice = nullptr;
    MusicFeed *m_feed = nullptr;
    QTimer m_timer;
    QTimer m_rampTimer;
    QByteArray m_pending;
    std::function<void()> m_onFinished;

    double m_userVolume = 1.0;
    double m_volume = 1.0;
    int m_rampStep = 0;
    bool m_ramping = false;
    bool m_rampUp = false;
    bool m_rampToPause = false;
    QString m_playAfterStop;

    bool m_running = false;
    bool m_paused = false;
    bool m_eos = false;
};

class FxMixer : public QIODevice
{
public:
    explicit FxMixer(QObject *parent = nullptr);
    ~FxMixer() override;

    void setMasterVolume(double v);
    bool preload(const QString &name, const QString &path);
    bool isLoaded(const QString &name) const;
    void play(const QString &name);
    void stopAll();

    bool isSequential() const override { return true; }
    qint64 readData(char *data, qint64 maxlen) override;
    qint64 writeData(const char *, qint64) override { return -1; }

private:
    bool ensureSink();
    bool decodeFile(const QString &path, QByteArray &pcm, int &frames);

    struct Sample {
        QByteArray pcm;
        int frames = 0;
    };
    struct Voice {
        int sample = -1;
        int offset = 0;
        bool active = false;
    };

    static constexpr int kRate = 44100;
    static constexpr int kChannels = 2;
    static constexpr int kBytesPerFrame = kChannels * int(sizeof(qint16));

    QAudioSink *m_sink = nullptr;
    QHash<QString, int> m_named;
    std::vector<Sample> m_samples;
    std::vector<Voice> m_voices;
    std::mutex m_mutex;
    int m_master = 65536;
};

class GameAudio : public QObject
{
public:
    explicit GameAudio(QObject *parent = nullptr);
    ~GameAudio() override;

    enum class MusicMode { None, Menu, Playlist, OneShot };

    void smoothSwitch(MusicMode mode, const QString &oneShotTrack = QString());

    void setMusicVolume(double v);
    void setSoundVolume(double v);

    void startMenuMusic();
    void startOrResumeMusic();
    void restartRunMusic();
    void pauseMusic();
    void stopMusic();
    void pauseForPhoto();
    void resumeForPhoto();

    void playOneShotTrack(const QString &name);

    void warmUpFx(const QStringList &names);
    void playSound(const QString &name);

    void setFxFrameBudget(int budget);
    bool consumeBeat();

private:
    bool m_shuttingDown = false;
    QString findAudioFile(const QString &name) const;
    void buildMusicPlaylist();
    void reshuffleMusicOrder();
    void onTrackFinished();
    void preloadFx(const QString &name);
    void startGapTimer();
    void pauseGapTimer();
    void resumeGapTimer();
    void cancelGapTimer();

    MusicMode m_musicMode = MusicMode::None;

    MusicPlayer *m_musicPlayer = nullptr;
    FxMixer *m_fxMixer = nullptr;

    QTimer m_gapTimer;
    QElapsedTimer m_gapClock;
    static constexpr int kGapMs = 2000;
    int m_gapRemainingMs = 0;

    QStringList m_musicPlaylist;
    std::vector<int> m_musicOrder;
    int m_musicOrderPos = 0;
    int m_musicCurrent = -1;
    bool m_playingOneShotTrack = false;

    int m_fxFrameBudget = 0;
    int m_fxBudgetRemaining = 0;

    double m_musicVolume = 1.0;
    double m_soundVolume = 1.0;

    QElapsedTimer m_beatClock;
    qint64 m_lastBeatMs = -10000;
    qint64 m_beatPendingMs = -1;
};
