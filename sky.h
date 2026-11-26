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

#include <QBrush>
#include <QColor>
#include <QGuiApplication>
#include <QImage>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QRandomGenerator>
#include <QScreen>
#include <algorithm>
#include <cmath>
#include <map>
#include <vector>

#include "game_core.h"

constexpr double SKY_DAY_CYCLE_SECONDS = 120.0;

struct Sparkle {
    double angle;
    double dist;
    double phase;
    double speed;
    double size;
};

namespace {

double randRange(QRandomGenerator *rnd, double lo, double hi)
{
    return lo + (hi - lo) * rnd->generateDouble();
}

QColor mixc(int r1, int g1, int b1, int r2, int g2, int b2, double w)
{
    return QColor(int(r1 + (r2 - r1) * w),
                  int(g1 + (g2 - g1) * w),
                  int(b1 + (b2 - b1) * w));
}

QColor withAlpha(const QColor &c, int a)
{
    QColor t = c;
    t.setAlpha(a < 0 ? 0 : a);
    return t;
}

QColor warmc(const QColor &c, double w)
{
    const int tr = std::min(255, c.red() + 10);
    const int tg = int(c.green() * 0.80);
    const int tb = int(c.blue() * 0.55);
    return QColor(int(c.red() + (tr - c.red()) * w),
                  int(c.green() + (tg - c.green()) * w),
                  int(c.blue() + (tb - c.blue()) * w),
                  c.alpha());
}

const QPainterPath &unitStarPath()
{
    static const QPainterPath path = []() {
        QPainterPath p;
        for (int i = 0; i < 8; ++i) {
            double a = i * (M_PI / 4.0);
            double rad = (i % 2 == 0) ? 1.0 : 0.28;
            double px = std::cos(a) * rad;
            double py = std::sin(a) * rad;
            if (i == 0)
                p.moveTo(px, py);
            else
                p.lineTo(px, py);
        }
        p.closeSubpath();
        return p;
    }();
    return path;
}

QPainterPath makeCrossPath(double innerRatio)
{
    const double k = 0.70710678;
    QPainterPath p;
    p.moveTo(0.0, -1.0);
    p.lineTo(k * innerRatio, -k * innerRatio);
    p.lineTo(1.0, 0.0);
    p.lineTo(k * innerRatio, k * innerRatio);
    p.lineTo(0.0, 1.0);
    p.lineTo(-k * innerRatio, k * innerRatio);
    p.lineTo(-1.0, 0.0);
    p.lineTo(-k * innerRatio, -k * innerRatio);
    p.closeSubpath();
    return p;
}

const QColor STAR_COLORS[] = {
    QColor(255, 255, 255),
    QColor(200, 220, 255),
    QColor(255, 245, 230),
    QColor(220, 230, 255),
    QColor(255, 250, 240),
};
const int STAR_COLOR_COUNT = 5;

struct StarBrushes {
    QBrush glow[STAR_COLOR_COUNT];
    QBrush core[STAR_COLOR_COUNT];
};

const StarBrushes &starBrushes()
{
    static const StarBrushes b = []() {
        StarBrushes x;
        for (int i = 0; i < STAR_COLOR_COUNT; ++i) {
            const QColor &c = STAR_COLORS[i];
            QRadialGradient g(0.0, 0.0, 1.0);
            g.setColorAt(0.0, c);
            g.setColorAt(1.0, withAlpha(c, 0));
            x.glow[i] = QBrush(g);
            QRadialGradient s(0.0, 0.0, 1.0);
            s.setColorAt(0.0, QColor(255, 255, 255, 255));
            s.setColorAt(0.25, c);
            s.setColorAt(1.0, withAlpha(c, 0));
            x.core[i] = QBrush(s);
        }
        return x;
    }();
    return b;
}

} // namespace

class StarRenderer
{
public:
    explicit StarRenderer(int width = 1280,
                          int gameAreaHeight = 720,
                          int starCount = 25,
                          double starSpeedMin = 0.02,
                          double starSpeedMax = 0.08,
                          double starMinDist = 28.0);

    void update(double dtFactor);
    void draw(QPainter &p, double alphaScale) const;
    void configure(int width, int gameAreaHeight,
                   int starCount, double starSpeedMin,
                   double starSpeedMax, double starMinDist);

private:
    struct Star {
        double x;
        double y;
        double size;
        double phase;
        double speed;
        double baseAlpha;
        int    colorIdx;
        bool   small;
    };

    void initStars();

    int    m_width;
    int    m_gameAreaHeight;
    int    m_starCount;
    double m_starSpeedMin;
    double m_starSpeedMax;
    double m_starMinDist;

    QPainterPath m_smallStarPath;
    QPainterPath m_bigStarPath;

    std::vector<Star> m_stars;
};

inline StarRenderer::StarRenderer(int width, int gameAreaHeight,
                                  int starCount, double starSpeedMin,
                                  double starSpeedMax, double starMinDist)
    : m_width(width)
    , m_gameAreaHeight(gameAreaHeight)
    , m_starCount(starCount)
    , m_starSpeedMin(starSpeedMin)
    , m_starSpeedMax(starSpeedMax)
    , m_starMinDist(starMinDist)
{
    m_smallStarPath = makeCrossPath(0.075);
    m_bigStarPath = makeCrossPath(0.35 / 3.0);
    initStars();
}

inline void StarRenderer::configure(int width, int gameAreaHeight,
                                    int starCount, double starSpeedMin,
                                    double starSpeedMax, double starMinDist)
{
    m_width = width;
    m_gameAreaHeight = gameAreaHeight;
    m_starCount = starCount;
    m_starSpeedMin = starSpeedMin;
    m_starSpeedMax = starSpeedMax;
    m_starMinDist = starMinDist;
    initStars();
}

