#ifndef LOGINCONFIG_H
#define LOGINCONFIG_H

#include "greeterlogic.h"

#include <QByteArray>
#include <QString>
#include <QStringList>

// Réglages de l'écran de connexion, partagés par l'écran (lecture),
// Réglages (lecture) et nashi-login-config (écriture, en root) :
//   <dossier>/nashi.toml          connexion automatique, lu par greetd
//   <dossier>/nashi-greeter.ini   compte et session proposés, horloge, fond
//   <dossier>/nashi-wallpaper.*   copie de l'image choisie
namespace LoginConfig {

struct Paths {
    QString directory;              // /etc/greetd
    QString passwd;                 // /etc/passwd
    QStringList sessionDirectories;
    QString greeterSession;         // commande de l'écran de connexion
};

Paths systemPaths();

struct Settings {
    QString autologinUser;    // vide : pas de connexion automatique
    QString autologinSession; // identifiant de GreeterLogic::Session
    QString preselectedUser;  // vide : le dernier utilisé
    QString preselectedSession;
    bool showClock = true;
    QString wallpaper;        // chemin de la copie, vide : fond Nashi
    QString wallpaperName;    // nom de l'image d'origine
};

Settings read(const Paths &paths);

// Demande de Réglages (JSON) : les clés de Settings, avec « wallpaper »
// à « keep », « default » ou « set » (alors wallpaperName et
// wallpaperData, en base64). Seuls des comptes et des sessions qui
// existent sont acceptés, et aucun chemin. Renvoie l'erreur, ou rien ;
// rien n'est écrit si la demande est invalide.
QString apply(const QByteArray &request, const Paths &paths);

}

#endif // LOGINCONFIG_H
