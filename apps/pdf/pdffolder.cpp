#include "pdffolder.h"

#include <QDir>
#include <QVariantMap>

QVariantList PdfFolder::entries(const QUrl &folder, const QString &filter)
{
    QVariantList result;
    const QString local = folder.toLocalFile();
    // QDir("") désignerait le dossier courant
    if (local.isEmpty())
        return result;

    const auto found = QDir(local).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot,
        QDir::DirsFirst | QDir::Name | QDir::IgnoreCase | QDir::LocaleAware);
    for (const QFileInfo &info : found) {
        const QString name = info.fileName();
        if (!info.isDir() && !(info.isFile() && name.endsWith(QLatin1String(".pdf"), Qt::CaseInsensitive)))
            continue;
        if (!name.contains(filter, Qt::CaseInsensitive))
            continue;
        result.append(QVariantMap {
            { QStringLiteral("name"), name },
            { QStringLiteral("url"), QUrl::fromLocalFile(info.absoluteFilePath()) },
            { QStringLiteral("isDir"), info.isDir() },
        });
    }
    return result;
}

QString PdfFolder::path(const QUrl &folder)
{
    return folder.toLocalFile();
}

QUrl PdfFolder::parentFolder(const QUrl &folder)
{
    QDir directory(folder.toLocalFile());
    directory.cdUp();
    return QUrl::fromLocalFile(directory.absolutePath());
}
