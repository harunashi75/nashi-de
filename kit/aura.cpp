#include "aura.h"

#include <QPainter>
#include <QQuickWindow>
#include <QRadialGradient>
#include <QSGSimpleTextureNode>

#include <algorithm>
#include <vector>
#include <cmath>

namespace {

// L'image est peinte six fois plus petite que l'écran, puis agrandie
constexpr int Shrink = 6;
constexpr qreal Tau = 2 * M_PI;

struct Lobe {
    qreal x, y, r;
    int color; // 0 : l'accent, 1 : son compagnon plus froid, 2 : une touche chaude
    qreal alpha, phase;
};

constexpr Lobe Lobes[] = {
    { 0.28, 0.36, 0.50, 0, 0.55, 0.0 },
    { 0.72, 0.62, 0.55, 1, 0.48, 1.7 },
    { 0.55, 0.86, 0.40, 2, 0.22, 3.1 },
    { 0.64, 0.22, 0.36, 0, 0.32, 4.4 },
    { 0.16, 0.80, 0.34, 1, 0.28, 5.6 },
};

QColor mixed(const QColor &a, const QColor &b, qreal t)
{
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t, a.greenF() + (b.greenF() - a.greenF()) * t,
        a.blueF() + (b.blueF() - a.blueF()) * t);
}

QColor withAlpha(QColor color, qreal alpha)
{
    color.setAlphaF(std::clamp(alpha, 0.0, 1.0));
    return color;
}

// Garde sa texture et la remplace à chaque image
class AuraNode final : public QSGSimpleTextureNode
{
public:
    ~AuraNode() override { delete texture(); }

    void replace(QSGTexture *next)
    {
        QSGTexture *previous = texture();
        setTexture(next);
        delete previous;
    }
};

void glow(QPainter &painter, const QPointF &at, qreal radius, const QColor &color, qreal alpha)
{
    if (radius <= 0 || alpha <= 0.002)
        return;
    QRadialGradient gradient(at, radius);
    gradient.setColorAt(0, withAlpha(color, alpha));
    gradient.setColorAt(0.45, withAlpha(color, alpha * 0.42));
    gradient.setColorAt(1, withAlpha(color, 0));
    painter.fillRect(QRectF(at.x() - radius, at.y() - radius, radius * 2, radius * 2), gradient);
}

}

Aura::Aura(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents);
    m_target = target(m_mood, m_night);
    m_current = m_target;
    connect(&m_timer, &QTimer::timeout, this, &Aura::tick);
}

Aura::Params Aura::target(const QString &mood, bool night)
{
    Params p;
    if (mood == QLatin1String("activity"))
        p = { 0.34, 8, 0.10, 0.55, 0.95, 0, 0 };
    else if (mood == QLatin1String("focus"))
        p = { 0.07, 11, 0.04, 0.18, 0.9, 0, 0 };
    else if (mood == QLatin1String("listening"))
        p = { 1.15, 6, 0.20, 1, 1.08, 1, 0 };
    else if (mood == QLatin1String("executing"))
        p = { 0.9, 7, 0.14, 1.2, 1, 0, 0 };
    else if (mood == QLatin1String("ambient"))
        p = { 1.05, 9, 0.20, 1.25, 1.06, 0, 0 };
    if (night) {
        p.intensity *= 0.72;
        p.period *= 1.6;
        p.amplitude *= 0.85;
        p.drift *= 0.42;
        p.scale *= 1.05;
        p.night = 1;
    }
    return p;
}

void Aura::setMood(const QString &mood)
{
    if (m_mood == mood)
        return;
    m_mood = mood;
    retarget();
    emit moodChanged();
}

void Aura::setNight(bool night)
{
    if (m_night == night)
        return;
    m_night = night;
    retarget();
    emit nightChanged();
}

void Aura::setLight(bool light)
{
    if (m_light == light)
        return;
    m_light = light;
    update();
    emit appearanceChanged();
}

void Aura::setAccent(const QColor &accent)
{
    if (m_accent == accent)
        return;
    m_accent = accent;
    update();
    emit appearanceChanged();
}

