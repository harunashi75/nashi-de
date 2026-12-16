#pragma once

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

// Le zip des fichiers OpenDocument (.ods, .odt)
namespace Zip {

// Les entrées voulues du zip, par leur nom
QHash<QString, QByteArray> unzip(const QString &path, const QStringList &wanted);

// Un zip que LibreOffice accepte ; « mimetype » d'abord et sans compression
QByteArray zipped(const QList<std::pair<QByteArray, QByteArray>> &entries);

}
