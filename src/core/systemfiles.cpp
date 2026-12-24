// Fichiers, dossiers et terminal : la partie de SystemCapabilities qui les ouvre
// et les cherche
#include "systemcapabilities.h"

#include "systemcommon.h"

#include "homepath.h"
#include "launchersearch.h"
#include "pathresolve.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>

using namespace Qt::StringLiterals;

namespace Core {

ActionResult SystemCapabilities::files(const Intent &intent)
{
    const QString kind = intent.kind;
    const QString value = intent.value;
    if (kind == "folder.open"_L1)
        return openFolder(value);
    if (kind == "folder.path"_L1)
        return showFolder(value);
    if (kind == "path.open"_L1)
        return openLocation(value);
    if (kind == "terminal.open"_L1)
        return openTerminal(value);
    if (kind == "terminal.path"_L1)
        return startTerminal(value);
    if (kind == "file.open"_L1)
        return openFile(value);
    if (kind == "file.path"_L1)
        return openPath(value);
    return findFiles(value);
}

namespace {

QString standardFolder(const QString &folded)
{
    return PathResolve::standardFolder(folded);
}

// Les dossiers du répertoire personnel qui portent ce nom, les moins profonds
// d'abord. Quelques niveaux seulement : la recherche ne doit pas se faire sentir
QStringList findFolders(const QString &folded)
{
    constexpr int MaxDepth = 4;
    constexpr int MaxVisited = 4000;
    static const QStringList skipped { u"node_modules"_s, u"target"_s, u"build"_s, u"venv"_s };
    QStringList found;
    QList<std::pair<QString, int>> queue { { QDir::homePath(), 0 } };
    int visited = 0;
    for (int at = 0; at < queue.size() && visited < MaxVisited && found.size() < 6; ++at) {
        const auto [path, depth] = queue.at(at);
        const QFileInfoList entries = QDir(path).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QFileInfo &entry : entries) {
            ++visited;
            if (entry.isSymLink())
                continue;
            if (IntentEngine::fold(entry.fileName()) == folded)
                found.append(entry.absoluteFilePath());
            if (depth + 1 < MaxDepth && !skipped.contains(entry.fileName()))
                queue.append({ entry.absoluteFilePath(), depth + 1 });
        }
    }
    return found;
}

}

// Le dossier demandé par son nom ou son chemin ; plusieurs : on demande lequel
ActionResult SystemCapabilities::withFolder(const QString &name, const QString &choiceKind,
    ActionResult (SystemCapabilities::*then)(const QString &))
{
    const QString wanted = name.trimmed();
    const QString folded = IntentEngine::fold(wanted);
    QString path = standardFolder(folded);
    if (path.isEmpty() && (wanted.contains(u'/') || wanted == u"~"_s)) {
        const QString found = PathResolve::resolve(wanted, QDir::homePath());
        if (QFileInfo(found).isDir())
            path = found;
    }
    if (path.isEmpty()) {
        const QStringList found = findFolders(folded);
        if (found.isEmpty())
            return failure(tr("Je ne trouve pas de dossier « %1 ».").arg(wanted));
        if (found.size() > 1) {
            ActionResult result { tr("Plusieurs dossiers correspondent. Lequel ?") };
            result.choiceKind = choiceKind;
            for (const QString &candidate : found)
                result.choices.append({ candidate, Nashi::homeRelative(candidate) });
            return result;
        }
        path = found.first();
    }
    return (this->*then)(path);
}

ActionResult SystemCapabilities::openTerminal(const QString &name)
{
    return withFolder(name, u"terminal.path"_s, &SystemCapabilities::startTerminal);
}

// Un chemin tapé dans la ligne : un dossier s'ouvre dans Lieux, un fichier
// dans son application
ActionResult SystemCapabilities::openLocation(const QString &text)
{
    const QString path = PathResolve::resolve(text, QDir::homePath());
    if (path.isEmpty())
        return failure(tr("Je ne trouve pas « %1 ».").arg(text.trimmed()));
    return QFileInfo(path).isDir() ? showFolder(path) : openPath(path);
}

ActionResult SystemCapabilities::openFolder(const QString &name)
{
    return withFolder(name, u"folder.path"_s, &SystemCapabilities::showFolder);
}

ActionResult SystemCapabilities::showFolder(const QString &path)
{
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path)))
        return failure(tr("Impossible d’ouvrir %1.").arg(Nashi::homeRelative(path)));
    return { tr("J’ouvre %1.").arg(Nashi::homeRelative(path)), {}, true };
}

