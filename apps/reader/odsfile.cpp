#include "odsfile.h"

#include "zipfile.h"

#include <QFile>
#include <QHash>
#include <QSaveFile>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>


using namespace Qt::StringLiterals;

namespace Ods {

namespace {

const QString OfficeNs = u"urn:oasis:names:tc:opendocument:xmlns:office:1.0"_s;
const QString TableNs = u"urn:oasis:names:tc:opendocument:xmlns:table:1.0"_s;
const QString TextNs = u"urn:oasis:names:tc:opendocument:xmlns:text:1.0"_s;
const QString StyleNs = u"urn:oasis:names:tc:opendocument:xmlns:style:1.0"_s;
const QString FoNs = u"urn:oasis:names:tc:opendocument:xmlns:xsl-fo-compatible:1.0"_s;
const QString MetaNs = u"urn:oasis:names:tc:opendocument:xmlns:meta:1.0"_s;
const QString ManifestNs = u"urn:oasis:names:tc:opendocument:xmlns:manifest:1.0"_s;
const QString OfNs = u"urn:oasis:names:tc:opendocument:xmlns:of:1.2"_s;
const QByteArray MimeType = "application/vnd.oasis.opendocument.spreadsheet";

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
    const auto entries = Zip::unzip(path, { u"mimetype"_s, u"content.xml"_s, u"meta.xml"_s });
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
    const QByteArray zip = Zip::zipped({ { "mimetype", MimeType }, { "content.xml", content(sheet, name) },
                                    { "meta.xml", meta }, { "META-INF/manifest.xml", manifest } });
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(zip) == zip.size() && file.commit();
}

}
