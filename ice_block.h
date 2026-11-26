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





#ifndef ICE_BLOCK_H
#define ICE_BLOCK_H

#include <QtWidgets>
#include <QImage>
#include <QPainter>
#include <QRandomGenerator>
#include <QRadialGradient>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <random>
#include <utility>
#include <vector>

#include "game_core.h"
#include "characters.h"

namespace iceblock_detail {

inline constexpr double ICE_SPAWN_RATE = 4.0;
inline constexpr double ICE_SPEED_MIN = 1.8;
inline constexpr double ICE_SPEED_MAX = 3.0;
inline constexpr double ICE_SIZE_MIN = 80.0;
inline constexpr double ICE_SIZE_MAX = 100.0;
inline constexpr double ICE_BASE_SIZE = 84.0;
inline constexpr double ICE_SPAWN_MARGIN = 80.0;
inline constexpr double ICE_HITBOX_SHRINK = 14.0;
inline constexpr double ICE_ROT_MIN = 1.0;
inline constexpr double ICE_ROT_MAX = 5.0;
inline constexpr double ICE_SPAWN_GAP_MIN = 40.0;
inline constexpr double ICE_SPAWN_GAP_MAX = 180.0;

inline constexpr double ICE_GRAVITY_FRAMES = 45.0;
inline constexpr double ICE_SPIN_UP_FRAMES = 40.0;
inline constexpr double ICE_START_SPEED_RATIO = 0.35;
inline constexpr double ICE_START_SPIN_RATIO = 0.30;
inline constexpr double ICE_SWAY_SPEED_MIN = 0.02;
inline constexpr double ICE_SWAY_SPEED_MAX = 0.05;
inline constexpr double ICE_SWAY_AMPLITUDE = 5.0;
inline constexpr double ICE_WOBBLE_SPEED_MIN = 0.03;
inline constexpr double ICE_WOBBLE_SPEED_MAX = 0.07;
inline constexpr double ICE_WOBBLE_AMPLITUDE = 3.0;

inline constexpr double ICE_LAYER_OFFSET_MAX = 3.0;
inline constexpr int ICE_SPRITE_SCALE = 4;
inline constexpr int ICE_SPRITE_SIZE = int(ICE_BASE_SIZE) * ICE_SPRITE_SCALE;

inline constexpr double kTwoPi = 6.28318530717958647692;

struct Rng {
    std::mt19937 eng;
    explicit Rng(int seedValue) : eng(static_cast<unsigned>(seedValue)) {}
    double uniform(double lo, double hi)
    {
        return std::uniform_real_distribution<double>(lo, hi)(eng);
    }
    int uniformInt(int lo, int hi)
    {
        return std::uniform_int_distribution<int>(lo, hi)(eng);
    }
    double gauss(double sigma)
    {
        return std::normal_distribution<double>(0.0, sigma)(eng);
    }
};

inline QColor mixC(const QColor &a, const QColor &b, double t)
{
    t = std::clamp(t, 0.0, 1.0);
    return QColor(int(a.red() + (b.red() - a.red()) * t),
                  int(a.green() + (b.green() - a.green()) * t),
                  int(a.blue() + (b.blue() - a.blue()) * t));
}

inline QColor withAlpha(const QColor &color, int alpha)
{
    QColor result = color;
    result.setAlpha(std::clamp(alpha, 0, 255));
    return result;
}

struct Layer {
    double w, h;
    int r, g, b, a;
};

struct IceLook {
    QColor glow;
    Layer layers[5];
    QColor edge;
    int edgeA;
    QColor spark;
    QColor highlight;
    int highlightA;
};

inline const IceLook DAY_LOOK = {
    QColor(120, 170, 220),
    { {0.45, 0.45, 115, 165, 215, 140}, {0.40, 0.38, 115, 165, 210, 180},
     {0.32, 0.30, 145, 185, 225, 220}, {0.24, 0.22, 175, 210, 240, 240},
     {0.16, 0.14, 205, 230, 250, 250} },
    QColor( 70, 105, 155), 110,
    QColor(255, 255, 255),
    QColor(255, 255, 255), 100,
    };

inline const IceLook NIGHT_LOOK = {
    QColor( 70, 100, 160),
    { {0.45, 0.45,  60,  85, 140, 130}, {0.40, 0.38,  50,  75, 130, 170},
     {0.32, 0.30,  70, 100, 155, 210}, {0.24, 0.22,  95, 130, 180, 235},
     {0.16, 0.14, 130, 165, 210, 250} },
    QColor( 45,  70, 120),  90,
    QColor(180, 205, 255),
    QColor(190, 210, 255),  80,
    };

inline const IceLook SUNSET_LOOK = {
    QColor(255, 150,  90),
    { {0.45, 0.45, 255, 175, 130, 135}, {0.40, 0.38, 255, 175, 120, 175},
     {0.32, 0.30, 255, 200, 150, 215}, {0.24, 0.22, 255, 222, 185, 240},
     {0.16, 0.14, 255, 240, 215, 250} },
    QColor(180,  95,  70), 105,
    QColor(255, 240, 215),
    QColor(255, 235, 205), 105,
    };

inline const IceLook DAWN_LOOK = {
    QColor(250, 140, 170),
    { {0.45, 0.45, 235, 150, 195, 135}, {0.40, 0.38, 235, 150, 185, 175},
     {0.32, 0.30, 248, 180, 200, 215}, {0.24, 0.22, 252, 210, 220, 240},
     {0.16, 0.14, 255, 232, 235, 250} },
    QColor(165,  95, 135), 105,
    QColor(255, 245, 250),
    QColor(255, 225, 235), 105,
    };

inline IceLook mixLook(const IceLook &a, const IceLook &b, double t)
{
    t = std::clamp(t, 0.0, 1.0);
    IceLook result;
    result.glow = mixC(a.glow, b.glow, t);
    for (int i = 0; i < 5; ++i) {
        result.layers[i].w = a.layers[i].w + (b.layers[i].w - a.layers[i].w) * t;
        result.layers[i].h = a.layers[i].h + (b.layers[i].h - a.layers[i].h) * t;
        result.layers[i].r = int(a.layers[i].r + (b.layers[i].r - a.layers[i].r) * t);
        result.layers[i].g = int(a.layers[i].g + (b.layers[i].g - a.layers[i].g) * t);
        result.layers[i].b = int(a.layers[i].b + (b.layers[i].b - a.layers[i].b) * t);
        result.layers[i].a = int(a.layers[i].a + (b.layers[i].a - a.layers[i].a) * t);
    }
    result.edge = mixC(a.edge, b.edge, t);
    result.edgeA = int(a.edgeA + (b.edgeA - a.edgeA) * t);
    result.spark = mixC(a.spark, b.spark, t);
    result.highlight = mixC(a.highlight, b.highlight, t);
    result.highlightA = int(a.highlightA + (b.highlightA - a.highlightA) * t);
    return result;
}

inline IceLook makeLook(double nightFactor, double warmth, bool dawn)
{
    IceLook look = mixLook(DAY_LOOK, NIGHT_LOOK, nightFactor);
    if (warmth > 0.0)
        look = mixLook(look, dawn ? DAWN_LOOK : SUNSET_LOOK, warmth);
    return look;
}

inline bool canPlaceSpark(const std::vector<QPointF> &placed, double px, double py,
                          double c, double zoneR, double minDist)
{
    const double dx = px - c;
    const double dy = py - c;
    if (dx * dx + dy * dy > zoneR * zoneR)
        return false;
    for (const QPointF &existing : placed) {
        const double ex = px - existing.x();
        const double ey = py - existing.y();
        if (ex * ex + ey * ey < minDist * minDist)
            return false;
    }
    return true;
}

inline void drawSparkClusters(QPainter &painter, const IceLook &look, Rng &rng,
                              std::vector<QPointF> &placed, int size, double c)
{
    const double zoneR = size * 0.38;
    const double minDist = size * 0.08;

    const int clusters = rng.uniformInt(3, 6);
    for (int i = 0; i < clusters; ++i) {
        const double clusterAngle = rng.uniform(0.0, kTwoPi);
        const double clusterDist = rng.uniform(0.0, size * 0.22);
        const double cx = c + std::cos(clusterAngle) * clusterDist;
        const double cy = c + std::sin(clusterAngle) * clusterDist;

        const int dots = rng.uniformInt(1, 3);
        for (int k = 0; k < dots; ++k) {
            const double px = cx + rng.gauss(size * 0.03);
            const double py = cy + rng.gauss(size * 0.03);
            const double coreR = rng.uniform(1.8, 3.5) * ICE_SPRITE_SCALE;
            if (!canPlaceSpark(placed, px, py, c, zoneR, minDist))
                continue;
            placed.emplace_back(px, py);

            const double glowR = coreR * 2.2;
            QRadialGradient sparkGlow(px, py, glowR);
            sparkGlow.setColorAt(0.0, withAlpha(look.spark, rng.uniformInt(160, 220)));
            sparkGlow.setColorAt(0.4, withAlpha(look.spark, rng.uniformInt(50, 100)));
            sparkGlow.setColorAt(1.0, withAlpha(look.spark, 0));
            painter.setBrush(sparkGlow);
            painter.drawEllipse(QPointF(px, py), glowR, glowR);

            painter.setBrush(withAlpha(look.spark, rng.uniformInt(200, 255)));
            painter.drawEllipse(QPointF(px, py), coreR * 0.5, coreR * 0.5);
        }
    }
}

inline void drawScatteredSparks(QPainter &painter, const IceLook &look, Rng &rng,
                                std::vector<QPointF> &placed, int size, double c)
{
    const double zoneR = size * 0.38;
    const double minDist = size * 0.08;

    const int scattered = rng.uniformInt(4, 9);
    for (int i = 0; i < scattered; ++i) {
        const double px = c + rng.gauss(size * 0.24);
        const double py = c + rng.gauss(size * 0.24);
        const double radius = rng.uniform(0.8, 1.8) * ICE_SPRITE_SCALE;
        if (!canPlaceSpark(placed, px, py, c, zoneR, minDist))
            continue;
        placed.emplace_back(px, py);

        const int tr = std::clamp(look.spark.red() + rng.uniformInt(-15, 5), 0, 255);
        const int tg = std::clamp(look.spark.green() + rng.uniformInt(-10, 10), 0, 255);
        const int tb = std::clamp(look.spark.blue() + rng.uniformInt(-5, 15), 0, 255);
        painter.setBrush(QColor(tr, tg, tb, rng.uniformInt(150, 240)));
        painter.drawEllipse(QPointF(px, py), radius, radius);
    }
}

inline void drawSparkStreaks(QPainter &painter, const IceLook &look, Rng &rng,
                             std::vector<QPointF> &placed, int size, double c)
{
    const double zoneR = size * 0.38;
    const double minDist = size * 0.08;

    const int streaks = rng.uniformInt(2, 5);
    for (int i = 0; i < streaks; ++i) {
        const double px = c + rng.gauss(size * 0.18);
        const double py = c + rng.gauss(size * 0.18);
        const double radius = rng.uniform(1.0, 2.0) * ICE_SPRITE_SCALE;
        if (!canPlaceSpark(placed, px, py, c, zoneR, minDist))
            continue;
        placed.emplace_back(px, py);

        const double angle = rng.uniform(0.0, 180.0);
        painter.save();
        painter.translate(px, py);
        painter.rotate(angle);
        const int streakAlpha = rng.uniformInt(100, 180);
        painter.setBrush(withAlpha(look.spark, streakAlpha));
        painter.drawEllipse(QPointF(0, 0), radius * 2.8, radius * 0.5);
        painter.setBrush(withAlpha(look.spark, std::min(255, streakAlpha + 60)));
        painter.drawEllipse(QPointF(0, 0), radius * 0.6, radius * 0.6);
        painter.restore();
    }
}

inline QPolygonF makePolygon(double cx, double cy, double rx, double ry,
                             int nSides, double angleOffset, Rng &rng,
                             double jitter)
{
    QPolygonF poly;
    poly.reserve(nSides);
    for (int i = 0; i < nSides; ++i) {
        const double a = angleOffset + i * kTwoPi / double(nSides);
        const double j = 1.0 + rng.uniform(-jitter, jitter);
        poly.append(QPointF(cx + std::cos(a) * rx * j,
                            cy + std::sin(a) * ry * j));
    }
    return poly;
}

inline QPixmap renderIceBody(int seed, const IceLook &look, int size)
{
    Rng rng(seed);

    QImage image(size, size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter.setPen(Qt::NoPen);

    const double c = size / 2.0;

    const double glowR = size * 0.50;
    QRadialGradient glow(c, c, glowR);
    glow.setColorAt(0.0, withAlpha(look.glow, 90));
    glow.setColorAt(0.6, withAlpha(look.glow, 50));
    glow.setColorAt(1.0, withAlpha(look.glow, 0));
    painter.setBrush(glow);
    painter.drawEllipse(QPointF(c, c), glowR, glowR);

    const int nSides = rng.uniformInt(16, 20);
    const double angleOffset = rng.uniform(0.0, kTwoPi / double(nSides));

    for (int i = 0; i < 5; ++i) {
        const Layer &layer = look.layers[i];
        const double ox = rng.uniform(-ICE_LAYER_OFFSET_MAX, ICE_LAYER_OFFSET_MAX) * ICE_SPRITE_SCALE;
        const double oy = rng.uniform(-ICE_LAYER_OFFSET_MAX, ICE_LAYER_OFFSET_MAX) * ICE_SPRITE_SCALE;
        const double rx = size * layer.w * rng.uniform(0.92, 1.08);
        const double ry = size * layer.h * rng.uniform(0.92, 1.08);
        painter.setBrush(QColor(layer.r, layer.g, layer.b, layer.a));
        painter.drawPolygon(makePolygon(c + ox, c + oy, rx, ry,
                                        nSides, angleOffset, rng, 0.08));
    }

    std::vector<QPointF> placed;
    drawSparkClusters(painter, look, rng, placed, size, c);
    drawScatteredSparks(painter, look, rng, placed, size, c);
    drawSparkStreaks(painter, look, rng, placed, size, c);

    painter.end();
    return QPixmap::fromImage(image);
}

inline QPixmap renderIceHighlight(const IceLook &look, int size)
{
    QImage image(size, size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);

    const double c = size / 2.0;
    const double hx = c - size * 0.12;
    const double hy = c - size * 0.12;
    const double hr = size * 0.15;
    QRadialGradient highlight(hx, hy, hr);
    highlight.setColorAt(0.0, withAlpha(look.highlight, look.highlightA));
    highlight.setColorAt(1.0, withAlpha(look.highlight, 0));
    painter.setBrush(highlight);
    painter.drawEllipse(QPointF(hx, hy), hr, hr);

    painter.end();
    return QPixmap::fromImage(image);
}

}

using iceblock_detail::ICE_SPAWN_RATE;
using iceblock_detail::ICE_SPEED_MIN;
using iceblock_detail::ICE_SPEED_MAX;
using iceblock_detail::ICE_SIZE_MIN;
using iceblock_detail::ICE_SIZE_MAX;
using iceblock_detail::ICE_BASE_SIZE;
using iceblock_detail::ICE_SPAWN_MARGIN;
using iceblock_detail::ICE_HITBOX_SHRINK;
using iceblock_detail::ICE_ROT_MIN;
using iceblock_detail::ICE_ROT_MAX;
using iceblock_detail::ICE_SPAWN_GAP_MIN;
using iceblock_detail::ICE_SPAWN_GAP_MAX;
using iceblock_detail::ICE_GRAVITY_FRAMES;
using iceblock_detail::ICE_SPIN_UP_FRAMES;
using iceblock_detail::ICE_START_SPEED_RATIO;
using iceblock_detail::ICE_START_SPIN_RATIO;
using iceblock_detail::ICE_SWAY_SPEED_MIN;
using iceblock_detail::ICE_SWAY_SPEED_MAX;
using iceblock_detail::ICE_SWAY_AMPLITUDE;
using iceblock_detail::ICE_WOBBLE_SPEED_MIN;
using iceblock_detail::ICE_WOBBLE_SPEED_MAX;
using iceblock_detail::ICE_WOBBLE_AMPLITUDE;
using iceblock_detail::ICE_LAYER_OFFSET_MAX;
using iceblock_detail::ICE_SPRITE_SCALE;
using iceblock_detail::ICE_SPRITE_SIZE;
using iceblock_detail::kTwoPi;
using iceblock_detail::IceLook;
using iceblock_detail::Layer;
using iceblock_detail::makeLook;
using iceblock_detail::renderIceBody;
using iceblock_detail::renderIceHighlight;

class IceBlockManager
{
public:
    struct Hit {
        double x, y;
        bool bonus;
        int combo;
    };

