#include "taskmanager.h"

#include <QDBusConnection>
#include <QDBusError>
#include <QDebug>
#include <QVariantMap>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonParseError>

TaskManager::TaskManager(QObject *parent)
    : QObject(parent)
{
    QDBusConnection bus =
        QDBusConnection::sessionBus();

    if (!bus.registerService(
            QStringLiteral("org.nashi.Desktop")))
    {
        qWarning()
            << "Nashi TaskManager: impossible d'enregistrer"
            << "le service D-Bus org.nashi.Desktop:"
            << bus.lastError().message();
    }

    if (!bus.registerObject(
            QStringLiteral("/TaskManager"),
            this,
            QDBusConnection::ExportAllSlots))
    {
        qWarning()
            << "Nashi TaskManager: impossible d'exporter"
            << "/TaskManager:"
            << bus.lastError().message();
    }
}

QVariantList TaskManager::windows() const
{
    return m_windows;
}

void TaskManager::updateWindows()
{
    // La synchronisation est maintenant déclenchée
    // par le bridge KWin.
}

void TaskManager::sendWindowCommand(
    const QString &action,
    const QString &internalId
)
{
    if (
        action.isEmpty()
        || internalId.isEmpty()
    ) {
        return;
    }

    m_pendingWindowCommand =
        action
        + QStringLiteral("|")
        + internalId;

    qDebug()
        << "Nashi TaskManager:"
        << "commande fenêtre envoyée:"
        << m_pendingWindowCommand;

    // Le script KWin réagit au raccourci et vient chercher la commande
    // par takeWindowCommand().
    QDBusMessage message = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.kglobalaccel"),
        QStringLiteral("/component/kwin"),
        QStringLiteral("org.kde.kglobalaccel.Component"),
        QStringLiteral("invokeShortcut")
    );

    message << QStringLiteral("Nashi Window Command");

    callAsync(message, QStringLiteral("KGlobalAccel indisponible:"));
}

void TaskManager::callAsync(
    const QDBusMessage &message,
    const QString &failure
)
{
    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::sessionBus().asyncCall(message),
        this
    );

    connect(
        watcher,
        &QDBusPendingCallWatcher::finished,
        this,
        [watcher, failure]()
        {
            watcher->deleteLater();

            if (watcher->isError()) {
                qWarning()
                    << "Nashi TaskManager:"
                    << failure
                    << watcher->error().message();
            }
        }
    );
}


QString TaskManager::takeWindowCommand()
{
    const QString command =
        m_pendingWindowCommand;

    m_pendingWindowCommand.clear();

    return command;
}

void TaskManager::updateWindowsSnapshot(
    const QString &json
)
{
    QJsonParseError parseError;

    const QJsonDocument document =
        QJsonDocument::fromJson(
            json.toUtf8(),
            &parseError
        );

    if (
        parseError.error !=
        QJsonParseError::NoError
    ) {
        qWarning()
            << "Nashi TaskManager:"
            << "snapshot KWin JSON invalide:"
            << parseError.errorString();

        return;
    }

    if (!document.isArray())
    {
        qWarning()
            << "Nashi TaskManager:"
            << "le snapshot KWin n'est pas un tableau";

        return;
    }

    const QJsonArray array =
        document.array();

    QVariantList newWindows;
    newWindows.reserve(array.size());

    for (const QJsonValue &value : array)
    {
        if (!value.isObject())
            continue;

        const QJsonObject object =
            value.toObject();

        QVariantMap window;

        window.insert(
            QStringLiteral("internalId"),
            object.value(
                QStringLiteral("internalId")
            ).toString()
        );

        window.insert(
            QStringLiteral("desktopFileName"),
            object.value(
                QStringLiteral("desktopFileName")
            ).toString()
        );

        window.insert(
            QStringLiteral("resourceClass"),
            object.value(
                QStringLiteral("resourceClass")
            ).toString()
        );

        window.insert(
            QStringLiteral("title"),
            object.value(
                QStringLiteral("title")
            ).toString()
        );

        window.insert(
            QStringLiteral("pid"),
            object.value(
                QStringLiteral("pid")
            ).toString()
        );

        window.insert(
            QStringLiteral("active"),
            object.value(
                QStringLiteral("active")
            ).toBool()
        );

        window.insert(
            QStringLiteral("minimized"),
            object.value(
                QStringLiteral("minimized")
            ).toBool()
        );

        newWindows.append(window);
    }

    m_windows = newWindows;

    emit windowsChanged();
}

