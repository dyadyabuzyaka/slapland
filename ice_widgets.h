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

#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QComboBox>
#include <QEvent>
#include <QGraphicsEffect>
#include <QImage>
#include <QPaintEvent>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPointF>
#include <QPolygonF>
#include <QPushButton>
#include <QResizeEvent>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <vector>

namespace iceui {

struct Rng {
    int m_state;

    explicit Rng(int seed) : m_state(seed) {}

    int next()
    {
        m_state = int((long long)m_state * 1664525 + 1013904223);
        return m_state & 0x7fffffff;
    }

    qreal uniform(qreal lo, qreal hi)
    {
        return lo + (hi - lo) * qreal(next() % 1000001) / 1000000.0;
    }

    int uniformInt(int lo, int hi)
    {
        return lo + next() % (hi - lo + 1);
    }

    qreal gauss(qreal sigma)
    {
        qreal u1 = (qreal(next()) + 1.0) / 2147483648.0;
        qreal u2 = (qreal(next()) + 1.0) / 2147483648.0;
        return sigma * std::sqrt(-2.0 * std::log(u1)) * std::cos(6.283185307179586 * u2);
    }
};

inline QColor mixC(const QColor &a, const QColor &b, qreal t)
{
    return QColor(int(a.red() + (b.red() - a.red()) * t),
                  int(a.green() + (b.green() - a.green()) * t),
                  int(a.blue() + (b.blue() - a.blue()) * t));
}

inline QColor withAlpha(const QColor &c, int alpha)
{
    QColor r = c;
    r.setAlpha(alpha);
    return r;
}

struct UiLayer { int r, g, b, a; };

struct UiLook {
    QColor glow;
    UiLayer layers[3];
    QColor spark;
    QColor highlight;
    int highlightA;
    QColor text;
};

inline const UiLook &dayLook()
{
    static const UiLook look = {
        QColor(120, 170, 220),
        { { 95, 145, 198, 200}, {150, 195, 232, 235}, {210, 235, 252, 250} },
        QColor(255, 255, 255),
        QColor(255, 255, 255), 110,
        QColor( 95, 145, 198)
    };
    return look;
}

inline const UiLook &nightLook()
{
    static const UiLook look = {
        QColor( 70, 100, 160),
        { { 40,  62, 112, 185}, { 78, 110, 160, 230}, {135, 168, 212, 248} },
        QColor(180, 205, 255),
        QColor(190, 210, 255),  90,
        QColor( 40,  62, 112)
    };
    return look;
}

inline const UiLook &sunsetLook()
{
    static const UiLook look = {
        QColor(255, 150,  90),
        { {255, 155, 102, 190}, {255, 200, 148, 230}, {255, 240, 215, 250} },
        QColor(255, 240, 215),
        QColor(255, 235, 205), 115,
        QColor(255, 155, 102)
    };
    return look;
}

inline const UiLook &dawnLook()
{
    static const UiLook look = {
        QColor(250, 140, 170),
        { {222, 128, 173, 190}, {249, 183, 202, 230}, {255, 232, 235, 250} },
        QColor(255, 245, 250),
        QColor(255, 225, 235), 115,
        QColor(222, 128, 173)
    };
    return look;
}

inline UiLook mixLook(const UiLook &a, const UiLook &b, qreal t)
{
    UiLook result;
    result.glow = mixC(a.glow, b.glow, t);
    for (int i = 0; i < 3; ++i) {
        result.layers[i].r = int(a.layers[i].r + (b.layers[i].r - a.layers[i].r) * t);
        result.layers[i].g = int(a.layers[i].g + (b.layers[i].g - a.layers[i].g) * t);
        result.layers[i].b = int(a.layers[i].b + (b.layers[i].b - a.layers[i].b) * t);
        result.layers[i].a = int(a.layers[i].a + (b.layers[i].a - a.layers[i].a) * t);
    }
    result.spark = mixC(a.spark, b.spark, t);
    result.highlight = mixC(a.highlight, b.highlight, t);
    result.highlightA = int(a.highlightA + (b.highlightA - a.highlightA) * t);
    result.text = mixC(a.text, b.text, t);
    return result;
}

inline UiLook uiLook(qreal nightF, qreal warmth, bool dawn)
{
    UiLook look = mixLook(dayLook(), nightLook(), nightF);
    if (warmth > 0.0)
        look = mixLook(look, dawn ? dawnLook() : sunsetLook(), warmth);
    return look;
}

inline QColor uiTextColor(qreal nightF, qreal warmth, bool dawn)
{
    return uiLook(nightF, warmth, dawn).text;
}

inline QPolygonF roundedRectOutline(const QRectF &rc, qreal rad, int edgeSegs, int cornerSegs)
{
    rad = std::min(rad, std::min(rc.width(), rc.height()) / 2.0);
    QPolygonF poly;
    poly.reserve(4 * (cornerSegs + 1) + 4 * edgeSegs);

    const QPointF c1(rc.left() + rad, rc.top() + rad);
    const QPointF c2(rc.right() - rad, rc.top() + rad);
    const QPointF c3(rc.right() - rad, rc.bottom() - rad);
    const QPointF c4(rc.left() + rad, rc.bottom() - rad);

    auto arc = [&](const QPointF &cc, qreal a0, qreal a1) {
        for (int i = 0; i <= cornerSegs; ++i) {
            const qreal a = qDegreesToRadians(a0 + (a1 - a0) * i / cornerSegs);
            poly.append(QPointF(cc.x() + std::cos(a) * rad, cc.y() + std::sin(a) * rad));
        }
    };
    auto edgeH = [&](qreal x0, qreal x1, qreal y) {
        for (int i = 1; i <= edgeSegs; ++i) {
            const qreal t = qreal(i) / edgeSegs;
            poly.append(QPointF(x0 + (x1 - x0) * t, y));
        }
    };
    auto edgeV = [&](qreal y0, qreal y1, qreal x) {
        for (int i = 1; i <= edgeSegs; ++i) {
            const qreal t = qreal(i) / edgeSegs;
            poly.append(QPointF(x, y0 + (y1 - y0) * t));
        }
    };

    arc(c1, 180.0, 270.0);
    edgeH(c1.x(), c2.x(), rc.top());
    arc(c2, 270.0, 360.0);
    edgeV(c2.y(), c3.y(), rc.right());
    arc(c3, 0.0, 90.0);
    edgeH(c3.x(), c4.x(), rc.bottom());
    arc(c4, 90.0, 180.0);
    edgeV(c4.y(), c1.y(), rc.left());
    return poly;
}

inline QPolygonF resamplePolygonClosed(const QPolygonF &src, qreal step)
{
    const int n = int(src.size());
    if (n < 2)
        return src;
    step = std::max(2.0, step);
    QPolygonF out;
    out.reserve(n * 2 + 8);
    for (int i = 0; i + 1 < n; ++i) {
        const QPointF &a = src[i];
        const QPointF &b = src[i + 1];
        const qreal len = std::hypot(b.x() - a.x(), b.y() - a.y());
        const int parts = std::max(1, int(std::lround(len / step)));
        for (int k = 0; k < parts; ++k) {
            const qreal t = qreal(k) / parts;
            out.append(QPointF(a.x() + (b.x() - a.x()) * t,
                               a.y() + (b.y() - a.y()) * t));
        }
    }
    return out;
}

inline QPolygonF floeJitter(const QPolygonF &src, Rng &rng, qreal amp)
{
    const int n = int(src.size());
    if (n < 3 || amp <= 0.0)
        return src;

    std::vector<qreal> raw((size_t(n)));
    std::vector<qreal> off((size_t(n)));

    for (int i = 0; i < n; ++i)
        raw[size_t(i)] = rng.uniform(-1.0, 1.0);
    for (int i = 0; i < n; ++i) {
        const qreal prev = raw[size_t((i + n - 1) % n)];
        const qreal next = raw[size_t((i + 1) % n)];
        off[size_t(i)] = 0.5 * raw[size_t(i)] + 0.25 * (prev + next);
    }

    QPolygonF out;
    out.reserve(size_t(n));
    for (int i = 0; i < n; ++i) {
        const QPointF &pa = src[size_t((i + n - 1) % n)];
        const QPointF &pb = src[size_t(i)];
        const QPointF &pc = src[size_t((i + 1) % n)];
        const qreal dx1 = pb.x() - pa.x();
        const qreal dy1 = pb.y() - pa.y();
        const qreal len1 = std::hypot(dx1, dy1);
        const qreal dx2 = pc.x() - pb.x();
        const qreal dy2 = pc.y() - pb.y();
        const qreal len2 = std::hypot(dx2, dy2);
        qreal nx = 0.0, ny = 0.0;
        if (len1 > 1e-9 && len2 > 1e-9) {
            nx = dy1 / len1 + dy2 / len2;
            ny = -dx1 / len1 - dx2 / len2;
            const qreal nl = std::hypot(nx, ny);
            if (nl > 1e-9) {
                nx /= nl;
                ny /= nl;
            }
        }
        out.append(QPointF(pb.x() + nx * (off[size_t(i)] * amp),
                           pb.y() + ny * (off[size_t(i)] * amp)));
    }
    return out;
}

inline QPolygonF floeOutline(const QPolygonF &src, Rng &rng, qreal amp, qreal size)
{
    return floeJitter(resamplePolygonClosed(src, std::max(3.0, size * 0.02)),
                      rng, amp);
}

inline QPolygonF scalePolygon(const QPolygonF &src, const QPointF &center, qreal k)
{
    QPolygonF out;
    out.reserve(src.size());
    for (const QPointF &pt : src)
        out.append(QPointF(center.x() + (pt.x() - center.x()) * k,
                           center.y() + (pt.y() - center.y()) * k));
    return out;
}

inline bool canPlaceSpark(const std::vector<QPointF> &placed, const QPointF &pt,
                          const QRectF &rc, qreal margin, qreal minDist)
{
    if (!rc.adjusted(margin, margin, -margin, -margin).contains(pt))
        return false;
    for (const QPointF &e : placed) {
        const qreal dx = pt.x() - e.x();
        const qreal dy = pt.y() - e.y();
        if (dx * dx + dy * dy < minDist * minDist)
            return false;
    }
    return true;
}

struct SparkShape {
    int kind = 0;
    QPointF pos;
    qreal r = 0.0;
    int a1 = 0;
    int a2 = 0;
    int a3 = 0;
    qreal rot = 0.0;
};

inline void recordSparkClusters(std::vector<SparkShape> &out, Rng &rng,
                                std::vector<QPointF> &placed,
                                const QRectF &rc, qreal size, qreal density)
{
    const QPointF c = rc.center();
    const qreal margin = size * 0.10;
    const qreal minDist = size * 0.09;

    const int clusters = std::max(1, int(std::lround(rng.uniform(2.0, 4.0) * density)));
    for (int i = 0; i < clusters; ++i) {
        const qreal clusterAngle = rng.uniform(0.0, 6.283185307179586);
        const qreal clusterDist = rng.uniform(0.0, size * 0.22);
        const qreal cx = c.x() + std::cos(clusterAngle) * clusterDist;
        const qreal cy = c.y() + std::sin(clusterAngle) * clusterDist;

        const int dots = rng.uniformInt(1, 3);
        for (int k = 0; k < dots; ++k) {
            const qreal px = cx + rng.gauss(size * 0.03);
            const qreal py = cy + rng.gauss(size * 0.03);
            const qreal coreR = rng.uniform(1.2, 2.6);
            if (!canPlaceSpark(placed, QPointF(px, py), rc, margin, minDist))
                continue;
            placed.emplace_back(px, py);

            SparkShape s;
            s.kind = 0;
            s.pos = QPointF(px, py);
            s.r = coreR;
            s.a1 = rng.uniformInt(150, 210);
            s.a2 = rng.uniformInt(40, 90);
            s.a3 = rng.uniformInt(200, 255);
            out.push_back(s);
        }
    }
}

inline void recordScatteredSparks(std::vector<SparkShape> &out, Rng &rng,
                                  std::vector<QPointF> &placed,
                                  const QRectF &rc, qreal size, qreal density)
{
    const QPointF c = rc.center();
    const qreal margin = size * 0.10;
    const qreal minDist = size * 0.09;

    const int scattered = std::max(2, int(std::lround(rng.uniform(3.0, 6.0) * density)));
    for (int i = 0; i < scattered; ++i) {
        const qreal px = c.x() + rng.gauss(size * 0.24);
        const qreal py = c.y() + rng.gauss(size * 0.24);
        const qreal radius = rng.uniform(0.7, 1.5);
        if (!canPlaceSpark(placed, QPointF(px, py), rc, margin, minDist))
            continue;
        placed.emplace_back(px, py);

        SparkShape s;
        s.kind = 1;
        s.pos = QPointF(px, py);
        s.r = radius;
        s.a1 = rng.uniformInt(150, 240);
        out.push_back(s);
    }
}

inline void recordSparkStreaks(std::vector<SparkShape> &out, Rng &rng,
                               std::vector<QPointF> &placed,
                               const QRectF &rc, qreal size, qreal density)
{
    const QPointF c = rc.center();
    const qreal margin = size * 0.10;
    const qreal minDist = size * 0.09;

    const int streaks = std::max(1, int(std::lround(rng.uniform(1.0, 3.0) * density)));
    for (int i = 0; i < streaks; ++i) {
        const qreal px = c.x() + rng.gauss(size * 0.18);
        const qreal py = c.y() + rng.gauss(size * 0.18);
        const qreal radius = rng.uniform(0.8, 1.6);
        if (!canPlaceSpark(placed, QPointF(px, py), rc, margin, minDist))
            continue;
        placed.emplace_back(px, py);

        SparkShape s;
        s.kind = 2;
        s.pos = QPointF(px, py);
        s.r = radius;
        s.rot = rng.uniform(0.0, 180.0);
        s.a1 = rng.uniformInt(90, 170);
        out.push_back(s);
    }
}

class IceSprite
{
public:
    void setGeometry(const QSize &sz, int seed, qreal rad, qreal jitterAmp, qreal sparkDensity)
    {
        if (sz.isEmpty()) {
            m_size = QSize();
            m_buf = QImage();
            m_sprite = QPixmap();
            return;
        }
        if (m_size == sz && m_seed == seed && m_rad == rad &&
            m_amp == jitterAmp && m_density == sparkDensity)
            return;
        m_size = sz;
        m_seed = seed;
        m_rad = rad;
        m_amp = jitterAmp;
        m_density = sparkDensity;
        m_sprite = QPixmap();
        buildShapes();
        compose();
    }

