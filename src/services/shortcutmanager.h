#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QStringList>

class QAction;

// Raccourcis globaux de Nashi (via KGlobalAccel, donc gérés par KWin :
// ils marchent même quand aucune fenêtre Nashi n'a le focus clavier).
//
// Lanceur : Meta seule et Alt+F1, par l'action standard de KDE
// (plasmashell / « activate application launcher ») que Nashi reprend
// hors Plasma. Un raccourci personnel s'y ajoute s'il est choisi dans
// Nashi Settings > Raccourcis (clé shortcuts/launcher du fichier partagé
// ~/.config/Nashi/NashiDesktop.conf, vide par défaut). Le changement
// s'applique tout de suite : le fichier est surveillé.
//
// Touches de volume du clavier : KDE les range dans le composant
// « kmix » (increase_volume, decrease_volume, mute…), qu'écoute
// plasma-pa sous Plasma. Nashi reprend ces mêmes actions : pas de
// conflit avec ~/.config/kglobalshortcutsrc, et les touches choisies
// dans Réglages système > Raccourcis > Volume audio restent valables.
class ShortcutManager : public QObject
{
    Q_OBJECT

    Q_PROPERTY(
        QString launcherShortcut
        READ launcherShortcut
        NOTIFY launcherShortcutChanged
    )

public:
    explicit ShortcutManager(bool clipboardHistoryAvailable, QObject *parent = nullptr);

    QString launcherShortcut() const;

signals:
    void launcherRequested();
    void clipboardRequested();
    // Meta+Entrée, Meta+E, Meta+I : ouvrir une application Nashi
    void appRequested(const QString &desktopId);
    // Meta+Ctrl+flèches : l'espace d'avant (-1) ou d'après (+1) ; avec Maj,
    // la fenêtre active vient aussi
    void spaceStepRequested(int step, bool carry);
    void spatialToggleRequested();
    void spatialFocusRequested();
    // +1 : plus de place pour la fenêtre active, -1 : moins
    void spatialResizeRequested(int step);
    void spatialLockRequested();
    void launcherShortcutChanged();

    // Pas en pourcentage : positif pour monter, négatif pour baisser
    void volumeStepRequested(int step);
    void muteToggleRequested();
    void microphoneToggleRequested();
    void mediaPlayPauseRequested();
    void mediaNextRequested();
    void mediaPreviousRequested();
    void mediaStopRequested();
    // Touches de luminosité, quand PowerDevil n'est pas installé (en %)
    void brightnessStepRequested(int step);

    // Options de nashi-shot
    void screenshotRequested(const QStringList &arguments);

private:
    void registerAppActions();
    void registerSpaceActions();
    // Les touches de Nashi, posées une seule fois : ensuite les choix faits
    // dans les Réglages restent
    void applyNashiKeys();
    QString configuredLauncherShortcut() const;
    void applyLauncherShortcut();
    void watchSettings();
    void registerVolumeActions();
    void registerLauncherAction();
    void registerMediaActions();
    void registerScreenshotActions();
    void registerSystemLauncherAction();
    void registerBrightnessActions();

    void registerVolumeAction(
        const QString &name,
        const QString &text,
        const QKeySequence &defaultKey
    );

    QAction *m_launcherAction = nullptr;
    QFileSystemWatcher m_watcher;
    QString m_launcherShortcut;
};
