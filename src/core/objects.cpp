#include "objects.h"

#include "intentengine.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QStandardPaths>
#include <QUrl>

using namespace Qt::StringLiterals;

namespace Core {

namespace {

QVariantMap row(const QString &title, const QString &subtitle, const QString &kind = {},
                const QString &value = {}, const QString &ui = {})
{
    return { { u"glyph"_s, u"action-run"_s }, { u"title"_s, title }, { u"subtitle"_s, subtitle },
             { u"kind"_s, kind }, { u"value"_s, value }, { u"ui"_s, ui } };
}

ActionResult failure(const QString &message)
{
    ActionResult result { message };
    result.failed = true;
    return result;
}

QString shortText(const QString &text)
{
    const QString line = text.simplified();
    return line.size() > 48 ? line.left(47) + u'…' : line;
}

QString home()
{
    return QDir::homePath();
}

// « ~/Documents/rapport.pdf » plutôt que le chemin entier
QString pretty(const QString &path)
{
    return path.startsWith(home() + u'/') ? u'~' + path.mid(home().size()) : path;
}

bool printable(const QString &path)
{
    const QMimeType type = QMimeDatabase().mimeTypeForFile(path);
    return type.inherits(u"application/pdf"_s) || type.name().startsWith("image/"_L1)
        || type.inherits(u"text/plain"_s) || type.inherits(u"application/postscript"_s);
}

}

Objects::Objects(const Sources &sources, QObject *parent)
    : QObject(parent)
    , m_sources(sources)
{
}

Objects::Thing Objects::classify(const QString &value, const QString &origin)
{
    const QString text = value.trimmed();
    if (text.isEmpty())
        return {};
    const QUrl url(text, QUrl::StrictMode);
    QString path;
    if (url.isLocalFile())
        path = url.toLocalFile();
    else if (text.startsWith(u'/'))
        path = text;
    else if (text.startsWith("~/"_L1))
        path = home() + text.mid(1);
    if (!path.isEmpty() && !text.contains(u'\n')) {
        const QFileInfo info(path);
        if (info.exists()) {
            const QString clean = info.absoluteFilePath();
            return { info.isDir() ? u"folder"_s : u"file"_s, clean, {}, info.fileName(), {}, origin };
        }
    }
    if (url.isValid() && (url.scheme() == "http"_L1 || url.scheme() == "https"_L1) && !text.contains(u' '))
        return { u"web"_s, {}, url.toString(), url.host(), {}, origin };
    return { u"text"_s, {}, {}, shortText(text), text, origin };
}

Objects::Thing Objects::current() const
{
    // La fenêtre au premier plan : le fichier ouvert, le dossier du terminal
    // ou la page de Nashi Web
    if (m_sources.active) {
        const Activities::Item item = m_sources.active();
        if (item.kind == "web"_L1 && !item.url.isEmpty()) {
            const QUrl url(item.url);
            return { u"web"_s, {}, item.url, item.title.isEmpty() ? url.host() : item.title, {},
                     tr("ouvert dans Nashi Web") };
        }
        if (item.kind == "app"_L1) {
            const QString name = m_sources.appName ? m_sources.appName(item.app) : item.app;
            const QString origin = tr("ouvert dans %1").arg(name);
            const int workdir = item.arguments.indexOf(u"--workdir"_s);
            if (workdir >= 0 && workdir + 1 < item.arguments.size()) {
                const Thing thing = classify(item.arguments.at(workdir + 1), origin);
                if (thing.kind == "folder"_L1)
                    return thing;
            }
            for (qsizetype i = item.arguments.size() - 1; i >= 0; --i) {
                const QString argument = item.arguments.at(i);
                if (argument.startsWith(u'-'))
                    continue;
                const Thing thing = classify(argument, origin);
                if (thing.kind == "file"_L1 || thing.kind == "folder"_L1)
                    return thing;
            }
        }
    }
    if (m_sources.recentDownload) {
        const Thing thing = classify(m_sources.recentDownload(), tr("téléchargé"));
        if (thing.kind == "file"_L1 || thing.kind == "folder"_L1)
            return thing;
    }
    if (m_sources.clipboard)
        return classify(m_sources.clipboard(), tr("copié"));
    return {};
}

QStringList Objects::verbs(const Thing &thing)
{
    if (thing.kind == "file"_L1) {
        QStringList list { u"compress"_s, u"send"_s };
        if (printable(thing.path))
            list.append(u"print"_s);
        list << u"rename"_s << u"move"_s << u"reveal"_s << u"copy"_s << u"note"_s << u"trash"_s;
        return list;
    }
    if (thing.kind == "folder"_L1)
        return { u"compress"_s, u"rename"_s, u"move"_s, u"reveal"_s, u"copy"_s, u"note"_s, u"trash"_s };
    if (thing.kind == "web"_L1)
        return { u"send"_s, u"copy"_s, u"note"_s };
    if (thing.kind == "text"_L1)
        return { u"search"_s, u"send"_s, u"note"_s };
    return {};
}

QString Objects::spec(const Thing &thing)
{
    if (thing.kind == "file"_L1 || thing.kind == "folder"_L1)
        return u"path:"_s + thing.path;
    if (thing.kind == "web"_L1)
        return u"url:"_s + thing.url;
    if (thing.kind == "text"_L1)
        return u"text:"_s + thing.text;
    return {};
}

Objects::Thing Objects::fromSpec(const QString &spec)
{
    if (spec.startsWith("path:"_L1)) {
        const QFileInfo info(spec.mid(5));
        if (!info.exists())
            return {};
        return { info.isDir() ? u"folder"_s : u"file"_s, info.absoluteFilePath(), {}, info.fileName(), {}, {} };
    }
    if (spec.startsWith("url:"_L1)) {
        const QUrl url(spec.mid(4));
        return { u"web"_s, {}, spec.mid(4), url.host(), {}, {} };
    }
    if (spec.startsWith("text:"_L1))
        return { u"text"_s, {}, {}, shortText(spec.mid(5)), spec.mid(5), {} };
    return {};
}

// La valeur d'une demande : « paramètre », ou « paramètre\ncible » quand la
// ligne choisie désigne déjà sa cible (elle ne change plus d'ici le oui)
Objects::Thing Objects::target(const Intent &intent, QString *parameter) const
{
    const qsizetype cut = intent.value.indexOf(u'\n');
    if (parameter)
        *parameter = (cut < 0 ? intent.value : intent.value.left(cut)).trimmed();
    if (cut >= 0)
        return fromSpec(intent.value.mid(cut + 1));
    return current();
}

QString Objects::describe(const Thing &thing) const
{
    if (thing.kind == "file"_L1 || thing.kind == "folder"_L1)
        return pretty(thing.path);
    if (thing.kind == "web"_L1)
        return thing.url;
    return thing.title;
}

QString Objects::folderFor(const QString &name)
{
    const QString wanted = name.trimmed();
    if (wanted.isEmpty())
        return {};
    if (wanted.startsWith(u'/'))
        return wanted;
    if (wanted == "~"_L1)
        return home();
    if (wanted.startsWith("~/"_L1))
        return home() + wanted.mid(1);
    const QString folded = IntentEngine::fold(wanted);
    static const QList<std::pair<QStringList, QStandardPaths::StandardLocation>> known {
        { { u"documents"_s, u"mes documents"_s }, QStandardPaths::DocumentsLocation },
        { { u"telechargements"_s, u"mes telechargements"_s, u"downloads"_s }, QStandardPaths::DownloadLocation },
        { { u"images"_s, u"mes images"_s, u"photos"_s, u"mes photos"_s, u"pictures"_s }, QStandardPaths::PicturesLocation },
        { { u"musique"_s, u"ma musique"_s, u"music"_s }, QStandardPaths::MusicLocation },
        { { u"videos"_s, u"mes videos"_s }, QStandardPaths::MoviesLocation },
        { { u"bureau"_s, u"desktop"_s }, QStandardPaths::DesktopLocation },
        { { u"dossier personnel"_s, u"maison"_s, u"home"_s }, QStandardPaths::HomeLocation },
    };
    for (const auto &[words, location] : known) {
        if (words.contains(folded))
            return QStandardPaths::writableLocation(location);
    }
    // Un dossier du dossier personnel, ou de Documents, du même nom
    for (const QString &base : { home(), QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) }) {
        const QDir dir(base);
        for (const QString &entry : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            if (IntentEngine::fold(entry) == folded)
                return dir.absoluteFilePath(entry);
        }
    }
    return {};
}

