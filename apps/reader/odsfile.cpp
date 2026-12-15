#include "odsfile.h"

#include <QFile>
#include <QHash>
#include <QSaveFile>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

#include <archive.h>
#include <archive_entry.h>

using namespace Qt::StringLiterals;

namespace Ods {

namespace {

// Un fichier piégé peut gonfler sans fin
constexpr qint64 MaxContent = 32 * 1024 * 1024;

const QString OfficeNs = u"urn:oasis:names:tc:opendocument:xmlns:office:1.0"_s;
const QString TableNs = u"urn:oasis:names:tc:opendocument:xmlns:table:1.0"_s;
const QString TextNs = u"urn:oasis:names:tc:opendocument:xmlns:text:1.0"_s;
const QString StyleNs = u"urn:oasis:names:tc:opendocument:xmlns:style:1.0"_s;
const QString FoNs = u"urn:oasis:names:tc:opendocument:xmlns:xsl-fo-compatible:1.0"_s;
const QString MetaNs = u"urn:oasis:names:tc:opendocument:xmlns:meta:1.0"_s;
const QString ManifestNs = u"urn:oasis:names:tc:opendocument:xmlns:manifest:1.0"_s;
const QString OfNs = u"urn:oasis:names:tc:opendocument:xmlns:of:1.2"_s;
const QByteArray MimeType = "application/vnd.oasis.opendocument.spreadsheet";

// Les entrées voulues du zip, par leur nom
QHash<QString, QByteArray> unzip(const QString &path, const QStringList &wanted)
{
    QHash<QString, QByteArray> found;
    archive *zip = archive_read_new();
    archive_read_support_format_zip(zip);
    if (archive_read_open_filename(zip, QFile::encodeName(path).constData(), 65536) == ARCHIVE_OK) {
        archive_entry *entry = nullptr;
        while (archive_read_next_header(zip, &entry) == ARCHIVE_OK) {
            const QString name = QString::fromUtf8(archive_entry_pathname_utf8(entry));
            if (!wanted.contains(name))
                continue;
            QByteArray data;
            char buffer[65536];
            la_ssize_t size;
            while ((size = archive_read_data(zip, buffer, sizeof buffer)) > 0 && data.size() <= MaxContent)
                data.append(buffer, size);
            if (size == 0 && data.size() <= MaxContent)
                found.insert(name, data);
        }
    }
    archive_read_free(zip);
    return found;
}

quint32 crc32(const QByteArray &data)
{
    quint32 crc = 0xffffffff;
    for (const char byte : data) {
        crc ^= quint8(byte);
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xedb88320 & (0 - (crc & 1)));
    }
    return ~crc;
}

void little(QByteArray &out, quint32 value, int bytes)
{
    for (int i = 0; i < bytes; ++i)
        out.append(i < 4 ? char(value >> (8 * i)) : char(0));
}

// Le zip est écrit ici : LibreOffice refuse celui que libarchive produit au
// fil de l'eau. « mimetype » d'abord et sans compression : c'est à lui qu'on
// reconnaît le format
QByteArray zipped(const QList<std::pair<QByteArray, QByteArray>> &entries)
{
    QByteArray result, directory;
    for (const auto &[name, data] : entries) {
        const bool stored = name == "mimetype";
        // qCompress : 4 octets de taille, 2 d'en-tête zlib, puis le flux
        // deflate et 4 octets de contrôle
        const QByteArray body = stored ? data : qCompress(data).mid(6).chopped(4);
        QByteArray common;
        little(common, 20, 2);                 // version pour lire
        little(common, 0x0800, 2);             // noms en UTF-8
        little(common, stored ? 0 : 8, 2);     // méthode
        little(common, 0, 2);                  // heure
        little(common, 0x0021, 2);             // date : 1er janvier 1980
        little(common, crc32(data), 4);
        little(common, quint32(body.size()), 4);
        little(common, quint32(data.size()), 4);
        little(common, quint32(name.size()), 2);
        little(common, 0, 2);                  // champ en plus

        little(directory, 0x02014b50, 4);
        little(directory, 20, 2);              // version qui a écrit
        directory += common;
        little(directory, 0, 4);               // commentaire, disque
        little(directory, 0, 6);               // attributs
        little(directory, quint32(result.size()), 4);
        directory += name;

        little(result, 0x04034b50, 4);
        result += common + name + body;
    }
    const quint32 start = quint32(result.size());
    result += directory;
    little(result, 0x06054b50, 4);
    little(result, 0, 4);
    little(result, quint32(entries.size()), 2);
    little(result, quint32(entries.size()), 2);
    little(result, quint32(directory.size()), 4);
    little(result, start, 4);
    little(result, 0, 2);
    return result;
}

struct Cell {
    QString text;
    QString formula;
};

// Le texte d'une case : ses paragraphes, sans les commentaires
Cell readCell(QXmlStreamReader &xml)
{
    const auto attributes = xml.attributes();
    const QString type = attributes.value(OfficeNs, u"value-type"_s).toString();
    const QString value = attributes.value(OfficeNs, u"value"_s).toString();
    Cell cell;
    cell.formula = attributes.value(TableNs, u"formula"_s).toString();
    QStringList paragraphs;
    int depth = 1;
    while (depth > 0 && !xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement()) {
            if (xml.name() == "annotation"_L1 || xml.namespaceUri().contains("drawing"_L1)) {
                xml.skipCurrentElement();
                continue;
            }
            ++depth;
            if (xml.namespaceUri() == TextNs) {
                if (xml.name() == "p"_L1)
                    paragraphs.append(QString());
                else if (!paragraphs.isEmpty() && xml.name() == "s"_L1)
                    paragraphs.last() += QString(qBound(1, xml.attributes().value(TextNs, u"c"_s).toInt(), 1000), u' ');
                else if (!paragraphs.isEmpty() && (xml.name() == "tab"_L1 || xml.name() == "line-break"_L1))
                    paragraphs.last() += u' ';
            }
        } else if (xml.isEndElement()) {
            --depth;
        } else if (xml.isCharacters() && !paragraphs.isEmpty() && depth > 1) {
            paragraphs.last() += xml.text();
        }
    }
    cell.text = paragraphs.join(u' ');
    // « 12,50 € » affiché : le nombre lui-même
    if (type == "float"_L1 && !Table::number(cell.text))
        cell.text = value;
    return cell;
}

