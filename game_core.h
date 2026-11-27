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

#include <QHash>
#include <QString>
#include <QStringList>
#include <QApplication>
#include <QElapsedTimer>
#include <QPainter>
#include <QMessageBox>
#include <QFile>
#include <QSaveFile>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QCoreApplication>
#include <QFontDatabase>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QScreen>
#include <QDateTime>
#include <QSysInfo>
#include <QMutex>
#include <QTimer>
#include <QObject>
#include <QLocale>

#include <exception>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>
#include <algorithm>
#include <cmath>
#include <functional>
#include <atomic>

#if defined(Q_OS_UNIX)
#include <execinfo.h>
#include <unistd.h>
#include <csignal>
#endif

#if defined(Q_OS_WIN)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

inline const QString GAME_VERSION = QStringLiteral("v0.8b");
inline const QString AUTHOR_NICK = QStringLiteral("dyadyabuzyaka");

inline constexpr int DESIGN_W = 1280;
inline constexpr int DESIGN_H = 720;
inline constexpr int FPS = 60;
inline constexpr double FIXED_STEP_SECONDS = 1.0 / 60.0;

inline constexpr int DEFAULT_TARGET_SCORE = 100;
inline constexpr double PLAYER_HIT_HALF = 34.0;

inline constexpr double END_FADE_DELAY_SECONDS = 2.0;
inline constexpr double END_FADE_SECONDS = 6.0;

inline constexpr int FX_MAX_PER_FRAME = 4;

inline constexpr int COMBO_BONUS_FROM   = 3;
inline constexpr int BONUS_PTS_SMALL = 1;

struct IceFieldBody {
    double cx = 0.0;
    double cy = 0.0;
    double hw = 0.0;
    double hh = 0.0;
    double vy = 0.0;
};

inline QString appConfigDir();

