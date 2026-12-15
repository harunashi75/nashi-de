#include "odtfile.h"

#include "zipfile.h"

#include <QHash>
#include <QSaveFile>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

using namespace Qt::StringLiterals;

namespace Odt {

namespace {

const QString OfficeNs = u"urn:oasis:names:tc:opendocument:xmlns:office:1.0"_s;
const QString TextNs = u"urn:oasis:names:tc:opendocument:xmlns:text:1.0"_s;
const QString StyleNs = u"urn:oasis:names:tc:opendocument:xmlns:style:1.0"_s;
const QString FoNs = u"urn:oasis:names:tc:opendocument:xmlns:xsl-fo-compatible:1.0"_s;
const QString MetaNs = u"urn:oasis:names:tc:opendocument:xmlns:meta:1.0"_s;
const QString ManifestNs = u"urn:oasis:names:tc:opendocument:xmlns:manifest:1.0"_s;
const QByteArray MimeType = "application/vnd.oasis.opendocument.text";

struct Look {
    bool bold = false;
    bool italic = false;
};

// Les styles de texte du fichier : gras, italique
using Looks = QHash<QString, Look>;

Look lookOf(const Looks &looks, const QString &name)
{
    Look look = looks.value(name);
    // Les styles de LibreOffice qui ne sont que dans styles.xml
    if (name.contains("Strong"_L1))
        look.bold = true;
    if (name.contains("Emphasis"_L1))
        look.italic = true;
    return look;
}

class Reader
{
public:
    Reader(const QByteArray &data, Text &text) : m_xml(data), m_text(text) {}

    void run()
    {
        while (!m_xml.atEnd()) {
            m_xml.readNext();
            if (!m_xml.isStartElement())
                continue;
            if (m_xml.namespaceUri() == StyleNs && m_xml.name() == "style"_L1)
                style();
            else if (m_xml.namespaceUri() == OfficeNs && m_xml.name() == "text"_L1)
                container(false);
        }
        if (m_xml.hasError())
            m_text.complete = false;
    }

private:
    bool is(const QString &ns, QLatin1StringView name) const
    {
        return m_xml.namespaceUri() == ns && m_xml.name() == name;
    }

    void style()
    {
        const QString name = m_xml.attributes().value(StyleNs, u"name"_s).toString();
        Look look;
        int depth = 1;
        while (depth > 0 && !m_xml.atEnd()) {
            m_xml.readNext();
            if (m_xml.isStartElement()) {
                ++depth;
                if (is(StyleNs, "text-properties"_L1)) {
                    const auto attributes = m_xml.attributes();
                    look.bold = attributes.value(FoNs, u"font-weight"_s) == "bold"_L1;
                    look.italic = attributes.value(FoNs, u"font-style"_s) == "italic"_L1;
                }
            } else if (m_xml.isEndElement()) {
                --depth;
            }
        }
        m_looks.insert(name, look);
    }

    // Les blocs d'un corps, d'une section ou d'un point de liste
    void container(bool inList)
    {
        // Dans une liste ou non, à chaque niveau ouvert
        QList<bool> lists { inList };
        int depth = 1;
        while (depth > 0 && !m_xml.atEnd()) {
            m_xml.readNext();
            if (m_xml.isEndElement()) {
                --depth;
                if (lists.size() > 1)
                    lists.removeLast();
                continue;
            }
            if (!m_xml.isStartElement())
                continue;
            if (m_text.blocks.size() >= MaxBlocks) {
                m_text.complete = false;
                m_xml.skipCurrentElement();
                --depth;
                continue;
            }
            if (m_xml.namespaceUri() == TextNs) {
                const QStringView name = m_xml.name();
                if (name == "p"_L1 || name == "h"_L1) {
                    paragraph(lists.last());
                    continue;
                }
                if (name == "list"_L1 || name == "list-item"_L1 || name == "list-header"_L1) {
                    ++depth;
                    lists.append(lists.last() || name == "list-item"_L1);
                    continue;
                }
                if (name == "section"_L1) {
                    ++depth;
                    lists.append(lists.last());
                    continue;
                }
                if (name == "sequence-decls"_L1 || name == "tracked-changes"_L1 || name == "forms"_L1) {
                    m_xml.skipCurrentElement();
                    continue;
                }
            }
            // Un tableau, une image, un sommaire… : le fichier ne se récrit pas
            m_text.complete = false;
            m_xml.skipCurrentElement();
        }
    }

