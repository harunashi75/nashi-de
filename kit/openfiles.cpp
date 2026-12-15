#include "openfiles.h"

#include "openstate.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QUrl>

namespace {

// Assez pour une liste de lecture, sans écrire des milliers de chemins
constexpr int MaxItems = 200;

QString program()
{
    return QFileInfo(QCoreApplication::applicationFilePath()).fileName();
}

}

OpenFiles::OpenFiles(QObject *parent) : QObject(parent)
{
    connect(qApp, &QCoreApplication::aboutToQuit, this,
        [] { QFile::remove(Nashi::OpenState::path(QCoreApplication::applicationPid())); });
}

void OpenFiles::set(const QVariantList &items)
{
    Nashi::OpenState::write(QCoreApplication::applicationPid(), program(), arguments(items));
}

QStringList OpenFiles::arguments(const QVariantList &items)
{
    QStringList result;
    for (const QVariant &item : items) {
        const QString text = item.typeId() == QMetaType::QUrl ? item.toUrl().toString(QUrl::FullyEncoded)
                                                               : item.toString();
        if (text.isEmpty())
            continue;
        if (text.startsWith(u'/')) {
            result.append(text);
        } else {
            const QUrl url(text);
            result.append(url.isLocalFile() ? url.toLocalFile() : url.toString(QUrl::RemovePassword));
        }
        if (result.size() == MaxItems)
            break;
    }
    return result;
}
