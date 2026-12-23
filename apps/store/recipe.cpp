#include "recipe.h"

#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStringDecoder>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
// Au-delà, un fichier se compare mais ne se montre pas
constexpr qint64 longestText = 256 * 1024;

QByteArray hashOf(const QByteArray &data)
{
    return QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex();
}

Recipe::File readFile(const QFileInfo &info)
{
    Recipe::File result;
    // Un lien ne se suit pas, un tube ne s'ouvre pas : l'archive vient d'ailleurs
    if (info.isSymLink() || !info.isFile()) {
        result.text = info.isSymLink() ? u"-> "_s + info.readSymLink() : u"?"_s;
        result.hash = hashOf("special " + result.text.toUtf8());
        result.readable = true;
        return result;
    }
    QFile file(info.filePath());
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!file.open(QIODevice::ReadOnly) || !hash.addData(&file))
        return result;
    result.hash = hash.result().toHex();
    if (file.size() <= longestText && file.seek(0)) {
        const QByteArray data = file.readAll();
        QStringDecoder decoder(QStringDecoder::Utf8);
        const QString text = decoder(data);
        if (!decoder.hasError() && !data.contains('\0')) {
            result.text = text;
            result.readable = true;
        }
    }
    return result;
}
}

QByteArray Recipe::fingerprint() const
{
    if (files.isEmpty())
        return {};
    QCryptographicHash hash(QCryptographicHash::Sha256);
    for (auto it = files.cbegin(); it != files.cend(); ++it) {
        const QByteArray name = it.key().toUtf8();
        hash.addData(QByteArray::number(name.size()) + ' ' + name + ' ' + it->hash + '\n');
    }
    return hash.result().toHex();
}

Recipe Recipe::read(const QString &folder)
{
    Recipe recipe;
    if (QFileInfo(folder).isSymLink())
        return recipe;
    const QDir dir(folder);
    // Sans suivre les liens
    QDirIterator it(folder, QDir::Files | QDir::Dirs | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QFileInfo info = it.nextFileInfo();
        const QString name = dir.relativeFilePath(info.filePath());
        if ((info.isDir() && !info.isSymLink()) || name == ".SRCINFO"_L1)
            continue;
        const File file = readFile(info);
        // Un fichier qu'on ne peut pas lire ne peut pas être approuvé
        if (file.hash.isEmpty())
            return {};
        recipe.files.insert(name, file);
    }
    return recipe;
}

RecipeChange RecipeChange::between(const QString &base, const Recipe &before, const Recipe &after)
{
    RecipeChange change;
    change.base = base;
    change.known = !before.isEmpty();
    change.fingerprint = after.fingerprint();
    QMap<QString, bool> names;
    for (auto it = after.files.cbegin(); it != after.files.cend(); ++it)
        names.insert(it.key(), true);
    for (auto it = before.files.cbegin(); it != before.files.cend(); ++it)
        names.insert(it.key(), true);
    for (auto it = names.cbegin(); it != names.cend(); ++it) {
        const bool was = before.files.contains(it.key());
        const bool is = after.files.contains(it.key());
        const Recipe::File old = before.files.value(it.key());
        const Recipe::File now = after.files.value(it.key());
        if (was && is && old.hash == now.hash)
            continue;
        File file;
        file.name = it.key();
        file.status = !was ? File::Added : !is ? File::Removed : File::Changed;
        file.readable = (!was || old.readable) && (!is || now.readable);
        if (file.readable)
            file.lines = StoreLogic::lineDiff(old.text, now.text);
        change.files.append(file);
    }
    // Le PKGBUILD d'abord
    std::stable_partition(change.files.begin(), change.files.end(),
                          [](const File &file) { return file.name == "PKGBUILD"_L1; });
    return change;
}

Recipe RecipeBook::load(const QString &base) const
{
    Recipe recipe;
    QFile file(path(base));
    if (!file.open(QIODevice::ReadOnly))
        return recipe;
    const QJsonObject files = QJsonDocument::fromJson(file.readAll()).object().value("files"_L1).toObject();
    for (auto it = files.constBegin(); it != files.constEnd(); ++it) {
        const QJsonObject entry = it->toObject();
        recipe.files.insert(it.key(), { entry.value("hash"_L1).toString().toLatin1(), entry.value("text"_L1).toString(),
                                        entry.value("readable"_L1).toBool() });
    }
    return recipe;
}

bool RecipeBook::save(const QString &base, const Recipe &recipe) const
{
    QJsonObject files;
    for (auto it = recipe.files.cbegin(); it != recipe.files.cend(); ++it) {
        files.insert(it.key(), QJsonObject { { u"hash"_s, QString::fromLatin1(it->hash) }, { u"text"_s, it->text },
                                             { u"readable"_s, it->readable } });
    }
    QSaveFile file(path(base));
    if (!QDir().mkpath(m_folder) || !file.open(QIODevice::WriteOnly))
        return false;
    file.write(QJsonDocument(QJsonObject { { u"files"_s, files } }).toJson(QJsonDocument::Compact));
    return file.commit();
}
