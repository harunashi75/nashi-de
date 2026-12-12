#include "starfield.h"

#include <QRandomGenerator>
#include <QSGGeometryNode>
#include <QSGVertexColorMaterial>

#include <algorithm>
#include <cmath>

namespace {
constexpr qreal Step = 1.0 / 60;
constexpr qreal Turn = 6.283185307179586;
constexpr qreal FleeReach = 150;
constexpr qreal HoleReach = 420;
constexpr qreal LinkReach = 210;
constexpr qreal LinkLength = 95;
constexpr int MaxStars = 2600;

using Vertex = QSGGeometry::ColoredPoint2D;

// Le matériau attend des couleurs prémultipliées
Vertex vertex(const QPointF &at, const QColor &color, qreal alpha)
{
    const qreal a = std::clamp(alpha, 0.0, 1.0);
    Vertex result;
    result.set(float(at.x()), float(at.y()), uchar(color.red() * a), uchar(color.green() * a),
               uchar(color.blue() * a), uchar(255 * a));
    return result;
}

// Un disque, ou un anneau, dont l'opacité passe de « inner » à « outer »
void ring(std::vector<Vertex> &out, const QPointF &centre, qreal from, qreal to, const QColor &color,
          qreal inner, qreal outer, int sides)
{
    for (int i = 0; i < sides; ++i) {
        const qreal a = i * Turn / sides;
        const qreal b = (i + 1) * Turn / sides;
        const QPointF first(std::cos(a), std::sin(a));
        const QPointF second(std::cos(b), std::sin(b));
        out.push_back(vertex(centre + first * from, color, inner));
        out.push_back(vertex(centre + first * to, color, outer));
        out.push_back(vertex(centre + second * to, color, outer));
        if (from > 0) {
            out.push_back(vertex(centre + first * from, color, inner));
            out.push_back(vertex(centre + second * to, color, outer));
            out.push_back(vertex(centre + second * from, color, inner));
        }
    }
}

void line(std::vector<Vertex> &out, const QPointF &a, const QPointF &b, const QColor &color, qreal alpha)
{
    const QPointF along = b - a;
    const qreal length = std::max(0.001, std::hypot(along.x(), along.y()));
    const QPointF side(-along.y() / length * 0.6, along.x() / length * 0.6);
    for (const QPointF &point : { a + side, a - side, b - side, a + side, b - side, b + side })
        out.push_back(vertex(point, color, alpha));
}
}

StarField::StarField(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents);
}

void StarField::setTint(const QColor &tint)
{
    if (m_tint == tint)
        return;
    m_tint = tint;
    update();
    emit appearanceChanged();
}

void StarField::setLight(bool light)
{
    if (m_light == light)
        return;
    m_light = light;
    update();
    emit appearanceChanged();
}

void StarField::setBrightness(qreal brightness)
{
    if (m_brightness == brightness)
        return;
    m_brightness = brightness;
    update();
    emit appearanceChanged();
}

void StarField::setPointer(const QPointF &pointer)
{
    if (m_pointer == pointer)
        return;
    m_pointer = pointer;
    emit pointerChanged();
}

void StarField::setHovering(bool hovering)
{
    if (m_hovering == hovering)
        return;
    m_hovering = hovering;
    emit pointerChanged();
}

void StarField::setHolding(bool holding)
{
    if (m_holding == holding)
        return;
    m_holding = holding;
    emit pointerChanged();
}

void StarField::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size())
        scatter();
}

// Toujours le même ciel pour une même taille d'écran
void StarField::scatter()
{
    QRandomGenerator random(7);
    const int wanted = std::min(MaxStars, int(width() * height() / 2600));
    m_stars.clear();
    m_stars.reserve(std::max(0, wanted));
    for (int i = 0; i < wanted; ++i) {
        const qreal x = random.generateDouble() * width();
        const qreal y = random.generateDouble() * height();
        const qreal near = random.generateDouble();
        const qreal z = near * near;
        m_stars.push_back({ x, y, z, 0.35 + z * 1.6, random.generateDouble() * 7,
                            random.generateDouble() < 0.22, {}, {} });
    }
    update();
    emit countChanged();
}

QPointF StarField::home(const Star &star) const
{
    const qreal depth = 8 + star.z * 60;
    return { std::fmod(star.x + m_time * (1 + star.z * 5), std::max(1.0, width())) - m_look.x() * depth,
             star.y - m_look.y() * depth };
}

QPointF StarField::starAt(int index) const
{
    if (index < 0 || index >= count())
        return {};
    return home(m_stars[index]) + m_stars[index].offset;
}

QPointF StarField::offsetAt(int index) const
{
    return index < 0 || index >= count() ? QPointF() : m_stars[index].offset;
}

