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





#include <QtWidgets>
#include <QElapsedTimer>
#include <QLineEdit>
#include <QIntValidator>
#include <QStringList>
#include <QRandomGenerator>
#include <cmath>
#include <algorithm>
#include <set>
#include <tuple>
#include <vector>

#include "game_core.h"
#include "sky.h"
#include "particles.h"
#include "audio.h"

#include "characters.h"
#include "snow.h"
#include "ice_block.h"

#include "ice_widgets.h"

extern "C" {
#include <libavutil/avutil.h>
}

static inline double quantLook(double v)
{
    return lookquant::quantize(v);
}

class GameWidget : public QWidget
{
public:
    GameWidget();
    ~GameWidget() override;

protected:
    void resizeEvent(QResizeEvent *e) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void paintEvent(QPaintEvent *) override;
    void keyPressEvent(QKeyEvent *) override;
    void closeEvent(QCloseEvent *) override;
    bool eventFilter(QObject *obj, QEvent *ev) override;

private:
    enum class UiState { Loading, MainMenu, Pause, Game, GameOver, Win };

    QString tr(const char *key) const { return langText(m_cfg.language, key); }

    void saveSettings();
    void resetSettings();
    void applyDefaultsToUi();
    void applyWindowMode();
    void toggleFullscreen();
    void applyResolution(int index);
    void updateScale();

    void enterGame();
    void restartRun(bool resetSky);
    void captureEndFrame(bool grayscale);
    int registerHit(const IceBlockManager::Hit &h);

    void buildMenuUi();
    void rescaleUi();
    void layoutMenu();
    void applyMenuState();
    void updateUiTexts();
    void applyUiStyle();
    void refreshIceLooks();
    void setGrayUi(bool on);

    void buildLookList();
    void togglePhotoPause();
    void toggleMute();
    void applyAudioVolumes();

    void drawMenuScene(QPainter &p);
    void drawScene(QPainter &p);
    void tick();

    QFont cachedFont(double size, QFont::Weight weight = QFont::Weight::Normal) const;
    QString uiStyleSheet() const;

    GameSettings m_cfg;
    UiState m_uiState = UiState::Loading;
    bool m_settingsOpen = false;

    bool m_monitorIs169 = true;
    int m_curW = DESIGN_W, m_curH = DESIGN_H;
    std::pair<int, int> m_windowedRes = {DESIGN_W, DESIGN_H};
    std::vector<std::pair<int, int>> m_availRes;
    double m_scaleX = 1.0, m_scaleY = 1.0, m_uiScale = 1.0;
    double m_mouseX = DESIGN_W * 0.5;
    double m_mouseY = DESIGN_H * 0.8;

    bool m_photoPause = false;
    bool m_skyFrozen = false;
    bool m_muted = false;
    bool m_showTps = false;
    QElapsedTimer m_tpsClock;
    int m_tpsFrames = 0;
    double m_tpsValue = 0.0;

    struct LookState { double n, w; bool d; };

    std::vector<LookState> m_loadStates;
    size_t m_loadIdx = 0;
    int m_loadPhase = 0;
    int m_warmupFrames = 0;
    QElapsedTimer m_loadDots;

    QString m_fontFamily;
    QFont m_popupBigFont;
    QFont m_popupSmallFont;
    QFont m_tpsFont;
    QColor m_lastTextKey;
    double m_lastStyleScale = -1.0;
    QColor m_lastFieldBorder = QColor(95, 145, 198, 200);

    double m_lastNq = -1.0;
    double m_lastWq = -1.0;
    bool m_lastIceDawn = false;
    double m_lastCharN = -1.0;
    double m_lastCharW = -1.0;

    double m_lastMenuN = -1.0;
    double m_lastMenuW = -1.0;
    bool m_lastMenuD = false;

    double m_lastNight = 0.0;
    double m_lastWarmth = 0.0;
    bool m_lastDawn = false;

    CharacterManager m_chars;

    StarRenderer m_stars{DESIGN_W, DESIGN_H, 25};
    SnowRenderer m_snow{DESIGN_W, DESIGN_H, 170};
    IceBlockManager m_ice{DESIGN_W, DESIGN_H};

    Sky m_sky;
    Particles m_particles;

    GameAudio *m_audio = nullptr;

    int m_score = 0;
    bool m_loseByIce = false;
    int m_comboRecord = 0;

    QPixmap m_endFrame;
    QElapsedTimer m_endClock;
    bool m_endClockValid = false;

    QTimer *m_timer = nullptr;
    QElapsedTimer m_elapsed;

    IcePanel *m_menuPanel = nullptr;
    QLabel *m_menuTitle = nullptr;
    QLabel *m_resultLabel = nullptr;
    IceButton *m_startButton = nullptr;
    IceButton *m_resumeButton = nullptr;
    IceButton *m_settingsButton = nullptr;
    IceButton *m_quitButton = nullptr;

    IcePanel *m_infoPanel = nullptr;
    QLabel *m_infoSpacer = nullptr;
    QLabel *m_infoTitle = nullptr;
    QLabel *m_infoScore = nullptr;
    QLabel *m_infoCombo = nullptr;
    QLabel *m_infoTech = nullptr;
    QLabel *m_infoHowto = nullptr;
    QLabel *m_winMsg = nullptr;

    IcePanel *m_settingsPanel = nullptr;
    QLabel *m_settingsTitle = nullptr;
    QLabel *m_soundLabel = nullptr;
    QSlider *m_soundSlider = nullptr;
    QLabel *m_musicLabel = nullptr;
    QSlider *m_musicSlider = nullptr;
    QLabel *m_speedLabel = nullptr;
    QSlider *m_speedSlider = nullptr;
    QLabel *m_resolutionLabel = nullptr;
    IceComboBox *m_resolutionCombo = nullptr;
    QWidget *m_comboPopup = nullptr;
    QCheckBox *m_fullscreenCheckbox = nullptr;
    QLabel *m_targetLabel = nullptr;
    QLineEdit *m_targetEdit = nullptr;
    IceButton *m_resetButton = nullptr;
    IceButton *m_langToggle = nullptr;
    IceButton *m_backButton = nullptr;

    std::vector<IceBlockManager::Hit> m_hits;
    std::vector<IceFieldBody> m_iceField;
};

GameWidget::GameWidget()
{
    setMouseTracking(true);

    m_fontFamily = loadAppFontCached();
    m_cfg.load();

    m_audio = new GameAudio(this);
    applyAudioVolumes();
    m_audio->warmUpFx({QStringLiteral("slap1.wav"),
                       QStringLiteral("slap2.wav"),
                       QStringLiteral("slap3.wav"),
                       QStringLiteral("combo1.wav"),
                       QStringLiteral("creaky-snow1.wav")});

    m_availRes = GameSettings::availableResolutions();

    QScreen *screen = QApplication::primaryScreen();
    QRect geo = screen ? screen->availableGeometry() : QRect(0, 0, DESIGN_W, DESIGN_H);
    m_monitorIs169 = geo.height() > 0 &&
                     std::abs(double(geo.width()) / geo.height() - 16.0 / 9.0) < 0.01;
    if (!m_monitorIs169)
        m_cfg.fullscreen = false;

    m_cfg.resolutionIndex = std::clamp(m_cfg.resolutionIndex, 0, int(m_availRes.size()) - 1);
    m_windowedRes = m_availRes[size_t(m_cfg.resolutionIndex)];

    connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this, [this](QScreen *) {
        if (m_cfg.fullscreen)
            showFullScreen();
    });

    m_stars.configure(DESIGN_W, DESIGN_H, 40, 0.008, 0.025, 26.0);
    m_snow.hideAll();

    applyWindowMode();
    buildMenuUi();
    rescaleUi();
    layoutMenu();
    updateUiTexts();
    applyMenuState();
    buildLookList();
    m_loadDots.start();

    m_hits.reserve(64);

    m_timer = new QTimer(this);
    m_timer->setTimerType(Qt::PreciseTimer);
    connect(m_timer, &QTimer::timeout, this, &GameWidget::tick);
    m_elapsed.start();
    m_tpsClock.start();
    m_timer->start(1000 / FPS);
}