    IceBlockManager(int w = 1280, int h = 720)
        : m_w(w), m_h(h)
    {
        init();
    }

    void init()
    {
        m_blocks.clear();
        m_spawnTimer = ICE_SPAWN_RATE;
    }

    void primeLook(double nightFactor, double warmth, bool dawn)
    {
        setLook(nightFactor, warmth, dawn);
    }

    void setLook(double nightFactor, double warmth, bool dawn)
    {
        if (m_lookN == nightFactor && m_lookW == warmth && m_lookDawn == dawn)
            return;
        m_lookN = nightFactor;
        m_lookW = warmth;
        m_lookDawn = dawn;
        const IceLook look = makeLook(nightFactor, warmth, dawn);
        m_palette.clear();
        m_palette.reserve(6);
        for (const Layer &layer : look.layers)
            m_palette.push_back(QColor(layer.r, layer.g, layer.b));
        m_palette.push_back(look.spark);
        m_highlight = renderIceHighlight(look, ICE_SPRITE_SIZE);
        for (IceBlock &block : m_blocks)
            block.pixmap = renderIceBody(block.seed, look, ICE_SPRITE_SIZE);
    }

    void update(double dtFactor, CharacterManager &octopi, std::vector<Hit> &hits)
    {
        hits.clear();

        m_spawnTimer -= dtFactor / 60.0;
        if (m_spawnTimer <= 0.0) {
            spawn();
            m_spawnTimer += ICE_SPAWN_RATE;
        }

        std::vector<QPointF> centers;
        std::vector<IceBlock> survivors;

        for (IceBlock &block : m_blocks) {
            const double gravityStep = block.targetSpeed * (1.0 - ICE_START_SPEED_RATIO)
                                       / ICE_GRAVITY_FRAMES;
            block.speed = std::min(block.speed + gravityStep * dtFactor, block.targetSpeed);

            const double spinStep = block.targetAngleSpeed * (1.0 - ICE_START_SPIN_RATIO)
                                    / ICE_SPIN_UP_FRAMES;
            block.angleSpeed = std::min(block.angleSpeed + spinStep * dtFactor,
                                        block.targetAngleSpeed);

            block.angle = std::fmod(block.angle + block.angleSpeed * dtFactor, 360.0);
            block.swayPhase += block.swaySpeed * dtFactor;
            block.wobblePhase += block.wobbleSpeed * dtFactor;
            block.y += block.speed * dtFactor;

            centers.clear();

            const double radius = blockRadius(block);
            const double cx = block.x + block.w * 0.5;
            const double cy = block.y + block.h * 0.5;
            const QRectF hitRect(cx - radius, cy - radius, radius * 2.0, radius * 2.0);
            const int knocked = octopi.knockByRect(hitRect.left(), hitRect.top(),
                                                   hitRect.width(), hitRect.height(),
                                                   centers);
            for (int k = 0; k < knocked; ++k) {
                block.comboCount += 1;
                const bool bonus = (block.comboCount >= COMBO_BONUS_FROM);
                const QPointF &center = centers[size_t(k)];
                hits.push_back({center.x(), center.y(), bonus, block.comboCount});
            }


            if (block.y <= double(m_h) + 60.0)
                survivors.push_back(std::move(block));
        }

        m_blocks.swap(survivors);
    }