inline void StarRenderer::initStars()
{
    QRandomGenerator *rnd = QRandomGenerator::global();
    m_stars.clear();
    int placed = 0;
    int attempts = 0;
    while (placed < m_starCount && attempts < m_starCount * 30) {
        ++attempts;
        double sx = randRange(rnd, 0.0, double(m_width));
        double sy = randRange(rnd, 0.0, m_gameAreaHeight * 0.55);
        bool ok = true;
        for (const Star &s : m_stars) {
            if (std::hypot(sx - s.x, sy - s.y) < m_starMinDist) {
                ok = false;
                break;
            }
        }
        if (!ok)
            continue;

        Star st;
        st.x = sx;
        st.y = sy;
        st.small = rnd->bounded(100) < 45;
        if (st.small)
            st.size = randRange(rnd, 1.5, 2.5);
        else
            st.size = randRange(rnd, 0.8, 1.5);
        st.phase = randRange(rnd, 0.0, 2.0 * M_PI);
        st.speed = randRange(rnd, m_starSpeedMin, m_starSpeedMax);
        st.colorIdx = rnd->bounded(STAR_COLOR_COUNT);
        st.baseAlpha = randRange(rnd, 0.5, 1.0);
        m_stars.push_back(st);
        ++placed;
    }
}

inline void StarRenderer::update(double dtFactor)
{
    for (Star &s : m_stars)
        s.phase += s.speed * dtFactor;
}

inline void StarRenderer::draw(QPainter &p, double alphaScale) const
{
    if (alphaScale <= 0.001)
        return;

    const StarBrushes &br = starBrushes();
    p.save();
    p.setPen(Qt::NoPen);
    for (const Star &s : m_stars) {
        const double twinkle = (std::sin(s.phase) + 1.0) * 0.5;
        if (twinkle < 0.08)
            continue;
        const double alpha = twinkle * s.baseAlpha * alphaScale;
        if (alpha <= 0.0)
            continue;

        const double size = s.size * (0.7 + twinkle * 0.3);
        const double outerR = s.small ? size * 4.0 : size * 3.0;
        const double glowR = s.small ? outerR * 1.4 : outerR * 1.3;

        p.save();
        p.translate(s.x, s.y);
        p.scale(glowR, glowR);
        p.setOpacity(alpha * 0.25);
        p.setBrush(br.glow[s.colorIdx]);
        p.drawEllipse(QPointF(0.0, 0.0), 1.0, 1.0);
        p.scale(outerR / glowR, outerR / glowR);
        p.setOpacity(std::clamp(alpha + 40.0 / 255.0, 0.0, 1.0));
        p.setBrush(br.core[s.colorIdx]);
        p.drawPath(s.small ? m_smallStarPath : m_bigStarPath);
        p.restore();
    }
    p.restore();
}

class SunRenderer
{
public:
    explicit SunRenderer(double r = 42.0,
                         int rayCount = 10,
                         double rayLenMin = 18.0,
                         double rayLenMax = 38.0,
                         double rayWidth = 5.0,
                         int sparkleCount = 6,
                         double rotationSpeed = 0.005,
                         double pulseSpeed = 0.04);

    void update(double dtFactor);
    void draw(QPainter &p, double cx, double cy, double warmth = 0.0) const;
    void primeFrame() const {}

private:
    struct SparkleState {
        double angle;
        double dist;
        double phase;
        double speed;
        double size;
        double drift;
    };

    void initSparkles();

    QPainterPath rayPath(double innerR, double outerR, double halfW) const;
    void drawRay(QPainter &p, double innerR, double outerR,
                 double halfW, double rp, double w) const;

    double m_r;
    int    m_rayCount;
    double m_rayLenMin;
    double m_rayLenMax;
    double m_rayWidth;
    int    m_sparkleCount;
    double m_rotationSpeed;
    double m_pulseSpeed;

    double m_rayAngle = 0.0;
    double m_pulsePhase = 0.0;

    std::vector<SparkleState> m_sparkles;
};

inline SunRenderer::SunRenderer(double r, int rayCount,
                                double rayLenMin, double rayLenMax,
                                double rayWidth, int sparkleCount,
                                double rotationSpeed, double pulseSpeed)
    : m_r(r)
    , m_rayCount(rayCount)
    , m_rayLenMin(rayLenMin)
    , m_rayLenMax(rayLenMax)
    , m_rayWidth(rayWidth)
    , m_sparkleCount(sparkleCount)
    , m_rotationSpeed(rotationSpeed)
    , m_pulseSpeed(pulseSpeed)
{
    initSparkles();
}

inline void SunRenderer::initSparkles()
{
    QRandomGenerator *rnd = QRandomGenerator::global();
    m_sparkles.clear();
    m_sparkles.reserve(size_t(m_sparkleCount));
    for (int i = 0; i < m_sparkleCount; ++i) {
        SparkleState sp;
        sp.angle = randRange(rnd, 0.0, 2.0 * M_PI);
        sp.dist  = randRange(rnd, m_r + 15.0, m_r + 50.0);
        sp.phase = randRange(rnd, 0.0, 2.0 * M_PI);
        sp.speed = randRange(rnd, 0.02, 0.06);
        sp.size  = randRange(rnd, 2.0, 5.0);
        sp.drift = randRange(rnd, -0.003, 0.003);
        m_sparkles.push_back(sp);
    }
}