void Aura::setBackground(const QColor &background)
{
    if (m_background == background)
        return;
    m_background = background;
    update();
    emit appearanceChanged();
}

void Aura::setStill(bool still)
{
    if (m_still == still)
        return;
    m_still = still;
    if (still) {
        m_ripples.clear();
        m_pulses.clear();
    }
    retime();
    update();
    emit appearanceChanged();
}

void Aura::retarget()
{
    m_target = target(m_mood, m_night);
    // La vie ambiante revient lentement ; le reste suit en un souffle
    m_tau = m_mood == QLatin1String("ambient") ? 7 : 1.4;
    if (m_mood == QLatin1String("executing"))
        m_nextRipple = m_time;
    retime();
}

void Aura::pulse(qreal x, qreal y)
{
    if (m_still)
        return;
    m_pulses.push_back({ { x, y }, m_time, 2.6 });
    retime();
}

void Aura::ripple()
{
    if (m_still)
        return;
    m_ripples.push_back({ { 0.5, 1.0 }, m_time, 4.2 });
}

void Aura::advance(qreal dt)
{
    m_time += dt;
    const qreal k = m_still ? 1 : 1 - std::exp(-dt / m_tau);
    const auto ease = [k](qreal &value, qreal goal) { value += (goal - value) * k; };
    ease(m_current.intensity, m_target.intensity);
    ease(m_current.period, m_target.period);
    ease(m_current.amplitude, m_target.amplitude);
    ease(m_current.drift, m_target.drift);
    ease(m_current.scale, m_target.scale);
    ease(m_current.listen, m_target.listen);
    ease(m_current.night, m_target.night);
    if (!m_still) {
        m_drift += dt * m_current.drift;
        m_breath += dt * Tau / m_current.period;
    }
    if (m_mood == QLatin1String("executing") && !m_still && m_time >= m_nextRipple) {
        ripple();
        m_nextRipple = m_time + 1.5;
    }
    const auto gone = [this](const Wave &wave) { return m_time - wave.born >= wave.life; };
    m_ripples.erase(std::remove_if(m_ripples.begin(), m_ripples.end(), gone), m_ripples.end());
    m_pulses.erase(std::remove_if(m_pulses.begin(), m_pulses.end(), gone), m_pulses.end());
}

