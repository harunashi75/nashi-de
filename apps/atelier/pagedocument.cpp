#include "pagedocument.h"

#include "filenames.h"
#include "exportcopy.h"

#include <QDir>
#include <QFileInfo>
#include <QQuickTextDocument>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextList>

#include <algorithm>

using namespace Qt::StringLiterals;
using Kind = Odt::Block::Kind;

namespace {

constexpr int TitleSize = 32;
constexpr int HeadingSize = 22;

QTextCharFormat charFormat(Kind kind, bool bold, bool italic)
{
    QTextCharFormat format;
    if (kind == Odt::Block::Title) {
        format.setProperty(QTextFormat::FontPixelSize, TitleSize);
        format.setFontWeight(QFont::Light);
    } else if (kind == Odt::Block::Heading) {
        format.setProperty(QTextFormat::FontPixelSize, HeadingSize);
        format.setFontWeight(QFont::Normal);
    }
    if (bold)
        format.setFontWeight(QFont::Bold);
    if (italic)
        format.setFontItalic(true);
    return format;
}

QTextBlockFormat blockFormat(Kind kind)
{
    QTextBlockFormat format;
    format.setHeadingLevel(kind == Odt::Block::Title ? 1 : kind == Odt::Block::Heading ? 2 : 0);
    format.setTopMargin(kind == Odt::Block::Heading ? 22 : 0);
    format.setBottomMargin(kind == Odt::Block::Item ? 6 : kind == Odt::Block::Paragraph ? 16 : 14);
    format.setLineHeight(kind == Odt::Block::Paragraph || kind == Odt::Block::Item ? 165 : 125,
                         QTextBlockFormat::ProportionalHeight);
    return format;
}

QTextListFormat listFormat()
{
    QTextListFormat format;
    format.setStyle(QTextListFormat::ListDisc);
    format.setIndent(1);
    return format;
}

Kind kindOf(const QTextBlock &block)
{
    const int level = block.blockFormat().headingLevel();
    if (level == 1)
        return Odt::Block::Title;
    if (level >= 2)
        return Odt::Block::Heading;
    return block.textList() ? Odt::Block::Item : Odt::Block::Paragraph;
}

bool isBold(const QTextCharFormat &format)
{
    return format.fontWeight() >= QFont::DemiBold;
}

// Un morceau de texte d'un seul style, dans [from, to[
struct Piece {
    int from;
    int to;
    Kind kind;
    bool bold;
    bool italic;
};

QList<Piece> piecesIn(QTextDocument *doc, int start, int end)
{
    QList<Piece> pieces;
    for (QTextBlock block = doc->findBlock(start); block.isValid() && block.position() <= end; block = block.next()) {
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            const int from = qMax(start, fragment.position());
            const int to = qMin(end, fragment.position() + fragment.length());
            if (fragment.isValid() && from < to)
                pieces.append({ from, to, kindOf(block), isBold(fragment.charFormat()), fragment.charFormat().fontItalic() });
        }
    }
    return pieces;
}

}

PageDocument::PageDocument(QObject *parent)
    : QObject(parent)
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(700);
    connect(&m_timer, &QTimer::timeout, this, &PageDocument::save);
}

PageDocument::~PageDocument()
{
    flush();
}

void PageDocument::attach(QObject *edit)
{
    const auto holder = edit ? edit->property("textDocument").value<QQuickTextDocument *>() : nullptr;
    QTextDocument *doc = holder ? holder->textDocument() : nullptr;
    if (!doc || doc == m_doc)
        return;
    m_doc = doc;
    connect(doc, &QTextDocument::contentsChange, this, &PageDocument::edited);
    connect(doc, &QTextDocument::contentsChanged, this, &PageDocument::modified);
    if (m_loaded)
        populate();
}

bool PageDocument::open(const QUrl &url)
{
    const QString path = url.toLocalFile();
    Odt::Text data;
    if (path.isEmpty() || !Odt::read(path, data))
        return false;
    flush();
    if (data.blocks.isEmpty())
        data.blocks = { {}, {} };
    m_data = data;
    m_path = QFileInfo(path).absoluteFilePath();
    m_onDisk = true;
    m_named = true;
    m_written = QFileInfo(path).lastModified();
    m_loaded = true;
    populate();
    setState(Kept);
    emit pathChanged();
    return true;
}

void PageDocument::create(const QString &name, const QString &folder)
{
    flush();
    const QString wanted = Filenames::clean(name);
    const QDir directory(folder.isEmpty()
        ? QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) : folder);
    QString title = wanted;
    if (!title.isEmpty())
        title[0] = title.at(0).toUpper();
    m_data = {};
    m_data.ours = true;
    Odt::Block heading;
    heading.kind = Odt::Block::Title;
    if (!title.isEmpty())
        heading.runs = { { title, false, false } };
    m_data.blocks = { heading, {} };
    m_named = !title.isEmpty();
    m_path = Filenames::freePath(directory, title.isEmpty() ? tr("Page") : title, u"odt"_s);
    m_onDisk = false;
    m_loaded = true;
    populate();
    setState(Kept);
    emit pathChanged();
}

