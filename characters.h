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
        int seed = 0;
        bool knocked = false;
        double knockVx = 0.0;
        double knockVy = 0.0;
        double knockSpin = 0.0;
        double rotation = 0.0;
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

    int m_w = 0;
    int m_h = 0;
    int m_maxCount = 40;
    std::vector<Octopus> m_octopi;
    double m_spawnTimer = 0.0;
    unsigned m_totalSpawns = 0;

    double m_darkness = 0.0;
    double m_warmth = 0.0;

    double m_x = 640.0;
    double m_y = 600.0;
    double m_startX = 640.0;
    double m_startY = 600.0;
    double m_speed = 4.0;
    double m_stopRadius = 45.0;
    bool m_dead = false;

    bool m_isMoving = false;
    double m_moveBlend = 0.0;
    double m_runPhase = 0.0;
    bool m_hopActive = false;
    double m_hopT = 0.0;
    double m_squashT = 999.0;
    double m_breathPhase = 0.0;
    double m_leanX = 0.0;
    double m_leanY = 0.0;
    double m_eyeX = 0.0;
    double m_eyeY = 0.0;

    EnterState m_enterState = EnterWait;
    double m_enterTimer = 0.0;
    double m_fallY = 0.0;
    double m_fallVy = 0.0;
    double m_eyesOpen = 0.0;
    double m_lookDir = 0.0;
    bool m_landedEvent = false;

    double m_lastDtFactor = -1.0;
    double m_jellyDampFactor = 1.0;
    double m_knockDragFactor = 1.0;

    double m_vx = 0.0;
    double m_vy = 0.0;
    double m_liftV = 0.0;

    mutable std::vector<DrawEntry> m_drawEntries;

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
    int m_shadowAlpha = 80;
};
