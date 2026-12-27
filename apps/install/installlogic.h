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

inline constexpr qint64 MiB = 1024 * 1024;
inline constexpr qint64 GiB = 1024 * MiB;
// Taille minimale du disque, comme dans nashi-install-run (« 20 Go »)
inline constexpr qint64 MinimumDiskBytes = 20'000'000'000;
// À côté d'un autre système : avec 1 Gio de démarrage (« 21 Go »)
inline constexpr qint64 MinimumPlaceBytes = 21'000'000'000;
// Une partition EFI créée en manuel : elle porte aussi le noyau (« 1 Go »)
inline constexpr qint64 MinimumEfiBytes = 950 * MiB;
// Un trou plus petit n'est pas montré
inline constexpr qint64 MinimumFreeBytes = 100 * MiB;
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
//
// Pour le dessin et le partitionnement manuel : layout (voir interleave) et
// manual (table GPT, ou disque vide où elle sera créée).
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

// ---------------------------------------------------------------------
// Partitionnement manuel. Le plan est une liste de rangées, dans l'ordre du
// disque ; chaque fonction rend le plan changé. Rien n'est écrit sur le disque.
//
//   { kind: "part" ou "free", path (vide : à créer), start, size (octets),
//     fstype, label, esp, homeUsable,
//     use: "", "/", "/home" ou "efi", format, isNew }
// ---------------------------------------------------------------------

// Les partitions, avec les espaces libres entre elles (alignés sur 1 Mio)
QVariantList interleave(const QVariantList &parts, qint64 diskBytes);

// Crée une partition au début de l'espace libre `index`. Son usage est
// proposé d'après ce qui manque encore : EFI (petite), puis /, puis /home
QVariantList manualCreate(const QVariantList &rows, int index, qint64 bytes, qint64 diskBytes);
QVariantList manualDelete(const QVariantList &rows, int index, qint64 diskBytes);
// Un usage n'est tenu que par une partition : l'ancienne le perd. / est
// toujours formatée, une partition EFI existante jamais.
QVariantList manualUse(const QVariantList &rows, int index, const QString &use);
QVariantList manualFormat(const QVariantList &rows, int index, bool format);
// Les usages possibles d'une rangée, "" compris
QStringList manualUses(const QVariantMap &row);
// Ce qui manque au plan : "root", "rootSmall", "rootSmallShared" (avec le
// démarrage à part), "efi", "efiSmall" ; vide s'il est complet
QString manualProblem(const QVariantList &rows);

// Le disque après l'installation, pour le dessin : { role, size, label,
// fstype, path, esp, format } ; role : "efi", "boot", "system", "home", "data",
// "kept" ou "free". `rows` ne sert qu'au mode « manual ».
QVariantList plannedLayout(const QVariantMap &disk, const QString &mode, const QString &partition,
                           const QVariantList &rows);
// Les partitions d'aujourd'hui dont le contenu sera perdu
QVariantList lostPartitions(const QVariantMap &disk, const QString &mode, const QString &partition,
                            const QVariantList &rows);

// Fichier de réglages de nashi-install-run. Clés : disk, hostname,
// username, fullName, locale, layout, variant, timezone, autologin, mode
// (« disk », « free », « partition » ou « manual »), partition, encrypt,
// update, manual et diskLayout (le plan ci-dessus et le disque
// d'aujourd'hui), homePartition (/home gardé d'un autre
// disque) ;
// `passwordHash` à part. Vide si une valeur contient un saut de ligne.
QByteArray configText(const QVariantMap &choices, const QString &passwordHash);

// La méthode de saisie d'une langue (« ja_JP.UTF-8 » → « mozc ») : fcitx5
// pour le japonais, le chinois et le coréen ; vide pour les autres
QString inputMethodFor(const QString &locale);

// Une ligne de nashi-install-run
struct Event {
    enum Type { Unknown, Step, Progress, Warning, Error, Done };
    Type type = Unknown;
    QString step;      // Step
    int progress = 0;  // Progress
    QString code;      // Error, Warning
    QString detail;    // Error
};
Event parseEvent(const QString &line);

}
