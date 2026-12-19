#pragma once

#include <QByteArray>
#include <QList>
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
// À côté d'un autre système : 20 Go pour Nashi, plus 1 Gio de démarrage
inline constexpr qint64 MinimumPlaceBytes = 21LL * 1024 * 1024 * 1024;
// Type GPT d'une partition système EFI
inline constexpr char EspType[] = "c12a7328-f81f-11d2-ba4b-00a0c93ec93b";

// Disques entiers d'après `lsblk -J -b -o NAME,KNAME,PATH,TYPE,SIZE,
// MODEL,TRAN,RM,MOUNTPOINTS,START,PTTYPE,PARTTYPE,FSTYPE,LABEL`. Chaque
// disque : path, model, size (octets), transport, removable, inUse (une
// partition est montée), live (porte le système live : `liveSource` est le
// périphérique du live, chemin canonique comme /dev/sdb1 ou /dev/dm-0),
// tooSmall, usable.
//
// Pour installer à côté d'un autre système (disques GPT seulement, sgdisk
// convertirait une table MBR) : gpt, esp (chemin de la partition EFI, vide
// s'il n'y en a pas), freeBytes (le plus grand espace libre), freeUsable,
// et partitions : celles qu'on peut remplacer, { path, size, fstype, label,
// usable } (ni EFI, ni montée, au moins MinimumPlaceBytes).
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

// Plus grand espace libre d'un disque de `diskBytes` octets, d'après ses
// partitions (début en secteurs de 512 octets, taille en octets). 1 Mio
// est gardé au début et à la fin pour la table GPT et l'alignement.
qint64 largestFree(qint64 diskBytes, const QList<std::pair<qint64, qint64>> &partitions);

// Fichier de réglages de nashi-install-run. Clés : disk, hostname,
// username, fullName, locale, layout, variant, timezone, autologin, mode
// (« disk », « free » ou « partition »), partition, encrypt, light,
// homePartition (/home gardé) ;
// `passwordHash` à part. Vide si une valeur contient un saut de ligne.
QByteArray configText(const QVariantMap &choices, const QString &passwordHash);

// La méthode de saisie d'une langue (« ja_JP.UTF-8 » → « mozc ») : fcitx5
// pour le japonais, le chinois et le coréen ; vide pour les autres
QString inputMethodFor(const QString &locale);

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
