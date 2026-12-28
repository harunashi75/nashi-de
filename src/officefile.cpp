#include "officefile.h"

#include <QDir>
#include <QFile>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace OfficeFile
{

QString program()
{
    const QString native = QStandardPaths::findExecutable(u"libreoffice"_s);
    return native.isEmpty() ? QStandardPaths::findExecutable(u"org.libreoffice.LibreOffice"_s) : native;
}

QString cleanName(const QString &name)
{
    QString text = name.simplified();
    text.replace(u'/', u'-');
    while (text.startsWith(u'.'))
        text.remove(0, 1);
    return text.left(80).trimmed();
}

QString create(const QString &folder, const QString &name, const QString &suffix)
{
    if (!QDir().mkpath(folder))
        return {};
    for (int i = 1; i < 1000; ++i) {
        const QString base = i == 1 ? name : u"%1 %2"_s.arg(name).arg(i);
        QFile file(QDir(folder).filePath(base + u'.' + suffix));
        // NewOnly : échoue si le fichier existe
        if (file.open(QIODevice::WriteOnly | QIODevice::NewOnly))
            return file.fileName();
        if (!file.exists())
            return {};
    }
    return {};
}

}