inline QString langText(const QString &lang, const QString &key)
{
    static const QHash<QString, QHash<QString, QString>> L = {
                                                              {"en", {
                                                                      {"loading",        "Loading"},
                                                                      {"stage_looks",    "Preparing sprites"},
                                                                      {"stage_warmup",   "Warm-up"},
                                                                      {"title",          "Slapland"},
                                                                      {"start",          "Start"},
                                                                      {"restart",        "Restart"},
                                                                      {"sounds",         "Sounds"},
                                                                      {"music",          "Music"},
                                                                      {"font_size",      "Font"},
                                                                      {"game_speed",     "Speed"},
                                                                      {"resolution",     "Resolution"},
                                                                      {"fullscreen",     "Fullscreen"},
                                                                      {"pause",          "PAUSE"},
                                                                      {"game_over",      "GAME OVER"},
                                                                      {"settings_title", "SETTINGS"},
                                                                      {"settings",       "Settings"},
                                                                      {"resume",         "Resume"},
                                                                      {"back",           "Back"},
                                                                      {"exit_game",      "Quit"},
                                                                      {"license_word",   "License"},
                                                                      {"howto", "The blue octopus follows your cursor,\n"
                                                                      "while the red octopuses chase it.\n"
                                                                      "Lure them under the ice blocks to slap them.\n"
                                                                      "If the blue octopus touches a block or\n"
                                                                      "the red ones catch it, you lose.\n"
                                                                      "Goal: score %1 slaps.\n"
                                                                      "[Esc] Menu [M] Mute [P] Stop [O] Freeze Time"},
                                                                      {"win_message",    "Thanks for playing my game!\n"
                                                                      "Send your questions and suggestions to\n"
                                                                      "dyadyabuzyaka@yandex.ru\n"},
                                                                      {"lose_ice",       "An ice block slapped you!"},
                                                                      {"lose_octopus",   "The octopuses slapped you!"},
                                                                      {"win",            "YOU WIN!"},
                                                                      {"score",          "Score"},
                                                                      {"combo",          "Slaps record"},
                                                                      {"info_title",     "INFORMATION"},
                                                                      {"sponsor",        "Made with Alisa AI"},
                                                                      {"reset",          "Reset"},
                                                                      }},
                                                              {"ru", {
                                                                         {"loading",        "Загрузка"},
                                                                         {"stage_looks",    "Подготовка спрайтов"},
                                                                         {"stage_warmup",   "Прогрев"},
                                                                         {"title",          "Шлепляндия"},
                                                                         {"start",          "Начать"},
                                                                         {"restart",        "Заново"},
                                                                         {"sounds",         "Звуки"},
                                                                         {"music",          "Музыка"},
                                                                         {"font_size",      "Шрифт"},
                                                                         {"game_speed",     "Скорость"},
                                                                         {"resolution",     "Разрешение"},
                                                                         {"fullscreen",     "Полноэкранный режим"},
                                                                         {"pause",          "ПАУЗА"},
                                                                         {"game_over",      "ПРОИГРЫШ"},
                                                                         {"settings_title", "НАСТРОЙКИ"},
                                                                         {"settings",       "Настройки"},
                                                                         {"resume",         "Продолжить"},
                                                                         {"back",           "Назад"},
                                                                         {"exit_game",      "Выход из игры"},
                                                                         {"license_word",   "Лицензия"},
                                                                         {"howto", "Синий осьминог следует за курсором,\n"
                                                                         "а красные осьминоги преследуют синего.\n"
                                                                         "Заманивайте их под глыбы, чтобы шлепнуть.\n"
                                                                         "Если синий осьминог коснется глыбы или\n"
                                                                         "красные его догонят, вы проиграете.\n"
                                                                         "Цель игры: набрать счет %1.\n"
                                                                         "[Esc] Меню [M] Мут [P] Стоп [O] Стоп время"},
                                                                         {"win_message",    "Спасибо, что прошли мою игру!\n"
                                                                         "Пишите свои вопросы и предложения\n"
                                                                         "dyadyabuzyaka@yandex.ru\n"},
                                                                         {"lose_ice",       "Вас шлепнуло ледяной глыбой!"},
                                                                         {"lose_octopus",   "Вас шлепнули осьминоги!"},
                                                                         {"win",            "ПОБЕДА!"},
                                                                         {"score",          "Счет"},
                                                                         {"combo",          "Шлепный рекорд"},
                                                                         {"info_title",     "ИНФОРМАЦИЯ"},
                                                                         {"sponsor",        "Сделано с помощью Алиса AI"},
                                                                         {"reset",          "Сброс"},
                                                                         }},
                                                              };

    const auto it = L.constFind(lang);
    if (it != L.constEnd()) {
        const auto v = it->constFind(key);
        if (v != it->constEnd())
            return v.value();
    }
    const auto fallback = L.constFind(QStringLiteral("en"));
    if (fallback != L.constEnd()) {
        const auto v = fallback->constFind(key);
        if (v != fallback->constEnd())
            return v.value();
    }
    return key;
}

inline const QString ORGANIZATION_NAME = QStringLiteral("dyadyabuzyaka");
inline const QString ORGANIZATION_DOMAIN = QStringLiteral("dyadyabuzyaka.example");
inline const QString APPLICATION_NAME = QStringLiteral("Slapland");

namespace diag {

enum class Level { Info, Warning, Error, Fatal };

inline constexpr qint64 kMaxLogBytes = 20 * 1024;
inline constexpr int kErrorHistorySize = 8;

inline QString levelName(Level level)
{
    switch (level) {
    case Level::Info:    return QStringLiteral("INFO");
    case Level::Warning: return QStringLiteral("WARN");
    case Level::Error:   return QStringLiteral("ERROR");
    case Level::Fatal:   return QStringLiteral("FATAL");
    }
    return QStringLiteral("INFO");
}

inline QString systemInfo()
{
#if defined(QT_NO_DEBUG)
    const char *buildType = "release";
#else
    const char *buildType = "debug";
#endif
    return QStringLiteral("%1 %2 | Qt %3 | build arch: %4 | runtime arch: %5 | kernel: %6 | build: %7")
        .arg(QSysInfo::productType(),
             QSysInfo::productVersion(),
             QStringLiteral(QT_VERSION_STR),
             QSysInfo::buildCpuArchitecture(),
             QSysInfo::currentCpuArchitecture(),
             QSysInfo::kernelVersion(),
             QString::fromLatin1(buildType));
}

inline QString logFilePath()
{
    return appConfigDir() + QStringLiteral("slapland.log");
}

class Logger
{
public:
    static Logger &instance()
    {
        static Logger logger;
        return logger;
    }

