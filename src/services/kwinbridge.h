#pragma once

#include "services/windowbridgelogic.h"

#include <QDBusContext>
#include <QDBusMessage>
#include <QList>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>

class QDBusServiceWatcher;

// Pont avec KWin, dans les deux sens.
//
// 1. Charge le script KWin « nashi-bridge » dans le KWin en cours, au
//    démarrage du shell, via D-Bus (org.kde.KWin /Scripting). Aucune
//    installation ni modification de kwinrc : le script vit tant que
//    le shell tourne, et est retiré à la fermeture.
//
// 2. Expose au script l'interface org.nashi.KWinBridge, sur
//    org.nashi.Desktop /KWinBridge. Seul le processus KWin peut
//    l'appeler (expéditeur vérifié par le bus) :
//      - pushWindows(json) : le script envoie la liste des fenêtres ;
//      - pollCommands() -> json : le script attend les commandes
//        (minimiser, restaurer, fermer). La réponse est retenue
//        jusqu'à ce qu'une commande arrive, ou 20 s au plus : un
//        script KWin ne peut pas recevoir d'appels, il vient donc
//        les chercher en continu.
//    Format des messages : voir services/windowbridgelogic.h.
//
// Désactivable avec NASHI_NO_KWIN_BRIDGE=1 ; chemin du script
// remplaçable avec NASHI_KWIN_SCRIPT.
class KWinBridge : public QObject, protected QDBusContext
{
    Q_OBJECT

    Q_CLASSINFO("D-Bus Interface", "org.nashi.KWinBridge")

public:
    explicit KWinBridge(QObject *parent = nullptr);
    ~KWinBridge() override;

    bool isLoaded() const;

public slots:
    // Appelés par TaskManager (pas exportés sur D-Bus)
    void sendCommand(const QString &action, const QString &window, const QString &desktop = {});
    void placeWindow(const QString &window, const QRect &rect);
    // Charge ou retire l'effet « nashi-morph » (kwin/effects)
    void setSurfaceAnimations(bool enabled);

    // Exportés sur D-Bus, pour le script KWin seulement
    Q_SCRIPTABLE void pushWindows(const QString &json);
    Q_SCRIPTABLE QString pollCommands();

signals:
    void windowsReceived(const QVariantList &windows);

private:
    static QString findScript();

    bool registerEndpoint();
    void loadScript();
    void forgetLegacyShortcuts();

    // Refuse (AccessDenied) tout appel D-Bus qui ne vient pas de KWin
    bool callerIsKWin();

    // Met en file et réveille le script
    void queue(const WindowBridge::Command &command);

    // Répond au script en attente avec les commandes en file (ou [])
    void answerPoll();

    bool m_loaded = false;

    // Nom unique de KWin sur le bus de session (« :1.42 »)
    QString m_kwinOwner;
    QDBusServiceWatcher *m_kwinWatcher = nullptr;

    QList<WindowBridge::Command> m_commands;

    bool m_pollPending = false;
    QDBusMessage m_poll;
    QTimer m_pollTimeout;
};