QVariantList Objects::answer(const Intent &intent) const
{
    QString parameter;
    const Thing thing = target(intent, &parameter);
    if (thing.kind.isEmpty())
        return { row(tr("Rien sous la main"), tr("Ouvre un fichier ou une page, ou copie quelque chose.")) };
    const QString verb = intent.kind.mid(7);
    const QString where = thing.origin.isEmpty() ? describe(thing) : thing.origin + u" · "_s + describe(thing);
    const QString held = u'\n' + spec(thing);
    const QStringList possible = verbs(thing);

    if (verb == "show"_L1) {
        QVariantList rows;
        // La chose elle-même : la rouvrir
        if (thing.kind == "file"_L1 || thing.kind == "folder"_L1)
            rows.append(row(thing.title, where, u"file.path"_s, thing.path));
        else if (thing.kind == "web"_L1)
            rows.append(row(thing.title, where, u"web.open"_s, thing.url));
        else
            rows.append(row(u"« %1 »"_s.arg(thing.title), thing.origin));
        for (const QString &name : possible) {
            if (name == "rename"_L1)
                rows.append(row(tr("Renommer…"), tr("renomme ça en …"), {}, {}, u"ask:"_s + tr("renomme ça en ")));
            else if (name == "move"_L1)
                rows.append(row(tr("Ranger…"), tr("range ça dans …"), {}, {}, u"ask:"_s + tr("range ça dans ")));
            else
                rows.append(row(title(name, thing), {}, u"object."_s + name, held));
        }
        return rows;
    }

    if (!possible.contains(verb))
        return { row(impossible(verb, thing), where) };
    if (verb == "rename"_L1 && parameter.isEmpty())
        return { row(tr("Renommer %1 en …").arg(thing.title), where, {}, {}, u"ask:"_s + tr("renomme ça en ")) };
    if (verb == "move"_L1) {
        if (parameter.isEmpty())
            return { row(tr("Ranger %1 dans …").arg(thing.title), where, {}, {}, u"ask:"_s + tr("range ça dans ")) };
        const QString folder = folderFor(parameter);
        if (folder.isEmpty() || !QFileInfo(folder).isDir())
            return { row(tr("Je ne trouve pas le dossier « %1 »").arg(parameter), where) };
        return { row(tr("Ranger %1 dans %2").arg(thing.title, QFileInfo(folder).fileName()), where,
                     intent.kind, parameter + held) };
    }
    if (verb == "rename"_L1)
        return { row(tr("Renommer %1 en %2").arg(thing.title, renamed(thing, parameter)), where,
                     intent.kind, parameter + held) };
    if (verb == "send"_L1 && !parameter.isEmpty())
        return { row(tr("Envoyer %1 à %2").arg(thing.title, parameter), where, intent.kind, parameter + held) };
    return { row(title(verb, thing), where, intent.kind, parameter + held) };
}