void StarField::advance(qreal seconds)
{
    // Des pas réguliers ; après une pause, on ne rattrape pas tout
    m_pending = std::min(m_pending + seconds, 6 * Step);
    while (m_pending >= Step - 1e-9) {
        m_pending -= Step;
        step();
    }
    update();
    emit advanced();
}

void StarField::step()
{
    m_time += Step;
    m_hole = m_holding ? std::min(1.0, m_hole + 0.02) : std::max(0.0, m_hole - 0.05);

    const QPointF wanted = m_hovering && width() > 0 && height() > 0
        ? QPointF(m_pointer.x() / width() - 0.5, m_pointer.y() / height() - 0.5)
        : QPointF();
    m_look += (wanted - m_look) * 0.04;

    for (Star &star : m_stars) {
        const QPointF away = home(star) + star.offset - m_pointer;
        const qreal distance = std::max(1.0, std::hypot(away.x(), away.y()));
        const QPointF direction = away / distance;
        if (m_hole > 0 && distance < HoleReach) {
            const qreal force = m_hole * (1 - distance / HoleReach) * 2.6;
            star.speed += QPointF(-direction.x() - direction.y() * 0.9,
                                  -direction.y() + direction.x() * 0.9) * force;
        } else if (m_hovering && distance < FleeReach) {
            const qreal close = 1 - distance / FleeReach;
            star.speed += direction * (close * close * (1.2 + star.z * 2.4));
        }
        // Le ressort la ramène à sa place
        star.speed = (star.speed - star.offset * 0.012) * 0.88;
        star.offset += star.speed;
    }
}

QSGNode *StarField::updatePaintNode(QSGNode *old, UpdatePaintNodeData *)
{
    auto *node = static_cast<QSGGeometryNode *>(old);
    if (!node) {
        node = new QSGGeometryNode;
        auto *geometry = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), 0);
        geometry->setDrawingMode(QSGGeometry::DrawTriangles);
        node->setGeometry(geometry);
        node->setMaterial(new QSGVertexColorMaterial);
        node->setFlags(QSGNode::OwnsGeometry | QSGNode::OwnsMaterial);
    }

    const float hue = std::max(0.0f, m_tint.hslHueF());
    const QColor plain = m_light ? QColor(0x6b, 0x5b, 0xb8) : QColor(235, 232, 255);
    const QColor tinted = QColor::fromHslF(hue, 0.95f, m_light ? 0.48f : 0.78f);

    std::vector<Vertex> out;
    out.reserve(m_stars.size() * 60);
    std::vector<QPointF> near;

    for (const Star &star : m_stars) {
        const QPointF at = home(star) + star.offset;
        const qreal alpha = m_brightness * (0.3 + star.z * 0.7) * (0.75 + 0.25 * std::sin(m_time * 1.6 + star.phase));
        const QColor &color = star.tinted ? tinted : plain;
        ring(out, at, 0, star.radius, color, alpha, alpha, 6);
        // Un bord doux, sans crénelage
        ring(out, at, star.radius, star.radius + 0.8, color, alpha, 0, 6);
        if (star.z > 0.6)
            ring(out, at, 0, star.radius * 5, tinted, alpha * 0.2, 0, 8);
        if (m_hovering && near.size() < 28 && star.z > 0.18) {
            const QPointF gap = at - m_pointer;
            if (std::hypot(gap.x(), gap.y()) < LinkReach)
                near.push_back(at);
        }
    }

    // Les constellations autour du curseur
    for (size_t i = 0; i < near.size(); ++i) {
        for (size_t j = i + 1; j < near.size(); ++j) {
            const QPointF gap = near[i] - near[j];
            const qreal length = std::hypot(gap.x(), gap.y());
            if (length > LinkLength)
                continue;
            const QPointF middle = (near[i] + near[j]) / 2 - m_pointer;
            const qreal fade = std::max(0.0, 1 - std::hypot(middle.x(), middle.y()) / LinkReach);
            line(out, near[i], near[j], tinted, fade * (1 - length / LinkLength) * 0.75);
        }
    }

    if (m_hole > 0) {
        const qreal radius = 8 + m_hole * 26;
        ring(out, m_pointer, radius, radius * 4, m_tint, 0.35 * m_hole, 0, 32);
        ring(out, m_pointer, 0, radius, Qt::black, m_hole, m_hole, 32);
        ring(out, m_pointer, radius, radius + 1.8, tinted, m_hole, m_hole, 32);
    }

    QSGGeometry *geometry = node->geometry();
    geometry->allocate(int(out.size()));
    std::copy(out.begin(), out.end(), geometry->vertexDataAsColoredPoint2D());
    node->markDirty(QSGNode::DirtyGeometry);
    return node;
}