    void setLook(qreal nightF, qreal warmth, bool dawn)
    {
        if (m_size.isEmpty())
            return;
        if (nightF == m_nightF && warmth == m_warmth && dawn == m_dawn && !m_sprite.isNull())
            return;
        m_nightF = nightF;
        m_warmth = warmth;
        m_dawn = dawn;
        compose();
    }

    void paint(QPainter *painter, const QRect &r)
    {
        if (m_sprite.isNull()) {
            if (m_size.isEmpty())
                return;
            compose();
            if (m_sprite.isNull())
                return;
        }
        painter->drawPixmap(r, m_sprite);
    }

private:
    void buildShapes()
    {
        const QRectF rc(1.0, 1.0, m_size.width() - 2.0, m_size.height() - 2.0);
        const QPointF center = rc.center();
        const qreal size = qMin(rc.width(), rc.height());
        Rng rng(m_seed);

        const QPolygonF base = roundedRectOutline(rc, m_rad, 2, 6);
        const QPolygonF floe = floeOutline(base, rng, m_amp, size);

        static const qreal kScales[3] = {1.00, 0.88, 0.74};
        for (int i = 0; i < 3; ++i) {
            QPolygonF poly = floeJitter(scalePolygon(floe, center, kScales[i]),
                                        rng, m_amp * 0.4);
            poly.translate(rng.uniform(-2.0, 2.0), rng.uniform(-2.0, 2.0));
            m_layerPolys[i] = poly;
        }

        m_sparks.clear();
        std::vector<QPointF> placed;
        recordSparkClusters(m_sparks, rng, placed, rc, size, m_density);
        recordScatteredSparks(m_sparks, rng, placed, rc, size, m_density);
        recordSparkStreaks(m_sparks, rng, placed, rc, size, m_density);
    }

