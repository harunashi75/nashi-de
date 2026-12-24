#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include <functional>

// Fenêtres ouvertes, pour le dock et le sélecteur de fenêtres.
//
// La liste arrive du pont KWin (setWindows) ; les actions demandées
// par l'interface repartent vers lui (windowCommandRequested). Aucun
// accès D-Bus ici : voir services/kwinbridge.h.
class TaskManager : public QObject
{
    Q_OBJECT
    // Pour Airi, sur org.nashi.Desktop /Windows
    Q_CLASSINFO("D-Bus Interface", "org.nashi.Windows")

    // Dans l'ordre d'empilement de KWin ; « opened » donne celui d'ouverture
    Q_PROPERTY(QVariantList windows READ windows NOTIFY windowsChanged)

    // Nashi Spatial est actif. Les fenêtres qu'il dispose portent alors
    // « spatial » (focus, coexist, dormant) et « spatialLocked »
    Q_PROPERTY(bool spatialEnabled READ spatialEnabled NOTIFY spatialEnabledChanged)

public:
    // La fenêtre à quoi « ça » renvoie : l'active, sauf la barre et le bureau ;
    // sinon celle d'avant
    static QString lastUsed(const QVariantList &windows, const QString &previous);

    explicit TaskManager(QObject *parent = nullptr);

    // Réponses de Surface()
    enum SurfaceResult { NotOpen, Done, NeedsSpatial, Refused };
    // Nashi Spatial : Spatial::Controller::command
    void setArranger(std::function<bool(const QString &, const QString &)> arranger) { m_arranger = std::move(arranger); }

    QVariantList windows() const;


    // Met la fenêtre au premier plan (la restaure si elle est réduite)
    Q_INVOKABLE void toggleWindow(const QString &internalId);

    Q_INVOKABLE void minimizeWindow(const QString &internalId);

    Q_INVOKABLE void restoreWindow(const QString &internalId);

    Q_INVOKABLE void closeWindow(const QString &internalId);

    bool spatialEnabled() const { return m_spatialEnabled; }

    // Nashi Spatial : Focus (ou retour à la Coexistence), plus (+1) ou
    // moins (-1) de place, verrouillage de la disposition
    Q_INVOKABLE void focusSurface(const QString &internalId) { emit spatialFocusRequested(internalId); }
    Q_INVOKABLE void resizeSurface(const QString &internalId, int step) { emit spatialResizeRequested(internalId, step); }
    Q_INVOKABLE void lockLayout(const QString &internalId) { emit spatialLockRequested(internalId); }

    // Emporte la fenêtre dans cet espace, et on la suit ; vide : un nouveau
    Q_INVOKABLE void moveWindow(const QString &internalId, const QString &desktop);

    // Donne le clavier à la barre « Demande » de cet écran, puis le rend à
    // la fenêtre qui l'avait
    Q_INVOKABLE void focusAsk(const QString &screen);
    // Donne le clavier à l'écran de repos, sans que la ligne le reprenne
    Q_INVOKABLE void focusRest(const QString &screen);
    Q_INVOKABLE void releaseAsk();

    Q_INVOKABLE bool isAppRunning(const QString &desktopId) const;

    Q_INVOKABLE bool isAppActive(const QString &desktopId) const;

    Q_INVOKABLE QString windowForApp(const QString &desktopId) const;

    Q_INVOKABLE QVariantList windowsForApp(const QString &desktopId) const;

public slots:
    void setWindows(const QVariantList &windows);
    void setSpatialEnabled(bool enabled);
    // Voir Spatial::Controller::statesChanged
    void setSpatialStates(const QVariantMap &states);

    // Fenêtres ouvertes d'une application (exporté sur D-Bus), et demande de
    // les fermer comme un clic sur la croix. Close n'est pas exporté : un
    // autre programme passe par Nashi Core (app.close), qui demande l'accord
    // de l'utilisateur pour fermer plusieurs applications
    Q_SCRIPTABLE int Count(const QString &desktopId) const;
    int Close(const QString &desktopId);
    // Airi : agit sur la fenêtre d'une application. Sans Spatial, « focus »
    // agrandit, « dormant » réduit et « restore » ramène. Rend un SurfaceResult
    Q_SCRIPTABLE int Surface(const QString &action, const QString &desktopId);
    // Une application Nashi confie à la barre « Demande » ce qui a été tapé
    // hors d'un champ de saisie
    Q_SCRIPTABLE void Ask(const QString &text) { emit askTyped(text); }

signals:
    void windowsChanged();
    void spatialEnabledChanged();
    void spatialFocusRequested(const QString &internalId);
    void spatialResizeRequested(const QString &internalId, int step);
    void spatialLockRequested(const QString &internalId);
    void windowMoveRequested(const QString &internalId, const QString &desktop);

    // action : "minimize", "restore" ou "close"
    void askTyped(const QString &text);
    void askFocusRequested(const QString &action, const QString &screen);

    void windowCommandRequested(const QString &action, const QString &internalId);

private:
    // La liste de KWin complétée par les états de Spatial
    void publish();

    std::function<bool(const QString &, const QString &)> m_arranger;
    bool m_spatialEnabled = false;
    QVariantMap m_spatialStates;
    QVariantList m_snapshot;
    // Fenêtre → rang d'ouverture : les points de la ligne ne bougent pas
    // quand une fenêtre passe devant
    QHash<QString, int> m_opened;
    int m_nextOpened = 0;
    QVariantList m_windows;
};
