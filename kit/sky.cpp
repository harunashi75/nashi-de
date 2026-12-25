#include "sky.h"

#include <QQuickWindow>
#include <QRandomGenerator>
#include <QSGGeometryNode>
#include <QSGVertexColorMaterial>

#include <algorithm>
#include <array>
#include <cmath>

namespace {

using Vertex = Sky::Vertex;

constexpr int MaxComets = 3;
constexpr int MaxClouds = 9;
constexpr qreal WeatherFade = 4000;
constexpr qreal FallingFade = 700;
constexpr qreal FlashLength = 1200;

qreal rnd(qreal a, qreal b)
{
    return a + QRandomGenerator::global()->generateDouble() * (b - a);
}

qreal unit(qreal value)
{
    return std::clamp(value, 0.0, 1.0);
}

qreal lerp(qreal a, qreal b, qreal t)
{
    return a + (b - a) * t;
}

QColor mix(const QColor &a, const QColor &b, qreal t)
{
    return QColor::fromRgbF(float(lerp(a.redF(), b.redF(), t)), float(lerp(a.greenF(), b.greenF(), t)),
        float(lerp(a.blueF(), b.blueF(), t)));
}

// Les couleurs d'un nœud à sommets colorés sont prémultipliées
Vertex vertex(qreal x, qreal y, const QColor &color, qreal alpha)
{
    const qreal a = unit(alpha);
    const auto part = [a](float channel) { return uchar(std::lround(qreal(channel) * a * 255)); };
    return { float(x), float(y), part(color.redF()), part(color.greenF()), part(color.blueF()),
        uchar(std::lround(a * 255)) };
}

void triangle(std::vector<Vertex> &out, const Vertex &a, const Vertex &b, const Vertex &c)
{
    out.push_back(a);
    out.push_back(b);
    out.push_back(c);
}

// a et b sur un bord, c et d sur l'autre
void quad(std::vector<Vertex> &out, const Vertex &a, const Vertex &b, const Vertex &c, const Vertex &d)
{
    triangle(out, a, b, c);
    triangle(out, b, d, c);
}

// Une lueur : pleine au centre, rien au bord
void glow(std::vector<Vertex> &out, QPointF at, qreal radius, const QColor &color, qreal alpha, int sides)
{
    if (alpha < 0.002)
        return;
    const Vertex center = vertex(at.x(), at.y(), color, alpha);
    Vertex last = vertex(at.x() + radius, at.y(), color, 0);
    for (int i = 1; i <= sides; ++i) {
        const qreal angle = 2 * M_PI * i / sides;
        const Vertex next = vertex(at.x() + std::cos(angle) * radius, at.y() + std::sin(angle) * radius, color, 0);
        triangle(out, center, last, next);
        last = next;
    }
}

// Un disque au bord adouci
void disc(std::vector<Vertex> &out, QPointF at, qreal radius, const QColor &color, qreal alpha)
{
    constexpr int sides = 48;
    const auto on = [&](int i, qreal r, qreal a) {
        const qreal angle = 2 * M_PI * i / sides;
        return vertex(at.x() + std::cos(angle) * r, at.y() + std::sin(angle) * r, color, a);
    };
    const Vertex center = vertex(at.x(), at.y(), color, alpha);
    for (int i = 0; i < sides; ++i) {
        triangle(out, center, on(i, radius - 0.6, alpha), on(i + 1, radius - 0.6, alpha));
        quad(out, on(i, radius - 0.6, alpha), on(i + 1, radius - 0.6, alpha), on(i, radius + 0.6, 0),
            on(i + 1, radius + 0.6, 0));
    }
}

// Un croissant : entre un demi-cercle et une demi-ellipse
void crescent(std::vector<Vertex> &out, QPointF at, qreal radius, const QColor &color, qreal alpha)
{
    constexpr int steps = 28;
    const auto on = [&](int i, qreal width, qreal grow, qreal a) {
        const qreal angle = -M_PI / 2 + M_PI * i / steps;
        return vertex(at.x() + std::cos(angle) * width + grow, at.y() + std::sin(angle) * radius, color, a);
    };
    const qreal inner = radius * 0.42;
    for (int i = 0; i < steps; ++i) {
        quad(out, on(i, inner, -0.7, 0), on(i + 1, inner, -0.7, 0), on(i, inner, 0, alpha), on(i + 1, inner, 0, alpha));
        quad(out, on(i, inner, 0, alpha), on(i + 1, inner, 0, alpha), on(i, radius, 0, alpha),
            on(i + 1, radius, 0, alpha));
        quad(out, on(i, radius, 0, alpha), on(i + 1, radius, 0, alpha), on(i, radius, 0.7, 0),
            on(i + 1, radius, 0.7, 0));
    }
}

// Une bande sur toute la largeur, d'une transparence à l'autre
void band(std::vector<Vertex> &out, qreal width, qreal top, qreal bottom, const QColor &above, qreal aboveAlpha,
    const QColor &below, qreal belowAlpha)
{
    quad(out, vertex(0, top, above, aboveAlpha), vertex(width, top, above, aboveAlpha),
        vertex(0, bottom, below, belowAlpha), vertex(width, bottom, below, belowAlpha));
}

struct Hue {
    qreal height;
    QRgb top, low;
};

// Deux palettes pour le même ciel : la teinte suit le soleil, la clarté suit
// le thème. En sombre, même midi reste foncé : le texte garde son contraste
constexpr std::array<Hue, 6> DarkSky {{
    { -12, 0x0b0b0e, 0x0e0e12 }, { -4, 0x0f0f19, 0x1c1826 }, { 0, 0x141628, 0x36242a },
    { 6, 0x121a2a, 0x2b2a31 }, { 20, 0x111b2c, 0x1d2836 }, { 50, 0x101c30, 0x1b2a3c },
}};
constexpr std::array<Hue, 6> LightSky {{
    { -12, 0xd6d8e4, 0xe6e5ea }, { -4, 0xd7d7e8, 0xeadfe3 }, { 0, 0xd9ddee, 0xf6ddc9 },
    { 6, 0xd4e1f2, 0xf6eadb }, { 20, 0xcfe0f3, 0xf1f1ee }, { 50, 0xcadef4, 0xeff2f3 },
}};

QColor hueAt(const std::array<Hue, 6> &sky, qreal height, int end)
{
    const auto color = [end](const Hue &hue) { return QColor(end == 0 ? hue.top : hue.low); };
    if (height <= sky.front().height)
        return color(sky.front());
    for (size_t i = 1; i < sky.size(); ++i) {
        if (height < sky[i].height)
            return mix(color(sky[i - 1]), color(sky[i]),
                (height - sky[i - 1].height) / (sky[i].height - sky[i - 1].height));
    }
    return color(sky.back());
}

Sky::Air between(const Sky::Air &a, const Sky::Air &b, qreal t)
{
    return { lerp(a.cover, b.cover, t), lerp(a.clouds, b.clouds, t), lerp(a.heavy, b.heavy, t), lerp(a.rain, b.rain, t),
        lerp(a.snow, b.snow, t), lerp(a.storm, b.storm, t), lerp(a.fog, b.fog, t) };
}

}

