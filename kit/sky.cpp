#include "sky.h"

#include <QQuickWindow>
#include <QRandomGenerator>
#include <QSGGeometryNode>
#include <QSGVertexColorMaterial>

#include <algorithm>
#include <cmath>

namespace {

constexpr int MaxComets = 3;
// Un quad pour une étoile, trois segments (deux triangles chacun) par comète
constexpr int StarVertices = 6;
constexpr int CometVertices = 18;

qreal rnd(qreal a, qreal b)
{
    return a + QRandomGenerator::global()->generateDouble() * (b - a);
}

// Les couleurs d'un nœud à sommets colorés sont prémultipliées
QSGGeometry::ColoredPoint2D vertex(float x, float y, const QColor &color, qreal alpha)
{
    const qreal a = std::clamp(alpha, 0.0, 1.0);
    return { x, y, uchar(color.red() * a), uchar(color.green() * a), uchar(color.blue() * a), uchar(a * 255) };
}

void quad(QSGGeometry::ColoredPoint2D *v, QPointF a, QPointF b, QPointF c, QPointF d,
    const QSGGeometry::ColoredPoint2D (&colors)[4])
{
    const QPointF p[4] = { a, b, c, d };
    const int order[6] = { 0, 1, 2, 1, 3, 2 };
    for (int i = 0; i < 6; ++i) {
        v[i] = colors[order[i]];
        v[i].x = float(p[order[i]].x());
        v[i].y = float(p[order[i]].y());
    }
}

}

Sky::Sky(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents);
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
    emit runningChanged();
    retime();
    update();
}

void Sky::setLight(bool light)
{
    if (m_light == light)
        return;
    m_light = light;
    emit lightChanged();
    update();
}

void Sky::setAccent(const QColor &accent)
{
    if (m_accent == accent)
        return;
    m_accent = accent;
    emit lightChanged();
    update();
}

// Une étoile pour neuf mille pixels, plus rares vers le bas (l'horizon)
void Sky::sow()
{
    m_stars.clear();
    const int n = int(width() * height() / 9000);
    for (int i = 0; i < n; ++i)
        m_stars.push_back({ rnd(0, 1), std::pow(rnd(0, 1), 1.25) * 0.9, rnd(0.4, 1.3), rnd(0, 6.28), rnd(0.4, 1.6),
            rnd(0.25, 0.8) });
}

qreal Sky::brightness(int index) const
{
    const Star &s = m_stars.at(size_t(index));
    return m_still ? s.base : s.base * (0.55 + 0.45 * std::sin(m_time / 1000 * s.speed + s.phase));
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
    if (!m_still) {
        if (m_time >= m_nextComet) {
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
    }
}

// Le ciel avance à la cadence de l'écran : chaque image peinte en demande la
// suivante, sans minuteur. Figé ou caché, plus rien n'est demandé
bool Sky::animating() const
{
    return m_running && !m_still && isVisible() && window();
}

void Sky::retime()
{
    if (!animating()) {
        m_waiting = false;
        return;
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

QSGNode *Sky::updatePaintNode(QSGNode *old, UpdatePaintNodeData *)
{
    if (animating()) {
        advance(std::min<qreal>(50, m_clock.restart()));
        update();
    } else {
        m_waiting = false;
    }
    auto *node = static_cast<QSGGeometryNode *>(old);
    const int capacity = int(m_stars.size()) * StarVertices + MaxComets * CometVertices;
    if (width() <= 0 || height() <= 0 || capacity == 0) {
        delete old;
        return nullptr;
    }
    if (!node) {
        node = new QSGGeometryNode;
        node->setFlag(QSGNode::OwnsGeometry);
        node->setFlag(QSGNode::OwnsMaterial);
        node->setMaterial(new QSGVertexColorMaterial);
        node->setGeometry(new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), 0));
        node->geometry()->setDrawingMode(QSGGeometry::DrawTriangles);
    }
    QSGGeometry *geometry = node->geometry();
    if (geometry->vertexCount() != capacity)
        geometry->allocate(capacity);
    auto *v = geometry->vertexDataAsColoredPoint2D();

    const QColor ink = m_light ? QColor(60, 50, 110) : QColor(236, 235, 232);
    const qreal k = m_light ? 0.55 : 1;
    int used = 0;
    for (size_t i = 0; i < m_stars.size(); ++i) {
        const Star &s = m_stars[i];
        const auto c = vertex(0, 0, ink, brightness(int(i)) * k);
        const QSGGeometry::ColoredPoint2D colors[4] = { c, c, c, c };
        const qreal x = s.x * width(), y = s.y * height(), r = s.radius;
        quad(v + used, { x - r, y - r }, { x + r, y - r }, { x - r, y + r }, { x + r, y + r }, colors);
        used += StarVertices;
    }

    const QColor head = m_light ? QColor(108, 85, 217) : QColor(255, 255, 255);
    for (const Comet &c : m_comets) {
        const qreal f = c.life / c.max, al = std::sin(M_PI * f) * k;
        const qreal n = std::hypot(c.vx, c.vy);
        const QPointF dir(c.vx / n, c.vy / n), side(-dir.y() * 0.8, dir.x() * 0.8);
        const QPointF p0(c.x, c.y), p1 = p0 - dir * (c.length * 0.3), p2 = p0 - dir * c.length;
        const QColor mid = m_accent;
        const auto h = vertex(0, 0, head, al), m = vertex(0, 0, mid, al * 0.45), t = vertex(0, 0, mid, 0);
        const QSGGeometry::ColoredPoint2D first[4] = { h, h, m, m }, second[4] = { m, m, t, t };
        const QPointF w1 = side, w2 = side * 0.6;
        quad(v + used, p0 - w1, p0 + w1, p1 - w2, p1 + w2, first);
        used += 6;
        quad(v + used, p1 - w2, p1 + w2, p2, p2, second);
        used += 6;
        // La tête : un petit point
        const QSGGeometry::ColoredPoint2D dot[4] = { h, h, h, h };
        quad(v + used, p0 + QPointF(-1.4, -1.4), p0 + QPointF(1.4, -1.4), p0 + QPointF(-1.4, 1.4),
            p0 + QPointF(1.4, 1.4), dot);
        used += 6;
    }
    // Ce qui reste du tampon : des triangles sans surface
    for (; used < capacity; ++used)
        v[used] = vertex(0, 0, ink, 0);

    node->markDirty(QSGNode::DirtyGeometry);
    return node;
}
