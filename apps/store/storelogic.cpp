#include "storelogic.h"
#include "foldtext.h"

#include <QCoreApplication>
#include <QLocale>
#include <QRegularExpression>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QXmlStreamReader>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace StoreLogic
{
namespace
{
QString tr(const char *text)
{
    return QCoreApplication::translate("StoreLogic", text);
}

// L'ordre compte : la première catégorie reconnue gagne
const std::pair<const char *, const char *> categoryMap[] = {
    {"Game", "games"},
    {"Development", "development"},
    {"Office", "office"},
    {"Graphics", "creation"},
    {"AudioVideo", "media"},
    {"Audio", "media"},
    {"Video", "media"},
    {"Network", "internet"},
    {"Education", "office"},
    {"Science", "office"},
};

// Du plus précis au plus vague
const std::pair<const char *, const char *> kindMap[] = {
    {"WebBrowser", QT_TRANSLATE_NOOP("StoreLogic", "navigateur")},
    {"Email", QT_TRANSLATE_NOOP("StoreLogic", "courriel")},
    {"InstantMessaging", QT_TRANSLATE_NOOP("StoreLogic", "messagerie")},
    {"Chat", QT_TRANSLATE_NOOP("StoreLogic", "messagerie")},
    {"FileTransfer", QT_TRANSLATE_NOOP("StoreLogic", "transfert de fichiers")},
    {"WordProcessor", QT_TRANSLATE_NOOP("StoreLogic", "traitement de texte")},
    {"Spreadsheet", QT_TRANSLATE_NOOP("StoreLogic", "tableur")},
    {"Presentation", QT_TRANSLATE_NOOP("StoreLogic", "présentations")},
    {"VectorGraphics", QT_TRANSLATE_NOOP("StoreLogic", "dessin vectoriel")},
    {"3DGraphics", QT_TRANSLATE_NOOP("StoreLogic", "3D")},
    {"Photography", QT_TRANSLATE_NOOP("StoreLogic", "photos")},
    {"RasterGraphics", QT_TRANSLATE_NOOP("StoreLogic", "dessin")},
    {"2DGraphics", QT_TRANSLATE_NOOP("StoreLogic", "dessin")},
    {"AudioVideoEditing", QT_TRANSLATE_NOOP("StoreLogic", "montage")},
    {"Recorder", QT_TRANSLATE_NOOP("StoreLogic", "enregistrement")},
    {"Player", QT_TRANSLATE_NOOP("StoreLogic", "lecteur")},
    {"Music", QT_TRANSLATE_NOOP("StoreLogic", "musique")},
    {"IDE", QT_TRANSLATE_NOOP("StoreLogic", "éditeur de code")},
    {"TextEditor", QT_TRANSLATE_NOOP("StoreLogic", "éditeur de texte")},
    {"Emulator", QT_TRANSLATE_NOOP("StoreLogic", "émulateur")},
    {"Game", QT_TRANSLATE_NOOP("StoreLogic", "jeu")},
    {"TerminalEmulator", QT_TRANSLATE_NOOP("StoreLogic", "terminal")},
    {"FileManager", QT_TRANSLATE_NOOP("StoreLogic", "fichiers")},
    {"Archiving", QT_TRANSLATE_NOOP("StoreLogic", "archives")},
    {"Finance", QT_TRANSLATE_NOOP("StoreLogic", "comptes")},
    {"Calendar", QT_TRANSLATE_NOOP("StoreLogic", "agenda")},
    {"Office", QT_TRANSLATE_NOOP("StoreLogic", "bureautique")},
    {"Development", QT_TRANSLATE_NOOP("StoreLogic", "développement")},
    {"Video", QT_TRANSLATE_NOOP("StoreLogic", "vidéo")},
    {"Audio", QT_TRANSLATE_NOOP("StoreLogic", "son")},
};

// Un souhait dit dans la ligne ou tapé dans la surface. Les mots sont sans
// accents (folded) ; la langue ne change pas les catégories.
const std::pair<const char *, const char *> wishMap[] = {
    {"navigateur|navigateurs|navigateur web|browser|web browser|internet", "WebBrowser"},
    {"courriel|courriels|mail|mails|e-mail|email|messagerie electronique", "Email"},
    {"messagerie|chat|discussion|discuter|messages|messaging", "InstantMessaging;Chat"},
    {"dessin|dessiner|peinture|peindre|illustration|draw|drawing|paint|painting", "RasterGraphics;2DGraphics"},
    {"vectoriel|svg|logo|vector", "VectorGraphics"},
    {"photo|photos|retouche|retoucher|photography", "Photography;RasterGraphics"},
    {"3d|modelisation|modeling", "3DGraphics"},
    {"video|videos|film|films|regarder|lecteur video|video player", "Video;Player"},
    {"montage|monter|video editing|editing", "AudioVideoEditing"},
    {"musique|ecouter|music", "Music;Audio"},
    {"son|audio|enregistrer|sound|record", "Audio;Recorder"},
    {"jeu|jeux|jouer|game|games|play|gaming", "Game"},
    {"emulateur|emulateurs|emulation|emulator", "Emulator"},
    {"code|coder|programmer|programmation|developper|developpement|ide|coding|programming|development", "IDE;Development"},
    {"bureautique|office|traitement de texte|word", "Office;WordProcessor"},
    {"tableur|excel|spreadsheet", "Spreadsheet"},
    {"presentation|presentations|slides", "Presentation"},
    {"terminal", "TerminalEmulator"},
    {"agenda|calendrier|calendar", "Calendar"},
};

QString textOf(QXmlStreamReader &xml)
{
    return xml.readElementText(QXmlStreamReader::IncludeChildElements).simplified();
}
}

QStringList categories()
{
    return {u"all"_s, u"internet"_s, u"office"_s, u"creation"_s, u"media"_s, u"games"_s,
            u"development"_s, u"tools"_s};
}

QString categoryLabel(const QString &category)
{
    static const std::pair<const char *, const char *> labels[] = {
        {"all", QT_TRANSLATE_NOOP("StoreLogic", "tout")},
        {"internet", QT_TRANSLATE_NOOP("StoreLogic", "internet")},
        {"office", QT_TRANSLATE_NOOP("StoreLogic", "bureautique")},
        {"creation", QT_TRANSLATE_NOOP("StoreLogic", "création")},
        {"media", QT_TRANSLATE_NOOP("StoreLogic", "son et vidéo")},
        {"games", QT_TRANSLATE_NOOP("StoreLogic", "jeux")},
        {"development", QT_TRANSLATE_NOOP("StoreLogic", "développement")},
        {"tools", QT_TRANSLATE_NOOP("StoreLogic", "outils")},
    };
    for (const auto &[id, label] : labels) {
        if (category == QLatin1StringView(id))
            return tr(label);
    }
    return category;
}

QString categoryOf(const QStringList &appstreamCategories)
{
    for (const auto &[from, to] : categoryMap) {
        if (appstreamCategories.contains(QLatin1StringView(from)))
            return QString::fromLatin1(to);
    }
    return u"tools"_s;
}

QString kindWord(const QStringList &appstreamCategories)
{
    for (const auto &[from, word] : kindMap) {
        if (appstreamCategories.contains(QLatin1StringView(from)))
            return tr(word);
    }
    return {};
}

QString normalizedId(const QString &componentId)
{
    QString id = componentId.trimmed();
    if (id.endsWith(".desktop"_L1))
        id.chop(8);
    return id;
}

bool validPackageName(const QString &name)
{
    static const QRegularExpression pattern(u"^[a-z0-9@_+][a-z0-9@._+-]{0,127}$"_s);
    return pattern.match(name).hasMatch();
}

QStringList wishCategories(const QString &word)
{
    const QString wanted = bareQuery(word);
    if (wanted.isEmpty())
        return {};
    for (const auto &[words, categories] : wishMap) {
        const QStringList choices = QString::fromLatin1(words).split(u'|');
        if (choices.contains(wanted))
            return QString::fromLatin1(categories).split(u';');
    }
    return {};
}

QString bareQuery(const QString &query)
{
    // Les petits mots qu'on retire du début, un à un
    static const QSet<QString> small = {
        u"un"_s, u"une"_s, u"le"_s, u"la"_s, u"les"_s, u"des"_s, u"du"_s, u"de"_s, u"mon"_s, u"ma"_s, u"mes"_s,
        u"logiciel"_s, u"logiciels"_s, u"app"_s, u"apps"_s, u"application"_s, u"applications"_s, u"programme"_s,
        u"outil"_s, u"truc"_s, u"chose"_s, u"quelque"_s, u"quoi"_s, u"pour"_s, u"qui"_s,
        u"a"_s, u"an"_s, u"the"_s, u"some"_s, u"something"_s, u"software"_s, u"program"_s, u"tool"_s,
        u"to"_s, u"for"_s,
    };
    QStringList words = folded(query).split(u' ', Qt::SkipEmptyParts);
    const QString whole = words.join(u' ');
    while (!words.isEmpty()) {
        QString &first = words.first();
        if (first.startsWith("l'"_L1) || first.startsWith("d'"_L1)) {
            first.remove(0, 2);
            if (!first.isEmpty())
                continue;
        }
        if (!first.isEmpty() && !small.contains(first))
            break;
        words.removeFirst();
    }
    // Rien que des petits mots : la demande telle quelle
    return words.isEmpty() ? whole : words.join(u' ');
}

QStringList paragraphs(const QString &markup)
{
    QStringList result;
    if (markup.trimmed().isEmpty())
        return result;
    // AppStream donne un fragment : plusieurs <p> sans racine
    QXmlStreamReader xml(u"<d>"_s + markup + u"</d>"_s);
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement())
            continue;
        if (xml.name() == "p"_L1) {
            const QString text = textOf(xml);
            if (!text.isEmpty())
                result.append(text);
        } else if (xml.name() == "li"_L1) {
            const QString text = textOf(xml);
            if (!text.isEmpty())
                result.append(u"· "_s + text);
        }
    }
    // Du texte brut, sans balises
    if (xml.hasError() && result.isEmpty())
        result.append(QString(markup).remove(QRegularExpression(u"<[^>]*>"_s)).simplified());
    return result;
}

