#pragma once

#include <QObject>

class QAction;

// Raccourcis globaux de Nashi (via KGlobalAccel, donc gérés par KWin :
// ils marchent même quand aucune fenêtre Nashi n'a le focus clavier).
//
// Raccourci du lanceur : « Ctrl+Space » par défaut, modifiable avec la
// clé shortcuts/launcher du fichier ~/.config/Nashi/Nashi.conf, ou dans
// Réglages système > Raccourcis > Nashi.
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
    explicit ShortcutManager(QObject *parent = nullptr);

    QString launcherShortcut() const;

signals:
    void launcherRequested();
    void launcherShortcutChanged();

    // Pas en pourcentage : positif pour monter, négatif pour baisser
    void volumeStepRequested(int step);
    void muteToggleRequested();

private:
    void registerVolumeAction(
        const QString &name,
        const QString &text,
        const QKeySequence &defaultKey
    );

    QAction *m_launcherAction = nullptr;
    QString m_launcherShortcut;
};