inline void SunRenderer::update(double dtFactor)
{
    m_rayAngle += m_rotationSpeed * dtFactor;
    m_pulsePhase += m_pulseSpeed * dtFactor;
    for (SparkleState &sp : m_sparkles) {
        sp.phase += sp.speed * dtFactor;
        sp.angle += sp.drift * dtFactor;
    }
}

inline QPainterPath SunRenderer::rayPath(double innerR, double outerR,
                                         double halfW) const
{
    QPainterPath path;
    path.moveTo(innerR, -halfW);
    path.cubicTo(innerR + (outerR - innerR) * 0.4, -halfW * 1.3,
                 innerR + (outerR - innerR) * 0.7, -halfW * 0.15,
                 outerR, 0.0);
    path.cubicTo(innerR + (outerR - innerR) * 0.7, halfW * 0.15,
                 innerR + (outerR - innerR) * 0.4, halfW * 1.3,
                 innerR, halfW);
    path.closeSubpath();
    return path;
}

inline void SunRenderer::drawRay(QPainter &p, double innerR, double outerR,
                                 double halfW, double rp, double w) const
{
    const QPainterPath path = rayPath(innerR, outerR, halfW);

    const int bright = 160 + int(rp * 80.0);
    QLinearGradient bodyGrad(innerR, 0.0, outerR, 0.0);
    bodyGrad.setColorAt(0.0, withAlpha(warmc(QColor(255, 250, 200), w), bright));
    bodyGrad.setColorAt(0.3, withAlpha(warmc(QColor(255, 245, 180), w), bright));
    bodyGrad.setColorAt(0.7, withAlpha(warmc(QColor(255, 235, 150), w),
                                       int(bright * 0.6)));
    bodyGrad.setColorAt(1.0, withAlpha(warmc(QColor(255, 225, 120), w), 0));
    p.setPen(Qt::NoPen);
    p.setBrush(bodyGrad);
    p.drawPath(path);

    QLinearGradient edgeGrad(innerR, -halfW, innerR, halfW);
    edgeGrad.setColorAt(0.0, QColor(255, 255, 230, 0));
    edgeGrad.setColorAt(0.5, QColor(255, 255, 240, 100 + int(rp * 60.0)));
    edgeGrad.setColorAt(1.0, QColor(255, 255, 230, 0));
    p.setBrush(edgeGrad);
    p.setCompositionMode(QPainter::CompositionMode_Plus);
    p.drawPath(path);
    p.setCompositionMode(QPainter::CompositionMode_SourceOver);
}

inline void SunRenderer::draw(QPainter &p, double cx, double cy,
                              double warmth) const
{
    const double w = std::clamp(warmth, 0.0, 1.0);
    const double pulse = (std::sin(m_pulsePhase) + 1.0) * 0.5;
    const double breath = 1.0 + pulse * 0.06;
    const double sizeBoost = 1.0 + 0.18 * w;
    const double r = m_r * breath * sizeBoost;

    p.setPen(Qt::NoPen);

    const double glowR[3] = { r + 80.0 + pulse * 16.0,
                             r + 50.0 + pulse * 10.0,
                             r + 22.0 + pulse * 5.0 };
    const int glowIn[3][4] = { { 255, 250, 210,  90 },
                              { 255, 248, 200, 140 },
                              { 255, 245, 180, 200 } };
    const int glowOut[3][3] = { { 255, 235, 140 },
                               { 255, 225, 120 },
                               { 255, 215, 100 } };

    for (int i = 0; i < 3; ++i) {
        QRadialGradient g(cx, cy, glowR[i]);
        g.setColorAt(0.0, warmc(QColor(glowIn[i][0], glowIn[i][1],
                                       glowIn[i][2], glowIn[i][3]), w));
        g.setColorAt(1.0, warmc(QColor(glowOut[i][0], glowOut[i][1],
                                       glowOut[i][2], 0), w));
        p.setBrush(g);
        p.drawEllipse(QPointF(cx, cy), glowR[i], glowR[i]);
    }

    p.save();
    p.translate(cx, cy);
    p.rotate(qRadiansToDegrees(m_rayAngle));
    const double step = 360.0 / double(m_rayCount);

    for (int i = 0; i < m_rayCount; ++i) {
        const double rp = (std::sin(m_pulsePhase + double(i) * 0.6) + 1.0) * 0.5;
        const double rlen = m_rayLenMin + rp * (m_rayLenMax - m_rayLenMin);
        p.save();
        p.rotate(step * double(i));
        drawRay(p, r + 4.0, r + 4.0 + rlen, m_rayWidth * 0.5, rp, w);
        p.restore();
    }

    p.rotate(step * 0.5);
    for (int i = 0; i < m_rayCount; ++i) {
        const double rp = (std::sin(m_pulsePhase + double(i) * 0.6 + M_PI) + 1.0) * 0.5;
        const double rlen = (m_rayLenMin + m_rayLenMax) * 0.45 * (0.5 + rp * 0.5);
        p.save();
        p.rotate(step * double(i));
        drawRay(p, r + 3.0, r + 3.0 + rlen, m_rayWidth / 3.0, rp, w);
        p.restore();
    }
    p.restore();

    QRadialGradient dg(cx - r * 0.15, cy - r * 0.15, r);
    dg.setColorAt(0.0, warmc(QColor(255, 255, 250), w));
    dg.setColorAt(0.4, warmc(QColor(255, 248, 205), w));
    dg.setColorAt(0.8, warmc(QColor(255, 228, 130, 250), w));
    dg.setColorAt(1.0, warmc(QColor(255, 205, 85, 220), w));
    p.setBrush(dg);
    p.drawEllipse(QPointF(cx, cy), r, r);

    QRadialGradient ring(cx, cy, r);
    ring.setColorAt(0.88, warmc(QColor(255, 200, 70, 0), w));
    ring.setColorAt(0.96, warmc(QColor(255, 195, 60, 90), w));
    ring.setColorAt(1.0, warmc(QColor(255, 190, 50, 0), w));
    p.setBrush(ring);
    p.drawEllipse(QPointF(cx, cy), r, r);

    const double hlR = r * 0.38;
    const double hlx = cx - r * 0.25;
    const double hly = cy - r * 0.30;
    QRadialGradient hl(hlx, hly, hlR);
    hl.setColorAt(0.0, withAlpha(QColor(255, 255, 255), 160));
    hl.setColorAt(1.0, QColor(255, 255, 255, 0));
    p.setBrush(hl);
    p.drawEllipse(QPointF(hlx, hly), hlR, hlR);

    for (const SparkleState &sp : m_sparkles) {
        const double tw = (std::sin(sp.phase) + 1.0) * 0.5;
        if (tw < 0.15)
            continue;
        const double sx = cx + std::cos(sp.angle) * sp.dist * sizeBoost;
        const double sy = cy + std::sin(sp.angle) * sp.dist * sizeBoost;
        const int alpha = int(tw * 200.0);
        const double orad = sp.size * (0.5 + tw * 0.5) * 1.6;
        const double irad = orad * 0.28;
        const double hr = orad * 1.8;

        QRadialGradient halo(sx, sy, hr);
        halo.setColorAt(0.0, QColor(255, 250, 220, alpha / 3));
        halo.setColorAt(1.0, QColor(255, 250, 220, 0));
        p.setBrush(halo);
        p.drawEllipse(QPointF(sx, sy), hr, hr);

        QRadialGradient core(sx, sy, orad);
        core.setColorAt(0.0, withAlpha(QColor(255, 255, 255), alpha));
        core.setColorAt(0.5, withAlpha(QColor(255, 250, 220), alpha));
        core.setColorAt(1.0, QColor(255, 240, 180, 0));
        p.setBrush(core);

        QPainterPath star;
        for (int i = 0; i < 8; ++i) {
            const double a = double(i) * (M_PI / 4.0);
            const double rad = (i % 2 == 0) ? orad : irad;
            const double px = sx + std::cos(a) * rad;
            const double py = sy + std::sin(a) * rad;
            if (i == 0)
                star.moveTo(px, py);
            else
                star.lineTo(px, py);
        }
        star.closeSubpath();
        p.drawPath(star);
    }
}