Sky::Sky(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents);
    m_slow.setInterval(100);
    connect(&m_slow, &QTimer::timeout, this, [this] {
        if (!lively())
            update();
    });
}

Sky::Air Sky::airOf(const QString &weather)
{
    if (weather == QLatin1String("veil"))
        return { 0.15, 4, 0, 0, 0, 0, 0 };
    if (weather == QLatin1String("clouds"))
        return { 0.65, 9, 0, 0, 0, 0, 0 };
    if (weather == QLatin1String("rain"))
        return { 0.75, 8, 1, 1, 0, 0, 0 };
    if (weather == QLatin1String("snow"))
        return { 0.6, 7, 0, 0, 1, 0, 0 };
    if (weather == QLatin1String("storm"))
        return { 0.85, 9, 1, 1, 0, 1, 0 };
    if (weather == QLatin1String("fog"))
        return { 0.75, 0, 0, 0, 0, 0, 1 };
    return {};
}

QColor Sky::colorAt(qreal sunHeight, qreal tone, qreal cover, int end)
{
    const QColor dark = mix(hueAt(DarkSky, sunHeight, end), QColor(end == 0 ? 0x111215 : 0x191a1e), cover);
    const QColor light = mix(hueAt(LightSky, sunHeight, end), QColor(end == 0 ? 0xd9dbde : 0xebebea), cover);
    return mix(dark, light, tone);
}