ActionResult SystemCapabilities::startTerminal(const QString &path)
{
    const QString terminal = QStandardPaths::findExecutable(u"nashi-terminal"_s);
    const bool started = m_controls.startTerminal ? m_controls.startTerminal(path)
        : !terminal.isEmpty() && QProcess::startDetached(terminal, { u"--workdir"_s, path });
    if (!started)
        return failure(tr("Nashi Terminal est introuvable."));
    return { tr("J’ouvre le terminal dans %1.").arg(Nashi::homeRelative(path)), {}, true };
}

ActionResult SystemCapabilities::openFile(const QString &name)
{
    const QString recent = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + u"/recently-used.xbel"_s;
    QStringList files, exact;
    for (const QString &path : LauncherSearch::findFiles(QDir::homePath(), recent, name, 20)) {
        const QFileInfo info(path);
        if (!info.isFile())
            continue;
        files.append(path);
        if (info.fileName().compare(name, Qt::CaseInsensitive) == 0)
            exact.append(path);
    }
    const QStringList found = exact.isEmpty() ? files : exact;
    if (found.isEmpty())
        return failure(tr("Aucun fichier trouvé pour « %1 ».").arg(name));
    if (found.size() == 1)
        return openPath(found.first());
    ActionResult result { tr("Plusieurs fichiers correspondent. Lequel ?") };
    result.choiceKind = u"file.path"_s;
    for (const QString &path : found.mid(0, 6))
        result.choices.append({ path, Nashi::homeRelative(path) });
    return result;
}

// Un programme ne se lance pas depuis une phrase : on montre son dossier
ActionResult SystemCapabilities::openPath(const QString &path)
{
    const QFileInfo info(path);
    static const QStringList programs { u"desktop"_s, u"sh"_s, u"appimage"_s, u"run"_s, u"exe"_s, u"jar"_s };
    const bool program = info.isExecutable() || programs.contains(info.suffix().toLower());
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(program ? info.absolutePath() : path)))
        return failure(tr("Impossible d’ouvrir %1.").arg(Nashi::homeRelative(path)));
    if (program)
        return { tr("%1 est un programme : je t’ouvre seulement son dossier.").arg(info.fileName()), {}, true };
    return { tr("J’ouvre %1.").arg(Nashi::homeRelative(path)), {}, true };
}

ActionResult SystemCapabilities::findFiles(const QString &text)
{
    const QString recent = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + u"/recently-used.xbel"_s;

    // « rapport dans downloads », « les pdf dans ~/Documents/thèse » : chercher
    // sous ce dossier seulement. Si ce qui suit « dans » n'est pas un dossier
    // (« cherche notes dans la nuit »), c'est toute la phrase qu'on cherche.
    QString query = text.trimmed();
    QString root = QDir::homePath();
    bool scoped = false;
    static const QRegularExpression inFolder(
        uR"(^(.+?)\s+(?:dans|in)\s+(?:(?:le|la|les|l'|mon|ma|mes|my|the)\s+)?(?:dossier\s+|folder\s+)?(.+)$)"_s,
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption);
    const QRegularExpressionMatch scope = inFolder.match(query);
    if (scope.hasMatch()) {
        const QString folder = PathResolve::resolve(scope.captured(2), QDir::homePath());
        if (QFileInfo(folder).isDir()) {
            root = folder;
            query = scope.captured(1).trimmed();
            scoped = true;
            // « les pdf » : les fichiers s'appellent .pdf
            static const QRegularExpression article(uR"(^(?:les|des|mes|my|the|all)\s+)"_s,
                QRegularExpression::CaseInsensitiveOption);
            query.remove(article);
            static const QRegularExpression plural(u"^(pdf|png|jpe?g|gif|mp3|mp4|txt|zip|iso|csv|odt|docx?)s$"_s,
                QRegularExpression::CaseInsensitiveOption);
            if (plural.match(query).hasMatch())
                query.chop(1);
        }
    }

    const QStringList paths = LauncherSearch::findFiles(root, scoped ? QString() : recent, query, 8);
    if (paths.isEmpty()) {
        return failure(scoped ? tr("Aucun fichier trouvé pour « %1 » dans %2.").arg(query, Nashi::homeRelative(root))
                              : tr("Aucun fichier trouvé pour « %1 ».").arg(query));
    }
    QStringList lines { scoped ? tr("Voici ce que j’ai trouvé dans %1 :").arg(Nashi::homeRelative(root))
                               : tr("Voici ce que j’ai trouvé :") };
    for (const QString &path : paths)
        lines.append(Nashi::homeRelative(path));
    return { lines.join(u'\n') };
}

}
