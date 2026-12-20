#include "storelogic.h"

#include <QCoreApplication>
#include <QLocale>
#include <QRegularExpression>
#include <QHash>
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
    static const QRegularExpression packages(u"^Packages \\((\\d+)\\)"_s);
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
    if (text.startsWith("downloading "_L1) && text.endsWith("..."_L1)) {
        if (total == 0 || downloaded < total)
            ++downloaded;
        return true;
    }
    return false;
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
    QString result;
    const QString decomposed = text.toLower().normalized(QString::NormalizationForm_D);
    result.reserve(decomposed.size());
    for (const QChar c : decomposed) {
        if (c.category() != QChar::Mark_NonSpacing)
            result.append(c == u'’' ? u'\'' : c);
    }
    return result.simplified();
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
}
