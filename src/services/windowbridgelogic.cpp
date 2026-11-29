#include "windowbridgelogic.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QUuid>
#include <QVariantMap>

namespace WindowBridge
{
bool isKnownAction(const QString &action)
{
    return action == QLatin1String("minimize")
        || action == QLatin1String("restore")
        || action == QLatin1String("close");
}

bool isWindowId(const QString &id)
{
    return !QUuid::fromString(id).isNull();
}

std::optional<Command> makeCommand(const QString &action, const QString &window)
{
    if (!isKnownAction(action) || !isWindowId(window))
        return std::nullopt;

    return Command { action, window };
}

QByteArray encodeCommands(const QList<Command> &commands)
{
    QJsonArray array;

    for (const Command &command : commands) {
        array.append(QJsonObject {
            { QStringLiteral("action"), command.action },
            { QStringLiteral("window"), command.window },
        });
    }

    return QJsonDocument(array).toJson(QJsonDocument::Compact);
}

std::optional<QVariantList> parseWindows(const QByteArray &json, QString *error)
{
    QJsonParseError parseError;

    const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        if (error)
            *error = parseError.errorString();
        return std::nullopt;
    }

    if (!document.isArray()) {
        if (error)
            *error = QStringLiteral("l'instantané n'est pas un tableau");
        return std::nullopt;
    }

    const QJsonArray array = document.array();

    QVariantList windows;
    windows.reserve(array.size());

    for (const QJsonValue &value : array) {
        if (!value.isObject())
            continue;

        const QJsonObject object = value.toObject();

        const QString internalId =
            object.value(QStringLiteral("internalId")).toString();

        // Sans identifiant valide, aucune commande ne pourrait viser
        // cette fenêtre
        if (!isWindowId(internalId))
            continue;

        windows.append(QVariantMap {
            { QStringLiteral("internalId"), internalId },
            { QStringLiteral("desktopFileName"),
              object.value(QStringLiteral("desktopFileName")).toString() },
            { QStringLiteral("resourceClass"),
              object.value(QStringLiteral("resourceClass")).toString() },
            { QStringLiteral("title"),
              object.value(QStringLiteral("title")).toString() },
            { QStringLiteral("pid"),
              object.value(QStringLiteral("pid")).toString() },
            { QStringLiteral("active"),
              object.value(QStringLiteral("active")).toBool() },
            { QStringLiteral("minimized"),
              object.value(QStringLiteral("minimized")).toBool() },
        });
    }

    return windows;
}
}