class MoonRenderer
{
public:
    explicit MoonRenderer(double r = 42.0,
                          double pulseSpeed = 0.03,
                          double shimmerSpeed = 0.02,
                          int sparkleCount = 4,
                          double sparkleMinDist = 38.0,
                          int craterCount = 7,
                          double rotationSpeed = 0.002);

    void update(double dtFactor);
    void rollBy(double dxPixels);
    void draw(QPainter &p, double cx, double cy) const;
    void primeFrame() const;

private:
    struct Crater { double dx, dy, r; };

    static constexpr qreal kDpr = 2.0;

    void initSparkles();
    void initCraters();
    void teleportSparkle(Sparkle &sp);
    void ensureFrame() const;

    void paintDisc(QPainter &p) const;
    void paintCraters(QPainter &p) const;

    double m_r;
    double m_pulseSpeed;
    double m_shimmerSpeed;
    double m_rotationSpeed;
    int    m_sparkleCount;
    double m_sparkleMinDist;
    int    m_craterCount;

    double m_pulsePhase = 0.0;
    double m_shimmerAngle = 0.0;
    double m_craterAngle = 0.0;
    double m_rollFactor = 0.25;

    std::vector<Sparkle> m_sparkles;
    std::vector<Crater>  m_craters;

    QPainterPath m_clipPath;
    QBrush m_glowBrush;
    QBrush m_discBrush;
    QBrush m_shadowBrush;
    QBrush m_rimBrush;
    QBrush m_shimmerBrush;
    QBrush m_haloBrush;
    QBrush m_coreBrush;

    mutable QPixmap m_discSprite;
    mutable QPixmap m_craterSprite;
};

