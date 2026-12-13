#pragma once

#include <QDir>
#include <QUrl>

inline bool isNetworkLocation(const QUrl &url)
{
    return (url.scheme() == QStringLiteral("smb") || url.scheme() == QStringLiteral("sftp"))
        && url.isValid() && !url.host().isEmpty() && url.password().isEmpty()
        && !url.hasQuery() && !url.hasFragment();
}

inline bool isFileLocation(const QUrl &url)
{
    return isNetworkLocation(url) || (url.isLocalFile() && url.host().isEmpty()
        && !url.hasQuery() && !url.hasFragment() && QDir::isAbsolutePath(url.toLocalFile()));
}

inline QUrl fileChild(QUrl folder, const QString &name)
{
    QString path = folder.path(QUrl::FullyDecoded);
    if (!path.endsWith(QLatin1Char('/')))
        path += QLatin1Char('/');
    folder.setPath(path + name, QUrl::DecodedMode);
    return folder;
}
