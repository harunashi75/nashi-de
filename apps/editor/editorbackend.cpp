#include "editorbackend.h"

#include "editorio.h"
#include "syntaxhighlighter.h"

#include <QAbstractTextDocumentLayout>
#include <QDir>
#include <QRegularExpression>
#include <QSet>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QStandardPaths>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

QString EditorBackend::fixedFamily() const
{
    return QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
}

QString EditorBackend::homePath() const
{
    return QDir::homePath();
}

QStringList EditorBackend::languages() const
{
    return EditorIO::languages();
}

QVariantList EditorBackend::places() const
{
    QVariantList result;
    const auto add = [&result](const QString &name, const QString &glyph, const QString &path) {
        if (!path.isEmpty() && QFileInfo(path).isDir())
            result.append(QVariantMap { { QStringLiteral("name"), name },
                { QStringLiteral("glyph"), glyph }, { QStringLiteral("path"), path } });
    };
    const auto location = [](QStandardPaths::StandardLocation type) {
        return QStandardPaths::writableLocation(type);
    };
    add(QStringLiteral("Accueil"), QStringLiteral("home"), QDir::homePath());
    add(QStringLiteral("Bureau"), QStringLiteral("desktop"), location(QStandardPaths::DesktopLocation));
    add(QStringLiteral("Documents"), QStringLiteral("documents"), location(QStandardPaths::DocumentsLocation));
    add(QStringLiteral("Téléchargements"), QStringLiteral("download"), location(QStandardPaths::DownloadLocation));
    // Racine : donne aussi accès aux clés USB (/run/media)
    add(QStringLiteral("Ordinateur"), QStringLiteral("drive"), QStringLiteral("/"));
    return result;
}

QVariantList EditorBackend::visibleLines(QQuickTextDocument *document, qreal top, qreal height) const
{
    QVariantList result;
    if (!document)
        return result;
    QTextDocument *text = document->textDocument();
    QAbstractTextDocumentLayout *layout = text->documentLayout();
    const int position = layout->hitTest(QPointF(0, qMax<qreal>(0, top)), Qt::FuzzyHit);
    QTextBlock block = text->findBlock(qMax(0, position));
    if (!block.isValid())
        block = text->begin();
    // Remonter d'une ligne : la première peut être à moitié visible
    if (block.previous().isValid())
        block = block.previous();
    for (; block.isValid(); block = block.next()) {
        const QRectF rect = layout->blockBoundingRect(block);
        if (rect.top() > top + height)
            break;
        result.append(QVariantMap { { QStringLiteral("number"), block.blockNumber() + 1 },
            { QStringLiteral("y"), rect.top() }, { QStringLiteral("height"), rect.height() } });
    }
    return result;
}

QVariantMap EditorBackend::lineInfo(QQuickTextDocument *document, int position) const
{
    if (!document)
        return { { QStringLiteral("line"), 1 }, { QStringLiteral("column"), 1 }, { QStringLiteral("before"), QString() } };
    const QTextBlock block = document->textDocument()->findBlock(position);
    const int column = qMax(0, position - block.position());
    return {
        { QStringLiteral("line"), block.blockNumber() + 1 },
        { QStringLiteral("column"), column + 1 },
        { QStringLiteral("before"), block.text().left(column) },
    };
}

int EditorBackend::lineStart(QQuickTextDocument *document, int line) const
{
    if (!document)
        return 0;
    QTextDocument *text = document->textDocument();
    QTextBlock block = text->findBlockByNumber(qBound(0, line - 1, text->blockCount() - 1));
    return block.isValid() ? block.position() : 0;
}

QVariantMap EditorBackend::open(const QString &path) const
{
    const QString absolute = QFileInfo(path).absoluteFilePath();
    const EditorIO::TextFile file = EditorIO::read(absolute);
    return {
        { QStringLiteral("text"), file.text },
        { QStringLiteral("error"), file.error },
        { QStringLiteral("encoding"), file.encoding },
        { QStringLiteral("crlf"), file.crlf },
        { QStringLiteral("modified"), file.modified },
        { QStringLiteral("path"), absolute },
        { QStringLiteral("name"), fileName(absolute) },
        { QStringLiteral("language"), EditorIO::languageFor(absolute) },
    };
}