void Sky::touched()
{
    emit appearanceChanged();
    retime();
    update();
}

void Sky::setRunning(bool running)
{
    if (m_running == running)
        return;
    m_running = running;
    emit runningChanged();
    retime();
}

void Sky::setStill(bool still)
{
    if (m_still == still)
        return;
    m_still = still;
    m_comets.clear();
    m_flash = 0;
    if (still) {
        m_blend = 1;
        m_air = m_to;
    }
    emit runningChanged();
    retime();
    update();
}

void Sky::setScenery(bool scenery)
{
    if (m_scenery == scenery)
        return;
    m_scenery = scenery;
    touched();
}

void Sky::setTone(qreal tone)
{
    if (qFuzzyCompare(m_tone + 1, tone + 1))
        return;
    m_tone = unit(tone);
    touched();
}

void Sky::setAccent(const QColor &accent)
{
    if (m_accent == accent)
        return;
    m_accent = accent;
    touched();
}

void Sky::setSunHeight(qreal height)
{
    if (m_sunHeight == height)
        return;
    m_sunHeight = height;
    touched();
}

void Sky::setSunProgress(qreal progress)
{
    if (m_sunProgress == progress)
        return;
    m_sunProgress = progress;
    touched();
}

void Sky::setSunUp(bool up)
{
    if (m_sunUp == up)
        return;
    m_sunUp = up;
    touched();
}

void Sky::setWeather(const QString &weather)
{
    if (m_weather == weather)
        return;
    m_weather = weather;
    m_from = m_air;
    m_to = airOf(weather);
    m_blend = m_still ? 1 : 0;
    if (m_still)
        m_air = m_to;
    touched();
}

void Sky::setEffects(qreal effects)
{
    if (m_effects == effects)
        return;
    m_effects = unit(effects);
    touched();
}

// Une étoile pour neuf mille pixels, plus rares vers le bas (l'horizon)
void Sky::sow()
{
    m_stars.clear();
    const int n = int(width() * height() / 9000);
    for (int i = 0; i < n; ++i)
        m_stars.push_back({ rnd(0, 1), std::pow(rnd(0, 1), 1.25) * 0.9, rnd(0.4, 1.3), rnd(0, 6.28), rnd(0.4, 1.6),
            rnd(0.25, 0.8) });

    m_clouds.clear();
    for (int i = 0; i < MaxClouds; ++i) {
        // Semés dans le désordre : les premiers ne sont pas tous à gauche
        Cloud cloud { (i * 4 % MaxClouds + rnd(0.2, 0.8)) / MaxClouds, rnd(0.04, 0.42), rnd(0.7, 1.4), rnd(2, 6), {} };
        for (int j = -2; j <= 2; ++j)
            cloud.puffs.push_back({ j * rnd(46, 64), rnd(-14, 10), rnd(60, 100) - std::abs(j) * 12 });
        m_clouds.push_back(std::move(cloud));
    }

    m_drops.clear();
    for (int i = 0; i < int(width() / 12); ++i)
        m_drops.push_back({ rnd(0, 1), rnd(0, 1), rnd(0.7, 1.3), rnd(0, 7) });
}

qreal Sky::brightness(int index) const
{
    const Star &s = m_stars.at(size_t(index));
    return m_still ? s.base : s.base * (0.55 + 0.45 * std::sin(m_time / 1000 * s.speed + s.phase));
}

qreal Sky::starlight() const
{
    return m_scenery ? unit((-m_sunHeight - 2) / 8) * unit(1 - m_air.cover * 1.6) : 1;
}

bool Sky::settled() const
{
    return m_blend >= 1 && m_falling == (m_running ? 1 : 0);
}