GameWidget::~GameWidget()
{
    if (m_timer) {
        m_timer->stop();
        m_timer->disconnect();
    }
    if (m_audio) {
        m_audio->stopMusic();
        delete m_audio;
        m_audio = nullptr;
    }
}

void GameWidget::buildLookList()
{
    m_loadStates.clear();
    m_loadStates.reserve(256);
    Sky tmp;
    tmp.restart();

    const int steps = 2400;
    const double dt = 0.001;
    const double cycleSeconds = 120.0;
    const double speed = (cycleSeconds / steps) / dt;

    std::set<std::tuple<double, double, bool>> seen;

    for (int i = 0; i < steps; ++i) {
        tmp.advance(dt, speed);
        LookState s{quantLook(tmp.darkness()),
                    quantLook(tmp.warmth()),
                    tmp.dawn()};
        if (seen.insert({s.n, s.w, s.d}).second)
            m_loadStates.push_back(s);
    }
    m_loadIdx = 0;
}

void GameWidget::setGrayUi(bool on)
{
    auto apply = [on](QWidget *w) {
        if (!w)
            return;
        if (!w->graphicsEffect())
            w->setGraphicsEffect(new GrayscaleEffect(w));
        if (auto *fx = static_cast<GrayscaleEffect *>(w->graphicsEffect())) {
            fx->setEnabled(on);
            fx->invalidate();
        }
    };
    apply(m_menuPanel);
    apply(m_infoPanel);
    apply(m_settingsPanel);
}

void GameWidget::saveSettings()
{
    for (size_t i = 0; i < m_availRes.size(); ++i) {
        if (m_availRes[i] == m_windowedRes) {
            m_cfg.resolutionIndex = int(i);
            break;
        }
    }
    m_cfg.save();
}

void GameWidget::resetSettings()
{
    GameSettings::removeFile();

    m_cfg = GameSettings();
    m_cfg.language = GameSettings::systemLanguage();

    m_windowedRes = m_availRes[size_t(m_cfg.resolutionIndex)];

    applyDefaultsToUi();
    applyWindowMode();
    m_resolutionCombo->setEnabled(!m_cfg.fullscreen);
    rescaleUi();
    layoutMenu();
    updateUiTexts();
    applyAudioVolumes();
    saveSettings();
    update();
}

void GameWidget::applyDefaultsToUi()
{
    auto setSlider = [](QSlider *s, int v) {
        s->blockSignals(true);
        s->setValue(v);
        s->blockSignals(false);
    };

    setSlider(m_soundSlider, m_cfg.soundVolume);
    setSlider(m_musicSlider, m_cfg.musicVolume);

    setSlider(m_speedSlider, int(m_cfg.gameSpeed * 100.0 + 0.5));

    m_resolutionCombo->blockSignals(true);
    m_resolutionCombo->setCurrentIndex(m_cfg.resolutionIndex);
    m_resolutionCombo->blockSignals(false);

    m_fullscreenCheckbox->blockSignals(true);
    m_fullscreenCheckbox->setChecked(m_cfg.fullscreen);
    m_fullscreenCheckbox->blockSignals(false);

    m_targetEdit->blockSignals(true);
    m_targetEdit->setText(QString::number(m_cfg.targetScore));
    m_targetEdit->blockSignals(false);

    m_langToggle->setText(m_cfg.language == "en" ? QStringLiteral("EN") : QStringLiteral("RU"));

    if (m_uiState != UiState::MainMenu) {
        m_infoScore->setText(tr("score") + QStringLiteral(": %1 / %2")
                                               .arg(m_score).arg(m_cfg.targetScore));
    } else {
        m_infoScore->clear();
    }
}

void GameWidget::updateScale()
{
    m_scaleX = double(m_curW) / DESIGN_W;
    m_scaleY = double(m_curH) / DESIGN_H;
    m_uiScale = m_scaleX;
}

void GameWidget::applyWindowMode()
{
    if (m_cfg.fullscreen) {
        setFixedSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
        QScreen *screen = windowHandle() ? windowHandle()->screen()
                                         : QApplication::primaryScreen();
        QRect geo = screen ? screen->geometry() : QRect(0, 0, DESIGN_W, DESIGN_H);
        m_curW = geo.width();
        m_curH = geo.height();
        updateScale();
        showFullScreen();
    } else {
        showNormal();
        setFixedSize(m_windowedRes.first, m_windowedRes.second);
        resize(m_windowedRes.first, m_windowedRes.second);
        m_curW = m_windowedRes.first;
        m_curH = m_windowedRes.second;
        updateScale();
    }
    m_elapsed.restart();
    if (m_uiState == UiState::GameOver || m_uiState == UiState::Win ||
        m_uiState == UiState::Pause)
        captureEndFrame(m_uiState == UiState::GameOver);
}

void GameWidget::resizeEvent(QResizeEvent *e)
{
    if (m_curW == width() && m_curH == height()) {
        QWidget::resizeEvent(e);
        return;
    }
    m_curW = width();
    m_curH = height();
    updateScale();
    if (m_menuPanel) {
        rescaleUi();
        layoutMenu();
    }
    QWidget::resizeEvent(e);
}

void GameWidget::toggleFullscreen()
{
    if (!m_monitorIs169)
        return;
    m_cfg.fullscreen = !m_cfg.fullscreen;
    applyWindowMode();
    if (m_resolutionCombo) {
        m_resolutionCombo->setEnabled(!m_cfg.fullscreen);
        if (!m_cfg.fullscreen) {
            int idx = -1;
            for (size_t i = 0; i < m_availRes.size(); ++i) {
                if (m_availRes[i] == m_windowedRes) {
                    idx = int(i);
                    break;
                }
            }
            if (idx >= 0) {
                m_resolutionCombo->blockSignals(true);
                m_resolutionCombo->setCurrentIndex(idx);
                m_resolutionCombo->blockSignals(false);
            }
        }
    }
    if (m_fullscreenCheckbox) {
        m_fullscreenCheckbox->blockSignals(true);
        m_fullscreenCheckbox->setChecked(m_cfg.fullscreen);
        m_fullscreenCheckbox->blockSignals(false);
    }
    rescaleUi();
    layoutMenu();
    saveSettings();
    update();
}

void GameWidget::applyResolution(int index)
{
    if (index < 0 || index >= int(m_availRes.size()) || m_cfg.fullscreen)
        return;
    m_windowedRes = m_availRes[size_t(index)];
    m_cfg.resolutionIndex = index;
    applyWindowMode();
    rescaleUi();
    layoutMenu();
    saveSettings();
    update();
}

void GameWidget::enterGame()
{
    m_photoPause = false;
    m_tpsFrames = 0;
    m_tpsClock.restart();
    m_settingsOpen = false;
    m_uiState = UiState::Game;
    applyMenuState();
    m_elapsed.restart();
    m_audio->startOrResumeMusic();
    update();
}

void GameWidget::restartRun(bool resetSky)
{
    m_chars.init();
    m_ice.init();
    m_score = 0;
    m_loseByIce = false;
    m_comboRecord = 0;
    m_particles.clearAll();
    m_endFrame = QPixmap();
    m_endClockValid = false;
    m_lastNq = -1.0;
    m_lastWq = -1.0;
    m_lastIceDawn = false;
    m_lastCharN = -1.0;
    m_lastCharW = -1.0;

    if (resetSky && !m_skyFrozen)
        m_sky.restart();

    m_audio->restartRunMusic();
    enterGame();
}