    void compose()
    {
        if (m_size.isEmpty())
            return;

        const UiLook look = uiLook(m_nightF, m_warmth, m_dawn);

        if (m_buf.size() != m_size ||
            m_buf.format() != QImage::Format_ARGB32_Premultiplied) {
            m_buf = QImage(m_size, QImage::Format_ARGB32_Premultiplied);
        }
        m_buf.fill(Qt::transparent);

        QPainter p(&m_buf);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);

        const QRectF rc(1.0, 1.0, m_size.width() - 2.0, m_size.height() - 2.0);
        const QPointF center = rc.center();
        const qreal size = qMin(rc.width(), rc.height());

        const qreal glowR = size * 0.75;
        QRadialGradient glow(center, glowR);
        glow.setColorAt(0.0, withAlpha(look.glow, 70));
        glow.setColorAt(0.6, withAlpha(look.glow, 35));
        glow.setColorAt(1.0, withAlpha(look.glow, 0));
        p.setBrush(glow);
        p.drawEllipse(center, glowR, glowR);

        for (int i = 0; i < 3; ++i) {
            p.setBrush(QColor(look.layers[i].r, look.layers[i].g,
                              look.layers[i].b, look.layers[i].a));
            p.drawPolygon(m_layerPolys[i]);
        }

        const QColor &sp = look.spark;
        for (const SparkShape &s : m_sparks) {
            if (s.kind == 0) {
                const qreal gr = s.r * 2.2;
                QRadialGradient g(s.pos, gr);
                g.setColorAt(0.0, withAlpha(sp, s.a1));
                g.setColorAt(0.4, withAlpha(sp, s.a2));
                g.setColorAt(1.0, withAlpha(sp, 0));
                p.setBrush(g);
                p.drawEllipse(s.pos, gr, gr);
                p.setBrush(withAlpha(sp, s.a3));
                p.drawEllipse(s.pos, s.r * 0.5, s.r * 0.5);
            } else if (s.kind == 1) {
                p.setBrush(withAlpha(sp, s.a1));
                p.drawEllipse(s.pos, s.r, s.r);
            } else {
                p.save();
                p.translate(s.pos);
                p.rotate(s.rot);
                p.setBrush(withAlpha(sp, s.a1));
                p.drawEllipse(QPointF(0.0, 0.0), s.r * 2.6, s.r * 0.5);
                p.setBrush(withAlpha(sp, std::min(255, s.a1 + 60)));
                p.drawEllipse(QPointF(0.0, 0.0), s.r * 0.6, s.r * 0.6);
                p.restore();
            }
        }

