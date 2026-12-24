#pragma once

#include <QColor>
#include <QElapsedTimer>
#include <QImage>
#include <QPointF>
#include <QQuickItem>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <vector>

// Nashi Aura : le fond qui respire (design/calme/aura.html). Quelques nappes
// de lumière à la couleur d'accent, peintes en tout petit puis agrandies, donc
// très douces. Chaque humeur fixe un but ; l'aura y glisse sans à-coup.
//
// Humeurs : « rest » (respiration lente), « activity » (une surface éphémère :
// elle s'efface), « focus » (presque rien), « listening » (Airi écoute : la
// lumière monte vers la ligne), « executing » (Airi exécute : des ondes
// légères), « ambient » (après une longue inactivité : la vie revient, lentement).
// La nuit approfondit les couleurs et ralentit tout ; pulse() est la petite
// pulsation d'une notification.
class Aura : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString mood READ mood WRITE setMood NOTIFY moodChanged)
    Q_PROPERTY(bool night READ night WRITE setNight NOTIFY nightChanged)
    // Fond clair : la lumière se pose au lieu de s'additionner
    Q_PROPERTY(bool light READ light WRITE setLight NOTIFY appearanceChanged)
    Q_PROPERTY(QColor accent READ accent WRITE setAccent NOTIFY appearanceChanged)
    Q_PROPERTY(QColor background READ background WRITE setBackground NOTIFY appearanceChanged)
    // Animations coupées : l'aura reste immobile, sans ondes ni pulsations
    Q_PROPERTY(bool still READ still WRITE setStill NOTIFY appearanceChanged)

public:
    struct Params {
        qreal intensity = 1;
        qreal period = 8; // secondes par respiration
        qreal amplitude = 0.16;
        qreal drift = 1;
        qreal scale = 1;
        qreal listen = 0;
        qreal night = 0;
    };

    explicit Aura(QQuickItem *parent = nullptr);

    QString mood() const { return m_mood; }
    void setMood(const QString &mood);
    bool night() const { return m_night; }
    void setNight(bool night);
    bool light() const { return m_light; }
    void setLight(bool light);
    QColor accent() const { return m_accent; }
    void setAccent(const QColor &accent);
    QColor background() const { return m_background; }
    void setBackground(const QColor &background);
    bool still() const { return m_still; }
    void setStill(bool still);

    // Une notification arrive en (x, y), de 0 à 1 dans l'élément
    Q_INVOKABLE void pulse(qreal x, qreal y);
    // Une onde depuis la ligne d'intention, en bas au centre
    Q_INVOKABLE void ripple();

    // Le but d'une humeur, la nuit comprise
    static Params target(const QString &mood, bool night);
    const Params &current() const { return m_current; }
    // Avance de dt secondes (les tests l'appellent directement)
    void advance(qreal dt);
    // L'image peinte à cette taille (petite : elle est agrandie à l'écran)
    QImage render(const QSize &size) const;
    int waves() const { return int(m_ripples.size() + m_pulses.size()); }

signals:
    void moodChanged();
    void nightChanged();
    void appearanceChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;

private:
    struct Wave {
        QPointF at;
        qreal born;
        qreal life;
    };

    void tick();
    void retime();
    void retarget();

    QString m_mood = QStringLiteral("rest");
    bool m_night = false;
    bool m_light = false;
    bool m_still = false;
    QColor m_accent = QColor(0xe3c27e);
    QColor m_background = QColor(0x0c0c0d);

    Params m_current;
    Params m_target;
    qreal m_tau = 1.4;
    qreal m_time = 0; // horloge de l'aura, en secondes
    qreal m_drift = 0; // le temps des déplacements, ralenti par drift
    qreal m_breath = 0; // la phase de la respiration
    qreal m_nextRipple = 0;
    std::vector<Wave> m_ripples;
    std::vector<Wave> m_pulses;

    QTimer m_timer;
    QElapsedTimer m_clock;
};