QString PageDocument::name() const
{
    return QFileInfo(m_path).completeBaseName();
}

QString PageDocument::folder() const
{
    return QFileInfo(m_path).dir().dirName();
}

int PageDocument::words() const
{
    if (!m_doc)
        return 0;
    return int(m_doc->toPlainText().split(QRegularExpression(u"\\s+"_s), Qt::SkipEmptyParts).size());
}

bool PageDocument::titleEmpty() const
{
    return m_doc && m_doc->firstBlock().length() <= 1;
}

int PageDocument::bodyStart() const
{
    if (!m_doc || m_doc->blockCount() != 2 || !titleEmpty())
        return -1;
    const QTextBlock body = m_doc->firstBlock().next();
    return body.length() <= 1 ? body.position() : -1;
}

// Le texte du fichier, dans le TextEdit ; sans rien qui s'annule
void PageDocument::populate()
{
    if (!m_doc)
        return;
    m_busy = true;
    m_doc->setUndoRedoEnabled(false);
    m_doc->clear();
    QTextCursor cursor(m_doc);
    QTextList *list = nullptr;
    bool first = true;
    for (const Odt::Block &block : std::as_const(m_data.blocks)) {
        const QTextBlockFormat format = blockFormat(block.kind);
        const QTextCharFormat base = charFormat(block.kind, false, false);
        if (first)
            cursor.setBlockFormat(format);
        else
            cursor.insertBlock(format, base);
        cursor.setBlockCharFormat(base);
        first = false;
        if (block.kind == Odt::Block::Item) {
            if (list)
                list->add(cursor.block());
            else
                list = cursor.createList(listFormat());
        } else {
            list = nullptr;
        }
        for (const Odt::Run &run : block.runs) {
            QString text = run.text;
            text.replace(u'\n', QChar::LineSeparator);
            cursor.insertText(text, charFormat(block.kind, run.bold, run.italic));
        }
    }
    m_doc->setUndoRedoEnabled(true);
    m_doc->setModified(false);
    m_busy = false;
    m_dirty = false;
    emit changed();
}

Odt::Text PageDocument::collect() const
{
    Odt::Text text;
    text.ours = true;
    for (QTextBlock block = m_doc->begin(); block.isValid(); block = block.next()) {
        Odt::Block out;
        out.kind = kindOf(block);
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            QString part = fragment.text();
            part.replace(QChar::LineSeparator, u'\n');
            part.remove(QChar::ObjectReplacementCharacter);
            if (part.isEmpty())
                continue;
            const bool bold = isBold(fragment.charFormat());
            const bool italic = fragment.charFormat().fontItalic();
            if (!out.runs.isEmpty() && out.runs.last().bold == bold && out.runs.last().italic == italic)
                out.runs.last().text += part;
            else
                out.runs.append({ part, bold, italic });
        }
        text.blocks.append(out);
    }
    return text;
}

// Une frappe isolée : « # », « ## » ou « - » suivi d'un espace en début de
// ligne forment un titre, un sous-titre ou une liste
void PageDocument::edited(int position, int removed, int added)
{
    if (m_busy || removed != 0 || added != 1 || !m_doc || readOnly())
        return;
    const QTextBlock block = m_doc->findBlock(position);
    const QString text = block.text();
    if (position != block.position() + text.size() - 1)
        return;
    if (text == "# "_L1 || text == "## "_L1 || text == "- "_L1) {
        const int start = block.position();
        const QString marker = text;
        QMetaObject::invokeMethod(this, [this, start, marker] { convert(start, marker); }, Qt::QueuedConnection);
    }
}

void PageDocument::convert(int start, const QString &marker)
{
    if (!m_doc)
        return;
    const QTextBlock block = m_doc->findBlock(start);
    if (!block.isValid() || block.text() != marker)
        return;
    QTextCursor cursor(m_doc);
    cursor.beginEditBlock();
    cursor.setPosition(start);
    cursor.setPosition(start + marker.size(), QTextCursor::KeepAnchor);
    cursor.removeSelectedText();
    cursor.endEditBlock();
    apply(marker == "# "_L1 ? u"grand"_s : marker == "## "_L1 ? u"titre"_s : u"liste"_s, start, start);
}

