#include "windowbridgelogic.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QStringList>
#include <QRect>
#include <QSize>
#include <QUuid>
#include <QVariantMap>

namespace WindowBridge
{
bool isKnownAction(const QString &action)
{
    return action == QLatin1String("minimize")
        || action == QLatin1String("restore")
        || action == QLatin1String("close")
        || action == QLatin1String("carry")
        || action == QLatin1String("maximize")
        || action == QLatin1String("bare")
        || action == QLatin1String("release");
}

bool isWindowId(const QString &id)
{
    return !QUuid::fromString(id).isNull();
}

std::optional<Command> makeCommand(
    const QString &action, const QString &window, const QString &desktop)
{
    // Le clavier de la barre « Demande » : pas de fenêtre désignée, et
    // `desktop` porte le nom de l'écran
    if (action == QLatin1String("ask") || action == QLatin1String("rest") || action == QLatin1String("askDone")) {
        if (!window.isEmpty())
            return std::nullopt;
        return Command { action, window, desktop };
    }

    // Redemande un instantané, passe d'un espace à l'autre, ou dit si Spatial
    // place les fenêtres neuves
    static const QStringList alone { QStringLiteral("sync"), QStringLiteral("spaces"),
        QStringLiteral("spatialOn"), QStringLiteral("spatialOff"),
        QStringLiteral("spaceLeft"), QStringLiteral("spaceRight"),
        QStringLiteral("carryLeft"), QStringLiteral("carryRight") };
    if (alone.contains(action)) {
        if (!window.isEmpty() || !desktop.isEmpty())
            return std::nullopt;
        return Command { action, window, desktop };
    }

    if (!isKnownAction(action) || !isWindowId(window))
        return std::nullopt;

    if (action != QLatin1String("carry") && !desktop.isEmpty())
        return std::nullopt;

    return Command { action, window, desktop };
}

std::optional<Command> makePlacement(const QString &window, const QRect &rect)
{
    if (!isWindowId(window) || rect.isEmpty())
        return std::nullopt;

    return Command { QStringLiteral("place"), window, QString(), rect };
}

QByteArray encodeCommands(const QList<Command> &commands)
{
    QJsonArray array;

    for (const Command &command : commands) {
        QJsonObject object {
            { QStringLiteral("action"), command.action },
            { QStringLiteral("window"), command.window },
        };
        if (!command.desktop.isEmpty())
            object.insert(QStringLiteral("desktop"), command.desktop);
        if (!command.rect.isEmpty()) {
            object.insert(QStringLiteral("x"), command.rect.x());
            object.insert(QStringLiteral("y"), command.rect.y());
            object.insert(QStringLiteral("width"), command.rect.width());
            object.insert(QStringLiteral("height"), command.rect.height());
        }
        array.append(object);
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

        QStringList desktops;
        for (const auto &desktop : object.value(QStringLiteral("desktops")).toArray()) {
            if (desktop.isString() && !desktop.toString().isEmpty())
                desktops.append(desktop.toString());
        }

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
            { QStringLiteral("desktops"), desktops },
            { QStringLiteral("x"), object.value(QStringLiteral("x")).toDouble() },
            { QStringLiteral("y"), object.value(QStringLiteral("y")).toDouble() },
            { QStringLiteral("width"), object.value(QStringLiteral("width")).toDouble() },
            { QStringLiteral("height"), object.value(QStringLiteral("height")).toDouble() },
            { QStringLiteral("minimized"),
              object.value(QStringLiteral("minimized")).toBool() },
            { QStringLiteral("screen"), object.value(QStringLiteral("screen")).toString() },
            { QStringLiteral("area"), QRect(
                object.value(QStringLiteral("areaX")).toInt(),
                object.value(QStringLiteral("areaY")).toInt(),
                object.value(QStringLiteral("areaWidth")).toInt(),
                object.value(QStringLiteral("areaHeight")).toInt()) },
            { QStringLiteral("minimum"), QSize(
                object.value(QStringLiteral("minWidth")).toInt(),
                object.value(QStringLiteral("minHeight")).toInt()) },
            { QStringLiteral("tileable"), object.value(QStringLiteral("tileable")).toBool() },
            { QStringLiteral("fullScreen"), object.value(QStringLiteral("fullScreen")).toBool() },
            { QStringLiteral("maximized"), object.value(QStringLiteral("maximized")).toBool() },
            { QStringLiteral("noBorder"), object.value(QStringLiteral("noBorder")).toBool() },
        });
    }

    return windows;
}
}
