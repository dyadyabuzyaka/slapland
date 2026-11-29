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

#include <QtWidgets>
#include <QPainterPath>
#include <QRandomGenerator>
#include <algorithm>
#include <cmath>
#include <vector>

class CharacterManager
{
public:
    explicit CharacterManager(int w = 1280, int h = 720);

    void init();
    void setLook(double darkness, double warmth);
    void setDead(bool dead) { m_dead = dead; }

    void update(double dtFactor, double mouseX, double mouseY);
    void onMusicBeat();

    struct Wake {
        double x = 0.0;
        double y = 0.0;
        double vx = 0.0;
        double vy = 0.0;
        double speed = 0.0;
    };

    void appendWake(std::vector<Wake> &out) const;

    void draw(QPainter &p) const;

    bool caughtPlayer() const;
    bool playerAwake() const { return m_enterState == EnterActive; }
    bool consumeLanded();
    double playerX() const { return m_x; }
    double playerY() const { return m_y; }
    int count() const;

    int knockByRect(double x, double y, double w, double h,
                    std::vector<QPointF> &centers);

    void setMaxCount(int n) { m_maxCount = n; }
    int maxCount() const { return m_maxCount; }

private:
    enum EnterState {
        EnterWait,
        EnterFall,
        EnterLook,
        EnterActive
    };

    static constexpr int kTentacleCount = 8;

    struct DrawEntry {
        double effY;
        bool isPlayer;
        size_t index;
    };

    struct Octopus {
        double x = 0.0;
        double y = 0.0;
        double vx = 0.0;
        double vy = 0.0;
        double jumpAngle = 0.0;
        double jellyPhase = 0.0;
        double jellyAmp = 0.0;
        double facing = 0.0;
        double facingY = 0.0;
        double eyeX = 0.0;
        double eyeY = 0.0;
        double reachAmt = 0.0;
        double reachPhase = 0.0;
        double knockVx = 0.0;
        double knockVy = 0.0;
        double knockSpin = 0.0;
        double rotation = 0.0;
        int seed = 0;
        bool knocked = false;
    };

    struct Leg {
        double baseX = 0.0;
        double c1X = 0.0;
        double c1Y = 0.0;
        double c2X = 0.0;
        double c2Y = 0.0;
        double tipX = 0.0;
        double tipY = 0.0;
    };

    void spawn();

    static double frand(double lo, double hi);
    static double clampd(double v, double lo, double hi);
    static double smoother(double t);
    static QColor blend(const QColor &a, const QColor &b, double t);
    static QColor shade(const QColor &base, double darkness, double warmth);
    static const QPainterPath &bodyDomePath();
    static const QPainterPath &eyeClipPath();

    void updateMotion(double dtFactor, double mouseX, double mouseY);
    void updatePlayerEyes(double dtFactor, double mouseX, double mouseY);
    void updateGait(double dtFactor);
    void updateEntrance(double dtFactor);
    void updateOctopi(double dtFactor);

    double playerEffY() const;
    double octoEffY(const Octopus &o) const;

    void drawShadows(QPainter &p) const;
    void drawOctopus(QPainter &p, const Octopus &o) const;
    void drawPlayer(QPainter &p) const;

    void buildPlayerLegs(double push, double trail, Leg *legs) const;
    void buildOctopusLegs(const Octopus &o, Leg *legs) const;
    void drawTentacles(QPainter &p, const QColor &stroke, const QColor &tip,
                       const Leg *legs) const;
    void drawBodyDome(QPainter &p, double skinY, const QColor &main,
                      const QColor &light, const QColor &dark) const;
    void drawFace(QPainter &p, double leanX, double dy, double pupilX,
                  double pupilY, const QColor &blush, bool hurt,
                  bool frown, double eyesOpen) const;

    QColor shaded(const QColor &base) const;

    double m_spawnTimer = 0.0;
    double m_darkness = 0.0;
    double m_warmth = 0.0;
    double m_x = 640.0;
    double m_y = 600.0;
    double m_startX = 640.0;
    double m_startY = 600.0;
    double m_speed = 4.0;
    double m_stopRadius = 45.0;
    double m_moveBlend = 0.0;
    double m_runPhase = 0.0;
    double m_hopT = 0.0;
    double m_squashT = 999.0;
    double m_breathPhase = 0.0;
    double m_leanX = 0.0;
    double m_leanY = 0.0;
    double m_eyeX = 0.0;
    double m_eyeY = 0.0;
    double m_enterTimer = 0.0;
    double m_fallY = 0.0;
    double m_fallVy = 0.0;
    double m_eyesOpen = 0.0;
    double m_lookDir = 0.0;
    double m_lastDtFactor = -1.0;
    double m_jellyDampFactor = 1.0;
    double m_knockDragFactor = 1.0;
    double m_vx = 0.0;
    double m_vy = 0.0;
    double m_liftV = 0.0;

    QColor m_playerMain;
    QColor m_playerTip;
    QColor m_playerLight;
    QColor m_playerDark;
    QColor m_playerBlush;
    QColor m_octoMain;
    QColor m_octoTip;
    QColor m_octoLight;
    QColor m_octoDark;
    QColor m_octoBlush;
    QColor m_eyeWhite;

    int m_w = 0;
    int m_h = 0;
    int m_maxCount = 40;
    unsigned m_totalSpawns = 0;
    int m_shadowAlpha = 80;

    EnterState m_enterState = EnterWait;

    bool m_dead = false;
    bool m_isMoving = false;
    bool m_hopActive = false;
    bool m_landedEvent = false;

    std::vector<Octopus> m_octopi;
    mutable std::vector<DrawEntry> m_drawEntries;

    static constexpr double TWO_PI = 6.283185307179586;

    static constexpr double SPRITE_SIZE = 68.0;

    static constexpr double OCTO_SPEED = 2.0;
    static constexpr double OCTO_SPAWN_RATE = 3.0;
    static constexpr double OCTO_REPULSION_RADIUS = 56.0;
    static constexpr double OCTO_REPULSION_FORCE_MULT = 1.2;
    static constexpr double OCTO_JUMP_RANGE = 3.0;
    static constexpr double OCTO_JUMP_SPEED = 0.1;