bool Sky::lively() const
{
    return !settled() || starlight() > 0 || !m_comets.empty() || m_flash > 0
        || (m_scenery && m_effects > 0 && m_air.rain + m_air.snow > 0);
}

void Sky::spawn()
{
    if (int(m_comets.size()) >= MaxComets)
        return;
    const qreal a = rnd(0.35, 0.6), speed = rnd(0.55, 0.9);
    m_comets.push_back({ rnd(width() * 0.1, width() * 0.95), rnd(0, height() * 0.35), -std::cos(a) * speed,
        std::sin(a) * speed, rnd(110, 200), 0, rnd(1100, 1700) });
}

void Sky::advance(qreal dt)
{
    m_time += dt;
    if (m_still)
        return;

    if (m_blend < 1) {
        m_blend = std::min(1.0, m_blend + dt / WeatherFade);
        m_air = between(m_from, m_to, m_blend);
    }
    m_falling = unit(m_falling + (m_running ? dt : -dt) / FallingFade);

    // Les comètes : une vraie nuit, dégagée
    if (m_time >= m_nextComet) {
        if (starlight() > 0.8 && (!m_scenery || m_effects > 0))
            spawn();
        m_nextComet = m_time + rnd(5000, 12000);
    }
    for (Comet &c : m_comets) {
        c.life += dt;
        c.x += c.vx * dt;
        c.y += c.vy * dt;
    }
    m_comets.erase(std::remove_if(m_comets.begin(), m_comets.end(), [](const Comet &c) { return c.life >= c.max; }),
        m_comets.end());

    if (!m_scenery || width() <= 0 || height() <= 0)
        return;
    const qreal seconds = dt / 1000;
    for (Cloud &cloud : m_clouds) {
        cloud.x += cloud.speed * seconds / width();
        const qreal reach = 230 * cloud.scale / width();
        if (cloud.x > 1 + reach)
            cloud.x = -reach;
    }
    const bool snow = m_air.snow > m_air.rain;
    for (Drop &drop : m_drops) {
        drop.y += (snow ? 30 : 520) * drop.speed * seconds / height();
        drop.x += (snow ? std::sin(m_time / 1000 + drop.phase) * 9 : -60) * seconds / width();
        if (drop.y > 1) {
            drop.y = -0.03;
            drop.x = rnd(0, 1.04);
        }
    }
    // L'orage : une lueur au loin, de temps en temps. Jamais d'éclair
    if (m_flash > 0) {
        m_flash = std::max(0.0, m_flash - dt);
    } else if (m_air.storm > 0.9 && m_running && m_effects > 0 && m_time >= m_nextFlash) {
        if (m_nextFlash > 0)
            m_flash = FlashLength;
        m_nextFlash = m_time + rnd(9000, 18000);
    }
}

// Chaque image peinte demande la suivante, ou bien le minuteur lent. Figé ou
// caché, plus rien n'est demandé
bool Sky::animating() const
{
    return (m_running || !settled()) && !m_still && isVisible() && window();
}

void Sky::retime()
{
    if (!animating()) {
        m_waiting = false;
        m_slow.stop();
        return;
    }
    if (m_scenery && m_to.clouds + m_to.fog > 0) {
        if (!m_slow.isActive())
            m_slow.start();
    } else {
        m_slow.stop();
    }
    if (!m_waiting) {
        m_waiting = true;
        m_clock.restart();
        m_nextComet = m_time + 1500;
        update();
    }
}

void Sky::geometryChange(const QRectF &next, const QRectF &previous)
{
    QQuickItem::geometryChange(next, previous);
    if (next.size() != previous.size()) {
        sow();
        update();
    }
}

void Sky::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuickItem::itemChange(change, value);
    if (change == ItemVisibleHasChanged || change == ItemSceneChange)
        retime();
}

