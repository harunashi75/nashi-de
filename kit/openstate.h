#pragma once

// Ce que montre une app Nashi en ce moment, pour que « reprendre » une activité
// rouvre ces fichiers-là et non ceux du lancement. Un petit fichier par
// processus dans le dossier d'exécution de l'utilisateur (il disparaît à la
// déconnexion) : l'app l'écrit (kit/openfiles.h), Nashi Core le lit.
//
// En-tête seul, sans Qt Gui ni QML.

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStringList>

#include <optional>

namespace Nashi::OpenState {

inline QString path(qint64 pid)
{
    const QString runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    return runtime.isEmpty() ? QString()
                             : runtime + QStringLiteral("/nashi-open/%1.json").arg(pid);
}

// « program » (nom de l'exécutable) évite de lire le fichier d'un autre
// processus qui aurait repris le même numéro
inline bool write(qint64 pid, const QString &program, const QStringList &arguments)
{
    const QString file = path(pid);
    if (file.isEmpty() || !QDir().mkpath(QFileInfo(file).path()))
        return false;
    QSaveFile out(file);
    if (!out.open(QIODevice::WriteOnly))
        return false;
    out.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    out.write(QJsonDocument(QJsonObject { { QStringLiteral("program"), program },
        { QStringLiteral("arguments"), QJsonArray::fromStringList(arguments) } }).toJson(QJsonDocument::Compact));
    return out.commit();
}

// Rien : l'app n'a rien dit, la ligne de commande fait foi. Une liste vide dit
// au contraire qu'elle ne montre aucun fichier
inline std::optional<QStringList> read(qint64 pid, const QString &program)
{
    QFile file(path(pid));
    if (!file.open(QIODevice::ReadOnly))
        return std::nullopt;
    const QJsonObject object = QJsonDocument::fromJson(file.readAll()).object();
    if (program.isEmpty() || object.value(QStringLiteral("program")).toString() != program)
        return std::nullopt;
    QStringList arguments;
    const QJsonArray array = object.value(QStringLiteral("arguments")).toArray();
    for (const QJsonValue &value : array)
        arguments.append(value.toString());
    return arguments;
}

}