    static constexpr double REACH_MAX_DIST = 190.0;
    static constexpr double REACH_FULL_DIST = 80.0;
    static constexpr double REACH_LEN = 26.0;
    static constexpr double REACH_RATE = 0.10;
    static constexpr double REACH_PHASE_SPEED = 0.09;

    static constexpr double SPAWN_EDGE_BAND = 40.0;
    static constexpr double SPAWN_BEYOND = 80.0;
    static constexpr double SPAWN_MIN_DIST = 80.0;
    static constexpr int SPAWN_ATTEMPTS = 10;

    static constexpr double OCTO_KNOCK_VX_MIN = 5.0;
    static constexpr double OCTO_KNOCK_VX_MAX = 11.0;
    static constexpr double OCTO_KNOCK_VY_MIN = -9.5;
    static constexpr double OCTO_KNOCK_VY_MAX = -6.5;
    static constexpr double OCTO_KNOCK_GRAVITY = 0.30;
    static constexpr double OCTO_KNOCK_SPIN_MIN = 4.0;
    static constexpr double OCTO_KNOCK_SPIN_MAX = 8.5;
    static constexpr double OCTO_KNOCK_DRAG = 0.995;

    static constexpr double ENTER_WAIT_FRAMES = 60.0;
    static constexpr double ENTER_FALL_GRAVITY = 0.85;
    static constexpr double ENTER_FALL_MAX_SPEED = 34.0;
    static constexpr double ENTER_EYES_FRAMES = 12.0;
    static constexpr double ENTER_LOOK_FRAMES = 90.0;
    static constexpr double ENTER_LOOK_LEAN = 0.6;

    static constexpr double JELLY_IDLE_AMP = 0.04;
    static constexpr double JELLY_IDLE_FREQ = 0.15;
    static constexpr double JELLY_HIT_AMP = 0.42;
    static constexpr double JELLY_HIT_FREQ = 0.55;
    static constexpr double JELLY_DAMP = 0.965;
    static constexpr double JELLY_SPAWN_AMP = 0.12;
    static constexpr double JELLY_BUMP_AMP = 0.07;
    static constexpr double JELLY_MAX_AMP = 0.35;

    static constexpr double SHADOW_Y_OFF = 32.0;
    static constexpr double SHADOW_RX = 24.0;
    static constexpr double SHADOW_RY = 9.6;
    static constexpr double MOVE_MARGIN = 30.0;
    static constexpr double BODY_ANCHOR_Y = 12.0;

    static constexpr double FACING_RATE = 0.10;
    static constexpr double LEAN_MAX_DEG = 6.0;
    static constexpr double LEAN_VERT_DEG = 9.0;
    static constexpr double BLEND_RATE = 0.04;

    static constexpr double RUN_SPEED = 0.10;
    static constexpr double RUN_BOB = 2.5;

    static constexpr double HOP_DURATION = 34.0;
    static constexpr double HOP_HEIGHT = 26.0;

    static constexpr double WOBBLE_AMP = 0.08;
    static constexpr double WOBBLE_FREQ = 0.22;
    static constexpr double WOBBLE_DAMP = 0.09;
    static constexpr double WOBBLE_ONSET = 8.0;
    static constexpr double WOBBLE_LIFETIME = 60.0;

    static constexpr double TAKEOFF_STRETCH = 0.07;
    static constexpr double BREATH_AMP = 0.02;
    static constexpr double BREATH_FREQ = 0.15;

    static constexpr double TENTACLE_BASE_SPAN = 44.0;
    static constexpr double TENTACLE_TIP_Y = 25.0;
    static constexpr double TENTACLE_SWAY = 5.5;
    static constexpr double TENTACLE_WAVE_Y = 3.5;
    static constexpr double TENTACLE_SHIFT = 2.5;

    static constexpr double PUSH_SPREAD = 12.0;
    static constexpr double PUSH_DOWN = 10.0;

    static constexpr double TRAIL_LIFT = 9.0;

    static constexpr double PUPIL_SHIFT_X = 2.6;
    static constexpr double PUPIL_SHIFT_Y = 2.2;
    static constexpr double PUPIL_BASE_Y = 0.6;
    static constexpr double EYE_TRACK_RATE = 0.15;
    static constexpr double PLAYER_FACE_SHIFT_Y = 4.0;
    static constexpr double OCTO_FACE_SHIFT_Y = 3.0;
    static constexpr double PLAYER_SKIN_SHIFT_Y = 2.5;
    static constexpr double OCTO_SKIN_SHIFT_Y = 2.0;
    static constexpr double BLUSH_SHIFT = 2.0;
    static constexpr double SMILE_SHIFT = 2.5;

    static constexpr double EYE_DX = 8.5;
    static constexpr double EYE_RX = 5.8;
    static constexpr double EYE_RY = 6.7;

    static constexpr double NIGHT_DIM_R = 0.42;
    static constexpr double NIGHT_DIM_G = 0.40;
    static constexpr double NIGHT_DIM_B = 0.62;
    static constexpr double NIGHT_MIX_MAX = 0.72;
    static constexpr double WARM_MIX_MAX = 0.35;

    static inline const QColor PLAYER_BODY_MAIN{64, 132, 240};
    static inline const QColor PLAYER_BODY_LIGHT{152, 200, 255};
    static inline const QColor PLAYER_BODY_DARK{26, 58, 148};
    static inline const QColor PLAYER_SKIN_SOFT{168, 214, 252};
    static inline const QColor PLAYER_BLUSH{255, 190, 200, 140};

    static inline const QColor OCTO_BODY_MAIN{255, 97, 94};
    static inline const QColor OCTO_BODY_LIGHT{255, 168, 168};
    static inline const QColor OCTO_BODY_DARK{165, 41, 20};

    static inline const QColor OCTO_SKIN_SOFT{252, 212, 176};
    static inline const QColor OCTO_BLUSH{252, 178, 168, 150};

    static inline const QColor EYE_DARK{44, 43, 45};
};

double CharacterManager::frand(double lo, double hi)
{
    return lo + (hi - lo) * QRandomGenerator::global()->generateDouble();
}

