#pragma once

#include <QColor>
#include <QElapsedTimer>
#include <QQuickItem>
#include <QSGGeometry>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <vector>

// Le ciel du bureau (maquettes : design/Nashi_meteo.html, et Calme Horizon
// pour les étoiles). Avec `scenery`, tout un ciel : sa teinte suit la hauteur
// du soleil et le temps qu'il fait, sa clarté suit le thème (`tone`) ; le
// soleil ou la lune, des nuages, un peu de pluie ou de neige. Sans, seulement
// les étoiles et les comètes, à poser sur l'aura.
//
// Tout est fait de triangles colorés (un seul nœud, aucune texture).
// `running` faux : ce qui tombe s'efface, puis tout se fige et plus rien ne
// consomme. `still` : figé tout de suite, sans comètes ni pluie. Il suit la
// cadence de l'écran quand quelque chose bouge vite ; pour des nuages, dix
// images par seconde ; pour un ciel de jour dégagé, aucune.
class Sky : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    // Le ciel vit : faux quand on travaille ou que la machine est inactive
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY runningChanged)
    // Animations coupées : étoiles fixes, jamais de comète
    Q_PROPERTY(bool still READ still WRITE setStill NOTIFY runningChanged)
    Q_PROPERTY(bool scenery READ scenery WRITE setScenery NOTIFY appearanceChanged)
    // De 0 (thème sombre) à 1 (thème clair) : entre les deux, un fondu
    Q_PROPERTY(qreal tone READ tone WRITE setTone NOTIFY appearanceChanged)
    Q_PROPERTY(QColor accent READ accent WRITE setAccent NOTIFY appearanceChanged)
    // Le soleil (sun.h)
    Q_PROPERTY(qreal sunHeight READ sunHeight WRITE setSunHeight NOTIFY appearanceChanged)
    Q_PROPERTY(qreal sunProgress READ sunProgress WRITE setSunProgress NOTIFY appearanceChanged)
    Q_PROPERTY(bool sunUp READ sunUp WRITE setSunUp NOTIFY appearanceChanged)
    // Le temps qu'il fait (Weather::kind) ; vide : ciel dégagé
    Q_PROPERTY(QString weather READ weather WRITE setWeather NOTIFY appearanceChanged)
    // Force des effets, de 0 (couleurs seules) à 1
    Q_PROPERTY(qreal effects READ effects WRITE setEffects NOTIFY appearanceChanged)

public:
    using Vertex = QSGGeometry::ColoredPoint2D;

    struct Star {
        qreal x, y; // de 0 à 1
        qreal radius, phase, speed, base;
    };
    struct Comet {
        qreal x, y, vx, vy, length, life, max; // pixels, millisecondes
    };
    struct Puff {
        qreal x, y, radius;
    };
    struct Cloud {
        qreal x, y, scale, speed; // x et y de 0 à 1, pixels par seconde
        std::vector<Puff> puffs;
    };
    struct Drop {
        qreal x, y, speed, phase; // x et y de 0 à 1
    };
    // Ce que le temps met dans l'air : un temps glisse vers un autre
    struct Air {
        qreal cover = 0; // de 0 (dégagé) à 1
        qreal clouds = 0; // combien
        qreal heavy = 0; // nuages chargés
        qreal rain = 0, snow = 0, storm = 0, fog = 0;
    };

    explicit Sky(QQuickItem *parent = nullptr);

    bool running() const { return m_running; }
    void setRunning(bool running);
    bool still() const { return m_still; }
    void setStill(bool still);
    bool scenery() const { return m_scenery; }
    void setScenery(bool scenery);
    qreal tone() const { return m_tone; }
    void setTone(qreal tone);
    QColor accent() const { return m_accent; }
    void setAccent(const QColor &accent);
    qreal sunHeight() const { return m_sunHeight; }
    void setSunHeight(qreal height);
    qreal sunProgress() const { return m_sunProgress; }
    void setSunProgress(qreal progress);
    bool sunUp() const { return m_sunUp; }
    void setSunUp(bool up);
    QString weather() const { return m_weather; }
    void setWeather(const QString &weather);
    qreal effects() const { return m_effects; }
    void setEffects(qreal effects);

    // Avance de dt millisecondes (les tests l'appellent directement)
    void advance(qreal dt);
    int starCount() const { return int(m_stars.size()); }
    int cometCount() const { return int(m_comets.size()); }
    // Luminosité d'une étoile à l'instant t (secondes), de 0 à 1
    qreal brightness(int index) const;
    const Air &air() const { return m_air; }
    // Quelque chose bouge vite : chaque image de l'écran compte
    bool lively() const;

    static Air airOf(const QString &weather);
    // Couleur du haut (0) ou de l'horizon (1)
    static QColor colorAt(qreal sunHeight, qreal tone, qreal cover, int end);

signals:
    void runningChanged();
    void appearanceChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *) override;
    void geometryChange(const QRectF &next, const QRectF &previous) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;

private:
    void sow();
    bool animating() const;
    bool settled() const;
    // Les étoiles, de 0 (jour, ou ciel couvert) à 1
    qreal starlight() const;
    void retime();
    void touched();
    void spawn();

    void paintScenery();
    void paintStars();
    void paintFalling();

    bool m_running = true;
    bool m_still = false;
    bool m_scenery = false;
    qreal m_tone = 0;
    QColor m_accent = QColor(0xe3c27e);
    qreal m_sunHeight = -90;
    qreal m_sunProgress = 0.5;
    bool m_sunUp = false;
    QString m_weather;
    qreal m_effects = 1;

    std::vector<Star> m_stars;
    std::vector<Comet> m_comets;
    std::vector<Cloud> m_clouds;
    std::vector<Drop> m_drops;
    Air m_air, m_from, m_to;
    qreal m_blend = 1; // où en est le passage de m_from à m_to
    qreal m_falling = 1; // ce qui tombe : 0 quand le ciel se fige
    qreal m_time = 0; // millisecondes
    qreal m_nextComet = 0;
    qreal m_flash = 0; // lueur d'orage, millisecondes restantes
    qreal m_nextFlash = 0;

    std::vector<Vertex> m_vertices;
    bool m_waiting = false;
    QElapsedTimer m_clock;
    QTimer m_slow;
};