static QImage boxBlurOnce(const QImage &src, int r, bool horizontal)
{
    QImage dst(src.size(), QImage::Format_ARGB32_Premultiplied);
    const int w = src.width(), h = src.height();
    if (r < 1 || w < 2 || h < 2)
        return src;
    const int win = 2 * r + 1;

    if (horizontal) {
        for (int y = 0; y < h; ++y) {
            const QRgb *s = reinterpret_cast<const QRgb *>(src.constScanLine(y));
            QRgb *d = reinterpret_cast<QRgb *>(dst.scanLine(y));
            int rs = 0, gs = 0, bs = 0;
            for (int i = -r; i <= r; ++i) {
                const QRgb c = s[qBound(0, i, w - 1)];
                rs += qRed(c); gs += qGreen(c); bs += qBlue(c);
            }
            for (int x = 0; x < w; ++x) {
                d[x] = qRgb(rs / win, gs / win, bs / win);
                const int add = qBound(0, x + r + 1, w - 1);
                const int sub = qBound(0, x - r, w - 1);
                const QRgb ca = s[add], cs = s[sub];
                rs += qRed(ca) - qRed(cs);
                gs += qGreen(ca) - qGreen(cs);
                bs += qBlue(ca) - qBlue(cs);
            }
        }
    } else {
        const size_t rowCount = size_t(h);
        std::vector<const QRgb *> rows(rowCount);
        for (int y = 0; y < h; ++y)
            rows[size_t(y)] = reinterpret_cast<const QRgb *>(src.constScanLine(y));

        std::vector<int> rs(w), gs(w), bs(w);
        for (int x = 0; x < w; ++x) {
            int sr = 0, sg = 0, sb = 0;
            for (int i = -r; i <= r; ++i) {
                const QRgb c = rows[size_t(qBound(0, i, h - 1))][x];
                sr += qRed(c); sg += qGreen(c); sb += qBlue(c);
            }
            rs[x] = sr; gs[x] = sg; bs[x] = sb;
        }
        for (int y = 0; y < h; ++y) {
            QRgb *d = reinterpret_cast<QRgb *>(dst.scanLine(y));
            const QRgb *rowA = rows[size_t(qBound(0, y + r + 1, h - 1))];
            const QRgb *rowS = rows[size_t(qBound(0, y - r, h - 1))];
            for (int x = 0; x < w; ++x) {
                rs[x] += qRed(rowA[x]) - qRed(rowS[x]);
                gs[x] += qGreen(rowA[x]) - qGreen(rowS[x]);
                bs[x] += qBlue(rowA[x]) - qBlue(rowS[x]);
                d[x] = qRgb(rs[x] / win, gs[x] / win, bs[x] / win);
            }
        }
    }
    return dst;
}

static QImage gaussianBlurEndFrame(QImage src, double radius)
{
    if (src.isNull() || radius <= 0.0)
        return src;

    const int sw = std::max(1, src.width() / 4);
    const int sh = std::max(1, src.height() / 4);
    QImage small = src.scaled(sw, sh, Qt::IgnoreAspectRatio,
                              Qt::SmoothTransformation);

    const int r = std::max(1, int(radius / 4.0 + 0.5));
    for (int pass = 0; pass < 3; ++pass) {
        small = boxBlurOnce(small, r, true);
        small = boxBlurOnce(small, r, false);
    }
    return small.scaled(src.size(), Qt::IgnoreAspectRatio,
                        Qt::SmoothTransformation);
}

void GameWidget::captureEndFrame(bool grayscale)
{
    QImage img(m_curW, m_curH, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::black);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);
    m_sky.drawSky(p, m_curW, m_curH);
    drawScene(p);
    p.end();

    if (grayscale)
        img = img.convertToFormat(QImage::Format_Grayscale8)
                  .convertToFormat(QImage::Format_ARGB32_Premultiplied);
    else
        img = gaussianBlurEndFrame(img, 8.0);

    m_endFrame = QPixmap::fromImage(img);
}

void GameWidget::buildMenuUi()
{
    m_menuPanel = new IcePanel(this);
    m_menuPanel->setSeed(1001);
    m_menuPanel->setObjectName("menuPanel");

    m_menuTitle = new QLabel(m_menuPanel);
    m_menuTitle->setObjectName("menuTitle");
    m_menuTitle->setAlignment(Qt::AlignCenter);

    m_resultLabel = new QLabel(m_menuPanel);
    m_resultLabel->setObjectName("resultLabel");
    m_resultLabel->setAlignment(Qt::AlignCenter);

    m_startButton = new IceButton(m_menuPanel);
    m_startButton->setSeed(2001);
    m_startButton->setObjectName("menuButton");
    connect(m_startButton, &QPushButton::clicked, this, [this]() {
        restartRun(m_uiState != UiState::MainMenu);
    });

    m_resumeButton = new IceButton(m_menuPanel);
    m_resumeButton->setSeed(2002);
    m_resumeButton->setObjectName("menuButton");
    connect(m_resumeButton, &QPushButton::clicked, this, &GameWidget::enterGame);

    m_settingsButton = new IceButton(m_menuPanel);
    m_settingsButton->setSeed(2003);
    m_settingsButton->setObjectName("menuButton");
    connect(m_settingsButton, &QPushButton::clicked, this, [this]() {
        m_settingsOpen = true;
        applyMenuState();
    });

    m_quitButton = new IceButton(m_menuPanel);
    m_quitButton->setSeed(2004);
    m_quitButton->setObjectName("menuButton");
    connect(m_quitButton, &QPushButton::clicked, this, [this]() {
        saveSettings();
        close();
    });

    m_infoPanel = new IcePanel(this);
    m_infoPanel->setSeed(1002);
    m_infoPanel->setObjectName("infoPanel");

    m_infoSpacer = new QLabel(m_infoPanel);
    m_infoSpacer->setObjectName("infoSpacer");

    m_infoTitle = new QLabel(m_infoPanel);
    m_infoTitle->setObjectName("infoTitle");
    m_infoTitle->setAlignment(Qt::AlignCenter);

    m_infoScore = new QLabel(m_infoPanel);
    m_infoScore->setObjectName("infoScore");
    m_infoScore->setAlignment(Qt::AlignCenter);

    m_infoCombo = new QLabel(m_infoPanel);
    m_infoCombo->setObjectName("infoCombo");
    m_infoCombo->setAlignment(Qt::AlignCenter);

    m_infoTech = new QLabel(m_infoPanel);
    m_infoTech->setObjectName("infoTech");
    m_infoTech->setAlignment(Qt::AlignHCenter | Qt::AlignVCenter);

    m_infoTech->setTextFormat(Qt::RichText);
    m_infoTech->setTextInteractionFlags(Qt::TextBrowserInteraction);
    m_infoTech->setOpenExternalLinks(true);

    m_infoHowto = new QLabel(m_infoPanel);
    m_infoHowto->setObjectName("infoHowto");
    m_infoHowto->setAlignment(Qt::AlignHCenter | Qt::AlignTop);

    m_winMsg = new QLabel(m_infoPanel);
    m_winMsg->setObjectName("winMsg");
    m_winMsg->setAlignment(Qt::AlignHCenter | Qt::AlignTop);

    m_settingsPanel = new IcePanel(this);
    m_settingsPanel->setSeed(1003);
    m_settingsPanel->setObjectName("settingsPanel");

    m_settingsTitle = new QLabel(m_settingsPanel);
    m_settingsTitle->setObjectName("menuTitle");
    m_settingsTitle->setAlignment(Qt::AlignCenter);

    m_soundLabel = new QLabel(m_settingsPanel);
    m_soundSlider = new QSlider(Qt::Horizontal, m_settingsPanel);
    m_soundSlider->setRange(0, 100);
    m_soundSlider->setValue(m_cfg.soundVolume);
    connect(m_soundSlider, &QSlider::valueChanged, this, [this](int v) {
        m_cfg.soundVolume = v;
        applyAudioVolumes();
        saveSettings();
    });

    m_musicLabel = new QLabel(m_settingsPanel);
    m_musicSlider = new QSlider(Qt::Horizontal, m_settingsPanel);
    m_musicSlider->setRange(0, 100);
    m_musicSlider->setValue(m_cfg.musicVolume);
    connect(m_musicSlider, &QSlider::valueChanged, this, [this](int v) {
        m_cfg.musicVolume = v;
        m_audio->setMusicVolume(v / 100.0);
        saveSettings();
    });

    m_speedLabel = new QLabel(m_settingsPanel);
    m_speedSlider = new QSlider(Qt::Horizontal, m_settingsPanel);
    m_speedSlider->setRange(50, 150);
    m_speedSlider->setValue(int(m_cfg.gameSpeed * 100.0 + 0.5));
    connect(m_speedSlider, &QSlider::valueChanged, this, [this](int v) {
        m_cfg.gameSpeed = v / 100.0;
        saveSettings();
    });

    m_resolutionLabel = new QLabel(m_settingsPanel);
    m_resolutionCombo = new IceComboBox(m_settingsPanel);
    m_resolutionCombo->setSeed(3001);
    for (const auto &r : m_availRes)
        m_resolutionCombo->addItem(QString("%1x%2").arg(r.first).arg(r.second));
    m_resolutionCombo->setCurrentIndex(m_cfg.resolutionIndex);
    m_resolutionCombo->setEnabled(!m_cfg.fullscreen);
    connect(m_resolutionCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &GameWidget::applyResolution);

    QListView *listView = new QListView(m_resolutionCombo);
    listView->setFrameShape(QFrame::NoFrame);
    listView->viewport()->setAutoFillBackground(false);
    m_resolutionCombo->setView(listView);

    m_comboPopup = m_resolutionCombo->view()->window();
    if (m_comboPopup) {
        m_comboPopup->setAttribute(Qt::WA_TranslucentBackground);
        m_comboPopup->setWindowFlag(Qt::FramelessWindowHint);
        if (QLayout *lay = m_comboPopup->layout())
            lay->setContentsMargins(4, 4, 4, 4);
        m_comboPopup->installEventFilter(this);
    }
    m_resolutionCombo->primePopup();

    m_fullscreenCheckbox = new QCheckBox(m_settingsPanel);
    m_fullscreenCheckbox->setChecked(m_cfg.fullscreen);
    m_fullscreenCheckbox->setEnabled(m_monitorIs169);
    connect(m_fullscreenCheckbox, &QCheckBox::toggled, this, [this](bool checked) {
        if (checked == m_cfg.fullscreen)
            return;
        if (checked && !m_monitorIs169) {
            m_fullscreenCheckbox->blockSignals(true);
            m_fullscreenCheckbox->setChecked(false);
            m_fullscreenCheckbox->blockSignals(false);
            return;
        }
        toggleFullscreen();
    });

    m_targetLabel = new QLabel(m_settingsPanel);

    m_targetEdit = new QLineEdit(m_settingsPanel);
    m_targetEdit->setValidator(new QIntValidator(1, 9999, m_targetEdit));
    m_targetEdit->setMaxLength(4);
    m_targetEdit->setAlignment(Qt::AlignCenter);
    m_targetEdit->setText(QString::number(m_cfg.targetScore));
    connect(m_targetEdit, &QLineEdit::editingFinished, this, [this]() {
        bool ok = false;
        int v = m_targetEdit->text().toInt(&ok);
        if (!ok || v < 1)
            v = 1;
        if (v > 9999)
            v = 9999;
        m_cfg.targetScore = v;
        m_targetEdit->setText(QString::number(v));
        m_infoHowto->setText(tr("howto").arg(m_cfg.targetScore));
        saveSettings();
    });

    m_resetButton = new IceButton(m_settingsPanel);
    m_resetButton->setSeed(2005);
    m_resetButton->setObjectName("menuButton");
    connect(m_resetButton, &QPushButton::clicked, this, &GameWidget::resetSettings);

    m_langToggle = new IceButton(m_settingsPanel);
    m_langToggle->setSeed(2006);
    m_langToggle->setObjectName("menuButton");
    connect(m_langToggle, &QPushButton::clicked, this, [this]() {
        m_cfg.language = (m_cfg.language == "en") ? "ru" : "en";
        updateUiTexts();
        applyMenuState();
        saveSettings();
        update();
    });

    m_backButton = new IceButton(m_settingsPanel);
    m_backButton->setSeed(2007);
    m_backButton->setObjectName("menuButton");
    connect(m_backButton, &QPushButton::clicked, this, [this]() {
        m_settingsOpen = false;
        applyMenuState();
    });
}