        const qreal hx = rc.left() + rc.width() * 0.30;
        const qreal hy = rc.top() + rc.height() * 0.28;
        const qreal hr = size * 0.22;
        QRadialGradient hg(hx, hy, hr);
        hg.setColorAt(0.0, withAlpha(look.highlight, look.highlightA));
        hg.setColorAt(1.0, withAlpha(look.highlight, 0));
        p.setBrush(hg);
        p.drawEllipse(QPointF(hx, hy), hr, hr);
        p.end();

        m_sprite = QPixmap::fromImage(m_buf);
    }

    QPolygonF m_layerPolys[3];
    std::vector<SparkShape> m_sparks;
    QImage m_buf;
    QPixmap m_sprite;
    QSize m_size;
    int m_seed = 0;
    qreal m_rad = 0.0;
    qreal m_amp = 0.0;
    qreal m_density = 0.0;
    qreal m_nightF = 0.0;
    qreal m_warmth = 0.0;
    bool m_dawn = false;
};

} // namespace iceui

class GrayscaleEffect : public QGraphicsEffect
{
public:
    explicit GrayscaleEffect(QObject *parent = nullptr)
        : QGraphicsEffect(parent) {}

    void draw(QPainter *painter) override
    {
        QPoint offset;
        const QPixmap pm = sourcePixmap(Qt::LogicalCoordinates, &offset);
        if (pm.isNull())
            return;

        if (m_dirty || m_cache.size() != pm.size()) {
            QImage img = pm.toImage();
            const QImage::Format f = img.format();
            if (f != QImage::Format_ARGB32_Premultiplied &&
                f != QImage::Format_RGB32 &&
                f != QImage::Format_ARGB32) {
                img = img.convertToFormat(QImage::Format_ARGB32);
            }
            for (int y = 0; y < img.height(); ++y) {
                QRgb *line = reinterpret_cast<QRgb *>(img.scanLine(y));
                for (int x = 0; x < img.width(); ++x) {
                    const int g = qGray(line[x]);
                    line[x] = qRgba(g, g, g, qAlpha(line[x]));
                }
            }
            m_cache = std::move(img);
            m_cache.setDevicePixelRatio(pm.devicePixelRatio());
            m_dirty = false;
        }
        painter->drawImage(offset, m_cache);
    }