QList<Permission> flatpakPermissions(const QByteArray &metadata)
{
    QList<Permission> result;
    if (metadata.isEmpty())
        return result;

    // Un GKeyFile : [section], puis clé=valeur, les listes séparées par « ; »
    QHash<QString, QStringList> keys;
    QString section;
    for (const QByteArray &raw : metadata.split('\n')) {
        const QString line = QString::fromUtf8(raw).trimmed();
        if (line.isEmpty() || line.startsWith(u'#'))
            continue;
        if (line.startsWith(u'[') && line.endsWith(u']')) {
            section = line.mid(1, line.size() - 2);
            continue;
        }
        const qsizetype equal = line.indexOf(u'=');
        if (equal <= 0)
            continue;
        QStringList values;
        for (const QString &item : line.mid(equal + 1).split(u';', Qt::SkipEmptyParts))
            values.append(item.trimmed());
        keys.insert(section + u'/' + line.left(equal).trimmed(), values);
    }
    const auto list = [&keys](const QString &key) { return keys.value(key); };
    const QStringList shared = list(u"Context/shared"_s);
    const QStringList sockets = list(u"Context/sockets"_s);
    const QStringList devices = list(u"Context/devices"_s);
    const QStringList filesystems = list(u"Context/filesystems"_s);
    const QStringList talk = list(u"Session Bus Policy/org.freedesktop.Flatpak"_s);

    // Les fichiers d'abord : c'est ce qui compte le plus
    static const std::pair<const char *, const char *> folders[] = {
        {"xdg-download", QT_TRANSLATE_NOOP("StoreLogic", "Téléchargements")},
        {"xdg-documents", QT_TRANSLATE_NOOP("StoreLogic", "Documents")},
        {"xdg-pictures", QT_TRANSLATE_NOOP("StoreLogic", "Images")},
        {"xdg-music", QT_TRANSLATE_NOOP("StoreLogic", "Musique")},
        {"xdg-videos", QT_TRANSLATE_NOOP("StoreLogic", "Vidéos")},
        {"xdg-desktop", QT_TRANSLATE_NOOP("StoreLogic", "Bureau")},
    };
    QString files;
    bool wideFiles = false;
    QStringList named;
    for (QString entry : filesystems) {
        if (entry.startsWith(u'!'))
            continue;
        entry = entry.section(u':', 0, 0);
        if (entry == "host"_L1 || entry == "host-os"_L1 || entry == "/"_L1) {
            files = tr("tous");
            wideFiles = true;
            break;
        }
        if (entry == "home"_L1 || entry == "~"_L1) {
            files = tr("tout ton dossier personnel");
            wideFiles = true;
            continue;
        }
        bool known = false;
        for (const auto &[id, label] : folders) {
            if (entry == QLatin1StringView(id)) {
                if (!named.contains(tr(label)))
                    named.append(tr(label));
                known = true;
            }
        }
        if (!known && !entry.startsWith("xdg-run"_L1) && !entry.startsWith("xdg-config"_L1)
            && !entry.startsWith("xdg-cache"_L1) && !entry.startsWith("xdg-data"_L1))
            named.append(entry);
    }
    if (files.isEmpty())
        files = named.isEmpty() ? tr("seulement ceux que tu lui donnes")
                                : named.size() == 1 ? tr("%1 seulement").arg(named.first())
                                                    : named.join(", "_L1);
    result.append({tr("tes fichiers"), files, false, wideFiles});

    result.append({tr("le réseau"), shared.contains("network"_L1) ? tr("oui") : tr("non"), !shared.contains("network"_L1)});
    if (sockets.contains("pulseaudio"_L1))
        result.append({tr("le son et le micro"), tr("oui")});
    if (devices.contains("all"_L1))
        result.append({tr("les appareils"), tr("tous (caméra, manettes, clés…)")});
    else if (devices.contains("input"_L1))
        result.append({tr("les appareils"), tr("manettes et tablettes")});
    if (sockets.contains("x11"_L1) && !sockets.contains("wayland"_L1))
        result.append({tr("l’écran"), tr("à l’ancienne (X11) : peut voir les autres fenêtres"), false, true});
    if (!talk.isEmpty() || shared.contains("org.freedesktop.Flatpak"_L1))
        result.append({tr("son bac à sable"), tr("peut en sortir"), false, true});
    return result;
}

