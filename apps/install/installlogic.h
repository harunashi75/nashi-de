#pragma once

#include <QByteArray>
#include <QSet>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

// Logique de nashi-install sans interface, partagée avec les tests :
// lecture des disques, des langues, vérification des choix, fichier de
// réglages et messages de nashi-install-run.
namespace InstallLogic {

// Taille minimale du disque, comme dans nashi-install-run
inline constexpr qint64 MinimumDiskBytes = 20LL * 1024 * 1024 * 1024;

// Disques entiers d'après `lsblk -J -b -o NAME,KNAME,PATH,TYPE,SIZE,
// MODEL,TRAN,RM,MOUNTPOINTS`. Chaque disque : path, model, size (octets),
// transport, removable, inUse (une partition est montée), live (porte le
// système live : `liveSource` est le périphérique du live, chemin
// canonique comme /dev/sdb1 ou /dev/dm-0),
// tooSmall, usable.
QVariantList parseDisks(const QByteArray &lsblkJson, const QString &liveSource);

// Langues proposées d'après /usr/share/i18n/SUPPORTED : locales UTF-8
// seulement, { id: "fr_CA.UTF-8", label: "français (Canada)" }. Les
// langues traduites (français, anglais) d'abord, puis les autres par
// libellé ; celles que Qt ne sait pas nommer sont écartées
QVariantList parseSupportedLocales(const QByteArray &supported);

// Problème du nom d'utilisateur, vide s'il convient. `taken` : noms déjà
// pris dans le système copié (comptes système)
QString usernameProblem(const QString &name, const QSet<QString> &taken);
QString hostnameProblem(const QString &name);

// « Haru Nashi » → « haru », pour préremplir le nom d'utilisateur
QString suggestUsername(const QString &fullName);
// « haru » → « haru-pc »
QString suggestHostname(const QString &username);

// UUID de la clé live dans la ligne de commande du noyau
// (archisosearchuuid=…), vide s'il n'y en a pas
QString liveSearchUuid(const QString &commandLine);

// Comptes du fichier passwd (première colonne)
QSet<QString> passwdNames(const QByteArray &passwd);

// Fichier de réglages de nashi-install-run. Clés : disk, hostname,
// username, fullName, locale, layout, variant, timezone, autologin ;
// `passwordHash` à part. Vide si une valeur contient un saut de ligne.
QByteArray configText(const QVariantMap &choices, const QString &passwordHash);

// Une ligne de nashi-install-run
struct Event {
    enum Type { Unknown, Step, Progress, Error, Done };
    Type type = Unknown;
    QString step;      // Step
    int progress = 0;  // Progress
    QString code;      // Error
    QString detail;    // Error
};
Event parseEvent(const QString &line);

}