    void invalidate() { m_dirty = true; }

private:
    QImage m_cache;
    bool m_dirty = true;
};

class IcePanel : public QWidget
{
public:
    explicit IcePanel(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setAttribute(Qt::WA_NoSystemBackground);
    }

    void primeLook(qreal nightF, qreal warmth, bool dawn)
    {
        m_ice.setLook(nightF, warmth, dawn);
    }

    void setIceLook(qreal nightF, qreal warmth, bool dawn)
    {
        m_ice.setLook(nightF, warmth, dawn);
        update();
    }

    void setSeed(int seed)
    {
        if (m_seed == seed)
            return;
        m_seed = seed;
        rebuild();
    }

protected:
    void resizeEvent(QResizeEvent *e) override
    {
        QWidget::resizeEvent(e);
        rebuild();
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        m_ice.paint(&p, rect());
    }

private:
    void rebuild()
    {
        if (size().isEmpty())
            return;
        const qreal k = qMin(qreal(width()), qreal(height())) / 430.0;
        m_ice.setGeometry(size(), m_seed, qMax(8.0, 16.0 * k),
                          qMax(2.0, 4.0 * k), 1.0);
        update();
    }

    iceui::IceSprite m_ice;
    int m_seed = 1001;
};

class IceButton : public QPushButton
{
public:
    explicit IceButton(QWidget *parent = nullptr)
        : QPushButton(parent)
    {
        setAttribute(Qt::WA_Hover);
    }