    void init()
    {
        const QMutexLocker lock(&m_mutex);
        QDir().mkpath(appConfigDir());
        resetIfFullLocked();
        writeLocked(QStringLiteral("=== start %1 ===")
                        .arg(QDateTime::currentDateTime().toString(Qt::ISODate)));
        writeLocked(systemInfo());
    }

    void log(Level level, const QString &message)
    {
        const QMutexLocker lock(&m_mutex);
        const QString line = QStringLiteral("[%1] [%2] %3")
                                 .arg(QDateTime::currentDateTime()
                                          .toString(QStringLiteral("hh:mm:ss.zzz")),
                                      levelName(level), message);
        writeLocked(line);
        if (level == Level::Error || level == Level::Fatal) {
            m_errors.append(line);
            while (m_errors.size() > kErrorHistorySize)
                m_errors.removeFirst();
        }
    }

    QStringList errorHistory() const
    {
        const QMutexLocker lock(&m_mutex);
        return m_errors;
    }

private:
    void resetIfFullLocked()
    {
        const QFileInfo info(logFilePath());
        if (info.exists() && info.size() >= kMaxLogBytes)
            QFile::remove(logFilePath());
    }

    void writeLocked(const QString &line)
    {
        QFile f(logFilePath());
        if (!f.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
            return;
        f.write(line.toUtf8());
        f.write("\n");
    }

    mutable QMutex m_mutex;
    QStringList m_errors;
};

inline QString shortSource(const char *file)
{
    if (!file)
        return QStringLiteral("?");
    const QString path = QString::fromLatin1(file);
    int idx = path.lastIndexOf(QLatin1Char('/'));
#if defined(Q_OS_WIN)
    const int alt = path.lastIndexOf(QLatin1Char('\\'));
    if (alt > idx)
        idx = alt;
#endif
    return idx >= 0 ? path.mid(idx + 1) : path;
}

inline void logAt(Level level, const char *file, int line,
                  const char *func, const QString &message)
{
    Logger::instance().log(level,
                           QStringLiteral("%1:%2 [%3] %4")
                               .arg(shortSource(file), QString::number(line),
                                    QString::fromLatin1(func ? func : "?"), message));
}

inline void log(Level level, const QString &message)
{
    Logger::instance().log(level, message);
}

inline void info(const QString &message) { log(Level::Info, message); }
inline void warning(const QString &message) { log(Level::Warning, message); }
inline void error(const QString &message) { log(Level::Error, message); }

inline QLoggingCategory &coreCategory()
{
    static QLoggingCategory c("slapland.core");
    return c;
}

inline QLoggingCategory &audioCategory()
{
    static QLoggingCategory c("slapland.audio");
    return c;
}

inline QLoggingCategory &renderCategory()
{
    static QLoggingCategory c("slapland.render");
    return c;
}

inline QLoggingCategory &stateCategory()
{
    static QLoggingCategory c("slapland.state");
    return c;
}

class ScopedTimer
{
public:
    explicit ScopedTimer(const char *name, double warnMs = 16.0)
        : m_name(name), m_warnMs(warnMs)
    {
        m_clock.start();
    }

    ~ScopedTimer()
    {
        const double ms = elapsedMs();
        if (m_warnMs <= 0.0 || ms >= m_warnMs)
            log(Level::Warning,
                QStringLiteral("[profile] %1 took %2 ms").arg(m_name).arg(ms, 0, 'f', 1));
    }