QString Objects::title(const QString &verb, const Thing &thing)
{
    const QString name = thing.kind == "text"_L1 ? u"« %1 »"_s.arg(thing.title) : thing.title;
    if (verb == "compress"_L1)
        return tr("Compresser %1").arg(name);
    if (verb == "send"_L1)
        return tr("Envoyer %1").arg(name);
    if (verb == "print"_L1)
        return tr("Imprimer %1").arg(name);
    if (verb == "copy"_L1)
        return thing.kind == "web"_L1 ? tr("Copier l’adresse") : tr("Copier le chemin");
    if (verb == "reveal"_L1)
        return tr("Montrer dans son dossier");
    if (verb == "note"_L1)
        return tr("En faire une note");
    if (verb == "trash"_L1)
        return tr("Mettre %1 à la corbeille").arg(name);
    if (verb == "search"_L1)
        return tr("Chercher %1 sur le Web").arg(name);
    return name;
}

QString Objects::impossible(const QString &verb, const Thing &thing)
{
    const QString name = thing.kind == "text"_L1 ? u"« %1 »"_s.arg(thing.title) : thing.title;
    if (verb == "print"_L1)
        return tr("Je ne sais pas imprimer %1").arg(name);
    if (verb == "compress"_L1)
        return tr("Seuls les fichiers et les dossiers se compressent");
    if (verb == "search"_L1)
        return tr("Je ne cherche que du texte");
    if (verb == "send"_L1)
        return tr("Un dossier ne s’envoie pas tel quel : compresse-le d’abord");
    return tr("Ça ne s’applique pas à %1").arg(name);
}