void readContent(const QByteArray &data, Sheet &sheet)
{
    QXmlStreamReader xml(data);
    QList<QList<Cell>> rows;
    QList<Cell> row;
    int tables = 0, pendingRows = 0, pendingCells = 0, rowRepeat = 1;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement() && xml.namespaceUri() == TableNs) {
            if (xml.name() == "table"_L1) {
                if (++tables > 1) {
                    // Les autres feuilles : on ne les montre pas
                    sheet.ours = false;
                    break;
                }
            } else if (xml.name() == "table-row"_L1) {
                row.clear();
                pendingCells = 0;
                rowRepeat = qMax(1, xml.attributes().value(TableNs, u"number-rows-repeated"_s).toInt());
            } else if (xml.name() == "table-cell"_L1 || xml.name() == "covered-table-cell"_L1) {
                const int repeat = qMax(1, xml.attributes().value(TableNs, u"number-columns-repeated"_s).toInt());
                const Cell cell = readCell(xml);
                // Les cases vides en fin de ligne sont des millions : on ne les
                // compte que si quelque chose les suit
                if (cell.text.isEmpty() && cell.formula.isEmpty()) {
                    pendingCells = qMin(pendingCells + repeat, MaxColumns + 1);
                    continue;
                }
                if (row.size() + pendingCells + repeat > MaxColumns) {
                    sheet.complete = false;
                    continue;
                }
                row.resize(row.size() + pendingCells);
                pendingCells = 0;
                for (int i = 0; i < repeat; ++i)
                    row.append(cell);
            }
        } else if (xml.isEndElement() && xml.namespaceUri() == TableNs && xml.name() == "table-row"_L1) {
            if (row.isEmpty()) {
                pendingRows = qMin(pendingRows + rowRepeat, MaxRows + 1);
                continue;
            }
            if (rows.size() + pendingRows + rowRepeat > MaxRows + 1) {
                sheet.complete = false;
                break;
            }
            rows.resize(rows.size() + pendingRows);
            pendingRows = 0;
            for (int i = 0; i < rowRepeat; ++i)
                rows.append(row);
        }
    }
    if (xml.hasError())
        sheet.complete = false;
    if (rows.isEmpty())
        return;

    qsizetype width = 1;
    for (const auto &cells : std::as_const(rows))
        width = qMax(width, cells.size());
    for (qsizetype c = 0; c < width; ++c)
        sheet.columns.append(rows.first().value(c).text);
    const int count = int(rows.size()) - 1;
    for (int r = 0; r < count; ++r) {
        QStringList line;
        for (int c = 0; c < width; ++c) {
            const Cell cell = rows.at(r + 1).value(c);
            QString text = cell.text;
            if (!cell.formula.isEmpty()) {
                const QString ours = Table::fromOdf(cell.formula, r, c, count);
                if (ours.isEmpty())
                    sheet.ours = false; // on garde le résultat, pas le calcul
                else
                    text = ours;
            }
            line.append(text);
        }
        sheet.rows.append(line);
    }
}