inline MoonRenderer::MoonRenderer(double r, double pulseSpeed, double shimmerSpeed,
                                  int sparkleCount, double sparkleMinDist,
                                  int craterCount, double rotationSpeed)
    : m_r(r)
    , m_pulseSpeed(pulseSpeed)
    , m_shimmerSpeed(shimmerSpeed)
    , m_rotationSpeed(rotationSpeed)
    , m_sparkleCount(sparkleCount)
    , m_sparkleMinDist(sparkleMinDist)
    , m_craterCount(craterCount)
{
    m_clipPath.addEllipse(QPointF(0.0, 0.0), m_r, m_r);

    QRadialGradient glow(0.0, 0.0, 1.0);
    glow.setColorAt(0.0,  QColor(200, 220, 255,  80));
    glow.setColorAt(0.35, QColor(180, 200, 240,  40));
    glow.setColorAt(0.7,  QColor(150, 180, 220,  15));
    glow.setColorAt(1.0,  QColor(130, 160, 200,   0));
    m_glowBrush = QBrush(glow);

    QRadialGradient disc(-6.0, -6.0, m_r);
    disc.setColorAt(0.0,  QColor(245, 248, 255, 255));
    disc.setColorAt(0.45, QColor(220, 230, 245, 255));
    disc.setColorAt(0.8,  QColor(190, 210, 235, 250));
    disc.setColorAt(1.0,  QColor(160, 180, 215, 230));
    m_discBrush = QBrush(disc);

    QRadialGradient shadow(0.3, 0.3, 1.0);
    shadow.setColorAt(0.0, QColor(150, 165, 195,  0));
    shadow.setColorAt(0.7, QColor(150, 165, 195, 40));
    shadow.setColorAt(1.0, QColor(140, 155, 185, 80));
    m_shadowBrush = QBrush(shadow);

    QRadialGradient rim(-1.0 / 12.0, -1.0 / 12.0, 7.0 / 6.0);
    rim.setColorAt(0.0, QColor(255, 255, 255, 40));
    rim.setColorAt(1.0, QColor(255, 255, 255,  0));
    m_rimBrush = QBrush(rim);

    QRadialGradient shimmer(0.0, 0.0, 1.0);
    shimmer.setColorAt(0.0, QColor(255, 255, 255, 255));
    shimmer.setColorAt(1.0, QColor(255, 255, 255,   0));
    m_shimmerBrush = QBrush(shimmer);

    QRadialGradient halo(0.0, 0.0, 1.8);
    halo.setColorAt(0.0, QColor(200, 220, 255, 255));
    halo.setColorAt(1.0, QColor(200, 220, 255,   0));
    m_haloBrush = QBrush(halo);

    QRadialGradient core(0.0, 0.0, 1.0);
    core.setColorAt(0.0, QColor(255, 255, 255, 255));
    core.setColorAt(0.5, QColor(220, 235, 255, 255));
    core.setColorAt(1.0, QColor(200, 220, 255,   0));
    m_coreBrush = QBrush(core);

    initSparkles();
    initCraters();
}

inline void MoonRenderer::initSparkles()
{
    QRandomGenerator *rnd = QRandomGenerator::global();
    m_sparkles.clear();
    int attempts = 0;
    while (int(m_sparkles.size()) < m_sparkleCount
           && attempts < m_sparkleCount * 30) {
        ++attempts;
        double angle = randRange(rnd, 0.0, 2.0 * M_PI);
        double dist  = randRange(rnd, m_r + 15.0, m_r + 45.0);
        double sx = std::cos(angle) * dist;
        double sy = std::sin(angle) * dist;
        bool ok = true;
        for (const Sparkle &sp : m_sparkles) {
            double ox = std::cos(sp.angle) * sp.dist;
            double oy = std::sin(sp.angle) * sp.dist;
            if (std::hypot(sx - ox, sy - oy) < m_sparkleMinDist) {
                ok = false;
                break;
            }
        }
        if (ok) {
            Sparkle sp;
            sp.angle = angle;
            sp.dist  = dist;
            sp.phase = randRange(rnd, 0.0, 2.0 * M_PI);
            sp.speed = randRange(rnd, 0.02, 0.06);
            sp.size  = randRange(rnd, 2.0, 5.0);
            m_sparkles.push_back(sp);
        }
    }
}

inline void MoonRenderer::teleportSparkle(Sparkle &sp)
{
    QRandomGenerator *rnd = QRandomGenerator::global();
    double angle = randRange(rnd, 0.0, 2.0 * M_PI);
    double dist  = randRange(rnd, m_r + 15.0, m_r + 45.0);

    for (const Sparkle &other : m_sparkles) {
        if (&other == &sp)
            continue;
        double ox = std::cos(other.angle) * other.dist;
        double oy = std::sin(other.angle) * other.dist;
        double sx = std::cos(angle) * dist;
        double sy = std::sin(angle) * dist;
        if (std::hypot(sx - ox, sy - oy) < m_sparkleMinDist) {
            angle = randRange(rnd, 0.0, 2.0 * M_PI);
            break;
        }
    }
    sp.angle = angle;
    sp.dist  = dist;
}

inline void MoonRenderer::initCraters()
{
    QRandomGenerator *rnd = QRandomGenerator::global();
    m_craters.clear();
    int attempts = 0;
    while (int(m_craters.size()) < m_craterCount && attempts < 300) {
        ++attempts;
        double ang = randRange(rnd, 0.0, 2.0 * M_PI);
        double d = randRange(rnd, 0.0, m_r * 0.62);
        double r = randRange(rnd, 3.0, 9.0);
        double dx = std::cos(ang) * d;
        double dy = std::sin(ang) * d;
        if (std::hypot(dx, dy) + r > m_r * 0.88)
            continue;
        bool ok = true;
        for (const Crater &c : m_craters) {
            if (std::hypot(dx - c.dx, dy - c.dy) < r + c.r + 4.0) {
                ok = false;
                break;
            }
        }
        if (ok)
            m_craters.push_back({dx, dy, r});
    }
}

inline void MoonRenderer::update(double dtFactor)
{
    m_pulsePhase += m_pulseSpeed * dtFactor;
    m_shimmerAngle += m_shimmerSpeed * dtFactor;
    m_craterAngle += m_rotationSpeed * dtFactor;
    for (Sparkle &sp : m_sparkles) {
        sp.phase += sp.speed * dtFactor;
        double tw = (std::sin(sp.phase) + 1.0) * 0.5;
        if (tw < 0.15)
            teleportSparkle(sp);
    }
}

inline void MoonRenderer::rollBy(double dxPixels)
{
    m_craterAngle += (dxPixels / m_r) * m_rollFactor;
}

inline void MoonRenderer::paintDisc(QPainter &p) const
{
    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(m_discBrush);
    p.drawEllipse(QPointF(0.0, 0.0), m_r, m_r);
    p.restore();
}

