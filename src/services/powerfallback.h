#pragma once

#include "controls/powerpolicy.h"

#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>

namespace KScreen
{
class Dpms;
}

// Ce que fait PowerDevil, quand il n'est pas installé (installation
// légère, sans plasma-workspace) : éteindre l'écran et mettre en veille
// après l'inactivité, choisir le mode de power-profiles-daemon de chaque
// profil. Mêmes réglages que lui (powerdevilrc, page Énergie des
// Réglages). Le capot reste à logind (HandleLidSwitch), les touches de
// luminosité au ShortcutManager.
class PowerFallback : public QObject
{
    Q_OBJECT

public:
    explicit PowerFallback(QObject *parent = nullptr);
    ~PowerFallback() override;

private:
    void reload();
    void watchConfig();
    void clearTimeouts();
    void onIdle(int id);
    void act(int action);
    void applyPerformance(const QString &profile);

    KScreen::Dpms *m_dpms = nullptr;
    QFileSystemWatcher m_watcher;
    QTimer m_sourceTimer;
    QString m_source;
    PowerPolicy::Policy m_policy;
    int m_displayTimeout = -1;
    int m_actionTimeout = -1;
};