    double elapsedMs() const
    {
        return double(m_clock.nsecsElapsed()) / 1.0e6;
    }

private:
    const char *m_name;
    double m_warnMs;
    QElapsedTimer m_clock;
};

inline void showErrorDialog(const QString &title, const QString &detail)
{
    const QStringList history = Logger::instance().errorHistory();
    QString text = detail;
    if (!history.isEmpty())
        text += QStringLiteral("\n\n") + history.join(QLatin1Char('\n'));
    QMessageBox::critical(nullptr, title, text);
}

inline void reportError(const QString &what)
{
    Logger::instance().log(Level::Error, what);
    showErrorDialog(APPLICATION_NAME, what);
}

inline void messageHandler(QtMsgType type, const QMessageLogContext &context,
                           const QString &msg)
{
    switch (type) {
    case QtDebugMsg:
    case QtInfoMsg:
        Logger::instance().log(Level::Info, msg);
        break;
    case QtWarningMsg:
        Logger::instance().log(Level::Warning, msg);
        break;
    case QtCriticalMsg:
        Logger::instance().log(Level::Error, msg);
        break;
    case QtFatalMsg:
        Logger::instance().log(Level::Fatal, msg);
        showErrorDialog(APPLICATION_NAME, msg);
        std::abort();
    }

    if (type != QtFatalMsg) {
        QString prefix;
        if (context.file && context.line > 0) {
            prefix = QStringLiteral("%1:%2 [%3] ")
                         .arg(shortSource(context.file))
                         .arg(context.line)
                         .arg(context.function ? QString::fromLatin1(context.function)
                                               : QString());
        }
        std::fprintf(stderr, "%s%s\n", prefix.toLocal8Bit().constData(),
                     msg.toLocal8Bit().constData());
        std::fflush(stderr);
    }
}

inline void dumpBacktrace()
{
#if defined(Q_OS_UNIX)
    void *frames[64];
    const int n = backtrace(frames, 64);
    backtrace_symbols_fd(frames, n, STDERR_FILENO);
#endif
#if defined(Q_OS_WIN)
    void *frames[62];
    const USHORT n = RtlCaptureStackBackTrace(0, 62, frames, nullptr);
    std::fprintf(stderr, "stack (%u frames):\n", unsigned(n));
    for (USHORT i = 0; i < n; ++i)
        std::fprintf(stderr, "  #%u %p\n", unsigned(i), frames[i]);
    std::fflush(stderr);
#endif
}

inline void terminateHandler()
{
    error(QStringLiteral("std::terminate called"));
    dumpBacktrace();
    showErrorDialog(APPLICATION_NAME,
                    QStringLiteral("Unexpected termination (std::terminate)."));
    std::abort();
}

#if defined(Q_OS_UNIX)
inline void crashSignalHandler(int sig)
{
    const char *msg = "=== fatal signal, stack trace follows ===\n";
    const ssize_t ignored = write(STDERR_FILENO, msg, std::strlen(msg));
    Q_UNUSED(ignored);
    void *frames[64];
    const int n = backtrace(frames, 64);
    backtrace_symbols_fd(frames, n, STDERR_FILENO);
    _exit(128 + sig);
}
#endif

#if defined(Q_OS_WIN)
inline LONG WINAPI windowsCrashFilter(EXCEPTION_POINTERS *)
{
    std::fprintf(stderr, "=== fatal: unhandled exception ===\n");
    dumpBacktrace();
    std::fflush(stderr);
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif

inline void installCrashHandlers()
{
#if defined(Q_OS_UNIX)
    struct sigaction sa;
    std::memset(&sa, 0, sizeof(sa));
    sa.sa_handler = crashSignalHandler;
    sa.sa_flags = SA_RESTART;
    sigemptyset(&sa.sa_mask);
    const int handled[] = {SIGSEGV, SIGABRT, SIGFPE, SIGILL, SIGBUS, SIGTERM};
    for (int s : handled)
        sigaction(s, &sa, nullptr);
#endif
#if defined(Q_OS_WIN)
    SetUnhandledExceptionFilter(windowsCrashFilter);
#endif
}

inline void init()
{
#if defined(Q_OS_WIN)
    SetConsoleOutputCP(CP_UTF8);
#endif
#if defined(Q_OS_UNIX)
    std::signal(SIGPIPE, SIG_IGN);
#endif
    Logger::instance().init();
    installCrashHandlers();
    std::set_terminate(terminateHandler);
    qInstallMessageHandler(messageHandler);
}

}

#define DIAG_LOG(LEVEL, MSG) \
::diag::logAt(::diag::Level::LEVEL, __FILE__, __LINE__, Q_FUNC_INFO, (MSG))
#define DIAG_INFO(MSG) DIAG_LOG(Info, (MSG))
#define DIAG_WARN(MSG) DIAG_LOG(Warning, (MSG))
#define DIAG_ERROR(MSG) DIAG_LOG(Error, (MSG))
#define DIAG_SCOPED_TIMER(Name, WarnMs) \
    ::diag::ScopedTimer diagScopedTimer(Name, WarnMs)