    bool hitsPlayer(const QRectF &playerRect) const
    {
        for (const IceBlock &block : m_blocks) {
            const double radius = blockRadius(block);
            if (radius <= 0.0)
                continue;

            const double cx = block.x + block.w * 0.5;
            const double cy = block.y + block.h * 0.5;

            const double px = std::clamp(cx, playerRect.left(), playerRect.right());
            const double py = std::clamp(cy, playerRect.top(), playerRect.bottom());

            const double dx = cx - px;
            const double dy = cy - py;
            if (dx * dx + dy * dy <= radius * radius)
                return true;
        }
        return false;
    }

    int count() const
    {
        return int(m_blocks.size());
    }

    void draw(QPainter &painter) const
    {
        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

        for (const IceBlock &block : m_blocks) {
            if (block.pixmap.isNull())
                continue;

            const double sway = std::sin(block.swayPhase)
                                * ICE_SWAY_AMPLITUDE * block.scaleFactor;
            const double wobble = std::sin(block.wobblePhase) * ICE_WOBBLE_AMPLITUDE;
            const double s = block.scaleFactor / ICE_SPRITE_SCALE;

            painter.save();
            painter.translate(block.x + block.w * 0.5 + sway, block.y + block.h * 0.5);

            painter.save();
            painter.rotate(block.angle + wobble);
            painter.scale(s, s);
            painter.drawPixmap(QPointF(-ICE_SPRITE_SIZE / 2.0, -ICE_SPRITE_SIZE / 2.0),
                               block.pixmap);
            painter.restore();

            painter.scale(s, s);
            painter.drawPixmap(QPointF(-ICE_SPRITE_SIZE / 2.0, -ICE_SPRITE_SIZE / 2.0),
                               m_highlight);
            painter.restore();
        }

        painter.restore();
    }

