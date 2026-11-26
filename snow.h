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





#ifdef near
#undef near
#endif

#ifndef SNOW_H
#define SNOW_H

#include <QtWidgets>
#include <algorithm>
#include <cmath>
#include <list>
#include <map>
#include <utility>
#include <vector>

#include "characters.h"
#include "game_core.h"

class SnowRenderer
{
public:
    SnowRenderer(int w = 1280, int h = 720, int count = 25)
        : m_w(w), m_h(h), m_flakes(size_t(std::max(1, count)))
    {
        setLook(0.0, 0.0, false);
        reseed();
    }

    void primeActivity()
    {
        m_intensity = 1.0;
        m_targetIntensity = 1.0;
        for (Flake &flake : m_flakes)
            flake.activity = 1.0;
    }

    void reseed()
    {
        QRandomGenerator *rng = QRandomGenerator::global();
        constexpr double sizeMin = 8.0;
        constexpr double sizeMax = 14.0;
        const double sizeRange = std::max(1.0, sizeMax - sizeMin);

        for (Flake &flake : m_flakes) {
            flake.size = sizeMin + double(rng->bounded(7));
            flake.sizeNorm = (flake.size - sizeMin) / sizeRange;
            flake.massK = 1.0 / (1.0 + flake.sizeNorm * 1.4);

            flake.x = rng->generateDouble() * double(m_w);
            flake.baseX = flake.x;
            flake.y = -double(m_h) + rng->generateDouble() * double(m_h) * 2.0;

            flake.vt = (0.7 + rng->generateDouble() * 0.5)
                       * (0.65 + flake.sizeNorm * 0.9);

            flake.alpha = double(140 + rng->bounded(81)) / 255.0;
            flake.drawAlpha = flake.alpha;
            flake.activity = 1.0;

            flake.rotation = rng->generateDouble() * TAU;
            flake.rotationSpeed = -0.03 + rng->generateDouble() * 0.06;

            flake.swayAmp = (10.0 + rng->generateDouble() * 18.0)
                            * (1.0 - flake.sizeNorm * 0.4);
            flake.swaySpeed = 0.015 + rng->generateDouble() * 0.025;
            flake.swayPhase = rng->generateDouble() * TAU;

            flake.flutterSpeed = 0.012 + rng->generateDouble() * 0.018;
            flake.flutterAmp = 0.25 + rng->generateDouble() * 0.45;
            flake.flutterPhase = rng->generateDouble() * TAU;

            flake.drift = -0.3 + rng->generateDouble() * 0.6;

            flake.vx = rng->generateDouble() * 0.4 - 0.2;
            flake.vy = flake.vt;
            flake.spinBoost = 0.0;
            flake.lifePhase = rng->generateDouble() * TAU;
            flake.lifeSpeed = 0.002 + rng->generateDouble() * 0.004;
        }
        resetWeather();
    }

    void resetWeather()
    {
        QRandomGenerator *rng = QRandomGenerator::global();
        m_intensity = 0.0;
        m_targetIntensity = 0.0;
        m_eventTimer = 0.0;
        m_eventDuration = 5.0 + rng->generateDouble() * 9.0;
        m_wind = 0.0;
        m_windTarget = 0.0;
        m_windTimer = 0.0;
        m_windDuration = 6.0 + rng->generateDouble() * 8.0;
        m_gusts.clear();
        m_gustTimer = 2.0 + rng->generateDouble() * 4.0;
    }

    void hideAll()
    {
        resetWeather();
        for (Flake &f : m_flakes) {
            f.activity = 0.0;
            f.drawAlpha = 0.0;
            f.vx = 0.0;
            f.vy = 0.0;
        }
    }