bool GameWidget::eventFilter(QObject *obj, QEvent *ev)
{
    if (obj == m_comboPopup && ev->type() == QEvent::Paint) {
        QWidget *w = static_cast<QWidget *>(obj);
        if (w->width() <= 0 || w->height() <= 0)
            return true;

        const iceui::UiLook look = iceui::uiLook(m_lastNight, m_lastWarmth, m_lastDawn);
        const QColor border(look.layers[0].r, look.layers[0].g,
                            look.layers[0].b, look.layers[0].a);
        const QColor core(look.layers[2].r, look.layers[2].g,
                          look.layers[2].b, look.layers[2].a);

        QPainter p(w);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(border);
        const QRectF outer = QRectF(w->rect()).adjusted(1.0, 1.0, -1.0, -1.0);
        p.drawRoundedRect(outer, 6.0, 6.0);
        p.setBrush(core);
        p.drawRoundedRect(outer.adjusted(3.0, 3.0, -3.0, -3.0), 4.2, 4.2);
        return true;
    }
    return QWidget::eventFilter(obj, ev);
}

void GameWidget::refreshIceLooks()
{
    if (!m_menuPanel)
        return;

    const double n = quantLook(std::clamp(m_sky.darkness(), 0.0, 1.0));
    const double w = quantLook(std::clamp(m_sky.warmth(), 0.0, 1.0));
    const bool d = m_sky.dawn();

    m_lastNight = n;
    m_lastWarmth = w;
    m_lastDawn = d;

    m_menuPanel->setIceLook(n, w, d);
    m_infoPanel->setIceLook(n, w, d);
    m_settingsPanel->setIceLook(n, w, d);

    const QColor tc = iceui::uiTextColor(n, w, d);
    const iceui::UiLook look = iceui::uiLook(n, w, d);
    const QColor fieldBorder(look.layers[0].r, look.layers[0].g,
                             look.layers[0].b, look.layers[0].a);

    for (IceButton *b : {m_startButton, m_resumeButton, m_settingsButton,
                         m_quitButton, m_resetButton, m_langToggle, m_backButton}) {
        b->setIceLook(n, w, d);
        b->setTextColor(tc);
    }
    m_resolutionCombo->setIceLook(n, w, d);
    m_resolutionCombo->setTextColor(tc);

    const int delta = std::abs(tc.red() - m_lastTextKey.red())
                      + std::abs(tc.green() - m_lastTextKey.green())
                      + std::abs(tc.blue() - m_lastTextKey.blue())
                      + std::abs(fieldBorder.red() - m_lastFieldBorder.red())
                      + std::abs(fieldBorder.green() - m_lastFieldBorder.green())
                      + std::abs(fieldBorder.blue() - m_lastFieldBorder.blue());
    if (delta > 8 || !qFuzzyCompare(m_lastStyleScale, m_uiScale)) {
        m_lastTextKey = tc;
        m_lastFieldBorder = fieldBorder;
        m_lastStyleScale = m_uiScale;
        setStyleSheet(uiStyleSheet());
    }
}

void GameWidget::rescaleUi()
{
    applyUiStyle();

    double s = m_uiScale;

    m_menuTitle->setFont(cachedFont(std::max(10, int(26 * s)), QFont::Weight::Bold));
    m_resultLabel->setFont(cachedFont(std::max(10, int(17 * s)), QFont::Weight::Bold));
    for (IceButton *b : {m_startButton, m_resumeButton, m_settingsButton, m_quitButton})
        b->setFont(cachedFont(std::max(10, int(18 * s)), QFont::Weight::Bold));

    m_infoSpacer->setFont(cachedFont(std::max(8, int(16 * s))));
    m_infoTitle->setFont(cachedFont(std::max(10, int(22 * s)), QFont::Weight::Bold));
    m_infoScore->setFont(cachedFont(std::max(10, int(18 * s)), QFont::Weight::Bold));
    m_infoCombo->setFont(cachedFont(std::max(10, int(18 * s)), QFont::Weight::Bold));

    m_infoTech->setFont(cachedFont(std::max(9, int(13 * s))));
    m_infoHowto->setFont(cachedFont(std::max(8, int(14 * s))));
    m_winMsg->setFont(cachedFont(std::max(9, int(15 * s))));

    m_settingsTitle->setFont(cachedFont(std::max(10, int(26 * s)), QFont::Weight::Bold));
    for (QLabel *lbl : {m_soundLabel, m_musicLabel, m_speedLabel, m_resolutionLabel, m_targetLabel})
        lbl->setFont(cachedFont(std::max(8, int(18 * s)), QFont::Weight::Bold));
    for (QSlider *sl : {m_soundSlider, m_musicSlider, m_speedSlider})
        sl->setFont(cachedFont(std::max(8, int(18 * s))));
    m_resolutionCombo->setFont(cachedFont(std::max(8, int(18 * s))));
    m_resolutionCombo->view()->setFont(cachedFont(std::max(8, int(18 * s))));
    m_fullscreenCheckbox->setFont(cachedFont(std::max(8, int(18 * s)), QFont::Weight::Bold));
    m_targetEdit->setFont(cachedFont(std::max(8, int(18 * s))));
    m_resetButton->setFont(cachedFont(std::max(8, int(18 * s)), QFont::Weight::Bold));
    m_langToggle->setFont(cachedFont(std::max(8, int(18 * s)), QFont::Weight::Bold));
    m_backButton->setFont(cachedFont(std::max(10, int(20 * s)), QFont::Weight::Bold));

    m_popupBigFont = cachedFont(28, QFont::Weight::Bold);
    m_popupSmallFont = cachedFont(20, QFont::Weight::Bold);
    m_tpsFont = cachedFont(std::max(12, int(20 * m_uiScale)));
}