QVariantMap EditorBackend::save(const QString &path, const QString &text,
    const QString &encoding, bool crlf) const
{
    const EditorIO::WriteResult result = EditorIO::write(path, text, encoding, crlf);
    return {
        { QStringLiteral("error"), result.error },
        { QStringLiteral("encoding"), result.encoding },
        { QStringLiteral("modified"), result.modified },
    };
}

qint64 EditorBackend::modifiedTime(const QString &path) const
{
    return EditorIO::modifiedTime(path);
}

QVariantList EditorBackend::entries(const QString &folder, const QString &filter, bool showHidden) const
{
    QVariantList result;
    // QDir("") désignerait le dossier courant
    if (folder.isEmpty())
        return result;

    QDir::Filters filters = QDir::AllEntries | QDir::NoDotAndDotDot;
    if (showHidden)
        filters |= QDir::Hidden;
    const auto found = QDir(folder).entryInfoList(filters,
        QDir::DirsFirst | QDir::Name | QDir::IgnoreCase | QDir::LocaleAware);
    for (const QFileInfo &info : found) {
        const QString name = info.fileName();
        if (!filter.isEmpty() && !name.contains(filter, Qt::CaseInsensitive))
            continue;
        result.append(QVariantMap {
            { QStringLiteral("name"), name },
            { QStringLiteral("path"), info.absoluteFilePath() },
            { QStringLiteral("isDir"), info.isDir() },
        });
    }
    return result;
}

QVariantList EditorBackend::projectFiles(const QString &folder, bool showHidden, int limit) const
{
    QVariantList result;
    if (folder.isEmpty())
        return result;

    static const QSet<QString> skipped = {
        QStringLiteral(".git"), QStringLiteral("node_modules"), QStringLiteral("build"),
        QStringLiteral("target"), QStringLiteral("__pycache__"), QStringLiteral(".cache"),
    };
    const QDir root(folder);
    QDir::Filters filters = QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot;
    if (showHidden)
        filters |= QDir::Hidden;

    // Parcours en largeur : les fichiers proches de la racine d'abord
    QStringList queue { root.absolutePath() };
    for (int i = 0; i < queue.size() && result.size() < limit; ++i) {
        const auto found = QDir(queue.at(i)).entryInfoList(filters,
            QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);
        for (const QFileInfo &info : found) {
            if (info.isDir()) {
                if (!info.isSymLink() && !skipped.contains(info.fileName()))
                    queue.append(info.absoluteFilePath());
                continue;
            }
            if (result.size() >= limit)
                break;
            result.append(QVariantMap {
                { QStringLiteral("name"), info.fileName() },
                { QStringLiteral("path"), info.absoluteFilePath() },
                { QStringLiteral("rel"), root.relativeFilePath(info.absoluteFilePath()) },
            });
        }
    }
    return result;
}

QVariantList EditorBackend::searchProject(const QString &folder, const QString &query,
    bool caseSensitive, bool showHidden, int limit) const
{
    QVariantList result;
    if (folder.isEmpty() || query.isEmpty())
        return result;
    const Qt::CaseSensitivity sensitivity = caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive;
    const QVariantList files = projectFiles(folder, showHidden, 5000);
    for (const QVariant &entry : files) {
        const QVariantMap file = entry.toMap();
        QFile handle(file.value(QStringLiteral("path")).toString());
        if (handle.size() > 1024 * 1024 || !handle.open(QIODevice::ReadOnly))
            continue;
        // Binaire : un octet nul dans le début
        if (handle.peek(4096).contains('\0'))
            continue;
        int number = 0;
        while (!handle.atEnd()) {
            const QString line = QString::fromUtf8(handle.readLine());
            ++number;
            if (!line.contains(query, sensitivity))
                continue;
            result.append(QVariantMap {
                { QStringLiteral("path"), file.value(QStringLiteral("path")) },
                { QStringLiteral("rel"), file.value(QStringLiteral("rel")) },
                { QStringLiteral("line"), number },
                { QStringLiteral("text"), line.trimmed().left(200) },
            });
            if (result.size() >= limit)
                return result;
        }
    }
    return result;
}