    void update(double dtFactor, const CharacterManager *chars = nullptr,
                const std::vector<IceFieldBody> *ice = nullptr)
    {
        m_ice = ice;
        const double dtSec = dtFactor / kFps;
        m_time += dtSec;
        advanceWeather(dtSec);

        m_wake.clear();
        if (chars)
            chars->appendWake(m_wake);
        buildWakeFx();
        advanceGusts(dtFactor);

        const bool hasWake = !m_wakeFx.empty();
        const bool hasGusts = !m_gusts.empty();
        const bool hasIce = m_ice && !m_ice->empty();

        const double wMax = double(m_w);
        const double hMax = double(m_h);
        const size_t n = m_flakes.size();
        const double visible = m_intensity * double(n);
        const double speedMul = 0.65 + 0.35 * m_intensity;

        if (m_spinDtFactor != dtFactor) {
            m_spinDampFactor = std::pow(kSpinDamp, dtFactor);
            m_spinDtFactor = dtFactor;
        }
        const double spinDampFactor = m_spinDampFactor;

        for (size_t i = 0; i < n; ++i) {
            Flake &flake = m_flakes[i];

            const double slot = std::clamp((visible - double(i)) / kFadeFlakes, 0.0, 1.0);
            flake.activity += (slot - flake.activity) * std::min(1.0, dtSec * 2.0);

            if (flake.activity <= 0.01) {
                flake.drawAlpha = 0.0;
                continue;
            }

            flake.swayPhase += flake.swaySpeed * dtFactor;
            flake.flutterPhase += flake.flutterSpeed * dtFactor;
            if (flake.flutterPhase >= TAU)
                flake.flutterPhase -= TAU;
            flake.rotation += (flake.rotationSpeed + flake.spinBoost) * dtFactor;
            if (flake.rotation >= TAU)
                flake.rotation -= TAU;
            else if (flake.rotation <= -TAU)
                flake.rotation += TAU;
            flake.spinBoost *= spinDampFactor;

            flake.lifePhase += flake.lifeSpeed * dtFactor;
            if (flake.lifePhase >= TAU)
                flake.lifePhase -= TAU;

            if (hasWake)
                applyWakes(flake, dtFactor);
            if (hasGusts)
                applyGusts(flake, dtFactor);
            if (hasIce)
                applyIceFlows(flake, dtFactor);

            const double windX = windAt(flake.y);
            const double updraft = updraftAt(flake.x, flake.y);
            const double vt = flake.vt * speedMul;

            flake.vy += (vt + updraft - flake.vy) * std::min(1.0, dtFactor * kVertK);
            flake.vx += (windX - flake.vx) * std::min(1.0, dtFactor * kHorizK);

            flake.vx = std::clamp(flake.vx, -kMaxDrift, kMaxDrift);
            flake.vy = std::clamp(flake.vy, -kMaxLift, kMaxFall);

            const double swayDamp = 1.0 - std::min(0.6, std::abs(windX) * 0.35);
            flake.baseX += (flake.drift * (0.35 + m_wind * 0.9) + flake.vx) * dtFactor;
            flake.x = flake.baseX + std::sin(flake.swayPhase) * flake.swayAmp * swayDamp;
            flake.y += (flake.vy + std::sin(flake.flutterPhase) * flake.flutterAmp) * dtFactor;

            if (flake.y > hMax + 20.0) {
                flake.y = -20.0;
                flake.x = rngFrac() * wMax;
                flake.baseX = flake.x;
                flake.vx = 0.0;
                flake.vy = vt;
            }

            if (flake.x > wMax + 30.0) {
                flake.x = -30.0;
                flake.baseX = -30.0;
            } else if (flake.x < -30.0) {
                flake.x = wMax + 30.0;
                flake.baseX = wMax + 30.0;
            }

            const double shimmer = 0.75 + 0.25 * std::sin(flake.lifePhase);
            flake.drawAlpha = flake.alpha * flake.activity * shimmer;
        }
    }

    void setLook(double nightFactor, double warmth, bool dawn)
    {
        setLookQuant(lookquant::quantize(nightFactor),
                     lookquant::quantize(warmth), dawn);
    }

    void primeLook(double nightFactor, double warmth, bool dawn)
    {
        setLookQuant(lookquant::quantize(nightFactor),
                     lookquant::quantize(warmth), dawn);
    }

