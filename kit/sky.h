#pragma once

#include <QColor>
#include <QElapsedTimer>
#include <QQuickItem>
#include <QtQml/qqmlregistration.h>

#include <vector>

// Le ciel de Calme Horizon (design/calme-horizon/commencer.html) : des
// étoiles qui scintillent et, de temps en temps, une étoile filante. Posé sur
// l'aura, il en fait le fond animé du bureau.
//
// Il ne dessine que des petits quads colorés (un seul nœud, aucune texture) :
// `running` faux ou `still` vrai arrêtent l'horloge, et le ciel reste figé tel
// quel (rien ne consomme plus), sans comètes. Il suit la cadence de l'écran.
class Sky : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    // Le ciel vit : faux quand on travaille ou que la machine est inactive
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY runningChanged)
    // Animations coupées : étoiles fixes, jamais de comète
    Q_PROPERTY(bool still READ still WRITE setStill NOTIFY runningChanged)
    // Fond clair : étoiles d'encre violette, plus discrètes
    Q_PROPERTY(bool light READ light WRITE setLight NOTIFY lightChanged)
    Q_PROPERTY(QColor accent READ accent WRITE setAccent NOTIFY lightChanged)

public:
    struct Star {
        qreal x, y; // de 0 à 1
        qreal radius, phase, speed, base;
    };
    struct Comet {
        qreal x, y, vx, vy, length, life, max; // pixels, millisecondes
    };

    explicit Sky(QQuickItem *parent = nullptr);

    bool running() const { return m_running; }
    void setRunning(bool running);
    bool still() const { return m_still; }
    void setStill(bool still);
    bool light() const { return m_light; }
    void setLight(bool light);
    QColor accent() const { return m_accent; }
    void setAccent(const QColor &accent);

    // Avance de dt millisecondes (les tests l'appellent directement)
    void advance(qreal dt);
    int starCount() const { return int(m_stars.size()); }
    int cometCount() const { return int(m_comets.size()); }
    // Luminosité d'une étoile à l'instant t (secondes), de 0 à 1
    qreal brightness(int index) const;

signals:
    void runningChanged();
    void lightChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *) override;
    void geometryChange(const QRectF &next, const QRectF &previous) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;

private:
    void sow();
    bool animating() const;
    void retime();
    void spawn();

    bool m_running = true;
    bool m_still = false;
    bool m_light = false;
    QColor m_accent = QColor(0xb7a8ff);
    std::vector<Star> m_stars;
    std::vector<Comet> m_comets;
    qreal m_time = 0; // millisecondes
    qreal m_nextComet = 0;

    bool m_waiting = false;
    QElapsedTimer m_clock;
};