// « budget » garde l'extension de « rapport.pdf » : « budget.pdf »
QString Objects::renamed(const Thing &thing, const QString &name)
{
    QString wanted = name.trimmed();
    if (thing.kind == "file"_L1) {
        const QString suffix = QFileInfo(thing.path).completeSuffix();
        if (!suffix.isEmpty() && !wanted.contains(u'.'))
            wanted += u'.' + suffix;
    }
    return wanted;
}

ActionResult Objects::runRequest(const Intent &intent)
{
    if (intent.kind == "object.restore"_L1)
        return restore(intent.value);
    QString parameter;
    const Thing thing = target(intent, &parameter);
    if (thing.kind.isEmpty())
        return failure(tr("Je ne vois rien sous la main : ouvre un fichier ou une page, ou copie quelque chose."));
    const QString verb = intent.kind.mid(7);
    if (verb == "show"_L1)
        return { u"%1 — %2"_s.arg(thing.kind == "text"_L1 ? u"« %1 »"_s.arg(thing.title) : thing.title,
                                   thing.origin.isEmpty() ? describe(thing) : thing.origin) };
    if (!verbs(thing).contains(verb))
        return failure(impossible(verb, thing) + u'.');
    if (verb == "compress"_L1)
        return compress(thing);
    if (verb == "send"_L1)
        return send(thing, parameter);
    if (verb == "print"_L1)
        return print(thing);
    if (verb == "copy"_L1)
        return copy(thing);
    if (verb == "rename"_L1)
        return rename(thing, parameter);
    if (verb == "move"_L1)
        return move(thing, parameter);
    if (verb == "reveal"_L1)
        return reveal(thing);
    if (verb == "note"_L1)
        return note(thing);
    if (verb == "trash"_L1)
        return trash(thing);
    if (verb == "search"_L1)
        return search(thing);
    return failure(tr("Je ne sais pas faire ça."));
}

ActionResult Objects::compress(const Thing &thing)
{
    if (!m_sources.run || !m_sources.run(u"nashi-archive"_s, { u"--compress"_s, thing.path }))
        return failure(tr("Nashi Archives ne s’ouvre pas."));
    ActionResult result { tr("Je prépare l’archive de %1.").arg(thing.title) };
    result.opened = true;
    return result;
}

