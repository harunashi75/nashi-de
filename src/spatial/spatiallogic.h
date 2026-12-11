#ifndef SPATIALLOGIC_H
#define SPATIALLOGIC_H

// Nashi Spatial : états des surfaces et dispositions automatiques.
// Logique pure (ni KWin ni D-Bus), testée dans
// tests/tst_spatiallogic.cpp.
//
// Un « espace » réunit les surfaces d'un écran et d'un espace de
// travail. Les dialogues, le plein écran et les applications laissées en
// mode traditionnel n'y entrent pas : c'est à l'appelant de les écarter.

#include <QList>
#include <QRect>
#include <QSize>
#include <QString>
#include <QStringList>

namespace Spatial
{
constexpr int MinPriority = -2;
constexpr int MaxPriority = 2;

struct Surface
{
    QString id;
    QSize minimum;
    // Plus la priorité est haute, plus la surface est en tête et large
    int priority = 0;
    // Masquée mais toujours active (fenêtre réduite côté KWin)
    bool dormant = false;
};

struct Placement
{
    QString id;
    QRect rect;
};

struct Arrangement
{
    QList<Placement> placed;
    // Éveillées mais sans place : derrière la surface en Focus, ou trop
    // grandes pour partager l'écran. Les dormantes n'y figurent pas.
    QStringList hidden;
};

class Space
{
public:
    // Une application ouverte rejoint la Coexistence et met fin au Focus
    void add(const QString &id, const QSize &minimum = {});
    void remove(const QString &id);

    bool contains(const QString &id) const;
    bool isDormant(const QString &id) const;
    QString focused() const { return m_focused; }
    bool isLocked() const { return m_locked; }
    int priority(const QString &id) const;

    // Faux si la surface est inconnue
    bool focus(const QString &id);
    bool setDormant(const QString &id);
    bool restore(const QString &id);
    // Quitte le Focus : les surfaces éveillées se partagent l'écran
    void coexist() { m_focused.clear(); }

    // Faux si la surface est inconnue ou la disposition verrouillée
    bool setPriority(const QString &id, int priority);
    // En tête (principale, à gauche) ou en dernier (à droite). Faux si la
    // surface est inconnue ou la disposition verrouillée
    bool moveTo(const QString &id, bool first);
    // Verrouillée : l'ordre et les tailles ne changent plus
    void setLocked(bool locked) { m_locked = locked; }

    Arrangement arrange(const QRect &area, int gap) const;

private:
    qsizetype indexOf(const QString &id) const;

    // Dans l'ordre d'importance : la première est la surface principale
    QList<Surface> m_surfaces;
    QString m_focused;
    // Dernière ouverte ou restaurée : jamais écartée faute de place
    QString m_latest;
    bool m_locked = false;
};
}

#endif // SPATIALLOGIC_H