void GameWidget::layoutMenu()
{
    double s = m_uiScale;

    auto fitH = [this, s](QWidget *w, int baseH) {
        QFontMetrics fm(w->font());
        return std::max(baseH, fm.height() + int(8 * s));
    };

    auto insOf = [](int size) { return int(size * 0.155); };

    int panelW = int(430 * s), panelH = int(430 * s);
    int infoW = int(430 * s), infoH = int(430 * s);
    int pairGap = int(24 * s);
    int totalW = infoW + pairGap + panelW;
    int startX = (m_curW - totalW) / 2;
    int panelX = startX + infoW + pairGap;
    int panelY = (m_curH - panelH) / 2;
    int infoY = panelY + int(40 * s);

    const int mIns = insOf(panelW);
    const int iIns = insOf(infoW);

    m_menuPanel->setGeometry(panelX, panelY, panelW, panelH);
    m_menuTitle->setGeometry(mIns, mIns + int(2 * s), panelW - 2 * mIns,
                             fitH(m_menuTitle, int(44 * s)));
    m_resultLabel->setGeometry(mIns, mIns + int(52 * s), panelW - 2 * mIns,
                               fitH(m_resultLabel, int(26 * s)));

    int btnW = panelW - 2 * mIns;
    int btnH = std::max(int(30 * s), fitH(m_startButton, int(66 * s)));
    int gap = int(8 * s);
    int bx = mIns;
    int by = int(148 * s);
    m_startButton->setGeometry(bx, by, btnW, btnH);
    m_resumeButton->setGeometry(bx, by, btnW, btnH);
    m_settingsButton->setGeometry(bx, by + (btnH + gap), btnW, btnH);
    m_quitButton->setGeometry(bx, by + 2 * (btnH + gap), btnW, btnH);

    m_infoPanel->setGeometry(startX, infoY, infoW, infoH);
    m_infoSpacer->setGeometry(0, int(12 * s), infoW, int(16 * s));
    m_infoTitle->setGeometry(iIns, iIns + int(2 * s), infoW - 2 * iIns,
                             fitH(m_infoTitle, int(32 * s)));
    m_infoScore->setGeometry(iIns, iIns + int(40 * s), infoW - 2 * iIns,
                             fitH(m_infoScore, int(26 * s)));
    m_infoCombo->setGeometry(iIns, iIns + int(68 * s), infoW - 2 * iIns,
                             fitH(m_infoCombo, int(26 * s)));

    const int innerBottom = infoH - iIns;

    const QFontMetrics tfm(m_infoTech->font());
    const int techH = 2 * tfm.lineSpacing() + int(8 * s);
    const int techTop = innerBottom - techH - int(6 * s);
    m_infoTech->setGeometry(iIns, techTop, infoW - 2 * iIns, techH);
    m_infoTech->raise();

    const QFontMetrics hfm(m_infoHowto->font());
    const int howtoTop = iIns + int(80 * s);
    const int howtoH = 8 * hfm.lineSpacing() + int(6 * s);
    m_infoHowto->setGeometry(iIns, howtoTop, infoW - 2 * iIns, howtoH);

    int spW = int(560 * s), spH = int(620 * s);
    m_settingsPanel->setGeometry((m_curW - spW) / 2, (m_curH - spH) / 2, spW, spH);
    const int sInsX = insOf(spW);
    const int sInsY = insOf(spH);

    const QFontMetrics wfm(m_winMsg->font());
    const int winTop = iIns + int(120 * s);
    const int winH = 3 * wfm.lineSpacing() + int(6 * s);
    m_winMsg->setGeometry(iIns, winTop, infoW - 2 * iIns, winH);

    m_settingsTitle->setGeometry(sInsX, sInsY + int(2 * s), spW - 2 * sInsX,
                                 fitH(m_settingsTitle, int(36 * s)));

    int left = sInsX;
    int colW = int(160 * s);
    int ctlW = spW - 2 * sInsX - colW - int(6 * s);
    int rowH = int(58 * s);
    int y0 = sInsY + int(70 * s);
    int ctlH = fitH(m_resolutionCombo, std::max(int(18 * s), int(32 * s)));

    auto placeRow = [&](int row, QLabel *lbl, QWidget *ctl) {
        int y = y0 + row * rowH;
        lbl->setGeometry(left, y + int(5 * s), colW, fitH(lbl, int(26 * s)));
        ctl->setGeometry(left + colW, y, ctlW, ctlH);
    };
    placeRow(0, m_soundLabel, m_soundSlider);
    placeRow(1, m_musicLabel, m_musicSlider);
    placeRow(2, m_speedLabel, m_speedSlider);
    placeRow(3, m_resolutionLabel, m_resolutionCombo);

    const QFontMetrics cfm(m_fullscreenCheckbox->font());
    const double ss = std::clamp(s, 0.4, 1.5);
    const int cbSize = std::max(10, int(20 * ss + 0.5));
    const int cbGap = std::max(4, int(8 * ss + 0.5));
    int cbW = cbSize + cbGap + cfm.horizontalAdvance(m_fullscreenCheckbox->text()) + int(12 * ss);
    int cbH = std::max(int(20 * s), int(28 * s));
    int cbY = y0 + 4 * rowH;
    int cbX = left + int(24 * s);
    m_fullscreenCheckbox->setGeometry(cbX, cbY, cbW, cbH);

    int tLabelW = std::max(int(50 * s),
                           QFontMetrics(m_targetLabel->font()).horizontalAdvance(m_targetLabel->text()) + int(6 * s));
    int editW = std::max(int(64 * s),
                         QFontMetrics(m_targetEdit->font()).horizontalAdvance(QStringLiteral("8888")) + int(44 * s));
    int editX = spW - left - editW - int(24 * s);
    int tGap = int(8 * s);
    m_targetLabel->setGeometry(editX - tGap - tLabelW, cbY + int(5 * s), tLabelW,
                               fitH(m_targetLabel, int(26 * s)));
    m_targetEdit->setGeometry(editX, cbY, editW, cbH);

    int sideBtnW = int(80 * s), sideBtnH = std::max(int(24 * s), int(48 * s));
    int bottomY = spH - sInsY - sideBtnH - int(8 * s);
    m_resetButton->setGeometry(left, bottomY, sideBtnW, sideBtnH);
    m_langToggle->setGeometry(spW - left - sideBtnW, bottomY, sideBtnW, sideBtnH);

    int backW = int(200 * s), backH = std::max(int(26 * s), int(52 * s));
    m_backButton->setGeometry((spW - backW) / 2, bottomY, backW, backH);
}