double CharacterManager::clampd(double v, double lo, double hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

double CharacterManager::smoother(double t)
{
    t = clampd(t, 0.0, 1.0);
    return t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
}

QColor CharacterManager::blend(const QColor &a, const QColor &b, double t)
{
    t = clampd(t, 0.0, 1.0);
    return QColor(int(a.red() + (b.red() - a.red()) * t),
                  int(a.green() + (b.green() - a.green()) * t),
                  int(a.blue() + (b.blue() - a.blue()) * t),
                  int(a.alpha() + (b.alpha() - a.alpha()) * t));
}

QColor CharacterManager::shade(const QColor &base, double darkness, double warmth)
{
    const QColor night(int(base.red() * NIGHT_DIM_R),
                       int(base.green() * NIGHT_DIM_G),
                       int(base.blue() * NIGHT_DIM_B),
                       base.alpha());
    QColor c = blend(base, night, darkness * NIGHT_MIX_MAX);
    const QColor warm(std::min(255, c.red() + 45), c.green(),
                      int(c.blue() * 0.72), c.alpha());
    return blend(c, warm, warmth * WARM_MIX_MAX);
}

const QPainterPath &CharacterManager::bodyDomePath()
{
    static const QPainterPath dome = [] {
        QPainterPath path;
        path.moveTo(-25.0, 5.0);
        path.cubicTo(-29.0, -25.0, 29.0, -25.0, 25.0, 5.0);
        path.cubicTo(16.0, 12.0, -16.0, 12.0, -25.0, 5.0);
        path.closeSubpath();
        return path;
    }();
    return dome;
}

const QPainterPath &CharacterManager::eyeClipPath()
{
    static const QPainterPath path = [] {
        QPainterPath clip;
        clip.addEllipse(QPointF(-EYE_DX, 0.0), EYE_RX, EYE_RY);
        clip.addEllipse(QPointF(EYE_DX, 0.0), EYE_RX, EYE_RY);
        return clip;
    }();
    return path;
}

CharacterManager::CharacterManager(int w, int h)
    : m_w(w)
    , m_h(h)
{
    init();
}

void CharacterManager::init()
{
    m_octopi.clear();
    m_octopi.reserve(size_t(m_maxCount));
    m_spawnTimer = OCTO_SPAWN_RATE;
    m_totalSpawns = 0;

    m_startX = double(m_w) * 0.5;
    m_startY = double(m_h) * 5.0 / 6.0;
    m_x = m_startX;
    m_y = m_startY;
    m_dead = false;
    m_isMoving = false;
    m_moveBlend = 0.0;
    m_runPhase = 0.0;
    m_hopActive = false;
    m_hopT = 0.0;
    m_squashT = 999.0;
    m_breathPhase = 0.0;
    m_leanX = 0.0;
    m_leanY = 0.0;
    m_eyeX = 0.0;
    m_eyeY = 0.0;
    m_vx = 0.0;
    m_vy = 0.0;
    m_liftV = 0.0;
    m_enterState = EnterWait;
    m_enterTimer = 0.0;
    m_fallY = -(m_y + SPRITE_SIZE);
    m_fallVy = 0.0;
    m_eyesOpen = 0.0;
    m_lookDir = 0.0;
    m_landedEvent = false;

    m_lastDtFactor = -1.0;
    m_jellyDampFactor = 1.0;
    m_knockDragFactor = 1.0;
    m_drawEntries.clear();
    m_drawEntries.reserve(size_t(m_maxCount) + 1);
}

void CharacterManager::setLook(double darkness, double warmth)
{
    m_darkness = clampd(darkness, 0.0, 1.0);
    m_warmth = clampd(warmth, 0.0, 1.0);

    m_playerMain = shaded(PLAYER_BODY_MAIN);
    m_playerTip = shaded(PLAYER_SKIN_SOFT);
    m_playerLight = shaded(PLAYER_BODY_LIGHT);
    m_playerDark = shaded(PLAYER_BODY_DARK);
    m_playerBlush = shaded(PLAYER_BLUSH);
    m_octoMain = shaded(OCTO_BODY_MAIN);
    m_octoTip = shaded(OCTO_SKIN_SOFT);
    m_octoLight = shaded(OCTO_BODY_LIGHT);
    m_octoDark = shaded(OCTO_BODY_DARK);
    m_octoBlush = shaded(OCTO_BLUSH);
    m_eyeWhite = shaded(QColor(255, 255, 255));
    m_shadowAlpha = int(80.0 * (1.0 - 0.5 * m_darkness));
}

QColor CharacterManager::shaded(const QColor &base) const
{
    return shade(base, m_darkness, m_warmth);
}

void CharacterManager::spawn()
{
    if (int(m_octopi.size()) >= m_maxCount)
        return;
    QRandomGenerator *rng = QRandomGenerator::global();

    for (int attempt = 0; attempt < SPAWN_ATTEMPTS; ++attempt) {
        const double along = frand(0.0, SPAWN_EDGE_BAND);
        const bool nearSide = (rng->bounded(2) == 0);
        const bool horizontalEdge = (rng->bounded(2) == 0);

        double x;
        double y;
        if (horizontalEdge) {
            x = nearSide ? -SPAWN_BEYOND : double(m_w) + SPAWN_BEYOND;
            y = nearSide ? along : double(m_h) - along;
        } else {
            y = nearSide ? -SPAWN_BEYOND : double(m_h) + SPAWN_BEYOND;
            x = nearSide ? along : double(m_w) - along;
        }

        bool tooClose = false;
        for (const Octopus &o : m_octopi) {
            const double ddx = x - o.x;
            const double ddy = y - o.y;
            if (ddx * ddx + ddy * ddy < SPAWN_MIN_DIST * SPAWN_MIN_DIST) {
                tooClose = true;
                break;
            }
        }
        if (tooClose)
            continue;

        Octopus o;
        o.x = x;
        o.y = y;
        o.jumpAngle = frand(0.0, TWO_PI);
        o.jellyPhase = frand(0.0, TWO_PI);
        o.jellyAmp = JELLY_SPAWN_AMP;
        o.reachPhase = frand(0.0, TWO_PI);
        o.seed = int(rng->bounded(6));
        ++m_totalSpawns;
        m_octopi.push_back(o);
        return;
    }
}

void CharacterManager::updateEntrance(double dtFactor)
{
    if (m_enterState == EnterActive)
        return;

    m_isMoving = false;
    m_vx = 0.0;
    m_vy = 0.0;
    m_liftV = 0.0;
    m_leanY = 0.0;

    m_breathPhase += BREATH_FREQ * dtFactor;
    if (m_breathPhase >= TWO_PI)
        m_breathPhase -= TWO_PI;

    const double maxStep = FACING_RATE * dtFactor;

    switch (m_enterState) {
    case EnterWait:
        m_fallY = -(m_y + SPRITE_SIZE);
        m_fallVy = 0.0;
        m_eyesOpen = 0.0;
        m_lookDir = 0.0;
        m_eyeX += clampd(0.0 - m_eyeX, -maxStep, maxStep);
        m_leanX += clampd(0.0 - m_leanX, -maxStep, maxStep);
        m_enterTimer += dtFactor;
        if (m_enterTimer >= ENTER_WAIT_FRAMES) {
            m_enterState = EnterFall;
            m_enterTimer = 0.0;
        }
        break;
    case EnterFall:
        m_fallVy = std::min(m_fallVy + ENTER_FALL_GRAVITY * dtFactor,
                            ENTER_FALL_MAX_SPEED);
        m_fallY += m_fallVy * dtFactor;
        m_vy = m_fallVy;
        m_leanX = std::sin(m_enterTimer * 0.09) * 0.5;
        m_eyeX += clampd(0.0 - m_eyeX, -maxStep, maxStep);
        if (m_fallY >= 0.0) {
            m_fallY = 0.0;
            m_fallVy = 0.0;
            m_vy = 0.0;
            m_leanX = 0.0;
            m_enterState = EnterLook;
            m_enterTimer = 0.0;
            m_eyesOpen = 0.0;
            m_squashT = 0.0;
            m_landedEvent = true;
        }
        break;
    case EnterLook: {
        m_enterTimer += dtFactor;
        const double t = m_enterTimer;
        m_eyesOpen = clampd(t / ENTER_EYES_FRAMES, 0.0, 1.0);
        if (t > ENTER_EYES_FRAMES) {
            const double lt = clampd((t - ENTER_EYES_FRAMES) / ENTER_LOOK_FRAMES,
                                     0.0, 1.0);
            m_lookDir = std::sin(lt * TWO_PI);
            m_eyeX += clampd(m_lookDir - m_eyeX, -maxStep, maxStep);
            m_leanX += clampd(m_lookDir * ENTER_LOOK_LEAN - m_leanX,
                              -maxStep, maxStep);
        } else {
            m_lookDir = 0.0;
            m_eyeX += clampd(0.0 - m_eyeX, -maxStep, maxStep);
            m_leanX += clampd(0.0 - m_leanX, -maxStep, maxStep);
        }
        if (t >= ENTER_EYES_FRAMES + ENTER_LOOK_FRAMES) {
            m_enterState = EnterActive;
            m_enterTimer = 0.0;
            m_eyesOpen = 1.0;
        }
        break;
    }
    case EnterActive:
        break;
    }
}

void CharacterManager::updateMotion(double dtFactor, double mouseX, double mouseY)
{
    const double dx = mouseX - m_x;
    const double dy = mouseY - m_y;
    const double dist = std::hypot(dx, dy);

    double targetLeanX = 0.0;
    double targetLeanY = 0.0;

    if (dist > m_stopRadius) {
        m_isMoving = true;
        const double step = m_speed / dist * dtFactor;
        m_x += dx * step;
        m_y += dy * step;
        m_vx = m_speed * dx / dist;
        m_vy = m_speed * dy / dist;
        targetLeanX = (dx > 0.0) ? 1.0 : -1.0;
        targetLeanY = clampd(dy / dist * 2.2, -1.0, 1.0);
    } else {
        m_isMoving = false;
        m_vx = 0.0;
        m_vy = 0.0;
    }

    m_x = clampd(m_x, MOVE_MARGIN, double(m_w) - MOVE_MARGIN);
    m_y = clampd(m_y, MOVE_MARGIN, double(m_h) - MOVE_MARGIN);

    const double maxStep = FACING_RATE * dtFactor;
    m_leanX += clampd(targetLeanX - m_leanX, -maxStep, maxStep);
    m_leanY += clampd(targetLeanY - m_leanY, -maxStep, maxStep);
}

void CharacterManager::updatePlayerEyes(double dtFactor, double mouseX, double mouseY)
{
    const double dx = mouseX - m_x;
    const double dy = mouseY - m_y;
    const double dist = std::hypot(dx, dy);

    double targetX = 0.0;
    double targetY = 0.0;
    if (dist > 1.0) {
        targetX = dx / dist;
        targetY = dy / dist;
    }

    const double maxStep = EYE_TRACK_RATE * dtFactor;
    m_eyeX += clampd(targetX - m_eyeX, -maxStep, maxStep);
    m_eyeY += clampd(targetY - m_eyeY, -maxStep, maxStep);
}

void CharacterManager::updateGait(double dtFactor)
{
    const bool resting = !m_isMoving && !m_hopActive;

    const double target = m_isMoving ? 1.0 : 0.0;
    const double k = std::min(1.0, dtFactor * BLEND_RATE);
    m_moveBlend += (target - m_moveBlend) * k;

    if (!resting) {
        if (m_isMoving) {
            m_runPhase += RUN_SPEED * dtFactor;
            if (m_runPhase >= TWO_PI)
                m_runPhase -= TWO_PI;
        }

        m_breathPhase += BREATH_FREQ * dtFactor;
        if (m_breathPhase >= TWO_PI)
            m_breathPhase -= TWO_PI;

        if (m_hopActive) {
            const double at = clampd(m_hopT / HOP_DURATION, 0.0, 1.0);
            m_liftV = std::cos(at * TWO_PI * 0.5)
                      * (TWO_PI * 0.5 * HOP_HEIGHT / HOP_DURATION) * m_moveBlend;
            m_hopT += dtFactor;
            if (m_hopT >= HOP_DURATION) {
                m_hopActive = false;
                m_squashT = 0.0;
            }
        } else {
            m_liftV = 0.0;
        }

        if (m_squashT < WOBBLE_LIFETIME)
            m_squashT += dtFactor;
    } else {
        m_liftV = 0.0;
        if (m_squashT < WOBBLE_LIFETIME)
            m_squashT += dtFactor;
        else
            m_squashT = WOBBLE_LIFETIME;
    }
}

void CharacterManager::update(double dtFactor, double mouseX, double mouseY)
{
    if (m_lastDtFactor != dtFactor) {
        m_jellyDampFactor = std::pow(JELLY_DAMP, dtFactor);
        m_knockDragFactor = std::pow(OCTO_KNOCK_DRAG, dtFactor);
        m_lastDtFactor = dtFactor;
    }

    updateEntrance(dtFactor);
    if (m_enterState != EnterActive) {
        updateGait(dtFactor);
        updateOctopi(dtFactor);
        return;
    }
    updateMotion(dtFactor, mouseX, mouseY);
    updatePlayerEyes(dtFactor, mouseX, mouseY);
    updateGait(dtFactor);
    updateOctopi(dtFactor);
}

void CharacterManager::onMusicBeat()
{
    if (m_dead || m_hopActive || !m_isMoving || m_enterState != EnterActive)
        return;
    m_hopActive = true;
    m_hopT = 0.0;
}

bool CharacterManager::consumeLanded()
{
    if (!m_landedEvent)
        return false;
    m_landedEvent = false;
    return true;
}

void CharacterManager::updateOctopi(double dtFactor)
{
    m_spawnTimer -= dtFactor / 60.0;
    if (m_spawnTimer <= 0.0) {
        spawn();
        m_spawnTimer += OCTO_SPAWN_RATE;
    }

    for (Octopus &o : m_octopi) {
        if (o.knocked) {
            o.jumpAngle += OCTO_JUMP_SPEED * dtFactor;
            o.jellyPhase += JELLY_HIT_FREQ * dtFactor;
            o.jellyAmp *= m_jellyDampFactor;
            o.jellyAmp = std::min(o.jellyAmp, JELLY_MAX_AMP);
            if (o.jellyAmp < JELLY_IDLE_AMP)
                o.jellyAmp = JELLY_IDLE_AMP;

            o.knockVy += OCTO_KNOCK_GRAVITY * dtFactor;
            o.x += o.knockVx * dtFactor;
            o.y += o.knockVy * dtFactor;
            o.knockVx *= m_knockDragFactor;
            o.rotation += o.knockSpin * dtFactor;
            o.vx = o.knockVx;
            o.vy = o.knockVy;
            continue;
        }

        o.jumpAngle += OCTO_JUMP_SPEED * dtFactor;
        o.jellyPhase += JELLY_IDLE_FREQ * dtFactor;
        o.jellyAmp *= m_jellyDampFactor;
        o.jellyAmp = std::min(o.jellyAmp, JELLY_MAX_AMP);
        if (o.jellyAmp < JELLY_IDLE_AMP)
            o.jellyAmp = JELLY_IDLE_AMP;

        const double dx = m_x - o.x;
        const double dy = m_y - o.y;
        const double d = std::sqrt(dx * dx + dy * dy);
        if (d > 0.0) {
            const double nx = dx / d;
            const double ny = dy / d;

            const double step = OCTO_SPEED / d * dtFactor;
            o.x += dx * step;
            o.y += dy * step;

            o.vx = OCTO_SPEED * nx;
            o.vy = OCTO_SPEED * ny;

            const double targetX = (dx > 0.0) ? 1.0 : -1.0;
            const double maxStep = FACING_RATE * dtFactor;
            o.facing += clampd(targetX - o.facing, -maxStep, maxStep);

            const double targetY = clampd(dy / 60.0, -1.0, 1.0);
            o.facingY += clampd(targetY - o.facingY, -maxStep, maxStep);

            const double eyeStep = EYE_TRACK_RATE * dtFactor;
            o.eyeX += clampd(nx - o.eyeX, -eyeStep, eyeStep);
            o.eyeY += clampd(ny - o.eyeY, -eyeStep, eyeStep);

            o.reachPhase += REACH_PHASE_SPEED * dtFactor;
            const double targetReach =
                clampd((REACH_MAX_DIST - d) / (REACH_MAX_DIST - REACH_FULL_DIST),
                       0.0, 1.0);
            const double rStep = REACH_RATE * dtFactor;
            o.reachAmt += clampd(targetReach - o.reachAmt, -rStep, rStep);
        }
    }

    const int n = int(m_octopi.size());

    for (int i = 0; i < n; ++i) {
        if (m_octopi[size_t(i)].knocked)
            continue;
        for (int j = i + 1; j < n; ++j) {
            if (m_octopi[size_t(j)].knocked)
                continue;
            Octopus &o1 = m_octopi[size_t(i)];
            Octopus &o2 = m_octopi[size_t(j)];
            const double dx = o2.x - o1.x;
            const double dy = o2.y - o1.y;
            const double distSq = dx * dx + dy * dy;
            if (distSq >= OCTO_REPULSION_RADIUS * OCTO_REPULSION_RADIUS)
                continue;
            const double dist = std::sqrt(distSq);
            double nx, ny;
            if (dist > 0.0) {
                nx = dx / dist;
                ny = dy / dist;
            } else {
                nx = 1.0;
                ny = 0.0;
            }
            const double force = ((OCTO_REPULSION_RADIUS - dist) / (dist + 0.001))
                                 * OCTO_REPULSION_FORCE_MULT * dtFactor;
            o1.x -= nx * force;
            o1.y -= ny * force;
            o2.x += nx * force;
            o2.y += ny * force;

            if (o1.jellyAmp < JELLY_BUMP_AMP)
                o1.jellyAmp = JELLY_BUMP_AMP;
            if (o2.jellyAmp < JELLY_BUMP_AMP)
                o2.jellyAmp = JELLY_BUMP_AMP;
        }
    }

    m_octopi.erase(std::remove_if(m_octopi.begin(), m_octopi.end(),
                                  [this](const Octopus &o) {
                                      return o.knocked &&
                                             (o.y > double(m_h) + SPRITE_SIZE ||
                                              o.x < -SPRITE_SIZE ||
                                              o.x > double(m_w) + SPRITE_SIZE);
                                  }),
                   m_octopi.end());
}

bool CharacterManager::caughtPlayer() const
{
    if (m_enterState != EnterActive)
        return false;

    const double half = SPRITE_SIZE * 0.5;
    for (const Octopus &o : m_octopi) {
        if (o.knocked)
            continue;
        if (m_x > o.x - half && m_x < o.x + half &&
            m_y > o.y - half && m_y < o.y + half)
            return true;
    }
    return false;
}

int CharacterManager::count() const
{
    return int(m_octopi.size());
}

int CharacterManager::knockByRect(double x, double y, double w, double h,
                                  std::vector<QPointF> &centers)
{
    QRandomGenerator *rng = QRandomGenerator::global();
    const double half = SPRITE_SIZE * 0.5;
    int knocked = 0;
    for (Octopus &o : m_octopi) {
        if (o.knocked)
            continue;
        if (x < o.x + half && x + w > o.x - half &&
            y < o.y + half && y + h > o.y - half) {
            o.knocked = true;
            const double dir = (o.x < x + w * 0.5) ? -1.0 : 1.0;
            o.knockVx = dir * (OCTO_KNOCK_VX_MIN +
                               rng->generateDouble() *
                                   (OCTO_KNOCK_VX_MAX - OCTO_KNOCK_VX_MIN));
            o.knockVy = OCTO_KNOCK_VY_MIN +
                        rng->generateDouble() *
                            (OCTO_KNOCK_VY_MAX - OCTO_KNOCK_VY_MIN);
            o.y -= 10.0;
            o.rotation = 0.0;
            o.knockSpin = (dir > 0.0 ? 1.0 : -1.0) *
                          (OCTO_KNOCK_SPIN_MIN +
                           rng->generateDouble() *
                               (OCTO_KNOCK_SPIN_MAX - OCTO_KNOCK_SPIN_MIN));
            o.jellyPhase = 0.0;
            o.jellyAmp = JELLY_HIT_AMP;
            o.reachAmt = 0.0;
            centers.emplace_back(o.x, o.y);
            ++knocked;
        }
    }
    return knocked;
}

double CharacterManager::playerEffY() const
{
    return m_y + ((m_enterState == EnterFall) ? m_fallY : 0.0);
}

double CharacterManager::octoEffY(const Octopus &o) const
{
    return o.y + std::sin(o.jumpAngle) * OCTO_JUMP_RANGE;
}

void CharacterManager::drawShadows(QPainter &p) const
{
    p.setPen(Qt::NoPen);

    if (m_enterState != EnterWait) {
        const double runBob = std::sin(m_runPhase) * RUN_BOB * m_moveBlend;
        double hop = 0.0;
        if (m_hopActive) {
            const double at = clampd(m_hopT / HOP_DURATION, 0.0, 1.0);
            hop = std::sin(at * TWO_PI * 0.5) * HOP_HEIGHT;
        }
        double shadowShrink = 1.0;
        double shadowAlpha = 80.0;
        if (m_enterState == EnterFall) {
            const double start = m_y + SPRITE_SIZE;
            const double prog = clampd(1.0 + m_fallY / start, 0.0, 1.0);
            shadowShrink = 0.45 + 0.55 * prog;
            shadowAlpha *= 0.25 + 0.75 * prog;
        } else {
            const double air = (hop + std::abs(runBob)) / HOP_HEIGHT;
            shadowShrink = clampd(1.0 - air * 0.22, 0.72, 1.0);
        }
        p.setBrush(QColor(0, 0, 0, int(double(shadowAlpha) * (1.0 - 0.5 * m_darkness))));
        p.drawEllipse(QPointF(m_x, m_y + SHADOW_Y_OFF),
                      SHADOW_RX * shadowShrink, SHADOW_RY * shadowShrink);
    }

    p.setBrush(QColor(0, 0, 0, m_shadowAlpha));
    for (const Octopus &o : m_octopi) {
        if (o.knocked)
            continue;
        p.drawEllipse(QPointF(o.x, o.y + SPRITE_SIZE * 0.5),
                      SPRITE_SIZE * 0.375, SPRITE_SIZE * 0.15);
    }
}

void CharacterManager::draw(QPainter &p) const
{
    p.setRenderHints(QPainter::Antialiasing
                         | QPainter::SmoothPixmapTransform,
                     true);

    drawShadows(p);

    m_drawEntries.clear();
    for (size_t i = 0; i < m_octopi.size(); ++i)
        m_drawEntries.push_back({octoEffY(m_octopi[i]), false, i});
    if (m_enterState != EnterWait)
        m_drawEntries.push_back({playerEffY(), true, 0});

    std::stable_sort(m_drawEntries.begin(), m_drawEntries.end(),
                     [](const DrawEntry &a, const DrawEntry &b) {
                         return a.effY < b.effY;
                     });

    for (const DrawEntry &e : m_drawEntries) {
        if (e.isPlayer)
            drawPlayer(p);
        else
            drawOctopus(p, m_octopi[e.index]);
    }
}

void CharacterManager::drawOctopus(QPainter &p, const Octopus &o) const
{
    const double joff = std::sin(o.jumpAngle) * OCTO_JUMP_RANGE;
    const double wob = std::cos(o.jellyPhase) * o.jellyAmp;

    p.save();
    p.translate(o.x, o.y + joff);
    p.scale(1.0 + wob, 1.0 - wob);
    if (o.knocked)
        p.rotate(o.rotation);
    else
        p.rotate(o.facing * LEAN_MAX_DEG);

    const double skinY = o.facingY * OCTO_SKIN_SHIFT_Y;
    const double dy = o.facingY * OCTO_FACE_SHIFT_Y;

    Leg legs[kTentacleCount];
    buildOctopusLegs(o, legs);
    drawTentacles(p, m_octoMain, m_octoTip, legs);
    drawBodyDome(p, skinY, m_octoMain, m_octoLight, m_octoDark);

    drawFace(p, o.facing, dy,
             o.eyeX * PUPIL_SHIFT_X,
             -10.0 + dy + PUPIL_BASE_Y + o.eyeY * PUPIL_SHIFT_Y,
             m_octoBlush, o.knocked, false, 1.0);

    p.restore();
}

void CharacterManager::drawPlayer(QPainter &p) const
{
    const bool active = (m_enterState == EnterActive);
    const bool falling = (m_enterState == EnterFall);
    const bool resting = !m_isMoving && !m_hopActive;
    const double runBob = std::sin(m_runPhase) * RUN_BOB * m_moveBlend;

    double hop = 0.0;
    double push = 0.0;
    double trail = 0.0;
    if (m_hopActive) {
        const double at = clampd(m_hopT / HOP_DURATION, 0.0, 1.0);
        hop = std::sin(at * TWO_PI * 0.5) * HOP_HEIGHT;
        push = (at < 0.35) ? (1.0 - smoother(at / 0.35)) : 0.0;
        trail = std::sin(at * TWO_PI * 0.5);
    }

    double wobble = 0.0;
    if (m_squashT < WOBBLE_LIFETIME) {
        const double onset = smoother(m_squashT / WOBBLE_ONSET);
        wobble = WOBBLE_AMP * std::exp(-m_squashT * WOBBLE_DAMP)
                 * (-std::sin(m_squashT * WOBBLE_FREQ)) * onset;
    }

    double bodySquash = 0.0;
    if (falling) {
        bodySquash = 0.0;
    } else if (active && !resting) {
        bodySquash = wobble - TAKEOFF_STRETCH * push
                     + BREATH_AMP * std::sin(m_breathPhase);
    } else {
        bodySquash = wobble;
    }

    const double sy = 1.0 + bodySquash;
    const double sx = 1.0 - bodySquash * 0.55;
    const double yFix = BODY_ANCHOR_Y * (1.0 - sy);
    const double fallOff = falling ? m_fallY : 0.0;

    p.save();
    p.translate(m_x, m_y + fallOff - hop - runBob * 0.5 + yFix);
    p.scale(sx, sy);
    p.rotate(m_leanX * LEAN_MAX_DEG + m_leanY * LEAN_VERT_DEG);

    Leg legs[kTentacleCount];
    buildPlayerLegs(push, trail, legs);
    drawTentacles(p, m_playerMain, m_playerTip, legs);
    drawBodyDome(p, m_leanY * PLAYER_SKIN_SHIFT_Y + bodySquash * 4.0,
                 m_playerMain, m_playerLight, m_playerDark);

    const double eyesOpen = falling ? 0.0 : (active ? 1.0 : m_eyesOpen);
    const double dy = m_leanY * PLAYER_FACE_SHIFT_Y;
    drawFace(p, m_leanX, dy,
             m_eyeX * PUPIL_SHIFT_X,
             -10.0 + dy + PUPIL_BASE_Y + m_eyeY * PUPIL_SHIFT_Y,
             m_playerBlush, m_dead, m_dead, eyesOpen);

    p.restore();
}

void CharacterManager::buildPlayerLegs(double push, double trail, Leg *legs) const
{
    const double life = (m_enterState == EnterActive) ? m_moveBlend : 0.0;
    const double sway = TENTACLE_SWAY * life;
    const double shift = m_leanX * TENTACLE_SHIFT;
    const double waveT = m_runPhase * 2.0;
    const double spread = PUSH_SPREAD * push;
    const double dive = PUSH_DOWN * push - TRAIL_LIFT * trail;

    for (int i = 0; i < kTentacleCount; ++i) {
        const double t = double(i) / double(kTentacleCount - 1);
        const double baseX = -22.0 + t * TENTACLE_BASE_SPAN;
        const double side = (baseX < 0.0) ? -1.0 : 1.0;

        const double tipX = baseX
                            + std::sin(waveT + double(i) * 0.9) * sway
                            + shift
                            + side * spread;
        const double tipY = TENTACLE_TIP_Y
                            + std::cos(waveT * 1.3 + double(i) * 1.7)
                                  * TENTACLE_WAVE_Y * life
                            + dive;

        Leg &leg = legs[i];
        leg.baseX = baseX;
        leg.tipX = tipX;
        leg.tipY = tipY;
        leg.c1X = baseX + (tipX - baseX) / 3.0;
        leg.c1Y = 3.0 + (tipY - 3.0) / 3.0;
        leg.c2X = baseX + (tipX - baseX) * 2.0 / 3.0;
        leg.c2Y = 3.0 + (tipY - 3.0) * 2.0 / 3.0;
    }
}

void CharacterManager::buildOctopusLegs(const Octopus &o, Leg *legs) const
{
    const double waveT = o.jumpAngle * 2.0
                         + (o.knocked ? o.rotation * 0.05 : 0.0);
    const double swayAmp = (o.knocked ? 10.0 : 5.5);
    const double shift = o.facing * TENTACLE_SHIFT;

    double dirX = 0.0;
    double dirY = 0.0;
    double reach = 0.0;
    if (!o.knocked && o.reachAmt > 0.001) {
        const double dx = m_x - o.x;
        const double dy = m_y - o.y;
        const double d = std::hypot(dx, dy);
        if (d > 1.0) {
            dirX = dx / d;
            dirY = dy / d;
            reach = o.reachAmt;
        }
    }

    for (int i = 0; i < kTentacleCount; ++i) {
        const double t = double(i) / double(kTentacleCount - 1);
        const double baseX = -22.0 + t * TENTACLE_BASE_SPAN;
        const double side = (baseX < 0.0) ? -1.0 : 1.0;
        const double tipX0 = baseX
                             + std::sin(waveT + double(i) * 0.9) * swayAmp
                             + shift;
        const double tipY0 = TENTACLE_TIP_Y
                             + std::cos(waveT * 1.3 + double(i) * 1.7) * 3.5;
        const double curl = std::sin(waveT * 0.8 + double(i) * 2.1) * 4.5;

        double tipX = tipX0;
        double tipY = tipY0;
        double c2X = tipX0 - 4.0 + curl;
        double c2Y = tipY0 - 8.0;

        if (reach > 0.001) {
            const double nearF = clampd(0.5 + 0.5 * side * dirX, 0.0, 1.0);
            const double pulse = 0.55
                                 + 0.45 * std::sin(o.reachPhase
                                                   + double(i) * 1.1
                                                   + o.seed * 0.7);
            const double len = REACH_LEN * reach * nearF * pulse;
            tipX += dirX * len;
            tipY += dirY * len * 0.8;
            c2X += dirX * len * 0.45;
            c2Y += dirY * len * 0.3;
        }

        Leg &leg = legs[i];
        leg.baseX = baseX;
        leg.c1X = baseX - 2.0 + curl * 0.3;
        leg.c1Y = 13.0;
        leg.c2X = c2X;
        leg.c2Y = c2Y;
        leg.tipX = tipX + curl * 0.5;
        leg.tipY = tipY;
    }
}

void CharacterManager::drawTentacles(QPainter &p, const QColor &stroke,
                                     const QColor &tip, const Leg *legs) const
{
    p.setPen(QPen(stroke, 6.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    QPainterPath paths;
    for (int i = 0; i < kTentacleCount; ++i) {
        const Leg &leg = legs[i];
        paths.moveTo(leg.baseX, 3.0);
        paths.cubicTo(leg.c1X, leg.c1Y, leg.c2X, leg.c2Y, leg.tipX, leg.tipY);
    }
    p.drawPath(paths);

    QPainterPath tips;
    for (int i = 0; i < kTentacleCount; ++i)
        tips.addEllipse(QPointF(legs[i].tipX, legs[i].tipY), 1.8, 1.8);
    p.setPen(Qt::NoPen);
    p.setBrush(tip);
    p.drawPath(tips);
}

void CharacterManager::drawBodyDome(QPainter &p, double skinY, const QColor &main,
                                    const QColor &light, const QColor &dark) const
{
    p.setPen(Qt::NoPen);
    p.save();
    p.translate(0.0, skinY);
    p.setBrush(main);
    p.drawPath(bodyDomePath());
    p.setBrush(light);
    p.drawEllipse(QPointF(0.0, 2.0), 16.0, 6.5);
    p.setBrush(dark);
    p.drawEllipse(QPointF(-13.0, -17.0), 2.6, 2.6);
    p.drawEllipse(QPointF(9.5, -19.0), 2.1, 2.1);
    p.drawEllipse(QPointF(16.5, -8.0), 1.8, 1.8);
    p.drawEllipse(QPointF(-18.5, -7.0), 1.7, 1.7);
    p.restore();
}

void CharacterManager::drawFace(QPainter &p, double leanX, double dy,
                                double pupilX, double pupilY,
                                const QColor &blush, bool hurt,
                                bool frown, double eyesOpen) const
{
    const double eyeY = -10.0 + dy;

    p.setPen(Qt::NoPen);
    p.setBrush(blush);
    p.drawEllipse(QPointF(-17.5 + leanX * BLUSH_SHIFT, -2.0 + dy), 3.6, 2.2);
    p.drawEllipse(QPointF(17.5 + leanX * BLUSH_SHIFT, -2.0 + dy), 3.6, 2.2);

    if (hurt) {
        p.setPen(QPen(EYE_DARK, 2.4, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(Qt::NoBrush);
        for (int side = -1; side <= 1; side += 2) {
            const double ex = side * EYE_DX;
            p.drawLine(QPointF(ex - 2.9, eyeY - 2.9), QPointF(ex + 2.9, eyeY + 2.9));
            p.drawLine(QPointF(ex - 2.9, eyeY + 2.9), QPointF(ex + 2.9, eyeY - 2.9));
        }
        if (frown) {
            QPainterPath mouth;
            mouth.moveTo(-4.0 + leanX * SMILE_SHIFT, 2.0 + dy);
            mouth.quadTo(leanX * SMILE_SHIFT, -2.0 + dy,
                         4.0 + leanX * SMILE_SHIFT, 2.0 + dy);
            p.drawPath(mouth);
        }
        return;
    }

    if (eyesOpen < 0.12) {
        p.setPen(QPen(EYE_DARK, 2.2, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(Qt::NoBrush);
        QPainterPath closed;
        for (int side = -1; side <= 1; side += 2) {
            const double ex = side * EYE_DX;
            closed.moveTo(ex - 4.4, eyeY + 0.4);
            closed.quadTo(ex, eyeY + 2.9, ex + 4.4, eyeY + 0.4);
        }
        p.drawPath(closed);
        QPainterPath mouth;
        mouth.moveTo(-2.4 + leanX * SMILE_SHIFT, 1.8 + dy);
        mouth.lineTo(2.4 + leanX * SMILE_SHIFT, 1.8 + dy);
        p.drawPath(mouth);
        return;
    }

    const double open = clampd(eyesOpen, 0.0, 1.0);
    const double ry = EYE_RY * (0.12 + 0.88 * open);
    const double relPupilY = pupilY - eyeY;

    p.setBrush(m_eyeWhite);
    p.drawEllipse(QPointF(-EYE_DX, eyeY), EYE_RX, ry);
    p.drawEllipse(QPointF(EYE_DX, eyeY), EYE_RX, ry);

    p.save();
    p.translate(0.0, eyeY);
    if (open >= 0.999) {
        p.setClipPath(eyeClipPath());
    } else {
        QPainterPath clip;
        clip.addEllipse(QPointF(-EYE_DX, 0.0), EYE_RX, ry);
        clip.addEllipse(QPointF(EYE_DX, 0.0), EYE_RX, ry);
        p.setClipPath(clip);
    }
    p.setBrush(EYE_DARK);
    p.drawEllipse(QPointF(-EYE_DX + pupilX, relPupilY), 2.9, 3.3 * open);
    p.drawEllipse(QPointF(EYE_DX + pupilX, relPupilY), 2.9, 3.3 * open);
    p.setBrush(m_eyeWhite);
    p.drawEllipse(QPointF(-EYE_DX + pupilX - 0.9, relPupilY - 0.9), 1.0, 1.0);
    p.drawEllipse(QPointF(EYE_DX + pupilX - 0.9, relPupilY - 0.9), 1.0, 1.0);
    p.restore();

    p.setPen(QPen(EYE_DARK, 1.8, Qt::SolidLine, Qt::RoundCap));
    p.setBrush(Qt::NoBrush);
    QPainterPath smile;
    smile.moveTo(-4.0 + leanX * SMILE_SHIFT, 0.5 + dy);
    smile.quadTo(leanX * SMILE_SHIFT, 4.0 + dy,
                 4.0 + leanX * SMILE_SHIFT, 0.5 + dy);
    p.drawPath(smile);
}

void CharacterManager::appendWake(std::vector<Wake> &out) const
{
    Wake w;
    w.x = m_x;
    w.y = m_y;
    w.vx = m_vx;
    w.vy = m_vy - m_liftV * 0.6;
    w.speed = std::hypot(m_vx, m_vy) + std::abs(m_liftV) * 0.6;
    out.push_back(w);

    for (const Octopus &o : m_octopi) {
        w.x = o.x;
        w.y = octoEffY(o);
        w.vx = o.vx;
        w.vy = o.vy;
        w.speed = std::hypot(o.vx, o.vy);
        out.push_back(w);
    }
}
