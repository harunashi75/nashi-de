#include "zipfile.h"

#include <QFile>

#include <archive.h>
#include <archive_entry.h>

namespace Zip {

namespace {

// Un fichier piégé peut gonfler sans fin
constexpr qint64 MaxContent = 32 * 1024 * 1024;

}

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

static quint32 crc32(const QByteArray &data)
{
    quint32 crc = 0xffffffff;
    for (const char byte : data) {
        crc ^= quint8(byte);
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xedb88320 & (0 - (crc & 1)));
    }
    return ~crc;
}

static void little(QByteArray &out, quint32 value, int bytes)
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


}