    inline QString appConfigDir()
{
    const QString custom = qEnvironmentVariable("OCTOPUS_ICE_HOME");
    if (!custom.isEmpty())
        return custom;

    const QString appDir = QCoreApplication::applicationDirPath();
#if defined(Q_OS_WIN)
    if (QFileInfo::exists(appDir + QStringLiteral("/portable")))
        return appDir + QStringLiteral("/portable");
#endif

    QString base = QStandardPaths::writableLocation(
        QStandardPaths::GenericConfigLocation);
    if (base.isEmpty())
        base = QStandardPaths::writableLocation(
            QStandardPaths::AppLocalDataLocation);
    if (base.isEmpty())
        base = appDir;
    return base + QStringLiteral("/Slapland");
}

inline double clampDt(double dt)
{
    if (dt < 0.0)
        return 0.0;
    return dt > 1.0 / 30.0 ? 1.0 / 30.0 : dt;
}

class StepClock
{
public:
    void reset()
    {
        m_prev = 0.0;
        m_accum = 0.0;
        m_clock.start();
    }

    void setStep(double seconds)
    {
        if (seconds > 0.0)
            m_step = seconds;
    }

    void setSpeed(double s)
    {
        m_speed = std::clamp(s, 0.1, 4.0);
    }

    double speed() const { return m_speed; }

    int steps()
    {
        const double now = double(m_clock.nsecsElapsed()) / 1.0e9;
        double dt = now - m_prev;
        m_prev = now;
        dt = clampDt(dt) * m_speed;
        m_accum += dt;
        int n = int(m_accum / m_step);
        m_accum -= double(n) * m_step;
        if (n > 6)
            n = 6;
        return n;
    }

    double alpha() const
    {
        return m_step > 0.0 ? m_accum / m_step : 0.0;
    }

private:
    QElapsedTimer m_clock;
    double m_step = FIXED_STEP_SECONDS;
    double m_speed = 1.0;
    double m_prev = 0.0;
    double m_accum = 0.0;
};

class FrameWatchdog : public QObject
{
public:
    explicit FrameWatchdog(int intervalMs = 1000, int stallMs = 1500)
        : m_stallMs(stallMs)
    {
        m_clock.start();
        m_timer.setInterval(intervalMs);
        QObject::connect(&m_timer, &QTimer::timeout, this, [this]() {
            const qint64 silent = m_clock.elapsed();
            if (silent > qint64(m_stallMs)) {
                diag::warning(QStringLiteral("main loop stalled: %1 ms without kick")
                                  .arg(silent));
            }
            m_clock.restart();
        });
    }

    void start()
    {
        m_clock.restart();
        m_timer.start();
    }

    void stop()
    {
        m_timer.stop();
    }