    void drawFar(QPainter &painter) const { drawLayer(painter, false); }
    void drawNear(QPainter &painter) const { drawLayer(painter, true); }

private:
    static constexpr double TAU = 6.283185307179586;
    static constexpr int kDpr = 4;

    static constexpr double kLayerSplit = 11.0;
    static constexpr double kFps = 60.0;
    static constexpr double kFadeFlakes = 8.0;

    static constexpr double kWakeRadius = 110.0;
    static constexpr double kWakeRadiusSq = kWakeRadius * kWakeRadius;
    static constexpr double kWakeMaxGap = 55.0;
    static constexpr size_t kWakeMaxSamples = 28;

    static constexpr double kPush = 0.10;
    static constexpr double kCarry = 0.12;
    static constexpr double kSuck = 0.08;
    static constexpr double kLift = 0.05;
    static constexpr double kWakeVortex = 0.05;
    static constexpr double kWakeSpin = 0.02;

    static constexpr double kGustCarry = 0.08;
    static constexpr double kGustSwirl = 0.05;
    static constexpr double kGustSpin = 0.02;

    static constexpr double kIceField = 150.0;
    static constexpr double kIceCarry = 0.16;
    static constexpr double kIcePush = 0.10;
    static constexpr double kIceSuck = 0.08;
    static constexpr double kIceEject = 3.0;
    static constexpr double kIceSpin = 0.03;

    static constexpr double kTurb = 0.25;
    static constexpr double kUpdraft = 0.18;
    static constexpr double kVertK = 0.055;
    static constexpr double kHorizK = 0.035;

    static constexpr double kSpinDamp = 0.90;
    static constexpr double kMaxDrift = 6.0;
    static constexpr double kMaxLift = 5.0;
    static constexpr double kMaxFall = 3.0;

    static constexpr int kPixmapLogical = 23;
    static constexpr int kAngleSteps = 36;
    static constexpr int kSizeCount = 7;
    static constexpr size_t kLookCacheCap = 6;

    struct Flake {
        double x = 0.0, y = 0.0;
        double baseX = 0.0;
        double size = 8.0;
        double sizeNorm = 0.0;
        double massK = 1.0;
        double vt = 1.0;
        double alpha = 0.7;
        double drawAlpha = 0.7;
        double activity = 1.0;
        double rotation = 0.0;
        double rotationSpeed = 0.0;
        double swayAmp = 0.0, swaySpeed = 0.0, swayPhase = 0.0;
        double flutterAmp = 0.3, flutterSpeed = 0.015, flutterPhase = 0.0;
        double drift = 0.0;
        double vx = 0.0;
        double vy = 1.0;
        double spinBoost = 0.0;
        double lifePhase = 0.0;
        double lifeSpeed = 0.0;
    };

    struct Gust {
        double x = 0.0;
        double y = 0.0;
        double r = 0.0;
        double rSq = 0.0;
        double vx = 0.0;
        double vy = 0.0;
        double life = 0.0;
        double maxLife = 1.0;
        double strength = 1.0;
        double fade = 1.0;
        double spinSign = 1.0;
    };

    struct WakeFx {
        double x = 0.0;
        double y = 0.0;
        double vx = 0.0;
        double vy = 0.0;
        double ux = 0.0;
        double uy = 0.0;
        double speed = 0.0;
    };

    struct SnowLook {
        QColor flake;
        QColor glow;
        int glowA = 0;
    };

    struct LookCache {
        QImage base;
        std::vector<QPixmap> rots;
        qreal logicalSize = 0.0;
    };

    static double rngFrac()
    {
        return QRandomGenerator::global()->generateDouble();
    }

    static int angleIndex(double rotation)
    {
        double r = std::fmod(rotation, TAU);
        if (r < 0.0)
            r += TAU;
        int idx = int(r * double(kAngleSteps) / TAU);
        if (idx >= kAngleSteps)
            idx = kAngleSteps - 1;
        return idx;
    }

    static int sizeIndex(double size)
    {
        int idx = int(size) - 8;
        if (idx < 0)
            idx = 0;
        if (idx >= kSizeCount)
            idx = kSizeCount - 1;
        return idx;
    }

