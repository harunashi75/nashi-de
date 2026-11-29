#include "taskmanager.h"

#include <QVariantMap>

TaskManager::TaskManager(QObject *parent)
    : QObject(parent)
{
}

QVariantList TaskManager::windows() const
{
    return m_windows;
}

void TaskManager::updateWindows()
{
    // La synchronisation est déclenchée par le pont KWin.
}

void TaskManager::setWindows(const QVariantList &windows)
{
    m_windows = windows;

    emit windowsChanged();
}

void TaskManager::toggleWindow(
    const QString &internalId
)
{
    // Affiche la fenêtre au premier plan (la restaure si elle est
    // réduite), comme le faisait le lanceur de fenêtres de KWin.
    restoreWindow(internalId);
}

void TaskManager::minimizeWindow(
    const QString &internalId
)
{
    if (!internalId.isEmpty())
        emit windowCommandRequested(QStringLiteral("minimize"), internalId);
}

void TaskManager::restoreWindow(
    const QString &internalId
)
{
    if (!internalId.isEmpty())
        emit windowCommandRequested(QStringLiteral("restore"), internalId);
}

void TaskManager::closeWindow(
    const QString &internalId
)
{
    if (!internalId.isEmpty())
        emit windowCommandRequested(QStringLiteral("close"), internalId);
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