void Sky::paintScenery()
{
    const qreal w = width(), h = height();
    const qreal light = m_tone;
    const auto by = [light](qreal dark, qreal bright) { return lerp(dark, bright, light); };
    const auto tint = [light](QRgb dark, QRgb bright) { return mix(QColor(dark), QColor(bright), light); };
    const QColor top = colorAt(m_sunHeight, light, m_air.cover, 0), low = colorAt(m_sunHeight, light, m_air.cover, 1);
    band(m_vertices, w, 0, h, top, 1, low, 1);

    paintStars();

    // Le soleil ou la lune, d'est en ouest, toujours au-dessus de l'heure ;
    // ils naissent et s'éteignent au ras de l'horizon
    const QPointF at(w * (0.1 + 0.8 * m_sunProgress), h * (0.36 - 0.26 * std::sin(M_PI * m_sunProgress)));
    const qreal seen = (1 - m_air.cover * 0.85) * unit(std::min(m_sunProgress, 1 - m_sunProgress) * 14);
    if (m_sunUp) {
        const QColor warm = mix(QColor(255, 240, 205), QColor(255, 180, 120), unit(1 - m_sunHeight / 12));
        glow(m_vertices, at, 150, warm, by(0.11, 0.55) * seen, 64);
        disc(m_vertices, at, 16, mix(warm, mix(warm, QColor(240, 170, 60), 0.45), light), by(0.5, 0.8) * seen);
    } else {
        glow(m_vertices, at, 70, tint(0xd6d6ec, 0xffffff), by(0.09, 0.5) * seen, 48);
        crescent(m_vertices, at, 12, tint(0xe8e6e0, 0xffffff), by(0.65, 0.95) * seen);
    }

    // Des masses très douces, sans contour
    const qreal strength = 0.4 + 0.6 * m_effects;
    const QColor cloudColor = mix(mix(tint(0x464a58, 0xffffff), tint(0x464a58, 0xb2b8c4), m_air.heavy),
        tint(0x343644, 0xb2b8c4), m_air.storm);
    for (size_t i = 0; i < m_clouds.size(); ++i) {
        const Cloud &cloud = m_clouds[i];
        const qreal there = unit(m_air.clouds - qreal(i));
        for (const Puff &puff : cloud.puffs)
            glow(m_vertices, { cloud.x * w + puff.x * cloud.scale, cloud.y * h + puff.y * cloud.scale },
                puff.radius * cloud.scale, cloudColor, by(0.11, 0.26) * strength * there, 28);
    }

    if (m_air.fog > 0) {
        const QColor fog = tint(0x60626a, 0xffffff);
        const qreal alpha = by(0.13, 0.5) * strength * m_air.fog;
        for (int i = 0; i < 3; ++i) {
            const qreal y = h * (0.58 + i * 0.16) + std::sin(m_time / 6000 + i * 2) * 10;
            band(m_vertices, w, y - 110, y, fog, 0, fog, alpha);
            band(m_vertices, w, y, y + 110, fog, alpha, fog, 0);
        }
    }
    if (m_flash > 0)
        glow(m_vertices, { w * 0.74, h * 0.08 }, w * 0.35, tint(0xb4bce6, 0xffffff),
            std::sin(M_PI * m_flash / FlashLength) * by(0.12, 0.5) * m_effects, 64);
    paintFalling();
}

// La pluie et la neige : peu, fines, et elles s'effacent autour de l'heure
void Sky::paintFalling()
{
    const qreal rain = m_air.rain * m_falling, snow = m_air.snow * m_falling;
    if (m_still || m_effects <= 0 || rain + snow <= 0)
        return;
    const QColor water = mix(QColor(170, 184, 216), QColor(70, 90, 128), m_tone);
    const QColor flake = mix(QColor(236, 235, 232), QColor(126, 142, 172), m_tone);
    const qreal size = std::max(1.0, height() / 810);
    const size_t count = size_t(std::lround(qreal(m_drops.size()) * m_effects));
    for (size_t i = 0; i < count; ++i) {
        const Drop &drop = m_drops[i];
        const qreal x = drop.x * width(), y = drop.y * height();
        const qreal away = std::hypot((x - width() / 2) / 1.8, y - height() * 0.45) / (190 * size);
        const qreal hush = std::clamp(away - 0.35, 0.12, 1.0);
        if (snow > 0)
            glow(m_vertices, { x, y }, drop.speed * 2.2, flake, 0.75 * hush * snow, 8);
        if (rain > 0) {
            // Un trait plein au milieu, transparent aux deux bords
            const qreal alpha = 0.28 * hush * rain, dx = -1.4, dy = 12 * drop.speed;
            for (const qreal side : { -1.0, 1.0 })
                quad(m_vertices, vertex(x, y, water, alpha), vertex(x + dx, y + dy, water, alpha),
                    vertex(x + side, y, water, 0), vertex(x + dx + side, y + dy, water, 0));
        }
    }
}