    void buildWakeFx()
    {
        m_wakeFx.clear();
        if (m_wake.size() > kWakeMaxSamples) {
            const size_t cut = m_wake.size() - kWakeMaxSamples;
            m_wake.erase(m_wake.begin(), m_wake.begin() + long(cut));
        }

        m_wakeFx.reserve(m_wake.size() * 2);
        for (size_t i = 0; i < m_wake.size(); ++i) {
            const CharacterManager::Wake &s = m_wake[i];
            if (s.speed < 0.05)
                continue;
            pushWakeSample(s.x, s.y, s.vx, s.vy);

            if (i + 1 < m_wake.size()) {
                const CharacterManager::Wake &nx = m_wake[i + 1];
                if (nx.speed < 0.05)
                    continue;
                const double gap = std::hypot(nx.x - s.x, nx.y - s.y);
                const int fills = int(gap / kWakeMaxGap);
                for (int k = 1; k <= fills; ++k) {
                    const double t = double(k) / double(fills + 1);
                    pushWakeSample(s.x + (nx.x - s.x) * t,
                                   s.y + (nx.y - s.y) * t,
                                   s.vx + (nx.vx - s.vx) * t,
                                   s.vy + (nx.vy - s.vy) * t);
                }
            }
        }
    }

    void pushWakeSample(double x, double y, double vx, double vy)
    {
        const double sp = std::hypot(vx, vy);
        if (sp < 0.05)
            return;
        WakeFx fx;
        fx.x = x;
        fx.y = y;
        fx.vx = vx;
        fx.vy = vy;
        fx.ux = vx / sp;
        fx.uy = vy / sp;
        fx.speed = sp;
        m_wakeFx.push_back(fx);
    }

    double windAt(double y) const
    {
        return m_wind * (0.75 + 0.25 * std::sin(m_time * 0.35 + y * 0.004))
               + kTurb * std::sin(m_time * 0.9 + y * 0.011);
    }

    double updraftAt(double x, double y) const
    {
        return kUpdraft * std::sin(m_time * 0.6 + x * 0.006 + y * 0.003);
    }

    void advanceWeather(double dtSec)
    {
        m_eventTimer += dtSec;
        if (m_eventTimer >= m_eventDuration) {
            QRandomGenerator *rng = QRandomGenerator::global();
            const double r = rng->generateDouble();
            if (r < 0.22) {
                m_targetIntensity = 0.0;
            } else if (r < 0.82) {
                m_targetIntensity = 0.2 + rng->generateDouble() * 0.55;
            } else {
                m_targetIntensity = 0.8 + rng->generateDouble() * 0.2;
            }
            m_eventTimer = 0.0;
            m_eventDuration = 10.0 + rng->generateDouble() * 28.0;
        }

        const double rate = (m_targetIntensity < m_intensity)
                                ? (m_targetIntensity <= 0.0 ? 0.10 : 0.14)
                                : 0.18;
        m_intensity += (m_targetIntensity - m_intensity) * std::min(1.0, dtSec * rate);
        m_intensity = std::clamp(m_intensity, 0.0, 1.0);

        m_windTimer += dtSec;
        if (m_windTimer >= m_windDuration) {
            QRandomGenerator *rng = QRandomGenerator::global();
            m_windTarget = (-1.0 + rng->generateDouble() * 2.0) * (0.3 + 0.7 * m_intensity);
            m_windTimer = 0.0;
            m_windDuration = 4.0 + rng->generateDouble() * 10.0;
        }
        m_wind += (m_windTarget - m_wind) * std::min(1.0, dtSec * 0.5);
    }

