#pragma once

#include <QDir>
#include <QFileInfo>
#include <QString>

// Les noms de fichiers que le Lecteur crée : tableaux et pages
namespace Filenames {

// Un nom de fichier libre : « Notes.ods », puis « Notes 2.ods »
inline QString freePath(const QDir &folder, const QString &name, const QString &suffix)
{
    QString path = folder.filePath(name + u'.' + suffix);
    for (int i = 2; QFileInfo::exists(path); ++i)
        path = folder.filePath(QStringLiteral("%1 %2.%3").arg(name).arg(i).arg(suffix));
    return path;
}

inline QString clean(const QString &name)
{
    QString text = name.simplified();
    text.replace(u'/', u'-');
    while (text.startsWith(u'.'))
        text.remove(0, 1);
    return text.left(80).trimmed();
}

}