inline void MoonRenderer::paintCraters(QPainter &p) const
{
    p.save();
    p.setPen(Qt::NoPen);
    p.setClipPath(m_clipPath);

    for (const Crater &crater : m_craters) {
        p.save();
        p.translate(crater.dx, crater.dy);
        p.scale(crater.r, crater.r);
        p.setBrush(m_shadowBrush);
        p.drawEllipse(QPointF(0.0, 0.0), 1.0, 1.0);
        p.save();
        p.translate(-0.2, -0.2);
        p.scale(0.6, 0.6);
        p.setBrush(m_rimBrush);
        p.drawEllipse(QPointF(0.0, 0.0), 1.0, 1.0);
        p.restore();
        p.restore();
    }

    p.restore();
}

inline void MoonRenderer::ensureFrame() const
{
    if (!m_discSprite.isNull())
        return;

    const double extent = m_r + 4.0;
    const int logSize = int(std::ceil(extent * 2.0)) + 2;
    const int size = int(std::ceil(logSize * kDpr));

    QImage discImg(size, size, QImage::Format_ARGB32_Premultiplied);
    discImg.fill(Qt::transparent);
    QPainter pd(&discImg);
    pd.setRenderHint(QPainter::Antialiasing);
    pd.scale(kDpr, kDpr);
    pd.translate(logSize / 2.0, logSize / 2.0);
    paintDisc(pd);
    pd.end();
    m_discSprite = QPixmap::fromImage(std::move(discImg));
    m_discSprite.setDevicePixelRatio(kDpr);

    QImage craterImg(size, size, QImage::Format_ARGB32_Premultiplied);
    craterImg.fill(Qt::transparent);
    QPainter pc(&craterImg);
    pc.setRenderHint(QPainter::Antialiasing);
    pc.scale(kDpr, kDpr);
    pc.translate(logSize / 2.0, logSize / 2.0);
    paintCraters(pc);
    pc.end();
    m_craterSprite = QPixmap::fromImage(std::move(craterImg));
    m_craterSprite.setDevicePixelRatio(kDpr);
}

inline void MoonRenderer::primeFrame() const
{
    ensureFrame();
}

inline void MoonRenderer::draw(QPainter &p, double cx, double cy) const
{
    ensureFrame();

    const double pulse = (std::sin(m_pulsePhase) + 1.0) * 0.5;
    const double r = m_r;

    p.save();
    p.setPen(Qt::NoPen);

    const double glowR = r + 50.0 + pulse * 10.0;
    p.save();
    p.translate(cx, cy);
    p.scale(glowR, glowR);
    p.setBrush(m_glowBrush);
    p.drawEllipse(QPointF(0.0, 0.0), 1.0, 1.0);
    p.restore();

    const double logSize = double(m_discSprite.width()) / kDpr;

    p.save();
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    p.translate(cx, cy);
    p.drawPixmap(QRectF(-logSize * 0.5, -logSize * 0.5, logSize, logSize),
                 m_discSprite, m_discSprite.rect());
    p.setClipPath(m_clipPath);
    p.rotate(qRadiansToDegrees(m_craterAngle));
    p.drawPixmap(QRectF(-logSize * 0.5, -logSize * 0.5, logSize, logSize),
                 m_craterSprite, m_craterSprite.rect());
    p.restore();

    const double shimmerR = r * (0.3 + pulse * 0.15);
    const double shimmerX = std::cos(m_shimmerAngle) * r * 0.3;
    const double shimmerY = std::sin(m_shimmerAngle) * r * 0.3;
    p.save();
    p.translate(cx, cy);
    p.setClipPath(m_clipPath);
    p.translate(shimmerX, shimmerY);
    p.scale(shimmerR, shimmerR);
    p.setOpacity((60.0 + pulse * 40.0) / 255.0);
    p.setBrush(m_shimmerBrush);
    p.drawEllipse(QPointF(0.0, 0.0), 1.0, 1.0);
    p.restore();

    for (const Sparkle &sp : m_sparkles) {
        const double tw = (std::sin(sp.phase) + 1.0) * 0.5;
        if (tw < 0.15)
            continue;
        const double sx = cx + std::cos(sp.angle) * sp.dist;
        const double sy = cy + std::sin(sp.angle) * sp.dist;
        const double orad = sp.size * (0.5 + tw * 0.5) * 1.6;

        p.save();
        p.translate(sx, sy);
        p.scale(orad, orad);
        p.setOpacity(tw * 180.0 / 255.0 / 3.0);
        p.setBrush(m_haloBrush);
        p.drawEllipse(QPointF(0.0, 0.0), 1.8, 1.8);
        p.setOpacity(tw * 180.0 / 255.0);
        p.setBrush(m_coreBrush);
        p.drawPath(unitStarPath());
        p.restore();
    }

    p.restore();
}

class Sky
{
public:
    Sky();

    void setFrozen(bool on) { m_frozen = on; }
    bool frozen() const { return m_frozen; }

    void restart();
    void advance(double dt, double speed);

    void drawSky(QPainter &p, int w, int h) const;
    void drawBodies(QPainter &p) const;

    void primeAll() const;

    double darkness() const { return m_darkness; }
    double warmth() const { return m_warmth; }
    bool dawn() const;

private:
    void refreshColors();
    void arcPos(double u, double &x, double &y) const;
    void updateMoonRoll();

    SunRenderer m_sun;
    MoonRenderer m_moon;

    double m_cycleTime = 0.0;
    double m_phase = 0.0;
    double m_darkness = 1.0;
    double m_warmth = 1.0;
    QColor m_top, m_mid, m_low, m_hor;
    double m_thetaStart = M_PI;
    double m_thetaSpan = M_PI;