QByteArray content(const Sheet &sheet, const QString &name)
{
    QByteArray data;
    QXmlStreamWriter xml(&data);
    xml.writeStartDocument();
    xml.writeNamespace(OfficeNs, u"office"_s);
    xml.writeNamespace(TableNs, u"table"_s);
    xml.writeNamespace(TextNs, u"text"_s);
    xml.writeNamespace(StyleNs, u"style"_s);
    xml.writeNamespace(FoNs, u"fo"_s);
    xml.writeNamespace(OfNs, u"of"_s);
    xml.writeStartElement(OfficeNs, u"document-content"_s);
    xml.writeAttribute(OfficeNs, u"version"_s, u"1.3"_s);

    xml.writeStartElement(OfficeNs, u"automatic-styles"_s);
    xml.writeStartElement(StyleNs, u"style"_s);
    xml.writeAttribute(StyleNs, u"name"_s, u"co1"_s);
    xml.writeAttribute(StyleNs, u"family"_s, u"table-column"_s);
    xml.writeEmptyElement(StyleNs, u"table-column-properties"_s);
    xml.writeAttribute(StyleNs, u"column-width"_s, u"5cm"_s);
    xml.writeEndElement();
    xml.writeStartElement(StyleNs, u"style"_s);
    xml.writeAttribute(StyleNs, u"name"_s, u"title"_s);
    xml.writeAttribute(StyleNs, u"family"_s, u"table-cell"_s);
    xml.writeEmptyElement(StyleNs, u"text-properties"_s);
    xml.writeAttribute(FoNs, u"font-weight"_s, u"bold"_s);
    xml.writeEndElement();
    xml.writeEndElement();

    xml.writeStartElement(OfficeNs, u"body"_s);
    xml.writeStartElement(OfficeNs, u"spreadsheet"_s);
    xml.writeStartElement(TableNs, u"table"_s);
    // Les noms de feuille refusent ces signes
    QString sheetName = name;
    for (const QChar forbidden : u"[]*?:/\\'"_s)
        sheetName.remove(forbidden);
    xml.writeAttribute(TableNs, u"name"_s, sheetName.isEmpty() ? u"1"_s : sheetName);
    xml.writeEmptyElement(TableNs, u"table-column"_s);
    xml.writeAttribute(TableNs, u"style-name"_s, u"co1"_s);
    xml.writeAttribute(TableNs, u"number-columns-repeated"_s, QString::number(qMax<qsizetype>(1, sheet.columns.size())));

    const auto paragraph = [&xml](const QString &text) {
        xml.writeStartElement(TextNs, u"p"_s);
        // Les espaces doublés et les tabulations ont leurs propres éléments
        QString plain;
        const auto flush = [&] {
            xml.writeCharacters(plain);
            plain.clear();
        };
        for (qsizetype i = 0; i < text.size(); ++i) {
            const QChar c = text.at(i);
            if (c == u' ' && (i == 0 || text.at(i - 1) == u' ')) {
                flush();
                xml.writeEmptyElement(TextNs, u"s"_s);
            } else if (c == u'\t') {
                flush();
                xml.writeEmptyElement(TextNs, u"tab"_s);
            } else if (c >= u' ') {
                plain += c;
            }
        }
        flush();
        xml.writeEndElement();
    };

    xml.writeStartElement(TableNs, u"table-row"_s);
    for (const QString &column : sheet.columns) {
        xml.writeStartElement(TableNs, u"table-cell"_s);
        xml.writeAttribute(TableNs, u"style-name"_s, u"title"_s);
        xml.writeAttribute(OfficeNs, u"value-type"_s, u"string"_s);
        paragraph(column);
        xml.writeEndElement();
    }
    xml.writeEndElement();

    Table::Evaluator cells(sheet.rows);
    for (int r = 0; r < sheet.rows.size(); ++r) {
        xml.writeStartElement(TableNs, u"table-row"_s);
        for (int c = 0; c < sheet.columns.size(); ++c) {
            const QString text = sheet.rows.at(r).value(c);
            xml.writeStartElement(TableNs, u"table-cell"_s);
            if (!text.isEmpty()) {
                const QString formula = Table::toOdf(text, r, c, int(sheet.rows.size()));
                const QString shown = formula.isEmpty() ? text : cells.shown(r, c);
                const auto number = Table::number(shown);
                // « 007 » reste un texte
                const bool numeric = number && !(shown.size() > 1 && shown.startsWith(u'0') && shown.at(1).isDigit());
                if (!formula.isEmpty())
                    xml.writeAttribute(TableNs, u"formula"_s, formula);
                xml.writeAttribute(OfficeNs, u"value-type"_s, numeric ? u"float"_s : u"string"_s);
                if (numeric)
                    xml.writeAttribute(OfficeNs, u"value"_s, QString::number(*number, 'g', 15));
                paragraph(shown);
            }
            xml.writeEndElement();
        }
        xml.writeEndElement();
    }
    xml.writeEndDocument();
    return data;
}

}

bool read(const QString &path, Sheet &sheet)
{
    const auto entries = unzip(path, { u"mimetype"_s, u"content.xml"_s, u"meta.xml"_s });
    if (entries.value(u"mimetype"_s) != MimeType || !entries.contains(u"content.xml"_s))
        return false;
    sheet = {};
    sheet.ours = entries.value(u"meta.xml"_s).contains("<meta:generator>Nashi</meta:generator>");
    readContent(entries.value(u"content.xml"_s), sheet);
    return true;
}

bool write(const QString &path, const Sheet &sheet, const QString &name)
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
    const QByteArray zip = zipped({ { "mimetype", MimeType }, { "content.xml", content(sheet, name) },
                                    { "meta.xml", meta }, { "META-INF/manifest.xml", manifest } });
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(zip) == zip.size() && file.commit();
}

}