    void paragraph(bool inList)
    {
        const auto attributes = m_xml.attributes();
        const bool heading = m_xml.name() == "h"_L1;
        const QString styled = attributes.value(TextNs, u"style-name"_s).toString();
        Block block;
        if (heading)
            block.kind = attributes.value(TextNs, u"outline-level"_s).toInt() <= 1 ? Block::Title : Block::Heading;
        else if (styled == "Title"_L1)
            block.kind = Block::Title;
        else if (styled == "Subtitle"_L1)
            block.kind = Block::Heading;
        else if (inList)
            block.kind = Block::Item;
        const Look base = lookOf(m_looks, styled);
        QList<Look> looks { base };
        const auto add = [&](const QString &text) {
            if (text.isEmpty())
                return;
            if (!block.runs.isEmpty() && block.runs.last().bold == looks.last().bold
                && block.runs.last().italic == looks.last().italic)
                block.runs.last().text += text;
            else
                block.runs.append({ text, looks.last().bold, looks.last().italic });
        };
        int depth = 1;
        while (depth > 0 && !m_xml.atEnd()) {
            m_xml.readNext();
            if (m_xml.isStartElement()) {
                if (m_xml.namespaceUri() != TextNs) {
                    // Une image, un cadre : on ne les garde pas
                    m_text.complete = false;
                    m_xml.skipCurrentElement();
                    continue;
                }
                ++depth;
                const QStringView name = m_xml.name();
                if (name == "span"_L1) {
                    looks.append(lookOf(m_looks, m_xml.attributes().value(TextNs, u"style-name"_s).toString()));
                    // Le style de la ligne s'ajoute à celui du texte
                    looks.last().bold = looks.last().bold || base.bold;
                    looks.last().italic = looks.last().italic || base.italic;
                } else if (name == "s"_L1) {
                    add(QString(qBound(1, m_xml.attributes().value(TextNs, u"c"_s).toInt(), 1000), u' '));
                } else if (name == "tab"_L1) {
                    add(u"\t"_s);
                } else if (name == "line-break"_L1) {
                    add(u"\n"_s);
                } else if (name == "note"_L1) {
                    m_text.complete = false;
                    m_xml.skipCurrentElement();
                    --depth;
                } else {
                    looks.append(looks.last());
                }
            } else if (m_xml.isEndElement()) {
                --depth;
                if (looks.size() > 1 && m_xml.namespaceUri() == TextNs
                    && m_xml.name() != "s"_L1 && m_xml.name() != "tab"_L1 && m_xml.name() != "line-break"_L1)
                    looks.removeLast();
            } else if (m_xml.isCharacters()) {
                add(m_xml.text().toString());
            }
        }
        m_text.blocks.append(block);
    }