    double m_moonPrevX = 0.0;
    bool m_moonRollValid = false;
    bool m_frozen = false;

    QRadialGradient m_sunGlow;
};

namespace {

const double PAUSE_SECONDS = 1.0;

const double PAUSE_FRAC = PAUSE_SECONDS / SKY_DAY_CYCLE_SECONDS;
const double BODY_FRAC = (1.0 - 2.0 * PAUSE_FRAC) / 2.0;

const double SUN_END = BODY_FRAC;
const double MOON_START = SUN_END + PAUSE_FRAC;
const double MOON_END = MOON_START + BODY_FRAC;

const double TRAJ_CX = DESIGN_W * 0.50;
const double TRAJ_CY = DESIGN_H * 0.95;
const double TRAJ_R  = DESIGN_W * 0.45;

const double CELESTIAL_R = 42.0;
const double GLOW_MARGIN = 80.0;
const double SUN_GLOW_R = 340.0;

struct SkyKey {
    double t;
    QRgb   top, mid, low, hor;
    double warm;
};

const SkyKey SKY_KEYS[] = {
    {0.000, qRgb( 22,  18,  70), qRgb(110,  55, 160), qRgb(255,  85, 150), qRgb(255, 195, 115), 1.00},
    {0.018, qRgb( 30,  26,  86), qRgb(128,  70, 175), qRgb(255, 105, 155), qRgb(255, 205, 122), 0.92},
    {0.040, qRgb( 52,  64, 140), qRgb(158, 110, 210), qRgb(255, 160, 160), qRgb(255, 218, 160), 0.68},
    {0.065, qRgb(110, 140, 200), qRgb(180, 175, 230), qRgb(240, 205, 200), qRgb(255, 240, 205), 0.32},
    {0.095, qRgb(168, 216, 255), qRgb(190, 228, 255), qRgb(220, 240, 255), qRgb(255, 255, 255), 0.00},
    {0.400, qRgb(168, 216, 255), qRgb(190, 228, 255), qRgb(220, 240, 255), qRgb(255, 255, 255), 0.00},
    {0.430, qRgb(160, 196, 250), qRgb(200, 215, 250), qRgb(232, 232, 250), qRgb(255, 248, 238), 0.10},
    {0.455, qRgb(120, 140, 228), qRgb(226, 168, 215), qRgb(250, 196, 160), qRgb(255, 222, 160), 0.26},
    {0.478, qRgb( 72,  58, 158), qRgb(216,  96, 168), qRgb(255, 132, 112), qRgb(255, 194, 112), 0.78},
    {0.500, qRgb( 40,  26,  96), qRgb(140,  58, 132), qRgb(210,  88, 116), qRgb(226, 132, 116), 0.62},
    {0.528, qRgb( 16,  12,  48), qRgb( 52,  36,  88), qRgb( 84,  52, 104), qRgb(120,  80, 112), 0.28},
    {0.555, qRgb(  2,   8,  22), qRgb(  8,  28,  60), qRgb( 14,  45,  88), qRgb( 24,  62, 105), 0.00},
    {0.945, qRgb(  2,   8,  22), qRgb(  8,  28,  60), qRgb( 14,  45,  88), qRgb( 24,  62, 105), 0.00},
    {0.965, qRgb(  4,   9,  26), qRgb( 12,  32,  66), qRgb( 20,  52,  94), qRgb( 32,  70, 110), 0.02},
    {0.980, qRgb( 10,  12,  40), qRgb( 40,  36,  92), qRgb( 90,  58, 116), qRgb(120,  90, 124), 0.18},
    {0.990, qRgb( 18,  16,  62), qRgb( 80,  44, 124), qRgb(160,  74, 138), qRgb(210, 140, 126), 0.45},
    {0.997, qRgb( 21,  17,  68), qRgb( 98,  51, 146), qRgb(220,  81, 145), qRgb(240, 175, 114), 0.75},
    {1.000, qRgb( 22,  18,  70), qRgb(110,  55, 160), qRgb(255,  85, 150), qRgb(255, 195, 115), 1.00},
    };

double smootherstep(double t)
{
    t = std::clamp(t, 0.0, 1.0);
    return t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
}

QColor mix(const QColor &a, const QColor &b, double t)
{
    t = std::clamp(t, 0.0, 1.0);
    return QColor(int(a.red()   + (b.red() - a.red())   * t),
                  int(a.green() + (b.green() - a.green()) * t),
                  int(a.blue()  + (b.blue() - a.blue())  * t));
}

double darknessFromTopColor(const QColor &top)
{
    const double lum = (0.299 * top.red() + 0.587 * top.green() + 0.114 * top.blue()) / 255.0;
    return std::clamp(1.0 - (lum - 0.03) / 0.32, 0.0, 1.0);
}

void skyColorsFor(double t, QColor &top, QColor &mid, QColor &low,
                  QColor &hor, double &warm)
{
    t = std::clamp(t, 0.0, 1.0);
    const int n = int(sizeof(SKY_KEYS) / sizeof(SKY_KEYS[0]));
    int i = 0;
    while (i + 1 < n && SKY_KEYS[i + 1].t < t)
        ++i;

    if (i + 1 >= n) {
        const SkyKey &k = SKY_KEYS[n - 1];
        top = QColor(k.top); mid = QColor(k.mid);
        low = QColor(k.low); hor = QColor(k.hor);
        warm = k.warm;
        return;
    }

    const SkyKey &a = SKY_KEYS[i];
    const SkyKey &b = SKY_KEYS[i + 1];
    const double span = std::max(1e-9, b.t - a.t);
    const double f = smootherstep((t - a.t) / span);

    top  = mix(QColor(a.top),  QColor(b.top),  f);
    mid  = mix(QColor(a.mid),  QColor(b.mid),  f);
    low  = mix(QColor(a.low),  QColor(b.low),  f);
    hor  = mix(QColor(a.hor),  QColor(b.hor),  f);
    warm = a.warm + (b.warm - a.warm) * f;
}

bool bodyVisible(double x, double y, double r)
{
    return x + r > 0.0 && x - r < DESIGN_W &&
           y + r > 0.0 && y - r < DESIGN_H;
}

} // namespace