void Sky::paintStars()
{
    // Sur fond clair : étoiles d'encre violette, plus discrètes
    const QColor ink = mix(QColor(236, 235, 232), QColor(60, 50, 110), m_tone);
    const qreal k = lerp(1, m_scenery ? 0.35 : 0.55, m_tone) * starlight();
    if (k > 0) {
        for (size_t i = 0; i < m_stars.size(); ++i) {
            const Star &s = m_stars[i];
            const qreal x = s.x * width(), y = s.y * height(), r = s.radius, a = brightness(int(i)) * k;
            quad(m_vertices, vertex(x - r, y - r, ink, a), vertex(x + r, y - r, ink, a), vertex(x - r, y + r, ink, a),
                vertex(x + r, y + r, ink, a));
        }
    }

    const QColor head = mix(QColor(255, 255, 255), m_accent.darker(200), m_tone);
    for (const Comet &c : m_comets) {
        const qreal a = std::sin(M_PI * c.life / c.max) * lerp(1, 0.55, m_tone);
        const qreal n = std::hypot(c.vx, c.vy);
        const QPointF dir(c.vx / n, c.vy / n), side(-dir.y() * 0.8, dir.x() * 0.8);
        const QPointF p0(c.x, c.y), p1 = p0 - dir * (c.length * 0.3), p2 = p0 - dir * c.length;
        const auto on = [](QPointF p, const QColor &color, qreal alpha) { return vertex(p.x(), p.y(), color, alpha); };
        const Vertex left = on(p1 - side * 0.6, m_accent, a * 0.45), right = on(p1 + side * 0.6, m_accent, a * 0.45);
        quad(m_vertices, on(p0 - side, head, a), on(p0 + side, head, a), left, right);
        triangle(m_vertices, left, right, on(p2, m_accent, 0));
        // La tête : un petit point
        quad(m_vertices, on(p0 + QPointF(-1.4, -1.4), head, a), on(p0 + QPointF(1.4, -1.4), head, a),
            on(p0 + QPointF(-1.4, 1.4), head, a), on(p0 + QPointF(1.4, 1.4), head, a));
    }
}

QSGNode *Sky::updatePaintNode(QSGNode *old, UpdatePaintNodeData *)
{
    if (animating()) {
        advance(std::min<qreal>(150, m_clock.restart()));
        if (lively())
            update();
    } else {
        m_waiting = false;
    }
    if (width() <= 0 || height() <= 0) {
        delete old;
        return nullptr;
    }
    m_vertices.clear();
    if (m_scenery)
        paintScenery();
    else
        paintStars();

    auto *node = static_cast<QSGGeometryNode *>(old);
    if (!node) {
        node = new QSGGeometryNode;
        node->setFlag(QSGNode::OwnsGeometry);
        node->setFlag(QSGNode::OwnsMaterial);
        node->setMaterial(new QSGVertexColorMaterial);
        node->setGeometry(new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), 0));
        node->geometry()->setDrawingMode(QSGGeometry::DrawTriangles);
    }
    // Le tampon grandit par paliers ; ce qui reste : des triangles sans surface
    QSGGeometry *geometry = node->geometry();
    if (size_t(geometry->vertexCount()) < m_vertices.size())
        geometry->allocate(int(m_vertices.size() + m_vertices.size() / 4));
    auto *v = geometry->vertexDataAsColoredPoint2D();
    std::copy(m_vertices.begin(), m_vertices.end(), v);
    std::fill(v + m_vertices.size(), v + geometry->vertexCount(), Vertex {});
    node->markDirty(QSGNode::DirtyGeometry);
    return node;
}