void TaskManager::toggleWindow(
    const QString &internalId
)
{
    if (internalId.isEmpty())
        return;

    QDBusMessage message = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.KWin"),
        QStringLiteral("/WindowsRunner"),
        QStringLiteral("org.kde.krunner1"),
        QStringLiteral("Run")
    );

    message
        << QStringLiteral("0_%1").arg(internalId)
        << QString();

    callAsync(message, QStringLiteral("WindowsRunner KWin indisponible:"));
}

void TaskManager::minimizeWindow(
    const QString &internalId
)
{
    if (internalId.isEmpty())
        return;

    sendWindowCommand(
        QStringLiteral("minimize"),
        internalId
    );
}

void TaskManager::restoreWindow(
    const QString &internalId
)
{
    if (internalId.isEmpty())
        return;

    sendWindowCommand(
        QStringLiteral("restore"),
        internalId
    );
}

void TaskManager::closeWindow(
    const QString &internalId
)
{
    if (internalId.isEmpty())
        return;

    sendWindowCommand(
        QStringLiteral("close"),
        internalId
    );
}

bool TaskManager::isAppRunning(
    const QString &desktopId
) const
{
    if (desktopId.isEmpty())
        return false;

    for (const QVariant &entry : m_windows)
    {
        const QVariantMap window =
            entry.toMap();

        const QString desktopFileName =
            window.value(
                QStringLiteral("desktopFileName")
            ).toString();

        const QString resourceClass =
            window.value(
                QStringLiteral("resourceClass")
            ).toString();

        if (desktopFileName.compare(
                desktopId,
                Qt::CaseInsensitive
            ) == 0)
        {
            return true;
        }

        if (resourceClass.compare(
                desktopId,
                Qt::CaseInsensitive
            ) == 0)
        {
            return true;
        }
    }

    return false;
}

bool TaskManager::isAppActive(
    const QString &desktopId
) const
{
    if (desktopId.isEmpty())
        return false;

    for (const QVariant &entry : m_windows)
    {
        const QVariantMap window =
            entry.toMap();

        const QString desktopFileName =
            window.value(
                QStringLiteral("desktopFileName")
            ).toString();

        const QString resourceClass =
            window.value(
                QStringLiteral("resourceClass")
            ).toString();

        const bool matchesDesktopFile =
            desktopFileName.compare(
                desktopId,
                Qt::CaseInsensitive
            ) == 0;

        const bool matchesResourceClass =
            resourceClass.compare(
                desktopId,
                Qt::CaseInsensitive
            ) == 0;

        if (!matchesDesktopFile &&
            !matchesResourceClass)
        {
            continue;
        }

        if (
            window.value(
                QStringLiteral("active")
            ).toBool()
        ) {
            return true;
        }
    }

    return false;
}

QString TaskManager::windowForApp(
    const QString &desktopId
) const
{
    if (desktopId.isEmpty())
        return {};

    for (const QVariant &entry : m_windows)
    {
        const QVariantMap window =
            entry.toMap();

        const QString desktopFileName =
            window.value(
                QStringLiteral("desktopFileName")
            ).toString();

        const QString resourceClass =
            window.value(
                QStringLiteral("resourceClass")
            ).toString();

        const bool matchesDesktopFile =
            desktopFileName.compare(
                desktopId,
                Qt::CaseInsensitive
            ) == 0;

        const bool matchesResourceClass =
            resourceClass.compare(
                desktopId,
                Qt::CaseInsensitive
            ) == 0;

        if (!matchesDesktopFile &&
            !matchesResourceClass)
        {
            continue;
        }

        return window.value(
            QStringLiteral("internalId")
        ).toString();
    }

    return {};
}

QVariantList TaskManager::windowsForApp(
    const QString &desktopId
) const
{
    QVariantList result;

    if (desktopId.isEmpty())
        return result;

    for (const QVariant &entry : m_windows)
    {
        const QVariantMap window =
            entry.toMap();

        const QString desktopFileName =
            window.value(
                QStringLiteral("desktopFileName")
            ).toString();

        const QString resourceClass =
            window.value(
                QStringLiteral("resourceClass")
            ).toString();

        const bool matchesDesktopFile =
            desktopFileName.compare(
                desktopId,
                Qt::CaseInsensitive
            ) == 0;

        const bool matchesResourceClass =
            resourceClass.compare(
                desktopId,
                Qt::CaseInsensitive
            ) == 0;

        if (!matchesDesktopFile &&
            !matchesResourceClass)
        {
            continue;
        }

        result.append(window);
    }

    return result;
}