    void setTextColor(const QColor &c)
    {
        if (m_textColor == c)
            return;
        m_textColor = c;
        update();
    }

    void setIceLook(qreal nightF, qreal warmth, bool dawn)
    {
        if (m_n == nightF && m_w == warmth && m_d == dawn)
            return;
        m_n = nightF;
        m_w = warmth;
        m_d = dawn;
        const iceui::UiLook look = iceui::uiLook(m_n, m_w, m_d);
        m_border = QColor(look.layers[0].r, look.layers[0].g,
                          look.layers[0].b, look.layers[0].a);
        m_core = QColor(look.layers[2].r, look.layers[2].g,
                        look.layers[2].b, look.layers[2].a);
        update();
    }

    void setSeed(int) {}

protected:
    bool event(QEvent *e) override
    {
        const QEvent::Type type = e->type();
        if (type == QEvent::HoverEnter || type == QEvent::HoverLeave)
            update();
        return QPushButton::event(e);
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::TextAntialiasing);

        const qreal b = qMax(3.0, qreal(height()) * 0.10);
        const QRectF outer = QRectF(rect()).adjusted(1.0, 1.0, -1.0, -1.0);
        p.setPen(Qt::NoPen);
        p.setBrush(m_border);
        p.drawRoundedRect(outer, m_rad, m_rad);

        const QRectF inner = outer.adjusted(b, b, -b, -b);
        p.setBrush(m_core);
        p.drawRoundedRect(inner, m_rad * 0.7, m_rad * 0.7);

        const bool en = isEnabled();
        if (!en) {
            p.setBrush(QColor(10, 20, 40, 120));
            p.drawRoundedRect(inner, m_rad * 0.7, m_rad * 0.7);
        } else if (isDown()) {
            p.setBrush(QColor(2, 136, 209, 95));
            p.drawRoundedRect(inner, m_rad * 0.7, m_rad * 0.7);
        } else if (underMouse()) {
            p.setBrush(QColor(79, 195, 247, 45));
            p.drawRoundedRect(inner, m_rad * 0.7, m_rad * 0.7);
        }