double PacmanProgress::fraction() const
{
    if (total <= 0)
        return -1;
    return std::clamp((downloaded + installed) / (2.0 * total), 0.0, 1.0);
}

bool PacmanProgress::read(const QString &line)
{
    static const QRegularExpression counted(u"^\\(\\s*(\\d+)/(\\d+)\\)\\s+(installing|upgrading|reinstalling|downgrading|removing)\\b"_s);
    static const QRegularExpression packages(u"^Packages? \\((\\d+)\\)"_s);
    const QString text = line.trimmed();
    if (text.startsWith("error:"_L1)) {
        error = text.mid(6).trimmed();
        return true;
    }
    if (const auto match = packages.match(text); match.hasMatch()) {
        total = match.captured(1).toInt();
        return true;
    }
    if (const auto match = counted.match(text); match.hasMatch()) {
        total = std::max(total, match.captured(2).toInt());
        installed = match.captured(1).toInt();
        // Ce qui s'installe a forcément été téléchargé
        downloaded = total;
        return true;
    }
    // « downloading vlc... » ou, depuis pacman 6, « vlc-3.0-1-x86_64 downloading... »
    if ((text.startsWith("downloading "_L1) && text.endsWith("..."_L1)) || text.endsWith(" downloading..."_L1)) {
        if (total == 0 || downloaded < total)
            ++downloaded;
        return true;
    }
    return false;
}

