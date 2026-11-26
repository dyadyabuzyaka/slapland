// Slapland (Шлёпляндия) — octopus slapping arcade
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

#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QHash>
#include <QPainter>
#include <QPixmap>
#include <QRandomGenerator>
#include <algorithm>
#include <cmath>
#include <vector>

#include "game_core.h"

inline constexpr int kParticlesLookSteps = 64;

inline double quantizeParticlesNight(double nightF)
{
    const double n = std::clamp(nightF, 0.0, 1.0);
    const int step = int(n * double(kParticlesLookSteps) + 0.5);
    return double(step) / double(kParticlesLookSteps);
}

class Particles
{
public:
    void setPalette(const std::vector<QColor> &colors);
    void setPopupColor(const QColor &c) { m_popupColor = c; }

    void spawnBurst(double x, double y);
    void spawnConfetti(double x, double y);
    void addPopup(double x, double y, int value, bool bonus, const QColor &color);

    void clearAll();
    void update(double dtFactor);

    void draw(QPainter &p) const;
    void drawPopups(QPainter &p, const QFont &normalFont, const QFont &bonusFont) const;

private:
    struct Particle {
        double x, y, vx, vy, life, size;
        quint32 rgb;
    };
    struct ScorePopup {
        double x, y;
        int value;
        double life;
        bool bonus;
        QColor color;
    };

    static QPixmap spriteFor(quint32 rgb, int alphaLvl, int diamIdx);
    quint32 burstColor() const;

    static constexpr int kAlphaSteps = 32;
    static constexpr size_t kMaxParticles = 700;

    QColor m_popupColor = QColor(46, 130, 62);
    std::vector<Particle> m_particles;
    std::vector<ScorePopup> m_scorePopups;
    std::vector<quint32> m_burstPalette;
};

inline QPixmap Particles::spriteFor(quint32 rgb, int alphaLvl, int diamIdx)
{
    static QHash<quint64, QPixmap> cache;

    const quint64 key = (quint64(rgb) << 40) | (quint64(alphaLvl) << 20) | quint64(diamIdx);
    auto it = cache.constFind(key);
    if (it != cache.constEnd())
        return it.value();

    const int alpha = int(double(alphaLvl) * 255.0 / (kAlphaSteps - 1) + 0.5);
    const double d = diamIdx * 0.5;
    const int pmSize = int(std::ceil(d)) + 2;

    QPixmap pm(pmSize, pmSize);
    pm.fill(Qt::transparent);
    QPainter pp(&pm);
    pp.setRenderHint(QPainter::Antialiasing);
    pp.setPen(Qt::NoPen);
    QColor c = QColor::fromRgb(rgb);
    c.setAlpha(alpha);
    pp.setBrush(c);
    pp.drawEllipse(QRectF(1.0, 1.0, d, d));
    pp.end();

    cache.insert(key, pm);
    return pm;
}

inline quint32 Particles::burstColor() const
{
    if (m_burstPalette.empty())
        return qRgb(255, 255, 255);
    QRandomGenerator *rng = QRandomGenerator::global();
    return m_burstPalette[size_t(rng->bounded(int(m_burstPalette.size())))];
}

inline void Particles::setPalette(const std::vector<QColor> &colors)
{
    if (m_burstPalette.size() == colors.size()) {
        bool same = true;
        for (size_t i = 0; i < colors.size(); ++i) {
            if (m_burstPalette[i] != colors[i].rgb()) {
                same = false;
                break;
            }
        }
        if (same)
            return;
    }
    m_burstPalette.clear();
    m_burstPalette.reserve(colors.size());
    for (const QColor &c : colors)
        m_burstPalette.push_back(c.rgb());
}

inline void Particles::spawnBurst(double x, double y)
{
    QRandomGenerator *rng = QRandomGenerator::global();
    const size_t room = (m_particles.size() >= kMaxParticles)
                            ? 0 : kMaxParticles - m_particles.size();
    const int count = std::min(30, int(room));
    for (int i = 0; i < count; ++i) {
        const double ang = rng->generateDouble() * 2.0 * M_PI;
        const double spd = 2.0 + rng->generateDouble() * 4.0;
        m_particles.push_back({x, y, std::cos(ang) * spd, std::sin(ang) * spd,
                               1.0, 3.0 + rng->generateDouble() * 3.0,
                               burstColor()});
    }
}