        p.setFont(font());
        p.setPen(en ? m_textColor : QColor(120, 150, 180));
        p.drawText(rect(), Qt::AlignCenter, text());
    }

private:
    QColor m_textColor = QColor(234, 246, 255);
    QColor m_border = QColor(95, 145, 198, 200);
    QColor m_core = QColor(210, 235, 252, 250);
    qreal m_n = 0.0;
    qreal m_w = 0.0;
    bool m_d = false;
    qreal m_rad = 6.0;
};

class IceComboBox : public QComboBox
{
public:
    explicit IceComboBox(QWidget *parent = nullptr)
        : QComboBox(parent)
    {
        setAttribute(Qt::WA_Hover);
    }

    void setTextColor(const QColor &c)
    {
        if (m_textColor == c)
            return;
        m_textColor = c;
        update();
    }

    void primeLook(qreal, qreal, bool) {}

    void setIceLook(qreal nightF, qreal warmth, bool dawn)
    {
        if (m_n == nightF && m_w == warmth && m_d == dawn)
            return;
        m_n = nightF;
        m_w = warmth;
        m_d = dawn;
        const iceui::UiLook look = iceui::uiLook(m_n, m_w, m_d);
        m_border = QColor(look.layers[0].r, look.layers[0].g,
                          look.layers[0].b, look.layers[0].a);
        m_core = QColor(look.layers[2].r, look.layers[2].g,
                        look.layers[2].b, look.layers[2].a);
        update();
    }

    void setSeed(int) {}

    void primePopup()
    {
        if (QAbstractItemView *v = view())
            if (QWidget *w = v->window())
                w->winId();
    }

protected:
    bool event(QEvent *e) override
    {
        const QEvent::Type type = e->type();
        if (type == QEvent::HoverEnter || type == QEvent::HoverLeave)
            update();
        return QComboBox::event(e);
    }

    void changeEvent(QEvent *e) override
    {
        if (e->type() == QEvent::EnabledChange)
            update();
        QComboBox::changeEvent(e);
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::TextAntialiasing);

        const qreal rad = 6.0;
        const qreal b = qMax(3.0, qreal(height()) * 0.10);
        const QRectF outer = QRectF(rect()).adjusted(1.0, 1.0, -1.0, -1.0);
        p.setPen(Qt::NoPen);
        p.setBrush(m_border);
        p.drawRoundedRect(outer, rad, rad);

        const QRectF inner = outer.adjusted(b, b, -b, -b);
        p.setBrush(m_core);
        p.drawRoundedRect(inner, rad * 0.7, rad * 0.7);

        const bool en = isEnabled();

        if (!en) {
            p.setBrush(QColor(10, 20, 40, 120));
            p.drawRoundedRect(inner, rad * 0.7, rad * 0.7);
        } else if (underMouse()) {
            p.setBrush(QColor(79, 195, 247, 45));
            p.drawRoundedRect(inner, rad * 0.7, rad * 0.7);
        }

        p.setFont(font());
        p.setPen(en ? m_textColor : QColor(120, 150, 180));
        const QRectF textRect = QRectF(rect()).adjusted(10.0, 0, -32.0, 0);
        p.drawText(textRect, Qt::AlignVCenter | Qt::AlignHCenter, currentText());

        const qreal cx = width() - 16.0;
        const qreal cy = height() / 2.0;
        const qreal aw = 9.0, ah = 5.0;
        QPolygonF tri;
        tri << QPointF(cx - aw / 2.0, cy - ah / 2.0)
            << QPointF(cx + aw / 2.0, cy - ah / 2.0)
            << QPointF(cx, cy + ah / 2.0);
        p.setPen(Qt::NoPen);
        p.setBrush(en ? m_textColor : QColor(120, 150, 180));
        p.drawPolygon(tri);
    }

private:
    QColor m_textColor = QColor(234, 246, 255);
    QColor m_border = QColor(95, 145, 198, 200);
    QColor m_core = QColor(210, 235, 252, 250);
    qreal m_n = 0.0;
    qreal m_w = 0.0;
    bool m_d = false;
};