void GameWidget::applyMenuState()
{
    const bool inMenu = (m_uiState != UiState::Game) && (m_uiState != UiState::Loading);

    setGrayUi(m_uiState == UiState::GameOver);
    refreshIceLooks();

    const bool mainMenu = (m_uiState == UiState::MainMenu);
    m_infoTech->setVisible(mainMenu || m_uiState == UiState::Pause ||
                           m_uiState == UiState::Win);

    m_infoHowto->setVisible(mainMenu || m_uiState == UiState::Pause);
    m_winMsg->setVisible(m_uiState == UiState::Win);

    m_menuPanel->setVisible(inMenu && !m_settingsOpen);
    m_infoPanel->setVisible(inMenu && !m_settingsOpen);
    m_settingsPanel->setVisible(inMenu && m_settingsOpen);

    const bool targetVisible = (m_uiState == UiState::MainMenu ||
                                m_uiState == UiState::Win);
    m_targetLabel->setVisible(targetVisible);
    m_targetEdit->setVisible(targetVisible);

    if (inMenu && !m_settingsOpen) {
        const bool showStart = (m_uiState == UiState::MainMenu ||
                                m_uiState == UiState::GameOver ||
                                m_uiState == UiState::Win);
        m_startButton->setVisible(showStart);
        m_resumeButton->setVisible(!showStart);
        m_startButton->setText((m_uiState == UiState::MainMenu)
                                   ? tr("start") : tr("restart"));
        m_resumeButton->setText(tr("resume"));
        m_menuTitle->setText((m_uiState == UiState::GameOver) ? tr("game_over")
                             : (m_uiState == UiState::Win) ? tr("win")
                             : (m_uiState == UiState::Pause) ? tr("pause")
                                                              : tr("title"));

        if (m_uiState == UiState::GameOver)
            m_resultLabel->setText(tr(m_loseByIce ? "lose_ice" : "lose_octopus"));
        else
            m_resultLabel->clear();

        m_infoCombo->setText((m_uiState == UiState::Win)
                                 ? tr("combo") + QStringLiteral(": %1").arg(m_comboRecord)
                                 : QString());

        if (m_uiState != UiState::MainMenu) {
            m_infoScore->setText(tr("score") + QStringLiteral(": %1 / %2")
                                                   .arg(m_score).arg(m_cfg.targetScore));
        } else {
            m_infoScore->clear();
        }
    }

    if (inMenu)
        m_audio->pauseMusic();

    for (QWidget *w : {static_cast<QWidget *>(m_menuPanel),
                       static_cast<QWidget *>(m_infoPanel),
                       static_cast<QWidget *>(m_settingsPanel)}) {
        if (auto *fx = static_cast<GrayscaleEffect *>(w->graphicsEffect()))
            fx->invalidate();
    }

    update();
}

void GameWidget::updateUiTexts()
{
    setWindowTitle(tr("title") + " " + GAME_VERSION);
    m_settingsTitle->setText(tr("settings_title"));
    m_settingsButton->setText(tr("settings"));
    m_quitButton->setText(tr("exit_game"));
    m_resumeButton->setText(tr("resume"));
    m_backButton->setText(tr("back"));
    m_resetButton->setText(tr("reset"));
    m_soundLabel->setText(tr("sounds"));
    m_musicLabel->setText(tr("music"));
    m_speedLabel->setText(tr("game_speed"));
    m_resolutionLabel->setText(tr("resolution"));
    m_fullscreenCheckbox->setText(tr("fullscreen"));
    m_targetLabel->setText(tr("score") + QStringLiteral(":"));
    m_langToggle->setText(m_cfg.language == "en" ? QStringLiteral("EN") : QStringLiteral("RU"));

    m_infoSpacer->setText(QStringLiteral(" "));
    m_infoTitle->setText(tr("info_title"));

    m_infoTech->setText(
        tr("sponsor") +
        QStringLiteral(" Qt %1 C++").arg(QT_VERSION_STR) +
        QStringLiteral("  <a href=\"https://github.com/dyadyabuzyaka/slapland\""
                       " style=\"text-decoration: none;\">")
        + tr("GitHub") + QStringLiteral("</a>") +
        QStringLiteral("<br>") +
        QStringLiteral("© 2026 ") + AUTHOR_NICK +
        QStringLiteral("  ") + GAME_VERSION +
        QStringLiteral("  ") + tr("license_word") + QStringLiteral(" GNU GPL v3"));

    m_infoHowto->setText(tr("howto").arg(m_cfg.targetScore));
    m_winMsg->setText(tr("win_message"));

    layoutMenu();
}

QString GameWidget::uiStyleSheet() const
{
    const double s = std::clamp(m_uiScale, 0.4, 1.5);

    const QColor base = m_lastTextKey.isValid()
                            ? m_lastTextKey
                            : QColor(40, 62, 112);
    const QString tcol = base.name();
    const auto rgba = [&base](int a) {
        return QStringLiteral("rgba(%1, %2, %3, %4)")
            .arg(base.red()).arg(base.green()).arg(base.blue()).arg(a);
    };
    const QString soft = rgba(200);
    const QString soft2 = rgba(170);
    const QString frame = rgba(160);
    const QString fill = rgba(190);

    const int grooveH = std::max(4, int(8 * s + 0.5));
    const int b2 = std::max(1, int(2 * s + 0.5));
    const int handleS = std::max(10, int(20 * s + 0.5));
    const int handleM = -int(std::max(1.0, (handleS - grooveH) / 2.0));
    const int cbSize = std::max(10, int(20 * s + 0.5));
    const int cbGap = std::max(4, int(8 * s + 0.5));
    const int itemH = std::max(20, int(26 * s + 0.5));
    const int editPad = std::max(4, int(6 * s + 0.5));
    const QString fieldCol = m_lastFieldBorder.isValid()
                                 ? m_lastFieldBorder.name()
                                 : tcol;

    const auto N = [](int v) { return QString::number(v); };

    return QString(
               "QLabel { color: %1; background: transparent; }"
               "#menuTitle { color: %1; }"
               "#resultLabel { color: %1; }"
               "#infoTitle { color: %1; }"
               "#infoScore { color: %1; }"
               "#infoCombo { color: %1; }"
               "#infoHints { color: %2; }"
               "#infoHowto { color: %2; }"
               "#winMsg { color: %2; }"
               "#infoTech { color: %3; }"
               "QSlider { background: transparent; }"
               "QSlider::groove:horizontal {"
               "  border: 1px solid %4; height: %5px;"
               "  background: rgba(255, 255, 255, 25); border-radius: 0px; }"
               "QSlider::sub-page:horizontal { background: %6;"
               "  border-radius: 0px; }"
               "QSlider::handle:horizontal {"
               "  background: %6; border: %7px solid %4;"
               "  width: %8px; height: %8px; margin: %9px 0; border-radius: 0px; }"

               "QComboBox QAbstractItemView {"
               "  background: transparent;"
               "  color: black;"
               "  selection-background-color: rgba(90, 140, 200, 110);"
               "  selection-color: black;"
               "  outline: none; }"
               "QComboBox QAbstractItemView::item {"
               "  min-height: %10px; }"

               "QLineEdit { background: transparent; border: %7px solid %13;"
               "  color: %13; selection-background-color: rgba(90, 140, 200, 110);"
               "  selection-color: %13; border-radius: 0px;"
               "  padding-left: %14px; padding-right: %14px; }"
               "QLineEdit:disabled { color: rgba(120, 150, 180, 255);"
               "  background: transparent; }"

               "QCheckBox { color: %1; background: transparent; }"
               "QCheckBox::indicator { width: %11px; height: %11px; margin-right: %12px;"
               "  border: %7px solid %4; border-radius: 0px;"
               "  background: rgba(20, 36, 64, 220); }"
               "QCheckBox::indicator:checked { background: %6; }"
               )
        .arg(tcol).arg(soft).arg(soft2)
        .arg(frame).arg(N(grooveH)).arg(fill).arg(N(b2))
        .arg(N(handleS)).arg(N(handleM))
        .arg(N(itemH)).arg(N(cbSize)).arg(N(cbGap))
        .arg(fieldCol).arg(N(editPad));
}

void GameWidget::applyUiStyle()
{
    refreshIceLooks();
}