    void kick()
    {
        m_clock.restart();
    }

private:
    QTimer m_timer;
    QElapsedTimer m_clock;
    int m_stallMs;
};

inline QString findResourcePath(const QString &fileName)
{
    const QString appDir = QCoreApplication::applicationDirPath();
    QStringList candidates;

#ifdef SLAPLAND_INSTALL_RESOURCE_DIR
    candidates << QStringLiteral(SLAPLAND_INSTALL_RESOURCE_DIR) + QStringLiteral("/") + fileName;
#endif
    candidates << appDir + QStringLiteral("/") + fileName
               << appDir + QStringLiteral("/resources/") + fileName
               << appDir + QStringLiteral("/../resources/") + fileName;
#if defined(Q_OS_MAC)
    candidates << appDir + QStringLiteral("/../Resources/") + fileName;
    if (appDir.endsWith(QStringLiteral("/Contents/MacOS"))) {
        const int cut = appDir.lastIndexOf(QStringLiteral("/Contents"));
        candidates << appDir.left(cut) + QStringLiteral("/Resources/") + fileName;
    }
#endif
#if defined(Q_OS_WIN)
    candidates << appDir + QStringLiteral("/data/") + fileName;
#endif
    candidates << QDir::currentPath() + QStringLiteral("/") + fileName
               << QDir::currentPath() + QStringLiteral("/resources/") + fileName;

    for (const QString &p : candidates) {
        if (QFileInfo::exists(p))
            return p;
    }
    return QString();
}

inline QString loadAppFont(const QString &fontName)
{
    QString path = findResourcePath(fontName);

    if (path.isEmpty()) {
        const QString res = QStringLiteral(":/fonts/") + fontName;
        if (QFile::exists(res))
            path = res;
    }
    if (path.isEmpty()) {
        const QString alt = QCoreApplication::applicationDirPath()
                            + QStringLiteral("/fonts/") + fontName;
        if (QFileInfo::exists(alt))
            path = alt;
    }
    if (path.isEmpty())
        return QString();

    const int id = QFontDatabase::addApplicationFont(path);
    if (id < 0) {
        DIAG_WARN(QStringLiteral("font failed to load: %1").arg(path));
        return QString();
    }

    const QStringList families = QFontDatabase::applicationFontFamilies(id);
    if (families.isEmpty()) {
        DIAG_WARN(QStringLiteral("font has no families: %1").arg(path));
        return QString();
    }
    return families.first();
}

inline void applyApplicationStyle(QApplication &app)
{
    QCoreApplication::setOrganizationName(ORGANIZATION_NAME);
    QCoreApplication::setOrganizationDomain(ORGANIZATION_DOMAIN);
    QCoreApplication::setApplicationName(APPLICATION_NAME);
    app.setStyle(QStringLiteral("Fusion"));
#if defined(Q_OS_MAC)
    app.setQuitOnLastWindowClosed(true);
#endif
}

inline QString loadAppFontCached()
{
    static QString cached;
    if (cached.isEmpty()) {
        cached = loadAppFont(QStringLiteral("hi-melody-cyrillic.otf"));

        if (cached.isEmpty()) {
            const QString appDir = QCoreApplication::applicationDirPath();
            const QStringList dirs = {appDir, QDir::currentPath()};
            const QStringList filters = {QStringLiteral("hi-melody-cyrillic*.otf")};

            for (const QString &dir : dirs) {
                const QFileInfoList found =
                    QDir(dir).entryInfoList(filters, QDir::Files);
                if (!found.isEmpty()) {
                    cached = loadAppFont(found.first().fileName());
                    break;
                }
            }
        }

        if (cached.isEmpty())
            DIAG_WARN(QStringLiteral("custom font not found, using system font"));
        else
            DIAG_INFO(QStringLiteral("font loaded: %1").arg(cached));
    }
    return cached;
}

class GameSettings
{
public:
    void load();
    void save();
    static void removeFile();
    static QString dirPath();
    static QString filePath();
    static int defaultResolutionIndex();
    static QString systemLanguage();
    static std::vector<std::pair<int, int>> availableResolutions();

    static constexpr int kFormatVersion = 1;