bool UpdateProgress::read(const QString &line)
{
    static const QRegularExpression packages(u"^Packages? \\((\\d+)\\)"_s);
    static const QRegularExpression size(u"^Total Download Size:\\s+(.+)$"_s);
    static const QRegularExpression counted(u"^\\(\\s*(\\d+)/(\\d+)\\)\\s+(installing|upgrading|reinstalling|downgrading)\\s+(\\S+?)(\\.\\.\\.)?$"_s);
    static const QRegularExpression clash(u"^:: (\\S+) and (\\S+) are in conflict"_s);
    static const QRegularExpression version(u"-[^-]*\\d[^-]*-[\\d.]+$"_s);
    const QString text = line.trimmed();
    if (text.startsWith(":nashi: "_L1)) {
        const QString what = text.mid(8);
        if (what == "download"_L1)
            phase = Download;
        else if (what == "install"_L1)
            phase = Install;
        else if (what == "stopped"_L1)
            phase = Stopped;
        else if (what.startsWith("done "_L1)) {
            phase = Done;
            exitCode = QStringView(what).mid(5).toInt();
        }
        // Chaque étape recompte ses paquets, et ses erreurs sont les siennes
        if (what == "install"_L1 || what == "system"_L1) {
            started.clear();
            error.clear();
            finishing = false;
        }
        return true;
    }
    if (text.startsWith("error:"_L1)) {
        error = text.mid(6).trimmed();
        return true;
    }
    if (const auto match = clash.match(text); match.hasMatch()) {
        conflict = {match.captured(1).remove(version), match.captured(2).remove(version)};
        return true;
    }
    if (const auto match = packages.match(text); match.hasMatch()) {
        total = match.captured(1).toInt();
        return true;
    }
    if (const auto match = size.match(text); match.hasMatch()) {
        if (phase == Download)
            downloadSize = pacmanSize(match.captured(1));
        return true;
    }
    if (const auto match = counted.match(text); match.hasMatch()) {
        started.append(match.captured(4));
        total = std::max(total, match.captured(2).toInt());
        return true;
    }
    if (text.startsWith(":: Running post-transaction hooks"_L1)) {
        finishing = true;
        return true;
    }
    // Avant de connaître les paquets, pacman télécharge ses bases
    if (phase == Download && total > 0 && downloaded < total && text.endsWith(" downloading..."_L1)) {
        ++downloaded;
        return true;
    }
    return false;
}