inline void Particles::spawnConfetti(double x, double y)
{
    static const QColor PALETTE[] = {
        QColor(255, 50, 50), QColor(50, 255, 50), QColor(50, 50, 255),
        QColor(255, 255, 50), QColor(255, 50, 255), QColor(50, 255, 255),
        QColor(255, 165, 0), QColor(255, 105, 180), QColor(138, 43, 226),
    };
    QRandomGenerator *rng = QRandomGenerator::global();
    const size_t room = (m_particles.size() >= kMaxParticles)
                            ? 0 : kMaxParticles - m_particles.size();
    const int count = std::min(20, int(room));
    for (int i = 0; i < count; ++i) {
        const double ang = rng->generateDouble() * 2.0 * M_PI;
        const double spd = 0.5 + rng->generateDouble() * 4.5;
        m_particles.push_back({x, y, std::cos(ang) * spd, std::sin(ang) * spd,
                               1.0, 4.0 + rng->generateDouble() * 4.0,
                               PALETTE[rng->bounded(9)].rgb()});
    }
}

inline void Particles::addPopup(double x, double y, int value, bool bonus, const QColor &color)
{
    m_scorePopups.push_back({x, y, value, 1.0, bonus, color});
}

inline void Particles::clearAll()
{
    m_particles.clear();
    m_scorePopups.clear();
}

inline void Particles::update(double dtFactor)
{
    size_t w = 0;
    const size_t n = m_particles.size();
    for (size_t i = 0; i < n; ++i) {
        Particle &pt = m_particles[i];
        pt.x += pt.vx * dtFactor;
        pt.y += pt.vy * dtFactor;
        pt.life -= 0.02 * dtFactor;
        if (pt.life > 0.0 && pt.x > -10.0 && pt.x < DESIGN_W + 10.0 &&
            pt.y > -10.0 && pt.y < DESIGN_H + 10.0) {
            if (w != i)
                m_particles[w] = pt;
            ++w;
        }
    }
    m_particles.resize(w);

    size_t pw = 0;
    const size_t pn = m_scorePopups.size();
    for (size_t i = 0; i < pn; ++i) {
        ScorePopup &pop = m_scorePopups[i];
        pop.y += -2.0 * dtFactor;
        pop.life -= dtFactor / 60.0 / 1.5;
        if (pop.life > 0.0) {
            if (pw != i)
                m_scorePopups[pw] = pop;
            ++pw;
        }
    }
    m_scorePopups.resize(pw);
}

inline void Particles::draw(QPainter &p) const
{
    for (const Particle &pt : m_particles) {
        const int diamIdx = std::max(1, int(pt.size * 2.0 + 0.5));
        const int alphaLvl = int(std::clamp(pt.life, 0.0, 1.0)
                                     * (kAlphaSteps - 1) + 0.5);
        const QPixmap &pm = spriteFor(pt.rgb, alphaLvl, diamIdx);
        const double r = diamIdx * 0.25;
        p.drawPixmap(QPointF(pt.x - r - 1.0, pt.y - r - 1.0), pm);
    }
}

inline void Particles::drawPopups(QPainter &p, const QFont &normalFont,
                                  const QFont &bonusFont) const
{
    if (m_scorePopups.empty())
        return;

    const QFontMetrics nm(normalFont);
    const QFontMetrics bm(bonusFont);

    for (const ScorePopup &pop : m_scorePopups) {
        if (pop.life <= 0.0)
            continue;
        p.setOpacity(std::clamp(pop.life, 0.0, 1.0));
        if (pop.bonus) {
            p.setFont(bonusFont);
            p.setPen(pop.color);
            const QString s = (pop.value > 1)
                                  ? QStringLiteral("+%1").arg(pop.value)
                                  : QStringLiteral("+");
            p.drawText(QPointF(pop.x - bm.horizontalAdvance(s) / 2.0,
                               pop.y + bm.ascent()), s);
        } else {
            p.setFont(normalFont);
            p.setPen(m_popupColor);
            const QString s = QString::number(pop.value);
            p.drawText(QPointF(pop.x - nm.horizontalAdvance(s) / 2.0,
                               pop.y + nm.ascent()), s);
        }
        p.setOpacity(1.0);
    }
}

inline QColor scorePopupColor(double nightF)
{
    const double n = quantizeParticlesNight(nightF);
    const QColor day(120, 120, 200);
    const QColor night(215, 232, 255);
    return QColor(int(day.red()   + (night.red()   - day.red())   * n),
                  int(day.green() + (night.green() - day.green()) * n),
                  int(day.blue()  + (night.blue()  - day.blue())  * n));
}