    const std::vector<QColor> &palette() const { return m_palette; }

    void collectIceField(std::vector<IceFieldBody> &out) const
    {
        out.clear();
        out.reserve(m_blocks.size());
        for (const IceBlock &b : m_blocks) {
            const double sway = std::sin(b.swayPhase) * ICE_SWAY_AMPLITUDE * b.scaleFactor;
            out.push_back({b.x + b.w * 0.5 + sway,
                           b.y + b.h * 0.5,
                           b.w * 0.5,
                           b.h * 0.5,
                           b.speed});
        }
    }

private:
    struct IceBlock {
        double x = 0.0, y = 0.0, w = 0.0, h = 0.0;
        double speed = 0.0;
        double targetSpeed = 0.0;
        double angle = 0.0;
        double angleSpeed = 0.0;
        double targetAngleSpeed = 0.0;
        double swayPhase = 0.0;
        double swaySpeed = 0.0;
        double wobblePhase = 0.0;
        double wobbleSpeed = 0.0;
        double scaleFactor = 1.0;
        int seed = 0;
        int comboCount = 0;
        QPixmap pixmap;
    };

    void spawn()
    {
        QRandomGenerator *rng = QRandomGenerator::global();

        IceBlock block;
        block.w = block.h = rng->bounded(int(ICE_SIZE_MIN), int(ICE_SIZE_MAX) + 1);

        double minX = ICE_SPAWN_MARGIN;
        double maxX = double(m_w) - block.w - ICE_SPAWN_MARGIN;
        if (maxX < minX) {
            minX = 0.0;
            maxX = std::max(0.0, double(m_w) - block.w);
        }
        block.x = minX + rng->generateDouble() * (maxX - minX);

        const double gap = ICE_SPAWN_GAP_MIN
                           + rng->generateDouble() * (ICE_SPAWN_GAP_MAX - ICE_SPAWN_GAP_MIN);
        block.y = -(block.w + gap);

        block.targetSpeed = ICE_SPEED_MIN
                            + rng->generateDouble() * (ICE_SPEED_MAX - ICE_SPEED_MIN);
        block.speed = block.targetSpeed * ICE_START_SPEED_RATIO;

        block.targetAngleSpeed = ICE_ROT_MIN
                                 + rng->generateDouble() * (ICE_ROT_MAX - ICE_ROT_MIN);
        block.angleSpeed = block.targetAngleSpeed * ICE_START_SPIN_RATIO;
        block.angle = rng->generateDouble() * 360.0;

        block.swayPhase = rng->generateDouble() * kTwoPi;
        block.swaySpeed = ICE_SWAY_SPEED_MIN
                          + rng->generateDouble() * (ICE_SWAY_SPEED_MAX - ICE_SWAY_SPEED_MIN);
        block.wobblePhase = rng->generateDouble() * kTwoPi;
        block.wobbleSpeed = ICE_WOBBLE_SPEED_MIN
                            + rng->generateDouble() * (ICE_WOBBLE_SPEED_MAX - ICE_WOBBLE_SPEED_MIN);

        block.scaleFactor = block.w / ICE_BASE_SIZE;
        block.seed = int(rng->generateDouble() * 2147483647.0);
        block.pixmap = renderIceBody(block.seed,
                                     makeLook(m_lookN, m_lookW, m_lookDawn),
                                     ICE_SPRITE_SIZE);

        m_blocks.push_back(std::move(block));
    }

    double blockRadius(const IceBlock &block) const
    {
        return block.w * 0.5 - ICE_HITBOX_SHRINK;
    }

    int m_w = 0, m_h = 0;
    std::vector<IceBlock> m_blocks;
    double m_spawnTimer = 0.0;

    double m_lookN = 0.0;
    double m_lookW = 0.0;
    bool m_lookDawn = false;
    std::vector<QColor> m_palette;
    QPixmap m_highlight;
};

#endif