    void advanceGusts(double dtFactor)
    {
        const double dtSec = dtFactor / kFps;
        m_gustTimer -= dtSec;
        if (m_gustTimer <= 0.0) {
            QRandomGenerator *rng = QRandomGenerator::global();
            Gust g;
            g.x = rng->generateDouble() * double(m_w);
            g.y = rng->generateDouble() * double(m_h);
            g.r = 120.0 + rng->generateDouble() * 200.0;
            g.rSq = g.r * g.r;
            const double ang = rng->generateDouble() * TAU;
            const double sp = (1.5 + rng->generateDouble() * 3.0)
                              * (0.4 + 0.6 * m_intensity);
            g.vx = std::cos(ang) * sp;
            g.vy = std::sin(ang) * sp * 0.4;
            g.maxLife = 2.0 + rng->generateDouble() * 3.0;
            g.life = g.maxLife;
            g.strength = 0.5 + rng->generateDouble() * 0.7;
            g.fade = 0.0;
            g.spinSign = (rng->generateDouble() < 0.5) ? -1.0 : 1.0;
            m_gusts.push_back(g);
            m_gustTimer = 3.0 + rng->generateDouble() * 7.0;
        }

        for (size_t i = 0; i < m_gusts.size();) {
            Gust &g = m_gusts[i];
            g.life -= dtSec;
            g.x += g.vx * dtFactor;
            g.y += g.vy * dtFactor;
            if (g.life <= 0.0) {
                m_gusts[i] = m_gusts.back();
                m_gusts.pop_back();
            } else {
                const double fadeIn = std::min(1.0, (g.maxLife - g.life) / 0.4);
                const double fadeOut = std::min(1.0, g.life / 1.0);
                g.fade = fadeIn * fadeOut * g.strength;
                ++i;
            }
        }
    }

    void applyWakes(Flake &f, double dtFactor)
    {
        const double massK = f.massK;
        for (const WakeFx &s : m_wakeFx) {
            const double dx = f.x - s.x;
            const double dy = f.y - s.y;
            const double d2 = dx * dx + dy * dy;
            if (d2 > kWakeRadiusSq || d2 < 1e-6)
                continue;
            const double d = std::sqrt(d2);
            const double q = 1.0 - d / kWakeRadius;
            const double dd = q * q;
            const double inv = 1.0 / d;
            const double nx = dx * inv;
            const double ny = dy * inv;
            const double along = (dx * s.ux + dy * s.uy) * inv;
            const double behind = std::clamp(-along, 0.0, 1.0);
            const double ahead = std::clamp(along, 0.0, 1.0);

            const double push = kPush * (0.4 + 1.1 * ahead) * dd * s.speed
                                * dtFactor * massK;
            f.vx += nx * push;
            f.vy += ny * push;

            if (behind > 0.0) {
                const double carry = kCarry * behind * dd * s.speed * dtFactor * massK;
                f.vx += s.ux * carry;
                f.vy += s.uy * carry;

                const double suck = kSuck * behind * dd * s.speed * dtFactor * massK;
                f.vx -= nx * suck;
                f.vy -= ny * suck;

                f.vy -= kLift * behind * dd * s.speed * dtFactor * massK;
            }

            const double cross = dx * s.uy - dy * s.ux;
            const double side = cross > 0.0 ? 1.0 : -1.0;
            const double vortex = kWakeVortex * dd * s.speed * dtFactor * massK;
            f.vx += s.uy * side * vortex;
            f.vy -= s.ux * side * vortex;

            f.spinBoost += dd * s.speed * kWakeSpin * dtFactor;
        }
    }

    void applyGusts(Flake &f, double dtFactor)
    {
        const double massK = f.massK;
        for (const Gust &g : m_gusts) {
            const double dx = f.x - g.x;
            const double dy = f.y - g.y;
            const double d2 = dx * dx + dy * dy;
            if (d2 > g.rSq || d2 < 1e-6)
                continue;
            const double d = std::sqrt(d2);
            const double q = 1.0 - d / g.r;
            const double k = q * g.fade * dtFactor * massK;
            f.vx += g.vx * kGustCarry * k;
            f.vy += g.vy * kGustCarry * k;
            f.vx += (-dy / d) * kGustSwirl * k * g.spinSign;
            f.vy += (dx / d) * kGustSwirl * k * g.spinSign;
            f.spinBoost += q * kGustSpin * dtFactor;
        }
    }