void GameWidget::togglePhotoPause()
{
    if (m_uiState != UiState::Game && m_uiState != UiState::MainMenu)
        return;
    m_photoPause = !m_photoPause;
    if (m_photoPause)
        m_audio->pauseForPhoto();
    else if (m_uiState == UiState::Game) {
        m_elapsed.restart();
        m_audio->startOrResumeMusic();
    } else {
        m_audio->resumeForPhoto();
    }
    update();
}

void GameWidget::applyAudioVolumes()
{
    if (!m_audio)
        return;
    m_audio->setMusicVolume(m_muted ? 0.0 : m_cfg.musicVolume / 100.0);
    m_audio->setSoundVolume(m_muted ? 0.0 : m_cfg.soundVolume / 100.0);
}

void GameWidget::toggleMute()
{
    if (!m_audio)
        return;
    m_muted = !m_muted;
    applyAudioVolumes();
    diag::info(QStringLiteral("audio muted: %1").arg(m_muted ? "on" : "off"));
}

void GameWidget::drawMenuScene(QPainter &p)
{
    p.save();
    p.scale(m_scaleX, m_scaleY);
    p.setClipRect(0, 0, DESIGN_W, DESIGN_H);

    const double n = m_sky.darkness();
    const double w = m_sky.warmth();
    const bool d = m_sky.dawn();
    if (n != m_lastMenuN || w != m_lastMenuW || d != m_lastMenuD) {
        m_lastMenuN = n;
        m_lastMenuW = w;
        m_lastMenuD = d;
        m_snow.setLook(n, w, d);
    }

    m_sky.drawSky(p, DESIGN_W, DESIGN_H);

    if (m_sky.darkness() > 0.001)
        m_stars.draw(p, m_sky.darkness());

    m_snow.drawFar(p);
    m_sky.drawBodies(p);
    m_snow.drawNear(p);

    p.restore();
}

void GameWidget::drawScene(QPainter &p)
{
    p.save();
    p.scale(m_scaleX, m_scaleY);
    p.setClipRect(0, 0, DESIGN_W, DESIGN_H);

    if (m_sky.darkness() > 0.001)
        m_stars.draw(p, m_sky.darkness());

    m_snow.drawFar(p);
    m_sky.drawBodies(p);

    m_chars.draw(p);

    m_ice.draw(p);
    m_particles.draw(p);
    m_particles.drawPopups(p, m_popupBigFont, m_popupSmallFont);

    m_snow.drawNear(p);

    p.restore();
}

void GameWidget::paintEvent(QPaintEvent *)
{
    if (m_uiState == UiState::Loading) {
        const int looksTotal = int(m_loadStates.size());
        constexpr int kWarmupTotal = 3;
        const int total = looksTotal + kWarmupTotal;
        const int done = int(m_loadIdx) + (m_loadPhase == 1 ? m_warmupFrames : 0);
        const int dots = (int(m_loadDots.elapsed() / 400.0) % 3) + 1;

        QPainter p(this);
        p.fillRect(rect(), QColor(4, 8, 20));

        p.setPen(QColor(200, 220, 240));
        p.setFont(cachedFont(24, QFont::Weight::Bold));
        QString dotsStr;
        for (int i = 0; i < dots; ++i)
            dotsStr += QLatin1Char('.');
        p.drawText(rect(), Qt::AlignHCenter | Qt::AlignVCenter,
                   tr("loading") + dotsStr);

        p.setFont(cachedFont(14));
        const int pct = total > 0 ? int(100.0 * done / total + 0.5) : 100;
        p.drawText(QRect(0, height() / 2 + 30, width(), 30),
                   Qt::AlignHCenter, QString::number(pct) + QStringLiteral("%"));

        const QString stage = (m_loadPhase == 0) ? tr("stage_looks")
                                                 : tr("stage_warmup");
        p.drawText(QRect(0, height() / 2 + 62, width(), 30),
                   Qt::AlignHCenter, stage);
        p.end();
        return;
    }

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);
    p.fillRect(rect(), QColor(4, 8, 20));

    if (m_uiState == UiState::MainMenu) {
        drawMenuScene(p);
    } else if ((m_uiState == UiState::GameOver || m_uiState == UiState::Win ||
                m_uiState == UiState::Pause) && !m_endFrame.isNull()) {
        p.drawPixmap(0, 0, m_endFrame);
        if (m_uiState == UiState::GameOver)
            p.fillRect(0, 0, m_curW, m_curH, QColor(4, 8, 20, 110));

        if (m_endClockValid && m_uiState == UiState::GameOver) {
            const double t = m_endClock.elapsed() / 1000.0;
            const double fade = std::clamp((t - END_FADE_DELAY_SECONDS) / END_FADE_SECONDS,
                                           0.0, 1.0);
            if (fade > 0.0)
                p.fillRect(0, 0, m_curW, m_curH,
                           QColor(255, 255, 255, int(255.0 * fade + 0.5)));
        }
    } else {
        m_sky.drawSky(p, m_curW, m_curH);
        drawScene(p);

        if (m_uiState != UiState::Game)
            p.fillRect(0, 0, m_curW, m_curH, QColor(4, 8, 20, 110));
    }

    if (m_showTps) {
        const QString tpsText = (m_tpsValue > 0.0)
                                    ? QStringLiteral("TPS: %1").arg(m_tpsValue, 0, 'f', 0)
                                    : QStringLiteral("TPS: --");

        p.setFont(m_tpsFont);
        const QFontMetrics fm(p.font());
        const int x = width() - fm.horizontalAdvance(tpsText) - 12;
        const int y = fm.ascent() + 6;

        p.setPen(QColor(139, 0, 0));
        p.drawText(x, y, tpsText);
    }

    p.end();
}

void GameWidget::mouseMoveEvent(QMouseEvent *event)
{
    m_mouseX = event->position().x() / m_scaleX;
    m_mouseY = event->position().y() / m_scaleY;
    QWidget::mouseMoveEvent(event);
}

QFont GameWidget::cachedFont(double size, QFont::Weight weight) const
{
    QFont f(m_fontFamily.isEmpty() ? QStringLiteral("Arial") : m_fontFamily,
            std::max(6, int(size * m_cfg.fontScale)));
    f.setWeight(weight);
    return f;
}