void PageDocument::apply(const QString &verb, int start, int end)
{
    if (!m_doc || readOnly())
        return;
    if (start > end)
        std::swap(start, end);
    QTextCursor edit(m_doc);
    edit.beginEditBlock();

    if (verb == "gras"_L1 || verb == "italique"_L1) {
        const bool bold = verb == "gras"_L1;
        const QList<Piece> pieces = piecesIn(m_doc, start, end);
        const bool all = !pieces.isEmpty() && std::all_of(pieces.cbegin(), pieces.cend(),
            [bold](const Piece &piece) { return bold ? piece.bold : piece.italic; });
        for (const Piece &piece : pieces) {
            edit.setPosition(piece.from);
            edit.setPosition(piece.to, QTextCursor::KeepAnchor);
            edit.setCharFormat(charFormat(piece.kind, bold ? !all : piece.bold, bold ? piece.italic : !all));
        }
    } else {
        Kind kind = Odt::Block::Paragraph;
        if (verb == "grand"_L1)
            kind = Odt::Block::Title;
        else if (verb == "titre"_L1)
            kind = Odt::Block::Heading;
        else if (verb == "liste"_L1)
            kind = Odt::Block::Item;
        const int last = m_doc->findBlock(end).position();
        // « liste » sur des points de liste : on les sort de la liste
        if (kind == Odt::Block::Item) {
            bool every = true;
            for (QTextBlock block = m_doc->findBlock(start); block.isValid() && block.position() <= last; block = block.next())
                every = every && block.textList();
            if (every)
                kind = Odt::Block::Paragraph;
        }
        QTextList *list = m_doc->findBlock(start).previous().textList();
        for (QTextBlock block = m_doc->findBlock(start); block.isValid() && block.position() <= last; block = block.next()) {
            QTextCursor cursor(block);
            if (kind == Odt::Block::Item) {
                if (QTextList *existing = block.textList()) {
                    list = existing;
                } else if (list) {
                    list->add(block);
                } else {
                    list = cursor.createList(listFormat());
                }
            } else if (QTextList *existing = block.textList()) {
                existing->remove(block);
            }
            QTextBlockFormat format = blockFormat(kind);
            if (kind != Odt::Block::Item)
                format.setIndent(0);
            cursor.mergeBlockFormat(format);
            cursor.setBlockCharFormat(charFormat(kind, false, false));
            // Chaque morceau garde son gras et son italique
            const QList<Piece> pieces = piecesIn(m_doc, block.position(), block.position() + block.length() - 1);
            for (const Piece &piece : pieces) {
                edit.setPosition(piece.from);
                edit.setPosition(piece.to, QTextCursor::KeepAnchor);
                edit.setCharFormat(charFormat(kind, piece.bold, piece.italic));
            }
        }
    }
    edit.endEditBlock();
    emit changed();
}

bool PageDocument::enter(int position)
{
    if (!m_doc || readOnly())
        return false;
    const QTextBlock block = m_doc->findBlock(position);
    const bool empty = block.length() <= 1;
    if (kindOf(block) == Odt::Block::Item && empty) {
        apply(u"texte"_s, position, position);
        return true;
    }
    const int level = block.blockFormat().headingLevel();
    if (level > 0 && !empty && position == block.position() + block.length() - 1) {
        QTextCursor cursor(m_doc);
        cursor.setPosition(position);
        cursor.insertBlock(blockFormat(Odt::Block::Paragraph), charFormat(Odt::Block::Paragraph, false, false));
        return true;
    }
    return false;
}

bool PageDocument::undo()
{
    if (!m_doc || !m_doc->isUndoAvailable())
        return false;
    m_doc->undo();
    return true;
}

void PageDocument::modified()
{
    if (m_busy)
        return;
    emit changed();
    if (readOnly())
        return;
    m_dirty = true;
    setState(Writing);
    m_timer.start();
}

void PageDocument::flush()
{
    if (m_timer.isActive()) {
        m_timer.stop();
        save();
    }
}

void PageDocument::save()
{
    if (!m_dirty || !m_doc || m_path.isEmpty() || readOnly())
        return;
    const QFileInfo info(m_path);
    // Un autre l'a changé depuis : on n'écrase pas son travail
    if (m_onDisk && info.exists() && info.lastModified() != m_written) {
        setState(ChangedElsewhere);
        return;
    }
    // Un fichier venu d'ailleurs peut porter ce que la page ne montre pas :
    // son original reste à côté
    if (m_onDisk && !m_data.ours && info.exists()) {
        const QString copy = Filenames::freePath(info.dir(), tr("%1 (original)").arg(name()), u"odt"_s);
        if (!QFile::copy(m_path, copy)) {
            setState(Failed);
            return;
        }
    }
    const Odt::Text text = collect();
    // Une page neuve prend le nom de son titre
    if (!m_onDisk && !m_named && !text.blocks.isEmpty()) {
        QString title = Filenames::clean(text.blocks.first().text());
        if (!title.isEmpty()) {
            title[0] = title.at(0).toUpper();
            m_path = Filenames::freePath(info.dir(), title, u"odt"_s);
            m_named = true;
        }
    }
    QDir().mkpath(QFileInfo(m_path).path());
    if (!Odt::write(m_path, text)) {
        setState(Failed);
        return;
    }
    m_data.ours = true;
    m_dirty = false;
    m_written = QFileInfo(m_path).lastModified();
    const bool first = !m_onDisk;
    m_onDisk = true;
    setState(Kept);
    if (first)
        emit pathChanged();
}

void PageDocument::setState(State state)
{
    if (m_state == state)
        return;
    m_state = state;
    emit stateChanged();
}

void PageDocument::exportAs(const QString &format)
{
    const QString wanted = format.toLower();
    const QString suffix = wanted == "pdf"_L1 ? wanted : u"docx"_s;
    flush();
    if (!m_onDisk) {
        emit exported({}, tr("La page est encore vide."));
        return;
    }
    ExportCopy::convert(this, m_path, suffix, [this](const QString &file, const QString &error) {
        emit exported(file, error);
    });
}
