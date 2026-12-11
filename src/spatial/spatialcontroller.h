#ifndef SPATIALCONTROLLER_H
#define SPATIALCONTROLLER_H

// Nashi Spatial entre l'instantané des fenêtres (pont KWin) et les
// dispositions (spatiallogic). Ne parle pas à KWin : il annonce les
// placements voulus. Testé dans tests/tst_spatiallogic.cpp.
//
// Désactivé au démarrage. Dormant = fenêtre réduite : la réduire ou la
// restaurer par les moyens habituels suffit.

#include "spatiallogic.h"

#include <QHash>
#include <QObject>
#include <QVariantList>

namespace Spatial
{
class Controller : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    bool isEnabled() const { return m_enabled; }

    // Désactiver rend à chaque fenêtre sa place d'avant
    void setEnabled(bool enabled);
    // Fenêtre active, parmi celles que Spatial dispose ; vide sinon
    QString activeSurface() const;

    // Les trois commandes ne font rien si Spatial est désactivé ou la
    // fenêtre laissée en mode traditionnel

    // Focus sur la fenêtre, ou retour à la Coexistence
    void toggleFocus(const QString &window);
    // Plus (+1) ou moins (-1) de place. Faux si la disposition est
    // verrouillée ou la limite atteinte
    bool changePriority(const QString &window, int step);
    // Disposition de l'écran et de l'espace de la fenêtre
    bool toggleLock(const QString &window);
    bool isLocked(const QString &window) const;

public slots:
    void setWindows(const QVariantList &windows);

signals:
    void placementRequested(const QString &window, const QRect &rect);
    // Fenêtres disposées : identifiant -> { "state": "focus", "coexist" ou
    // "dormant", "locked": bool }. Vide si Spatial est désactivé
    void statesChanged(const QVariantMap &states);
    // Une fenêtre en Dormant reçoit le Focus
    void restoreRequested(const QString &window);
    // Des fenêtres vont bouger : redemander un instantané, la place
    // réservée par la barre « Demande » pouvant changer
    void syncRequested();

private:
    struct Window
    {
        // Place avant que Spatial ne la prenne
        QRect original;
        // Dernières places demandée et constatée
        QRect target;
        QRect seen;
        QString space;
    };

    void apply();
    void publishStates();
    // Espace d'une fenêtre disposée, ou nullptr
    Space *spaceOf(const QString &window);

    // Rend leur place aux fenêtres qui étaient réduites à la désactivation :
    // KWin n'applique pas de taille à une fenêtre réduite
    void giveBack();

    bool m_enabled = false;
    // Places à rendre : fenêtre -> géométrie d'avant
    QHash<QString, QRect> m_pending;
    // Focus demandé pour une fenêtre encore réduite
    QString m_focusOnRestore;
    QVariantMap m_states;
    QVariantList m_snapshot;
    QHash<QString, Window> m_windows;
    QHash<QString, Space> m_spaces;
};
}

#endif // SPATIALCONTROLLER_H