ActionResult Objects::send(const Thing &thing, const QString &to)
{
    QStringList arguments;
    if (thing.kind == "file"_L1)
        arguments << u"--subject"_s << thing.title << u"--attach"_s << thing.path;
    else if (thing.kind == "web"_L1)
        arguments << u"--subject"_s << thing.title << u"--body"_s << thing.url;
    else
        arguments << u"--body"_s << thing.text;
    if (!to.isEmpty()) {
        if (!to.contains(u'@'))
            return failure(tr("À quelle adresse ? Dis par exemple « envoie ça à lea@exemple.fr »."));
        arguments << to;
    }
    if (!m_sources.run || !m_sources.run(u"xdg-email"_s, arguments))
        return failure(tr("Aucun logiciel de courriel ne répond."));
    ActionResult result { to.isEmpty() ? tr("Le message est prêt.") : tr("Le message pour %1 est prêt.").arg(to) };
    result.opened = true;
    return result;
}

ActionResult Objects::print(const Thing &thing)
{
    if (!m_sources.run || !m_sources.run(u"lp"_s, { thing.path }))
        return failure(tr("L’impression ne part pas : aucune imprimante ?"));
    return { tr("%1 part à l’imprimante.").arg(thing.title) };
}

ActionResult Objects::copy(const Thing &thing)
{
    if (!m_sources.copyText)
        return failure(tr("Je ne peux pas copier."));
    if (thing.kind == "web"_L1)
        m_sources.copyText(thing.url);
    else if (thing.kind == "text"_L1)
        m_sources.copyText(thing.text);
    else
        m_sources.copyText(thing.path);
    return { thing.kind == "web"_L1 ? tr("Adresse copiée.") : tr("Chemin copié.") };
}

ActionResult Objects::rename(const Thing &thing, const QString &name)
{
    const QString wanted = renamed(thing, name);
    if (wanted.isEmpty())
        return failure(tr("Quel nouveau nom ? Dis par exemple « renomme ça en budget »."));
    if (wanted.contains(u'/') || wanted == "."_L1 || wanted == ".."_L1)
        return failure(tr("« %1 » ne peut pas être un nom.").arg(wanted));
    const QFileInfo info(thing.path);
    const QString destination = info.dir().absoluteFilePath(wanted);
    if (destination == info.absoluteFilePath())
        return { tr("%1 s’appelle déjà ainsi.").arg(thing.title) };
    if (QFileInfo::exists(destination))
        return failure(tr("« %1 » existe déjà ici.").arg(wanted));
    if (!QFile::rename(info.absoluteFilePath(), destination))
        return failure(tr("Je n’ai pas pu renommer %1.").arg(thing.title));
    ActionResult result { tr("%1 s’appelle maintenant %2.").arg(thing.title, wanted) };
    result.undoKind = u"object.restore"_s;
    result.undoValue = destination + u'\n' + info.absoluteFilePath();
    return result;
}

ActionResult Objects::move(const Thing &thing, const QString &where)
{
    if (where.isEmpty())
        return failure(tr("Où ? Dis par exemple « range ça dans Documents »."));
    const QString folder = folderFor(where);
    if (folder.isEmpty() || !QFileInfo(folder).isDir())
        return failure(tr("Je ne trouve pas le dossier « %1 ».").arg(where));
    const QFileInfo info(thing.path);
    const QString destination = QDir(folder).absoluteFilePath(info.fileName());
    if (QDir(folder).absolutePath() == info.absolutePath())
        return { tr("%1 est déjà dans %2.").arg(thing.title, QFileInfo(folder).fileName()) };
    if (thing.kind == "folder"_L1 && (folder + u'/').startsWith(info.absoluteFilePath() + u'/'))
        return failure(tr("Un dossier ne peut pas se ranger en lui-même."));
    if (QFileInfo::exists(destination))
        return failure(tr("%1 contient déjà « %2 ».").arg(QFileInfo(folder).fileName(), info.fileName()));
    if (!QFile::rename(info.absoluteFilePath(), destination))
        return failure(tr("Je n’ai pas pu déplacer %1.").arg(thing.title));
    ActionResult result { tr("%1 est rangé dans %2.").arg(thing.title, pretty(folder)) };
    result.undoKind = u"object.restore"_s;
    result.undoValue = destination + u'\n' + info.absoluteFilePath();
    return result;
}

