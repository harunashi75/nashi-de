#pragma once

// Partagé entre les morceaux de FileActions

#include "filelocation.h"

#include <KSharedConfig>

#include <QList>
#include <QSet>
#include <QUrl>

inline KSharedConfig::Ptr filesConfig()
{
    return KSharedConfig::openConfig(QStringLiteral("nashifilesrc"), KConfig::SimpleConfig);
}

// Des fichiers, chacun une fois ; vide si l'un d'eux n'en est pas un
inline QList<QUrl> fileSources(const QList<QUrl> &urls, bool localOnly = false)
{
    QList<QUrl> sources;
    QSet<QUrl> seen;
    for (const QUrl &url : urls) {
        if (!isFileLocation(url) || (localOnly && !url.isLocalFile()))
            return {};
        if (!seen.contains(url)) {
            seen.insert(url);
            sources.append(url);
        }
    }
    return sources;
}