QImage Aura::render(const QSize &size) const
{
    QImage image(size.expandedTo(QSize(1, 1)), QImage::Format_ARGB32_Premultiplied);
    image.fill(m_background);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    // Dans le noir la lumière s'additionne ; sur le papier, elle se pose
    painter.setCompositionMode(m_light ? QPainter::CompositionMode_SourceOver : QPainter::CompositionMode_Plus);

    const qreal w = image.width(), h = image.height(), m = std::min(w, h) * 1.25;
    const Params &p = m_current;
    // La nuit tire vers l'indigo ; sur fond clair, l'accent se renforce
    const QColor deep(38, 30, 92), dusk(70, 50, 80), paperTint = m_accent.darker(150);
    const QColor companion = QColor::fromRgbF(std::min(1.0, m_accent.redF() * 0.75 + 0.235),
        std::min(1.0, m_accent.greenF() * 0.85 + 0.157), std::min(1.0, m_accent.blueF() * 1.02 + 0.118));
    QColor colors[3] = { m_accent, companion, QColor(0xe6b980) };
    for (int i = 0; i < 3; ++i) {
        colors[i] = mixed(colors[i], i == 2 ? dusk : deep, p.night * 0.55);
        if (m_light)
            colors[i] = mixed(colors[i], paperTint, 0.25);
    }
    const qreal base = m_light ? 0.2 : 0.34;

    for (const Lobe &lobe : Lobes) {
        // Chaque nappe respire un peu décalée des autres : c'est ce qui fait organique
        const qreal b = std::sin(m_breath + lobe.phase * 0.35);
        const qreal x = (lobe.x + 0.07 * std::sin(m_drift * 0.061 + lobe.phase)
            + 0.035 * std::sin(m_drift * 0.023 + lobe.phase * 2)) * w;
        const qreal y = (lobe.y + 0.06 * std::cos(m_drift * 0.052 + lobe.phase)
            + 0.03 * std::sin(m_drift * 0.017 + lobe.phase * 3)) * h;
        const qreal r = lobe.r * m * p.scale * (1 + p.amplitude * b);
        glow(painter, { x, y }, r, colors[lobe.color], lobe.alpha * base * p.intensity * (0.78 + 0.22 * b));
    }

    // Airi écoute : la lumière monte de la ligne
    if (p.listen > 0.01) {
        const qreal b = std::sin(m_breath * 1.4);
        glow(painter, { w * 0.5, h * 1.02 }, m * (0.25 + 0.3 * p.listen) * (1 + 0.05 * b), colors[0],
            base * 1.6 * p.listen);
    }

    // Airi exécute : des ondes légères depuis la ligne
    for (const Wave &wave : m_ripples) {
        const qreal t = (m_time - wave.born) / wave.life;
        const qreal e = 1 - std::pow(1 - t, 2.2);
        const qreal rr = e * m * 0.8, band = m * 0.07, outer = rr + band;
        const QPointF at(wave.at.x() * w, wave.at.y() * h);
        const qreal alpha = (m_light ? 0.12 : 0.16) * std::pow(1 - t, 1.6) * std::min(1.0, p.intensity + 0.2);
        QRadialGradient ring(at, outer);
        ring.setColorAt(std::max(0.0, (rr - band) / outer), withAlpha(colors[0], 0));
        ring.setColorAt(rr / outer, withAlpha(colors[0], alpha));
        ring.setColorAt(1, withAlpha(colors[0], 0));
        painter.fillRect(image.rect(), ring);
    }

    // Une notification : deux petits battements là où elle s'écrit, puis rien
    for (const Wave &wave : m_pulses) {
        const qreal t = (m_time - wave.born) / wave.life;
        const qreal beat = std::max(0.0, std::sin(t * M_PI * 2.2)) * (1 - t);
        glow(painter, { wave.at.x() * w, wave.at.y() * h }, m * (0.06 + 0.1 * t), colors[m_light ? 0 : 2],
            (m_light ? 0.35 : 0.5) * beat);
    }
    return image;
}

void Aura::tick()
{
    const qreal dt = std::min<qreal>(0.1, m_clock.restart() / 1000.0);
    advance(dt);
    update();
    retime();
}

// Trente images par seconde quand l'aura vit ; dix quand elle se tait
// (concentration) ; aucune quand tout est immobile ou caché
void Aura::retime()
{
    const bool shown = isVisible() && window();
    const bool settled = m_still && std::abs(m_current.intensity - m_target.intensity) < 0.001;
    if (!shown || settled) {
        m_timer.stop();
        return;
    }
    const bool quiet = m_current.intensity < 0.15 && m_target.intensity < 0.15 && m_ripples.empty()
        && m_pulses.empty();
    const int interval = m_still ? 100 : quiet ? 100 : 33;
    if (!m_timer.isActive()) {
        m_clock.restart();
        m_timer.start(interval);
    } else if (m_timer.interval() != interval) {
        m_timer.setInterval(interval);
    }
}

void Aura::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuickItem::itemChange(change, value);
    if (change == ItemVisibleHasChanged || change == ItemSceneChange)
        retime();
}

QSGNode *Aura::updatePaintNode(QSGNode *old, UpdatePaintNodeData *)
{
    if (width() <= 0 || height() <= 0 || !window()) {
        delete old;
        return nullptr;
    }
    auto *node = static_cast<AuraNode *>(old);
    if (!node) {
        node = new AuraNode;
        node->setFiltering(QSGTexture::Linear);
    }
    const QSize size(std::max(8, int(std::ceil(width() / Shrink))), std::max(8, int(std::ceil(height() / Shrink))));
    node->replace(window()->createTextureFromImage(render(size)));
    node->setRect(boundingRect());
    return node;
}
