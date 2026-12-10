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

// Une fenêtre appartient à l'application si son fichier .desktop ou
// sa classe de ressource correspond à l'identifiant (sans casse).
static bool belongsTo(const QVariantMap &window, const QString &desktopId)
{
    return window.value(QStringLiteral("desktopFileName")).toString()
               .compare(desktopId, Qt::CaseInsensitive) == 0
        || window.value(QStringLiteral("resourceClass")).toString()
               .compare(desktopId, Qt::CaseInsensitive) == 0;
}

QVariantList TaskManager::windowsForApp(
    const QString &desktopId
) const
{
    QVariantList result;

    if (desktopId.isEmpty())
        return result;

    for (const QVariant &entry : m_windows) {
        if (belongsTo(entry.toMap(), desktopId))
            result.append(entry);
    }

    return result;
}

int TaskManager::Count(const QString &desktopId) const
{
    return windowsForApp(desktopId).size();
}

int TaskManager::Close(const QString &desktopId)
{
    const QVariantList windows = windowsForApp(desktopId);
    for (const QVariant &entry : windows)
        closeWindow(entry.toMap().value(QStringLiteral("internalId")).toString());
    return windows.size();
}

void TaskManager::focusAsk(const QString &screen)
{
    emit askFocusRequested(QStringLiteral("ask"), screen);
}

void TaskManager::releaseAsk()
{
    emit askFocusRequested(QStringLiteral("askDone"), QString());
}

void TaskManager::moveWindow(const QString &internalId, const QString &desktop)
{
    if (!internalId.isEmpty() && !desktop.isEmpty())
        emit windowMoveRequested(internalId, desktop);
}

bool TaskManager::isAppRunning(
    const QString &desktopId
) const
{
    return !windowsForApp(desktopId).isEmpty();
}

bool TaskManager::isAppActive(
    const QString &desktopId
) const
{
    const QVariantList windows = windowsForApp(desktopId);

    for (const QVariant &entry : windows) {
        if (entry.toMap().value(QStringLiteral("active")).toBool())
            return true;
    }

    return false;
}

QString TaskManager::windowForApp(
    const QString &desktopId
) const
{
    const QVariantList windows = windowsForApp(desktopId);

    if (windows.isEmpty())
        return {};

    return windows.first().toMap()
        .value(QStringLiteral("internalId")).toString();
}