    int version = kFormatVersion;
    double gameSpeed = 1.0;
    int soundVolume = 50;
    int musicVolume = 50;
    double fontScale = 1.0;
    int resolutionIndex = defaultResolutionIndex();
    QString language = QStringLiteral("en");
    bool fullscreen = false;
    int targetScore = 100;
};

inline QString GameSettings::dirPath()
{
    return appConfigDir();
}

inline QString GameSettings::filePath()
{
    return dirPath() + QStringLiteral("/slapland_settings.json");
}

inline void GameSettings::removeFile()
{
    QFile::remove(filePath());
}

inline std::vector<std::pair<int, int>> GameSettings::availableResolutions()
{
    QScreen *screen = QApplication::primaryScreen();
    QRect geo = screen ? screen->availableGeometry() : QRect(0, 0, DESIGN_W, DESIGN_H);

    static const int all[][2] = {
                                 {640, 360}, {1024, 576}, {1280, 720}, {1366, 768},
                                 {1600, 900}, {1920, 1080}, {2240, 1260}, {2560, 1440}, {3840, 2160},
                                 };
    const int count = int(sizeof(all) / sizeof(all[0]));

    std::vector<std::pair<int, int>> out;
    for (int i = 0; i < count; ++i) {
        if (all[i][0] <= geo.width() && all[i][1] <= geo.height())
            out.emplace_back(all[i][0], all[i][1]);
    }
    if (out.empty())
        out.emplace_back(640, 360);
    return out;
}

inline int GameSettings::defaultResolutionIndex()
{
    const std::vector<std::pair<int, int>> list = availableResolutions();
    for (size_t i = 0; i < list.size(); ++i) {
        if (list[i].first >= DESIGN_W && list[i].second >= DESIGN_H)
            return int(i);
    }
    return int(list.size()) - 1;
}

inline QString GameSettings::systemLanguage()
{
    const QLocale::Language sys = QLocale::system().language();
    return (sys == QLocale::Russian) ? QStringLiteral("ru")
                                     : QStringLiteral("en");
}

inline void GameSettings::load()
{
    QDir().mkpath(dirPath());

    QFile f(filePath());
    if (!f.open(QIODevice::ReadOnly)) {
        language = systemLanguage();
        resolutionIndex = defaultResolutionIndex();
        DIAG_INFO(QStringLiteral("settings: no file, using defaults, resolutionIndex = %1")
                      .arg(resolutionIndex));
        return;
    }

    const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
    version = o.value(QStringLiteral("version")).toInt(0);

    gameSpeed = std::clamp(o.value(QStringLiteral("game_speed")).toDouble(100.0) / 100.0,
                           0.5, 1.5);
    soundVolume = std::clamp(o.value(QStringLiteral("sound_volume")).toInt(50), 0, 100);
    musicVolume = std::clamp(o.value(QStringLiteral("music_volume")).toInt(50), 0, 100);
    fontScale = std::clamp(o.value(QStringLiteral("font_size")).toInt(100) / 100.0,
                           0.5, 1.5);
    resolutionIndex = std::max(0, o.value(QStringLiteral("resolution_index"))
                                      .toInt(defaultResolutionIndex()));
    language = o.value(QStringLiteral("language")).toString(QStringLiteral("en"));
    if (language != QStringLiteral("en") && language != QStringLiteral("ru"))
        language = QStringLiteral("en");
    fullscreen = o.value(QStringLiteral("fullscreen")).toBool(false);
    targetScore = std::clamp(o.value(QStringLiteral("target_score")).toInt(DEFAULT_TARGET_SCORE),
                             1, 9999);

    if (version < kFormatVersion) {
        DIAG_INFO(QStringLiteral("settings: migrated from version %1 to %2")
                      .arg(version).arg(kFormatVersion));
        version = kFormatVersion;
        save();
    }
}

inline void GameSettings::save()
{
    QJsonObject o;
    o[QStringLiteral("version")] = version;
    o[QStringLiteral("game_speed")] = int(gameSpeed * 100.0 + 0.5);
    o[QStringLiteral("sound_volume")] = soundVolume;
    o[QStringLiteral("music_volume")] = musicVolume;
    o[QStringLiteral("font_size")] = int(fontScale * 100.0 + 0.5);
    o[QStringLiteral("resolution_index")] = resolutionIndex;
    o[QStringLiteral("language")] = language;
    o[QStringLiteral("fullscreen")] = fullscreen;
    o[QStringLiteral("target_score")] = targetScore;

    QDir().mkpath(dirPath());
    QSaveFile f(filePath());
    if (!f.open(QIODevice::WriteOnly)) {
        DIAG_ERROR(QStringLiteral("settings: cannot open for write %1").arg(filePath()));
        return;
    }
    f.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
    if (!f.commit())
        DIAG_ERROR(QStringLiteral("settings: cannot commit %1").arg(filePath()));
}

namespace lookquant {

inline constexpr int kSteps = 192;

inline double quantize(double v)
{
    return std::round(std::clamp(v, 0.0, 1.0) * double(kSteps)) / double(kSteps);
}

inline quint64 lookKey(double n, double w, bool d)
{
    const quint64 ni = quint64(std::llround(std::clamp(n, 0.0, 1.0) * double(kSteps)));
    const quint64 wi = quint64(std::llround(std::clamp(w, 0.0, 1.0) * double(kSteps)));
    return (ni << 32) | (wi << 8) | quint64(d ? 1 : 0);
}

}
