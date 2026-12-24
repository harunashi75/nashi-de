#ifndef WINDOWBRIDGELOGIC_H
#define WINDOWBRIDGELOGIC_H

// Format des messages échangés avec le script KWin nashi-bridge
// (kwin/nashi-bridge/contents/code/main.js). Logique pure, testée
// dans tests/tst_windowbridge.cpp.
//
// KWin -> Nashi, pushWindows(json) : instantané des fenêtres
//   [{ "internalId": "{uuid}", "desktopFileName": "...",
//      "resourceClass": "...", "title": "...", "pid": "1234",
//      "active": true, "minimized": false, "desktops": ["id"],
//      "x": 0, "y": 0, "width": 800, "height": 600,
//      "screen": "eDP-1", "areaX": 0, "areaY": 0, "areaWidth": 1920,
//      "areaHeight": 1040, "minWidth": 200, "minHeight": 100,
//      "tileable": true, "fullScreen": false,
//      "maximized": false, "noBorder": false }, ...]
//   « area » est la zone utile (sans les barres) de l'écran
//
// Nashi -> KWin, réponse de pollCommands() : commandes à exécuter
//   [{ "action": "minimize" | "restore" | "close" | "carry",
//      "window": "{uuid}", "desktop": "id" (carry seulement) }]
//   « carry » emporte la fenêtre dans un espace ; sans "desktop", un nouveau.
//   « spaceLeft », « spaceRight » changent d'espace, « carryLeft » et
//   « carryRight » avec la fenêtre active, « spaces » confie les espaces à
//   Nashi : sans fenêtre ni espace.
//   « place » ajoute "x", "y", "width", "height" ; « sync » redemande un
//   instantané, sans fenêtre.
//   « ask » donne le clavier à la barre « Demande » de l'écran nommé dans
//   "desktop", « rest » à son écran de repos, « askDone » le rend ;
//   "window" est vide.

#include <QByteArray>
#include <QList>
#include <QRect>
#include <QString>
#include <QVariantList>

#include <optional>

namespace WindowBridge
{
struct Command
{
    QString action;
    QString window;
    QString desktop;
    // place seulement
    QRect rect = {};

    bool operator==(const Command &other) const
    {
        return action == other.action && window == other.window && desktop == other.desktop
            && rect == other.rect;
    }
};

// Seules actions comprises par le script
bool isKnownAction(const QString &action);

// Identifiant de fenêtre KWin : un UUID (« {xxxxxxxx-…} »)
bool isWindowId(const QString &id);

// Commande validée, ou rien si l'action ou la fenêtre est invalide
std::optional<Command> makeCommand(
    const QString &action, const QString &window, const QString &desktop = {});

// Placement d'une fenêtre (Nashi Spatial)
std::optional<Command> makePlacement(const QString &window, const QRect &rect);

QByteArray encodeCommands(const QList<Command> &commands);

// Fenêtres pour QML (mêmes clés que l'instantané). Les entrées sans
// identifiant valide sont ignorées. Rien si le JSON n'est pas un
// tableau ; `error` reçoit alors la raison.
std::optional<QVariantList> parseWindows(const QByteArray &json, QString *error = nullptr);
}

#endif // WINDOWBRIDGELOGIC_H
