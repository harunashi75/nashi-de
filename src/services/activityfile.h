#pragma once

// Ce qui s'est passé sur le bureau, pour le résumé « Pendant ton absence »
// de l'écran de verrouillage. Le shell écrit, l'écran de verrouillage (un
// autre processus, chargé par KScreenLocker) lit : un petit fichier JSON
// dans le dossier d'exécution de l'utilisateur, qui disparaît à la
// déconnexion. Seuls le genre, le nom de l'application ou du fichier et
// l'heure y sont gardés, jamais le texte d'une notification.
//
// En-tête seul, sans Qt Gui ni QML : le module org.nashi.lock l'inclut aussi.

#include <QDir>
#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStringList>
#include <QVariantMap>

#include <algorithm>

namespace Nashi::Activity {

struct Entry {
    qint64 at = 0;      // millisecondes depuis l'époque
    QString kind;       // « notification » ou « download »
    QString name;       // application ou fichier
};

inline QString defaultPath()
{
    const QString runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    return runtime.isEmpty() ? QString() : runtime + QStringLiteral("/nashi-activity.json");
}

inline QList<Entry> read(const QString &path)
{
    QList<Entry> entries;
    QFile file(path);
    if (path.isEmpty() || !file.open(QIODevice::ReadOnly))
        return entries;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    for (const QJsonValue &value : document.array()) {
        const QJsonObject object = value.toObject();
        const QString kind = object.value(QStringLiteral("kind")).toString();
        if (kind.isEmpty())
            continue;
        entries.append({ qint64(object.value(QStringLiteral("at")).toDouble()), kind,
                         object.value(QStringLiteral("name")).toString() });
    }
    return entries;
}

// Ajoute une ligne et ne garde que les `keep` dernières
inline bool record(const QString &path, const QString &kind, const QString &name, qint64 now,
                   int keep = 60)
{
    if (path.isEmpty())
        return false;
    QList<Entry> entries = read(path);
    entries.append({ now, kind, name.left(120) });
    while (entries.size() > keep)
        entries.removeFirst();

    QJsonArray array;
    for (const Entry &entry : std::as_const(entries)) {
        array.append(QJsonObject { { QStringLiteral("at"), double(entry.at) },
                                   { QStringLiteral("kind"), entry.kind },
                                   { QStringLiteral("name"), entry.name } });
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    file.write(QJsonDocument(array).toJson(QJsonDocument::Compact));
    return file.commit();
}

// Depuis `since` : notifications (nombre et applications, les plus
// fréquentes d'abord) et fichiers téléchargés
inline QVariantMap summary(const QList<Entry> &entries, qint64 since)
{
    int notifications = 0;
    QHash<QString, int> perApp;
    QStringList downloads;
    for (const Entry &entry : entries) {
        if (entry.at < since)
            continue;
        if (entry.kind == QStringLiteral("notification")) {
            ++notifications;
            if (!entry.name.isEmpty())
                ++perApp[entry.name];
        } else if (entry.kind == QStringLiteral("download") && !downloads.contains(entry.name)) {
            downloads.append(entry.name);
        }
    }
    QStringList apps = perApp.keys();
    std::sort(apps.begin(), apps.end(), [&perApp](const QString &a, const QString &b) {
        return perApp[a] != perApp[b] ? perApp[a] > perApp[b] : a < b;
    });
    return { { QStringLiteral("notifications"), notifications },
             { QStringLiteral("apps"), apps },
             { QStringLiteral("downloads"), downloads } };
}

}