inline Sky::Sky()
    : m_sun(CELESTIAL_R)
    , m_moon(CELESTIAL_R)
{
    double k = (DESIGN_H + CELESTIAL_R + GLOW_MARGIN - TRAJ_CY) / TRAJ_R;
    k = std::clamp(k, 0.0, 1.0);
    double phi = std::asin(k);
    m_thetaStart = M_PI + phi;
    m_thetaSpan = M_PI + 2.0 * phi;

    m_sunGlow.setRadius(SUN_GLOW_R);
    m_sunGlow.setColorAt(0.0,  QColor(255, 185, 105, 160));
    m_sunGlow.setColorAt(0.5,  QColor(255, 130, 125,  70));
    m_sunGlow.setColorAt(1.0,  QColor(255, 100, 150,   0));

    refreshColors();
}

inline void Sky::restart()
{
    m_cycleTime = 0.0;
    m_phase = 0.0;
    m_moonRollValid = false;
    refreshColors();
}

inline void Sky::arcPos(double u, double &x, double &y) const
{
    const double theta = m_thetaStart - u * m_thetaSpan;
    x = TRAJ_CX + TRAJ_R * std::cos(theta);
    y = TRAJ_CY - TRAJ_R * std::sin(theta);
}

inline void Sky::updateMoonRoll()
{
    if (m_phase < MOON_START || m_phase >= MOON_END) {
        m_moonRollValid = false;
        return;
    }

    double x, y;
    arcPos((m_phase - MOON_START) / BODY_FRAC, x, y);

    if (bodyVisible(x, y, CELESTIAL_R + GLOW_MARGIN)) {
        if (m_moonRollValid)
            m_moon.rollBy(x - m_moonPrevX);
        m_moonPrevX = x;
        m_moonRollValid = true;
    } else {
        m_moonRollValid = false;
    }
}

inline void Sky::advance(double dt, double speed)
{
    const double dtFactor = dt * FPS * speed;

    if (!m_frozen) {
        m_cycleTime += dt * speed;
        m_phase = std::fmod(m_cycleTime / SKY_DAY_CYCLE_SECONDS, 1.0);
        if (m_phase < 0.0)
            m_phase += 1.0;
    }

    refreshColors();

    m_sun.update(dtFactor);
    m_moon.update(dtFactor);
    updateMoonRoll();
}

inline bool Sky::dawn() const
{
    return m_phase > 0.9 || m_phase < 0.1;
}

inline void Sky::refreshColors()
{
    skyColorsFor(m_phase, m_top, m_mid, m_low, m_hor, m_warmth);
    m_darkness = darknessFromTopColor(m_top);
}

inline void Sky::primeAll() const
{
    m_sun.primeFrame();
    m_moon.primeFrame();
}

inline void Sky::drawSky(QPainter &p, int w, int h) const
{
    QLinearGradient g(0.0, 0.0, 0.0, double(h));
    g.setColorAt(0.00, m_top);
    g.setColorAt(0.22, mix(m_top, m_mid, 0.5));
    g.setColorAt(0.45, m_mid);
    g.setColorAt(0.60, mix(m_mid, m_low, 0.5));
    g.setColorAt(0.72, m_low);
    g.setColorAt(0.87, mix(m_low, m_hor, 0.5));
    g.setColorAt(1.00, m_hor);
    p.fillRect(0, 0, w, h, g);

    if (m_warmth > 0.005) {
        const int bandH = int(h * 0.55);
        QLinearGradient wg(0.0, double(h), 0.0, double(h - bandH));
        wg.setColorAt(0.0, QColor(255, 165, 120, 130));
        wg.setColorAt(0.35, QColor(255, 140, 130, 65));
        wg.setColorAt(1.0, QColor(255, 130, 150, 0));
        p.setPen(Qt::NoPen);
        p.setOpacity(m_warmth);
        p.fillRect(0, h - bandH, w, bandH, wg);
        p.setOpacity(1.0);
    }
}

inline void Sky::drawBodies(QPainter &p) const
{
    if (m_phase < SUN_END) {
        double x, y;
        arcPos(m_phase / BODY_FRAC, x, y);
        if (!bodyVisible(x, y, CELESTIAL_R + GLOW_MARGIN))
            return;
        if (m_warmth > 0.005) {
            p.setPen(Qt::NoPen);
            p.setBrush(QBrush(m_sunGlow));
            p.setOpacity(m_warmth);
            p.drawEllipse(QPointF(x, y), SUN_GLOW_R, SUN_GLOW_R);
            p.setOpacity(1.0);
        }
        m_sun.draw(p, x, y, m_warmth);
    } else if (m_phase >= MOON_START && m_phase < MOON_END) {
        double x, y;
        arcPos((m_phase - MOON_START) / BODY_FRAC, x, y);
        if (!bodyVisible(x, y, CELESTIAL_R + GLOW_MARGIN))
            return;
        m_moon.draw(p, x, y);
    }
}