bool UpdateProgress::finished(const QString &package) const
{
    const qsizetype at = started.indexOf(package);
    return at >= 0 && (finishing || at + 1 < started.size());
}

QString updateFailure(const UpdateProgress &progress)
{
    const QString &error = progress.error;
    if (progress.conflict.size() == 2)
        return tr("« %1 » et « %2 » ne peuvent pas vivre ensemble. Je ne choisis pas à ta place.")
            .arg(progress.conflict.first(), progress.conflict.last());
    if (error.contains("unable to lock database"_L1))
        return tr("Une autre installation est en cours. Réessaie quand elle sera finie.");
    if (error.contains("not enough free disk space"_L1))
        return tr("Il n’y a plus assez de place sur le disque.");
    if (error.contains("conflicting files"_L1))
        return tr("Un paquet veut écrire un fichier qui existe déjà.");
    if (error.contains("failed to synchronize"_L1) || error.contains("failed retrieving"_L1)
        || error.contains("failed to retrieve"_L1) || error.contains("download library"_L1))
        return tr("Le téléchargement a échoué. Vérifie le réseau, puis réessaie.");
    if (error.contains("invalid or corrupted"_L1) || error.contains("signature"_L1) || error.contains("keyring"_L1))
        return tr("La signature d’un paquet n’a pas pu être vérifiée.");
    if (error.contains("could not satisfy dependencies"_L1))
        return tr("Un paquet installé empêche la mise à jour d’un autre.");
    return error.isEmpty() ? tr("pacman s’est arrêté sans réussir.") : tr("pacman a refusé : %1").arg(error);
}

QList<SystemPackage> systemPackages(const QByteArray &checkupdates)
{
    QList<SystemPackage> result;
    for (const QByteArray &line : checkupdates.split('\n')) {
        const QStringList parts = QString::fromUtf8(line).simplified().split(u' ');
        if (parts.size() >= 4 && parts.at(2) == "->"_L1)
            result.append({parts.at(0), parts.at(1), parts.at(3)});
    }
    return result;
}

QString packageGroup(const QString &package)
{
    static const QStringList kernels = {u"linux"_s, u"linux-lts"_s, u"linux-zen"_s, u"linux-hardened"_s, u"linux-rt"_s};
    if (package.startsWith("nashi-"_L1))
        return u"nashi"_s;
    return kernels.contains(package) ? u"kernel"_s : u"other"_s;
}

QString restartAfter(const QStringList &packages)
{
    static const QStringList reboot = {u"glibc"_s, u"systemd"_s, u"dbus"_s, u"dbus-broker"_s, u"linux-firmware"_s};
    static const QStringList session = {
        u"kwin"_s, u"mesa"_s, u"qt6-base"_s, u"qt6-declarative"_s, u"qt6-wayland"_s, u"wayland"_s,
        u"pipewire"_s, u"wireplumber"_s, u"layer-shell-qt"_s,
    };
    bool relogin = false;
    for (const QString &package : packages) {
        if (packageGroup(package) == "kernel"_L1 || reboot.contains(package))
            return u"reboot"_s;
        relogin = relogin || packageGroup(package) == "nashi"_L1 || session.contains(package);
    }
    return relogin ? u"session"_s : QString();
}

QString pacmanFailure(int exitCode, const QString &error)
{
    // pkexec : mot de passe annulé ou refusé
    if (exitCode == 126 || exitCode == 127)
        return tr("Il faut ton mot de passe pour installer depuis Arch.");
    if (error.contains("unable to lock database"_L1))
        return tr("Une autre installation est en cours. Réessaie quand elle sera finie.");
    if (error.contains("target not found"_L1))
        return tr("Ce paquet n’est plus dans les dépôts d’Arch. Mets d’abord le système à jour.");
    if (error.contains("failed retrieving file"_L1) || error.contains("failed to retrieve"_L1))
        return tr("Le téléchargement a échoué. Mets d’abord le système à jour, ou vérifie le réseau.");
    if (error.contains("breaks dependency"_L1) || error.contains("could not satisfy dependencies"_L1))
        return tr("D’autres logiciels en ont besoin : il reste installé.");
    if (error.contains("conflict"_L1))
        return tr("Il entre en conflit avec un paquet déjà installé.");
    if (error.contains("not enough free disk space"_L1))
        return tr("Il n’y a plus assez de place sur le disque.");
    if (!error.isEmpty())
        return tr("pacman a refusé : %1").arg(error);
    return tr("pacman s’est arrêté sans réussir.");
}