    void applyIceFlows(Flake &f, double dtFactor)
    {
        const double massK = f.massK;
        for (const IceFieldBody &b : *m_ice) {
            const double dx = f.x - b.cx;
            const double dy = f.y - b.cy;
            const double adx = std::abs(dx);
            const double ady = std::abs(dy);
            const double qx = adx - b.hw;
            const double qy = ady - b.hh;

            double nx = 0.0, ny = 0.0, d = 0.0;
            if (qx <= 0.0 && qy <= 0.0) {
                const double ex = b.hw - adx;
                const double ey = b.hh - ady;
                if (ex < ey) {
                    nx = (dx > 0.0) ? 1.0 : -1.0;
                    d = ex;
                } else {
                    ny = (dy > 0.0) ? 1.0 : -1.0;
                    d = ey;
                }
            } else {
                const double ox = std::max(qx, 0.0) * ((dx > 0.0) ? 1.0 : -1.0);
                const double oy = std::max(qy, 0.0) * ((dy > 0.0) ? 1.0 : -1.0);
                d = std::hypot(ox, oy);
                if (d > 1e-6) {
                    nx = ox / d;
                    ny = oy / d;
                }
            }
            if (d >= kIceField)
                continue;
            const double q = 1.0 - d / kIceField;
            const double dd = q * q * massK * dtFactor;

            if (qx <= 0.0 && qy <= 0.0) {
                f.vx += nx * kIceEject * dtFactor * massK;
                f.vy += ny * kIceEject * dtFactor * massK * (1.0 + b.vy * 0.4);
                f.spinBoost += q * kIceSpin * dtFactor;
                continue;
            }

            f.vy += b.vy * kIceCarry * dd;

            const double sx = (dx > 0.0) ? 1.0 : ((dx < 0.0) ? -1.0 : 0.0);
            if (dy > 0.0) {
                f.vx += sx * b.vy * kIcePush * dd;
                f.vy += b.vy * kIcePush * dd * q;
            } else {
                f.vx -= sx * b.vy * kIceSuck * dd;
            }

            f.spinBoost += q * b.vy * kIceSpin * dtFactor;
        }
    }

    void setLookQuant(double n, double w, bool d)
    {
        const quint64 key = lookquant::lookKey(n, w, d);
        if (m_activeValid && key == m_activeKey)
            return;

        m_nightF = n;
        m_warmth = w;
        m_dawn = d;

        auto it = m_cacheMap.find(key);
        if (it == m_cacheMap.end()) {
            evictIfNeeded(key);
            it = m_cacheMap.emplace(key, std::make_pair(makeLookCache(n, w, d),
                                                        std::list<quint64>::iterator()))
                     .first;
            m_lru.push_back(key);
            it->second.second = std::prev(m_lru.end());
        } else {
            m_lru.splice(m_lru.end(), m_lru, it->second.second);
        }

        m_active = &it->second.first;
        m_activeKey = key;
        m_activeValid = true;
    }

    void evictIfNeeded(quint64 protectKey)
    {
        if (m_cacheMap.size() < kLookCacheCap)
            return;
        std::vector<quint64> doomed;
        for (const quint64 k : m_lru) {
            if (k == protectKey || k == m_activeKey)
                continue;
            doomed.push_back(k);
            if (m_cacheMap.size() - doomed.size() < kLookCacheCap)
                break;
        }
        for (const quint64 k : doomed) {
            m_lru.remove(k);
            m_cacheMap.erase(k);
        }
    }

    static LookCache makeLookCache(double n, double w, bool d)
    {
        LookCache lc;
        lc.logicalSize = qreal(kPixmapLogical);
        lc.base = makeFlakeImage(makeLook(n, w, d), kPixmapLogical * kDpr);
        lc.rots.assign(size_t(kAngleSteps * kSizeCount), QPixmap());
        return lc;
    }