QVariantList EditorBackend::minimap(QQuickTextDocument *document, int maxLines) const
{
    QVariantList result;
    if (!document)
        return result;
    int count = 0;
    for (QTextBlock block = document->textDocument()->begin(); block.isValid() && count < maxLines;
         block = block.next(), ++count) {
        const QString line = block.text();
        int indent = 0;
        qsizetype at = 0;
        while (at < line.size() && line.at(at).isSpace()) {
            indent += line.at(at) == QLatin1Char('\t') ? 4 : 1;
            ++at;
        }
        result.append(indent);
        result.append(int(qMin<qsizetype>(120, line.size() - at)));
    }
    return result;
}

int EditorBackend::blockCount(QQuickTextDocument *document) const
{
    return document ? document->textDocument()->blockCount() : 0;
}

QString EditorBackend::parentFolder(const QString &path) const
{
    QDir directory(path);
    directory.cdUp();
    return directory.absolutePath();
}

QString EditorBackend::fileName(const QString &path) const
{
    return QFileInfo(path).fileName();
}

QString EditorBackend::join(const QString &folder, const QString &name) const
{
    return QDir(folder).absoluteFilePath(name);
}

bool EditorBackend::exists(const QString &path) const
{
    return !path.isEmpty() && QFileInfo::exists(path);
}

bool EditorBackend::isDir(const QString &path) const
{
    return !path.isEmpty() && QFileInfo(path).isDir();
}

QString EditorBackend::displayPath(const QString &path) const
{
    const QString home = QDir::homePath();
    if (path == home)
        return QStringLiteral("~");
    if (path.startsWith(home + QLatin1Char('/')))
        return QLatin1Char('~') + path.mid(home.size());
    return path;
}

QString EditorBackend::languageFor(const QString &fileName) const
{
    return EditorIO::languageFor(fileName);
}

namespace {

QTextDocument::FindFlags flagsFor(bool caseSensitive, bool backward = false)
{
    QTextDocument::FindFlags flags;
    if (caseSensitive)
        flags |= QTextDocument::FindCaseSensitively;
    if (backward)
        flags |= QTextDocument::FindBackward;
    return flags;
}

} // namespace

int EditorBackend::replaceAll(QQuickTextDocument *document, const QString &find,
    const QString &replacement, bool caseSensitive) const
{
    if (!document || find.isEmpty())
        return 0;
    QTextDocument *text = document->textDocument();
    QTextCursor edit(text);
    edit.beginEditBlock();
    int replaced = 0;
    QTextCursor found = text->find(find, 0, flagsFor(caseSensitive));
    while (!found.isNull()) {
        found.insertText(replacement);
        ++replaced;
        found = text->find(find, found.position(), flagsFor(caseSensitive));
    }
    edit.endEditBlock();
    return replaced;
}

QVariantMap EditorBackend::find(QQuickTextDocument *document, const QString &query,
    int from, bool backward, bool caseSensitive) const
{
    QVariantMap result { { QStringLiteral("start"), -1 }, { QStringLiteral("end"), -1 } };
    if (!document || query.isEmpty())
        return result;
    QTextDocument *text = document->textDocument();
    const auto flags = flagsFor(caseSensitive, backward);
    QTextCursor found = text->find(query, from, flags);
    // Reprendre de l'autre bout du document
    if (found.isNull()) {
        QTextCursor edge(text);
        edge.movePosition(backward ? QTextCursor::End : QTextCursor::Start);
        found = text->find(query, edge, flags);
    }
    if (!found.isNull()) {
        result[QStringLiteral("start")] = found.selectionStart();
        result[QStringLiteral("end")] = found.selectionEnd();
    }
    return result;
}

int EditorBackend::count(QQuickTextDocument *document, const QString &query, bool caseSensitive) const
{
    if (!document || query.isEmpty())
        return 0;
    QTextDocument *text = document->textDocument();
    int total = 0;
    QTextCursor found = text->find(query, 0, flagsFor(caseSensitive));
    while (!found.isNull() && total < 10000) {
        ++total;
        found = text->find(query, found, flagsFor(caseSensitive));
    }
    return total;
}