void GameWidget::tick()
{
    ++m_tpsFrames;
    const qint64 tpsMs = m_tpsClock.elapsed();
    if (tpsMs >= 500) {
        m_tpsValue = m_tpsFrames * 1000.0 / double(tpsMs);
        m_tpsFrames = 0;
        m_tpsClock.restart();
    }

    if (m_uiState == UiState::Loading) {
        if (m_loadPhase == 0) {
            QElapsedTimer budget;
            budget.start();
            while (m_loadIdx < m_loadStates.size()
                   && budget.nsecsElapsed() < qint64(120) * 1000 * 1000) {
                const LookState &s = m_loadStates[m_loadIdx++];
                m_menuPanel->primeLook(s.n, s.w, s.d);
                m_infoPanel->primeLook(s.n, s.w, s.d);
                m_settingsPanel->primeLook(s.n, s.w, s.d);
                m_resolutionCombo->primeLook(s.n, s.w, s.d);
                m_snow.primeLook(s.n, s.w, s.d);
                m_ice.primeLook(s.n, s.w, s.d);
            }
            if (m_loadIdx >= m_loadStates.size()) {
                m_sky.primeAll();
                m_snow.primeActivity();
                for (int i = 0; i < 40; ++i)
                    m_snow.update(1.0);
                m_loadPhase = 1;
                m_lastMenuN = -1.0;
                m_lastMenuW = -1.0;
                m_lastMenuD = false;
            }
            update();
            return;
        }

        if (m_warmupFrames < 3) {
            if (m_warmupFrames == 2) {
                m_particles.spawnBurst(DESIGN_W * 0.35, DESIGN_H * 0.40);
                m_particles.spawnConfetti(DESIGN_W * 0.65, DESIGN_H * 0.40);
                m_particles.addPopup(DESIGN_W * 0.50, DESIGN_H * 0.50,
                                     777, true,
                                     scorePopupColor(m_sky.darkness()));
                m_particles.update(1.0);
            }
            QImage img(m_curW, m_curH, QImage::Format_ARGB32_Premultiplied);
            img.fill(Qt::black);
            QPainter p(&img);
            p.setRenderHint(QPainter::Antialiasing);
            p.setRenderHint(QPainter::TextAntialiasing);
            if (m_warmupFrames == 0)
                drawMenuScene(p);
            else
                drawScene(p);
            p.end();
            ++m_warmupFrames;
            update();
            return;
        }

        m_snow.hideAll();
        m_particles.clearAll();
        m_endFrame = QPixmap();
        m_endClockValid = false;
        m_loadPhase = 0;
        m_warmupFrames = 0;
        m_uiState = UiState::MainMenu;
        applyMenuState();
        m_audio->startMenuMusic();
        update();
        return;
    }

    m_audio->setFxFrameBudget(FX_MAX_PER_FRAME);

    const double dt = clampDt(m_elapsed.nsecsElapsed() / 1e9);
    m_elapsed.restart();

    if (m_uiState != UiState::Game) {
        if (m_uiState == UiState::MainMenu && !m_photoPause) {
            m_sky.advance(dt, m_cfg.gameSpeed);
            m_stars.update(dt * FPS * m_cfg.gameSpeed);
        }
        refreshIceLooks();
        const bool animated =
            m_uiState == UiState::MainMenu ||
            (m_uiState == UiState::GameOver && m_endClockValid &&
             m_endClock.elapsed() <
                 qint64((END_FADE_DELAY_SECONDS + END_FADE_SECONDS) * 1000.0 + 500.0));
        if (animated)
            update();
        return;
    }

    if (m_photoPause)
        return;

    m_sky.advance(dt, m_cfg.gameSpeed);
    const double dtFactor = dt * FPS * m_cfg.gameSpeed;

    const QColor scoreColor = scorePopupColor(m_sky.darkness());
    m_particles.setPopupColor(scoreColor);

    const double nq = quantLook(m_sky.darkness());
    const double wq = quantLook(m_sky.warmth());
    const bool dawn = m_sky.dawn();

    if (nq != m_lastCharN || wq != m_lastCharW) {
        m_lastCharN = nq;
        m_lastCharW = wq;
        m_chars.setLook(nq, wq);
    }
    if (nq != m_lastNq || wq != m_lastWq || dawn != m_lastIceDawn) {
        m_lastNq = nq;
        m_lastWq = wq;
        m_lastIceDawn = dawn;
        m_ice.setLook(nq, wq, dawn);
        m_snow.setLook(nq, wq, dawn);
    }

    m_particles.setPalette(m_ice.palette());

    m_stars.update(dtFactor);
    m_ice.collectIceField(m_iceField);
    m_snow.update(dtFactor, &m_chars, &m_iceField);

    m_chars.update(dtFactor, m_mouseX, m_mouseY);

    if (m_chars.consumeLanded()) {
        m_particles.spawnBurst(m_chars.playerX(), m_chars.playerY());
        m_audio->playSound(QStringLiteral("creaky-snow1.wav"));
    }

    if (m_audio->consumeBeat())
        m_chars.onMusicBeat();

    m_hits.clear();
    m_ice.update(dtFactor, m_chars, m_hits);

    QRandomGenerator *rng = QRandomGenerator::global();
    for (const IceBlockManager::Hit &h : m_hits) {
        const int bonusPts = registerHit(h);
        m_particles.spawnBurst(h.x, h.y);
        m_audio->playSound(QStringLiteral("slap%1.wav").arg(rng->bounded(1, 4)));
        if (h.bonus) {
            m_particles.addPopup(h.x + 30.0, h.y - 30.0, bonusPts, true, scoreColor);
            m_particles.spawnConfetti(h.x, h.y);
            m_audio->playSound(QStringLiteral("combo1.wav"));
        }
    }

    m_particles.update(dtFactor);

    if (m_score >= m_cfg.targetScore) {
        m_uiState = UiState::Win;
        captureEndFrame(false);
        m_endClock.restart();
        m_endClockValid = true;
        applyMenuState();
        saveSettings();
        QTimer::singleShot(100, this, [this]() {
            if (m_audio && m_uiState == UiState::Win)
                m_audio->playOneShotTrack(QStringLiteral("victory1.mp3"));
        });
        return;
    }

    const QRectF playerRect(m_chars.playerX() - PLAYER_HIT_HALF,
                            m_chars.playerY() - PLAYER_HIT_HALF,
                            PLAYER_HIT_HALF * 2.0, PLAYER_HIT_HALF * 2.0);
    const bool caught = m_chars.caughtPlayer();
    if (m_chars.playerAwake() && (caught || m_ice.hitsPlayer(playerRect))) {
        m_loseByIce = !caught;
        m_chars.setDead(true);
        m_uiState = UiState::GameOver;
        captureEndFrame(true);
        m_endClock.restart();
        m_endClockValid = true;
        applyMenuState();
        saveSettings();
        m_audio->playOneShotTrack(QStringLiteral("gameover1.mp3"));
        return;
    }

    update();
}

int GameWidget::registerHit(const IceBlockManager::Hit &h)
{
    ++m_score;

    int bonusPts = 0;
    if (h.bonus)
        bonusPts = BONUS_PTS_SMALL;
    m_score += bonusPts;

    m_particles.addPopup(h.x, h.y, m_score, false, QColor());

    if (h.combo > m_comboRecord)
        m_comboRecord = h.combo;

    return bonusPts;
}

void GameWidget::keyPressEvent(QKeyEvent *event)
{
    if (m_uiState == UiState::Loading)
        return;

    const QString t = event->text().toLower();
    if (event->key() == Qt::Key_T || t == QStringLiteral("е")) {
        m_showTps = !m_showTps;
        diag::info(QStringLiteral("tps counter: %1").arg(m_showTps ? "on" : "off"));
        update();
        return;
    }

    if (event->key() == Qt::Key_P || t == QStringLiteral("з")) {
        if (m_uiState == UiState::Game || m_uiState == UiState::MainMenu)
            togglePhotoPause();
        return;
    }

    if (event->key() == Qt::Key_O || t == QStringLiteral("щ")) {
        m_skyFrozen = !m_skyFrozen;
        m_sky.setFrozen(m_skyFrozen);
        diag::info(QStringLiteral("sky time: %1").arg(m_skyFrozen ? "frozen" : "running"));
        return;
    }

    if (event->key() == Qt::Key_M || t == QStringLiteral("ь")) {
        toggleMute();
        return;
    }

    switch (event->key()) {
    case Qt::Key_Escape:
        if (m_uiState == UiState::Game) {
            m_uiState = UiState::Pause;
            captureEndFrame(false);
            applyMenuState();
        } else if (m_settingsOpen) {
            m_settingsOpen = false;
            applyMenuState();
        } else if (m_uiState == UiState::GameOver || m_uiState == UiState::Win) {
            restartRun(true);
        } else if (m_uiState == UiState::Pause) {
            enterGame();
        }
        return;
    case Qt::Key_F11:
        toggleFullscreen();
        return;
    default:
        break;
    }
    QWidget::keyPressEvent(event);
}

void GameWidget::closeEvent(QCloseEvent *event)
{
    m_audio->stopMusic();
    m_audio->pauseMusic();
    saveSettings();
    event->accept();
}

int main(int argc, char *argv[])
{
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);

    QApplication app(argc, argv);
    app.setDesktopFileName(QStringLiteral("slapland"));

    diag::init();
    av_log_set_level(AV_LOG_FATAL);
    applyApplicationStyle(app);
    diag::info(QStringLiteral("launch %1").arg(GAME_VERSION));

    const QString iconPath = findResourcePath(QStringLiteral("slapland.png"));
    if (iconPath.isEmpty())
        diag::warning(QStringLiteral("icon not found"));
    else
        app.setWindowIcon(QIcon(iconPath));

    try {
        GameWidget win;
        if (QScreen *screen = QApplication::primaryScreen())
            win.setScreen(screen);
        if (!iconPath.isEmpty())
            win.setWindowIcon(QIcon(iconPath));
        win.show();
        return app.exec();
    } catch (const std::exception &e) {
        diag::error(QStringLiteral("uncaught exception: %1").arg(e.what()));
        return 1;
    }
}