    static QImage makeFlakeImage(const SnowLook &look, int imgSize)
    {
        const int alpha = 255;
        const int r = look.flake.red();
        const int g = look.flake.green();
        const int b = look.flake.blue();

        const double size = kMasterSize;
        const double glowR = size * 0.72;
        const double c = double(imgSize) / 2.0;
        const double s = double(kDpr);

        QImage img(imgSize, imgSize, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);

        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);

        if (look.glowA > 0) {
            QRadialGradient glow(c, c, glowR * s);
            glow.setColorAt(0.0, withA(look.glow, look.glowA));
            glow.setColorAt(0.5, withA(look.glow, look.glowA / 2));
            glow.setColorAt(1.0, withA(look.glow, 0));
            p.setBrush(QBrush(glow));
            p.drawEllipse(QPointF(c, c), glowR * s, glowR * s);
        }

        p.save();
        p.translate(c, c);
        const double armLen = size * 0.42 * s;

        for (int i = 0; i < 6; ++i) {
            p.save();
            p.rotate(60.0 * i);

            for (int seg = 0; seg < 3; ++seg) {
                const double segY = -armLen * (0.25 + seg * 0.28);
                const double segH = armLen * 0.24 * (1.0 - seg * 0.18);
                const double segW = size * 0.055 * (1.0 - seg * 0.12) * s;
                const int segA = int(alpha * (0.85 - seg * 0.10));
                p.setBrush(QColor(r, g, b, segA));
                p.drawEllipse(QPointF(0.0, segY), segW, segH);
            }

            p.save();
            p.translate(0.0, -armLen * 0.53);
            for (double ba : {50.0, -50.0}) {
                p.save();
                p.rotate(ba);
                p.setBrush(QColor(r, g, b, int(alpha * 0.50)));
                p.drawEllipse(QPointF(0.0, -size * 0.08 * s),
                              size * 0.02 * s, size * 0.06 * s);
                p.translate(0.0, -size * 0.08 * s);
                p.setBrush(QColor(r, g, b, int(alpha * 0.30)));
                p.drawEllipse(QPointF(0.0, -size * 0.05 * s),
                              size * 0.015 * s, size * 0.04 * s);
                p.restore();
            }
            p.restore();

            const int tipA = std::min(255, int(alpha * 0.9) + 30);
            p.setBrush(QColor(std::min(255, r + 15), std::min(255, g + 10), b, tipA));
            p.drawEllipse(QPointF(0.0, -armLen), size * 0.025 * s, size * 0.025 * s);

            p.restore();
        }

        const double coreR = size * 0.09 * s;
        QRadialGradient core(0.0, 0.0, coreR);
        core.setColorAt(0.0, QColor(255, 255, 255, std::min(255, alpha + 60)));
        core.setColorAt(0.5, QColor(r, g, b, std::min(255, alpha + 30)));
        core.setColorAt(1.0, QColor(r, g, b, int(alpha * 0.5)));
        p.setBrush(QBrush(core));
        p.drawEllipse(QPointF(0.0, 0.0), coreR, coreR);