    QXmlStreamReader m_xml;
    Text &m_text;
    Looks m_looks;
};

void paragraph(QXmlStreamWriter &xml, const Block &block)
{
    for (const Run &run : block.runs) {
        const bool styled = run.bold || run.italic;
        if (styled) {
            xml.writeStartElement(TextNs, u"span"_s);
            xml.writeAttribute(TextNs, u"style-name"_s, run.bold && run.italic ? u"T3"_s : run.bold ? u"T1"_s : u"T2"_s);
        }
        QString plain;
        const auto flush = [&] {
            xml.writeCharacters(plain);
            plain.clear();
        };
        for (qsizetype i = 0; i < run.text.size(); ++i) {
            const QChar c = run.text.at(i);
            if (c == u' ' && (i == 0 || run.text.at(i - 1) == u' ')) {
                flush();
                xml.writeEmptyElement(TextNs, u"s"_s);
            } else if (c == u'\t') {
                flush();
                xml.writeEmptyElement(TextNs, u"tab"_s);
            } else if (c == u'\n') {
                flush();
                xml.writeEmptyElement(TextNs, u"line-break"_s);
            } else if (c >= u' ') {
                plain += c;
            }
        }
        flush();
        if (styled)
            xml.writeEndElement();
    }
}

void textStyle(QXmlStreamWriter &xml, const QString &name, bool bold, bool italic)
{
    xml.writeStartElement(StyleNs, u"style"_s);
    xml.writeAttribute(StyleNs, u"name"_s, name);
    xml.writeAttribute(StyleNs, u"family"_s, u"text"_s);
    xml.writeEmptyElement(StyleNs, u"text-properties"_s);
    if (bold)
        xml.writeAttribute(FoNs, u"font-weight"_s, u"bold"_s);
    if (italic)
        xml.writeAttribute(FoNs, u"font-style"_s, u"italic"_s);
    xml.writeEndElement();
}

void headingStyle(QXmlStreamWriter &xml, const QString &name, const QString &size, const QString &before)
{
    xml.writeStartElement(StyleNs, u"style"_s);
    xml.writeAttribute(StyleNs, u"name"_s, name);
    xml.writeAttribute(StyleNs, u"family"_s, u"paragraph"_s);
    xml.writeEmptyElement(StyleNs, u"paragraph-properties"_s);
    xml.writeAttribute(FoNs, u"margin-top"_s, before);
    xml.writeAttribute(FoNs, u"margin-bottom"_s, u"0.3cm"_s);
    xml.writeEmptyElement(StyleNs, u"text-properties"_s);
    xml.writeAttribute(FoNs, u"font-size"_s, size);
    xml.writeEndElement();
}

QByteArray content(const Text &text)
{
    QByteArray data;
    QXmlStreamWriter xml(&data);
    xml.writeStartDocument();
    xml.writeNamespace(OfficeNs, u"office"_s);
    xml.writeNamespace(TextNs, u"text"_s);
    xml.writeNamespace(StyleNs, u"style"_s);
    xml.writeNamespace(FoNs, u"fo"_s);
    xml.writeStartElement(OfficeNs, u"document-content"_s);
    xml.writeAttribute(OfficeNs, u"version"_s, u"1.3"_s);

    xml.writeStartElement(OfficeNs, u"automatic-styles"_s);
    textStyle(xml, u"T1"_s, true, false);
    textStyle(xml, u"T2"_s, false, true);
    textStyle(xml, u"T3"_s, true, true);
    headingStyle(xml, u"H1"_s, u"24pt"_s, u"0cm"_s);
    headingStyle(xml, u"H2"_s, u"16pt"_s, u"0.7cm"_s);
    xml.writeEndElement();

    xml.writeStartElement(OfficeNs, u"body"_s);
    xml.writeStartElement(OfficeNs, u"text"_s);
    bool inList = false;
    for (const Block &block : text.blocks) {
        const bool item = block.kind == Block::Item;
        if (inList && !item) {
            xml.writeEndElement();
            inList = false;
        } else if (!inList && item) {
            xml.writeStartElement(TextNs, u"list"_s);
            inList = true;
        }
        if (item)
            xml.writeStartElement(TextNs, u"list-item"_s);
        if (block.kind == Block::Title || block.kind == Block::Heading) {
            const bool title = block.kind == Block::Title;
            xml.writeStartElement(TextNs, u"h"_s);
            xml.writeAttribute(TextNs, u"style-name"_s, title ? u"H1"_s : u"H2"_s);
            xml.writeAttribute(TextNs, u"outline-level"_s, title ? u"1"_s : u"2"_s);
        } else {
            xml.writeStartElement(TextNs, u"p"_s);
        }
        paragraph(xml, block);
        xml.writeEndElement();
        if (item)
            xml.writeEndElement();
    }
    if (inList)
        xml.writeEndElement();
    xml.writeEndDocument();
    return data;
}

}

bool read(const QString &path, Text &text)
{
    const auto entries = Zip::unzip(path, { u"mimetype"_s, u"content.xml"_s, u"meta.xml"_s });
    if (entries.value(u"mimetype"_s) != MimeType || !entries.contains(u"content.xml"_s))
        return false;
    text = {};
    text.ours = entries.value(u"meta.xml"_s).contains("<meta:generator>Nashi</meta:generator>");
    Reader(entries.value(u"content.xml"_s), text).run();
    return true;
}

bool write(const QString &path, const Text &text)
{
    const QByteArray meta = QString(u"<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
        "<office:document-meta xmlns:office=\"%1\" xmlns:meta=\"%2\" office:version=\"1.3\">"
        "<office:meta><meta:generator>Nashi</meta:generator></office:meta></office:document-meta>"_s)
        .arg(OfficeNs, MetaNs).toUtf8();
    const QByteArray manifest = QString(u"<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
        "<manifest:manifest xmlns:manifest=\"%1\" manifest:version=\"1.3\">"
        "<manifest:file-entry manifest:full-path=\"/\" manifest:media-type=\"%2\"/>"
        "<manifest:file-entry manifest:full-path=\"content.xml\" manifest:media-type=\"text/xml\"/>"
        "<manifest:file-entry manifest:full-path=\"meta.xml\" manifest:media-type=\"text/xml\"/>"
        "</manifest:manifest>"_s)
        .arg(ManifestNs, QString::fromLatin1(MimeType)).toUtf8();
    const QByteArray zip = Zip::zipped({ { "mimetype", MimeType }, { "content.xml", content(text) },
                                         { "meta.xml", meta }, { "META-INF/manifest.xml", manifest } });
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(zip) == zip.size() && file.commit();
}

}