QString folded(const QString &text)
{
    return Nashi::foldText(text).replace(u'’', u'\'').simplified();
}

int searchScore(const QString &query, const QString &name, const QString &words)
{
    const QString q = folded(query);
    if (q.isEmpty())
        return 1;
    const QString n = folded(name);
    if (n == q)
        return 100;
    if (n.startsWith(q))
        return 80;
    // Un mot du nom (« studio » dans « OBS Studio »)
    static const QRegularExpression separator(u"[\\s\\-_.:]+"_s);
    const QStringList nameWords = n.split(separator, Qt::SkipEmptyParts);
    for (const QString &word : nameWords) {
        if (word.startsWith(q))
            return 60;
    }
    if (n.contains(q))
        return 40;
    // Chaque mot cherché doit être quelque part
    const QString all = n + u' ' + folded(words);
    const QStringList wanted = q.split(u' ', Qt::SkipEmptyParts);
    for (const QString &word : wanted) {
        if (!all.contains(word))
            return 0;
    }
    return q.size() >= 3 ? 20 : 0;
}

QString sizeText(qint64 bytes)
{
    if (bytes <= 0)
        return {};
    return QLocale().formattedDataSize(bytes, bytes >= 1000LL * 1000 * 1000 ? 1 : 0, QLocale::DataSizeSIFormat);
}

qint64 pacmanSize(const QString &text)
{
    static const QRegularExpression pattern(u"([\\d.,]+)\\s*(B|KiB|MiB|GiB|TiB)"_s);
    const auto match = pattern.match(text);
    if (!match.hasMatch())
        return 0;
    const double value = QString(match.captured(1)).replace(u',', u'.').toDouble();
    const QString unit = match.captured(2);
    const int power = unit == "KiB"_L1 ? 1 : unit == "MiB"_L1 ? 2 : unit == "GiB"_L1 ? 3 : unit == "TiB"_L1 ? 4 : 0;
    double bytes = value;
    for (int i = 0; i < power; ++i)
        bytes *= 1024;
    return qint64(bytes);
}

namespace
{
QStringList strings(const QJsonValue &value)
{
    QStringList result;
    for (const QJsonValue &item : value.toArray())
        result.append(item.toString());
    return result;
}

// Les suffixes des variantes d'un logiciel dans l'AUR
const QStringList familySuffixes = {
    u"-bin"_s, u"-git"_s, u"-appimage"_s, u"-beta"_s, u"-nightly"_s, u"-stable"_s, u"-wayland"_s,
};

// rpmvercmp d'alpm : des blocs de chiffres ou de lettres, comparés un à un
int compareSegments(const QString &a, const QString &b)
{
    if (a == b)
        return 0;
    qsizetype i = 0;
    qsizetype j = 0;
    while (i < a.size() && j < b.size()) {
        const qsizetype startI = i;
        const qsizetype startJ = j;
        while (i < a.size() && !a.at(i).isLetterOrNumber())
            ++i;
        while (j < b.size() && !b.at(j).isLetterOrNumber())
            ++j;
        if (i >= a.size() || j >= b.size())
            break;
        // Des séparateurs de longueurs différentes décident
        if (i - startI != j - startJ)
            return i - startI < j - startJ ? -1 : 1;
        const qsizetype si = i;
        const qsizetype sj = j;
        const bool numeric = a.at(i).isDigit();
        if (numeric) {
            while (i < a.size() && a.at(i).isDigit())
                ++i;
            while (j < b.size() && b.at(j).isDigit())
                ++j;
        } else {
            while (i < a.size() && a.at(i).isLetter())
                ++i;
            while (j < b.size() && b.at(j).isLetter())
                ++j;
        }
        QString x = a.mid(si, i - si);
        QString y = b.mid(sj, j - sj);
        // Des blocs de types différents : un nombre est plus récent qu'un mot
        if (y.isEmpty())
            return numeric ? 1 : -1;
        if (numeric) {
            while (x.size() > 1 && x.startsWith(u'0'))
                x.remove(0, 1);
            while (y.size() > 1 && y.startsWith(u'0'))
                y.remove(0, 1);
            if (x.size() != y.size())
                return x.size() > y.size() ? 1 : -1;
        }
        const int c = x.compare(y);
        if (c != 0)
            return c > 0 ? 1 : -1;
    }
    const bool endA = i >= a.size();
    const bool endB = j >= b.size();
    if (endA && endB)
        return 0;
    // Un reste en lettres ne bat jamais rien (« 1.0a » < « 1.0 » < « 1.0.1 »)
    if ((endA && !b.at(j).isLetter()) || (!endA && a.at(i).isLetter()))
        return -1;
    return 1;
}

struct Version {
    QString epoch;
    QString version;
    QString release;
};

Version splitVersion(const QString &text)
{
    Version v;
    QString rest = text;
    const qsizetype colon = rest.indexOf(u':');
    if (colon >= 0 && std::all_of(rest.cbegin(), rest.cbegin() + colon, [](QChar c) { return c.isDigit(); })) {
        v.epoch = rest.left(colon);
        rest = rest.mid(colon + 1);
    }
    const qsizetype dash = rest.lastIndexOf(u'-');
    if (dash >= 0) {
        v.release = rest.mid(dash + 1);
        rest = rest.left(dash);
    }
    v.version = rest;
    if (v.epoch.isEmpty())
        v.epoch = u"0"_s;
    return v;
}
}