        p.restore();
        p.end();
        return img;
    }

    static QPixmap rotateBase(const QImage &base, int angleIdx, int devSize)
    {
        QImage out(devSize, devSize, QImage::Format_ARGB32_Premultiplied);
        out.fill(Qt::transparent);

        QPainter p(&out);
        p.setRenderHints(QPainter::Antialiasing
                             | QPainter::SmoothPixmapTransform,
                         true);
        p.translate(qreal(devSize) * 0.5, qreal(devSize) * 0.5);
        p.rotate(double(angleIdx) * 360.0 / double(kAngleSteps));
        p.drawImage(qreal(-devSize) * 0.5, qreal(-devSize) * 0.5, base);
        p.end();

        QPixmap pix = QPixmap::fromImage(std::move(out));
        pix.setDevicePixelRatio(qreal(kDpr));
        return pix;
    }

    void drawLayer(QPainter &painter, bool near) const
    {
        LookCache *lc = m_active;
        if (!lc)
            return;

        painter.save();
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

        const qreal ls = lc->logicalSize;
        const QRectF fullSrc(0.0, 0.0, qreal(lc->base.width()),
                             qreal(lc->base.height()));

        for (const Flake &f : m_flakes) {
            if (f.drawAlpha <= 0.004)
                continue;
            if ((f.size >= kLayerSplit) != near)
                continue;

            const int slot = angleIndex(f.rotation) * kSizeCount + sizeIndex(f.size);
            QPixmap &pix = lc->rots[size_t(slot)];
            if (pix.isNull())
                pix = rotateBase(lc->base, angleIndex(f.rotation),
                                 int(ls) * kDpr);

            const qreal w = ls * (f.size / kMasterSize);
            painter.setOpacity(f.drawAlpha);
            painter.drawPixmap(QRectF(f.x - w * 0.5, f.y - w * 0.5, w, w),
                               pix, fullSrc);
        }

        painter.restore();
    }

    static SnowLook makeLook(double nightF, double warmth, bool dawn)
    {
        SnowLook look = mixLook(DAY_LOOK, NIGHT_LOOK, nightF);
        if (warmth > 0.0)
            look = mixLook(look, dawn ? DAWN_LOOK : SUNSET_LOOK, warmth);
        return look;
    }

    static SnowLook mixLook(const SnowLook &a, const SnowLook &b, double t)
    {
        SnowLook result;
        result.flake = mixC(a.flake, b.flake, t);
        result.glow = mixC(a.glow, b.glow, t);
        result.glowA = int(a.glowA + (b.glowA - a.glowA) * t);
        return result;
    }

    static QColor mixC(const QColor &a, const QColor &b, double t)
    {
        t = std::clamp(t, 0.0, 1.0);
        return QColor(int(a.red() + (b.red() - a.red()) * t),
                      int(a.green() + (b.green() - a.green()) * t),
                      int(a.blue() + (b.blue() - a.blue()) * t));
    }

    static QColor withA(const QColor &color, int alpha)
    {
        QColor result = color;
        result.setAlpha(std::max(0, alpha));
        return result;
    }

    int m_w = 0, m_h = 0;
    std::vector<Flake> m_flakes;

    double m_time = 0.0;
    double m_intensity = 0.0;
    double m_targetIntensity = 0.0;
    double m_eventTimer = 0.0;
    double m_eventDuration = 12.0;
    double m_wind = 0.0;
    double m_windTarget = 0.0;
    double m_windTimer = 0.0;
    double m_windDuration = 6.0;

    std::vector<Gust> m_gusts;

    double m_gustTimer = 0.0;

    std::vector<CharacterManager::Wake> m_wake;
    std::vector<WakeFx> m_wakeFx;

    const std::vector<IceFieldBody> *m_ice = nullptr;

    double m_spinDtFactor = -1.0;
    double m_spinDampFactor = 1.0;

    double m_nightF = -1.0;
    double m_warmth = -1.0;
    bool m_dawn = false;
    LookCache *m_active = nullptr;
    quint64 m_activeKey = 0;
    bool m_activeValid = false;

    std::map<quint64, std::pair<LookCache, std::list<quint64>::iterator>> m_cacheMap;
    std::list<quint64> m_lru;

    static constexpr double kMasterSize = 14.0;

    static const SnowLook DAY_LOOK;
    static const SnowLook NIGHT_LOOK;
    static const SnowLook SUNSET_LOOK;
    static const SnowLook DAWN_LOOK;
};

const SnowRenderer::SnowLook SnowRenderer::DAY_LOOK = {
    QColor(255, 255, 255),
    QColor(240, 248, 255),
    26,
};

const SnowRenderer::SnowLook SnowRenderer::NIGHT_LOOK = {
    QColor(214, 232, 255),
    QColor(150, 200, 255),
    110,
};

const SnowRenderer::SnowLook SnowRenderer::SUNSET_LOOK = {
    QColor(255, 205, 180),
    QColor(255, 140, 110),
    96,
};

const SnowRenderer::SnowLook SnowRenderer::DAWN_LOOK = {
    QColor(255, 220, 226),
    QColor(255, 160, 170),
    92,
};

#endif