QVariantMap EditorBackend::toggleComment(QQuickTextDocument *document, int start, int end,
    const QString &token) const
{
    QVariantMap result { { QStringLiteral("start"), start }, { QStringLiteral("end"), end } };
    if (!document || token.isEmpty())
        return result;
    QTextDocument *text = document->textDocument();
    QTextBlock first = text->findBlock(start);
    QTextBlock last = text->findBlock(end);
    if (end > start && last.position() == end && last != first)
        last = last.previous();
    if (!first.isValid() || !last.isValid())
        return result;

    // Tout est commenté ? Alors on décommente, sinon on commente
    bool allCommented = true;
    bool any = false;
    qsizetype column = -1;
    for (QTextBlock b = first; b.isValid() && b.position() <= last.position(); b = b.next()) {
        const QString line = b.text();
        const qsizetype lead = line.indexOf(QRegularExpression(QStringLiteral("\\S")));
        if (lead < 0)
            continue;
        any = true;
        column = column < 0 ? lead : qMin(column, lead);
        if (!line.mid(lead).startsWith(token))
            allCommented = false;
    }
    if (!any)
        return result;

    const int before = text->characterCount();
    QTextCursor edit(text);
    edit.beginEditBlock();
    for (QTextBlock b = first; b.isValid() && b.position() <= last.position(); b = b.next()) {
        const QString line = b.text();
        const qsizetype lead = line.indexOf(QRegularExpression(QStringLiteral("\\S")));
        if (lead < 0)
            continue;
        QTextCursor cursor(b);
        if (allCommented) {
            cursor.setPosition(b.position() + int(lead));
            int width = int(token.size());
            if (line.mid(lead + token.size(), 1) == QLatin1String(" "))
                ++width;
            cursor.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor, width);
            cursor.removeSelectedText();
        } else {
            cursor.setPosition(b.position() + int(column));
            cursor.insertText(token + QLatin1Char(' '));
        }
    }
    edit.endEditBlock();

    const int delta = text->characterCount() - before;
    result[QStringLiteral("start")] = start;
    result[QStringLiteral("end")] = qMax(start, end + delta);
    return result;
}

QVariantMap EditorBackend::indent(QQuickTextDocument *document, int start, int end,
    bool remove, const QString &unit) const
{
    QVariantMap result { { QStringLiteral("start"), start }, { QStringLiteral("end"), end } };
    if (!document || unit.isEmpty())
        return result;
    QTextDocument *text = document->textDocument();
    QTextBlock first = text->findBlock(start);
    QTextBlock last = text->findBlock(end);
    // Une sélection qui s'arrête au début d'une ligne ne la prend pas
    if (end > start && last.position() == end && last != first)
        last = last.previous();
    if (!first.isValid() || !last.isValid())
        return result;

    QTextCursor edit(text);
    edit.beginEditBlock();
    for (QTextBlock block = first; block.isValid(); block = block.next()) {
        QTextCursor cursor(block);
        if (!remove) {
            cursor.insertText(unit);
        } else {
            const QString line = block.text();
            qsizetype width = 0;
            if (line.startsWith(QLatin1Char('\t')))
                width = 1;
            else
                while (width < unit.size() && width < line.size() && line.at(width) == QLatin1Char(' '))
                    ++width;
            if (width > 0) {
                cursor.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor, int(width));
                cursor.removeSelectedText();
            }
        }
        if (block == last)
            break;
    }
    edit.endEditBlock();

    result[QStringLiteral("start")] = first.position();
    result[QStringLiteral("end")] = last.position() + last.length() - 1;
    return result;
}

void CodeHighlighter::setDocument(QQuickTextDocument *document)
{
    if (document == m_document)
        return;
    m_document = document;
    delete m_highlighter;
    if (m_document)
        m_highlighter = new SyntaxHighlighter(m_document->textDocument());
    apply();
    emit documentChanged();
}

void CodeHighlighter::setLanguage(const QString &language)
{
    if (language == m_language)
        return;
    m_language = language;
    apply();
    emit languageChanged();
}

void CodeHighlighter::setDark(bool dark)
{
    if (dark == m_dark)
        return;
    m_dark = dark;
    apply();
    emit darkChanged();
}

void CodeHighlighter::setEnabled(bool enabled)
{
    if (enabled == m_enabled)
        return;
    m_enabled = enabled;
    apply();
    emit enabledChanged();
}

void CodeHighlighter::apply()
{
    if (!m_highlighter)
        return;
    m_highlighter->setDark(m_dark);
    m_highlighter->setLanguage(m_enabled ? m_language : QString());
}