QList<AurPackage> aurPackages(const QByteArray &json, QString *error)
{
    QJsonParseError parse;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parse);
    const QJsonObject root = doc.object();
    if (parse.error != QJsonParseError::NoError || !root.contains("results"_L1)) {
        if (error)
            *error = tr("L’AUR a répondu quelque chose d’illisible.");
        return {};
    }
    if (root.value("type"_L1).toString() == "error"_L1) {
        if (error)
            *error = root.value("error"_L1).toString();
        return {};
    }
    QList<AurPackage> result;
    for (const QJsonValue &item : root.value("results"_L1).toArray()) {
        const QJsonObject o = item.toObject();
        AurPackage p;
        p.name = o.value("Name"_L1).toString();
        if (!validPackageName(p.name))
            continue;
        p.base = o.value("PackageBase"_L1).toString();
        if (!validPackageName(p.base))
            p.base = p.name;
        p.version = o.value("Version"_L1).toString();
        p.description = o.value("Description"_L1).toString();
        p.url = o.value("URL"_L1).toString();
        p.maintainer = o.value("Maintainer"_L1).toString();
        p.licenses = strings(o.value("License"_L1));
        p.keywords = strings(o.value("Keywords"_L1));
        p.depends = strings(o.value("Depends"_L1));
        p.makeDepends = strings(o.value("MakeDepends"_L1));
        p.provides = strings(o.value("Provides"_L1));
        p.votes = o.value("NumVotes"_L1).toInt();
        p.popularity = o.value("Popularity"_L1).toDouble();
        p.outOfDate = !o.value("OutOfDate"_L1).isNull() && !o.value("OutOfDate"_L1).isUndefined();
        result.append(p);
    }
    return result;
}

bool sameFamily(const QString &query, const QString &package)
{
    const QString q = folded(query);
    if (q.isEmpty())
        return false;
    if (package == q)
        return true;
    for (const QString &suffix : familySuffixes) {
        if (package == q + suffix)
            return true;
    }
    return false;
}

QString dependencyName(const QString &dependency)
{
    static const QRegularExpression constraint(u"[<>=:].*$"_s);
    return QString(dependency).remove(constraint).trimmed();
}

int vercmp(const QString &a, const QString &b)
{
    if (a == b)
        return 0;
    const Version x = splitVersion(a);
    const Version y = splitVersion(b);
    int c = compareSegments(x.epoch, y.epoch);
    if (c == 0)
        c = compareSegments(x.version, y.version);
    if (c == 0 && !x.release.isEmpty() && !y.release.isEmpty())
        c = compareSegments(x.release, y.release);
    return c;
}

QString packageOfFile(const QString &path)
{
    static const QRegularExpression pattern(
        u"^([a-z0-9@_+][a-z0-9@._+-]*)-[^-/]+-[^-/]+-[a-z0-9_]+\\.pkg\\.tar\\.(zst|xz|gz|bz2)$"_s);
    const auto match = pattern.match(path.section(u'/', -1));
    return match.hasMatch() ? match.captured(1) : QString();
}

