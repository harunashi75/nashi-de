#pragma once

#include <QObject>

class QAction;

// Raccourcis globaux de Nashi (via KGlobalAccel, donc gérés par KWin :
// ils marchent même quand aucune fenêtre Nashi n'a le focus clavier).
//
// Raccourci du lanceur : « Ctrl+Space » par défaut, modifiable avec la
// clé shortcuts/launcher du fichier ~/.config/Nashi/Nashi.conf, ou dans
// Réglages système > Raccourcis > Nashi.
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

private:
    QAction *m_launcherAction = nullptr;
    QString m_launcherShortcut;
};