ActionResult Objects::reveal(const Thing &thing)
{
    const QString folder = QFileInfo(thing.path).absolutePath();
    if (!m_sources.openPath || !m_sources.openPath(folder))
        return failure(tr("Je n’ai pas pu ouvrir %1.").arg(pretty(folder)));
    ActionResult result { tr("%1 est dans %2.").arg(thing.title, pretty(folder)) };
    result.opened = true;
    return result;
}

ActionResult Objects::note(const Thing &thing)
{
    if (!m_core)
        return failure(tr("Je ne peux pas écrire de note."));
    QString text = thing.text;
    if (thing.kind == "web"_L1)
        text = thing.title + u" — "_s + thing.url;
    else if (thing.kind != "text"_L1)
        text = thing.title + u" — "_s + thing.path;
    return m_core->execute({ u"note.add"_s, text }, true);
}

ActionResult Objects::trash(const Thing &thing)
{
    // Sur un compte neuf, la corbeille n'existe pas encore : Qt n'y mettrait rien
    const QString trash = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/Trash"_s;
    QDir().mkpath(trash + u"/files"_s);
    QDir().mkpath(trash + u"/info"_s);
    QString trashed;
    if (!QFile::moveToTrash(thing.path, &trashed))
        return failure(tr("Je n’ai pas pu mettre %1 à la corbeille.").arg(thing.title));
    ActionResult result { tr("%1 est à la corbeille.").arg(thing.title) };
    if (!trashed.isEmpty()) {
        result.undoKind = u"object.restore"_s;
        result.undoValue = trashed + u'\n' + thing.path;
    }
    return result;
}

ActionResult Objects::search(const Thing &thing)
{
    if (!m_core)
        return failure(tr("Je ne peux pas chercher."));
    return m_core->execute({ u"web.search"_s, thing.text.simplified() }, true);
}

// « annule » après un renommage, un rangement ou la corbeille : « actuel\nd'origine »
ActionResult Objects::restore(const QString &value)
{
    const QStringList paths = value.split(u'\n');
    if (paths.size() != 2 || paths.at(0).isEmpty() || paths.at(1).isEmpty())
        return failure(tr("Je ne sais plus d’où il venait."));
    const QString from = paths.at(0);
    const QString to = paths.at(1);
    if (!QFileInfo::exists(from))
        return failure(tr("%1 n’est plus là.").arg(QFileInfo(from).fileName()));
    if (QFileInfo::exists(to))
        return failure(tr("« %1 » existe de nouveau à sa place.").arg(QFileInfo(to).fileName()));
    QDir().mkpath(QFileInfo(to).absolutePath());
    if (!QFile::rename(from, to))
        return failure(tr("Je n’ai pas pu le remettre en place."));
    // Ce qui sort de la corbeille n'y laisse pas sa fiche
    if (from.contains(u"/Trash/files/"_s)) {
        const QString base = from.left(from.indexOf(u"/Trash/files/"_s));
        QFile::remove(base + u"/Trash/info/"_s + QFileInfo(from).fileName() + u".trashinfo"_s);
    }
    return { tr("%1 est revenu : %2.").arg(QFileInfo(to).fileName(), pretty(to)) };
}

void Objects::registerIn(NashiCore &core)
{
    m_core = &core;
    Capability capability;
    capability.id = u"objects"_s;
    capability.title = tr("Objets");
    capability.kinds = { u"object."_s };
    capability.sensitive = { u"object.trash"_s };
    capability.question = [this](const Intent &intent) {
        const Thing thing = target(intent);
        return tr("Mettre %1 à la corbeille ?").arg(thing.kind.isEmpty() ? tr("ça") : thing.title);
    };
    capability.run = [this](const Intent &intent) { return runRequest(intent); };
    capability.answer = [this](const Intent &intent) { return answer(intent); };
    core.add(capability);
}

}