QString visibleText(const QString &text)
{
    QString result = text;
    for (QChar &c : result) {
        if (c != u'\n' && c != u'\t' && (c.category() == QChar::Other_Control || c.category() == QChar::Other_Format))
            c = QChar::ReplacementCharacter;
    }
    return result;
}

QList<DiffLine> lineDiff(const QString &before, const QString &after, int context)
{
    const auto split = [](const QString &text) {
        QStringList lines = text.split(u'\n');
        if (lines.last().isEmpty())
            lines.removeLast();
        return lines;
    };
    const QStringList a = split(before);
    const QStringList b = split(after);
    qsizetype head = 0;
    while (head < a.size() && head < b.size() && a.at(head) == b.at(head))
        ++head;
    qsizetype tail = 0;
    while (tail < a.size() - head && tail < b.size() - head && a.at(a.size() - 1 - tail) == b.at(b.size() - 1 - tail))
        ++tail;

    QList<DiffLine> all;
    for (qsizetype i = 0; i < head; ++i)
        all.append({DiffLine::Same, a.at(i)});
    const qsizetype n = a.size() - head - tail;
    const qsizetype m = b.size() - head - tail;
    qsizetype i = 0;
    qsizetype j = 0;
    // La plus longue suite commune ; trop grand : tout l'ancien, tout le nouveau
    if (n * m <= 4'000'000) {
        const qsizetype width = m + 1;
        QList<int> common((n + 1) * width, 0);
        for (qsizetype x = n - 1; x >= 0; --x) {
            for (qsizetype y = m - 1; y >= 0; --y) {
                common[x * width + y] = a.at(head + x) == b.at(head + y)
                    ? common.at((x + 1) * width + y + 1) + 1
                    : std::max(common.at((x + 1) * width + y), common.at(x * width + y + 1));
            }
        }
        while (i < n && j < m) {
            if (a.at(head + i) == b.at(head + j)) {
                all.append({DiffLine::Same, a.at(head + i)});
                ++i;
                ++j;
            } else if (common.at((i + 1) * width + j) >= common.at(i * width + j + 1)) {
                all.append({DiffLine::Removed, a.at(head + i++)});
            } else {
                all.append({DiffLine::Added, b.at(head + j++)});
            }
        }
    }
    while (i < n)
        all.append({DiffLine::Removed, a.at(head + i++)});
    while (j < m)
        all.append({DiffLine::Added, b.at(head + j++)});
    for (qsizetype k = a.size() - tail; k < a.size(); ++k)
        all.append({DiffLine::Same, a.at(k)});

    // Seulement ce qui entoure un changement
    QList<bool> near(all.size(), false);
    for (qsizetype k = 0; k < all.size(); ++k) {
        if (all.at(k).kind == DiffLine::Same)
            continue;
        const qsizetype last = std::min(all.size() - 1, k + context);
        for (qsizetype at = std::max<qsizetype>(0, k - context); at <= last; ++at)
            near[at] = true;
    }
    QList<DiffLine> result;
    for (qsizetype k = 0; k < all.size(); ++k) {
        if (near.at(k))
            result.append({all.at(k).kind, visibleText(all.at(k).text)});
        else if (result.isEmpty() || result.last().kind != DiffLine::Gap)
            result.append(DiffLine{DiffLine::Gap, QString()});
    }
    return result;
}

QString makepkgFailure(int exitCode, const QString &output)
{
    if (output.contains("unknown public key"_L1) || output.contains("One or more PGP signatures could not be verified"_L1))
        return tr("La signature de ses sources vient d’une clé inconnue : la recette demande de l’importer d’abord (gpg --recv-keys).");
    if (output.contains("did not pass the validity check"_L1))
        return tr("Ses sources ne correspondent pas à la recette : la construction est arrêtée.");
    if (output.contains("Missing dependencies"_L1) || output.contains("Could not resolve all dependencies"_L1))
        return tr("Il manque des dépendances pour le construire.");
    if (output.contains("Failure while downloading"_L1))
        return tr("Le téléchargement de ses sources a échoué. Vérifie le réseau.");
    if (output.contains("A failure occurred in build()"_L1) || output.contains("A failure occurred in prepare()"_L1))
        return tr("La construction a échoué : la recette ne marche pas en ce moment.");
    if (output.contains("A failure occurred in package()"_L1))
        return tr("L’empaquetage a échoué : la recette ne marche pas en ce moment.");
    if (exitCode == 127)
        return tr("makepkg manque : il faut le paquet pacman et base-devel.");
    return tr("makepkg s’est arrêté sans réussir.");
}
}
