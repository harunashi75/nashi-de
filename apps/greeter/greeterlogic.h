#ifndef GREETERLOGIC_H
#define GREETERLOGIC_H

#include <QList>
#include <QString>
#include <QStringList>

// Comptes et sessions proposés par l'écran de connexion, sans interface.
namespace GreeterLogic {

struct User {
    QString login;
    QString name; // nom complet, ou l'identifiant s'il est vide
};

struct Session {
    QString id;           // nom du fichier sans « .desktop »
    QString name;
    QStringList command;  // Exec découpé, sans les codes %
    QStringList desktops; // DesktopNames
};

// Comptes de personnes d'un contenu au format /etc/passwd : UID 1000 à
// 60000 avec un shell qui permet de se connecter
QList<User> parseUsers(const QByteArray &passwd);

// Sessions Wayland des dossiers donnés, « nashi » en tête. Le premier
// dossier l'emporte pour un même nom de fichier.
QList<Session> readSessions(const QStringList &directories);

// Environnement ajouté à la session lancée
QStringList sessionEnvironment(const Session &session);

// greetd assemble la commande et la confie à « sh -c » : protéger les
// arguments que le shell interpréterait
QStringList shellQuoted(const QStringList &command);

}

#endif // GREETERLOGIC_H
