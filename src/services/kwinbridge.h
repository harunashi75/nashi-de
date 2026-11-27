#pragma once

#include <QObject>
#include <QString>

// Charge le script KWin « nashi-bridge » dans le KWin en cours, au
// démarrage du shell, via D-Bus (org.kde.KWin /Scripting). Aucune
// installation ni modification de kwinrc : le script vit tant que le
// shell tourne, et est retiré à la fermeture.
//
// Le script pousse la liste des fenêtres vers org.nashi.Desktop
// (points « application ouverte » du dock, sélecteur de fenêtres).
//
// Désactivable avec NASHI_NO_KWIN_BRIDGE=1 ; chemin du script
// remplaçable avec NASHI_KWIN_SCRIPT.
class KWinBridge : public QObject
{
    Q_OBJECT

public:
    explicit KWinBridge(QObject *parent = nullptr);
    ~KWinBridge() override;

    bool isLoaded() const;

private:
    static QString findScript();

    bool m_loaded = false;
};
