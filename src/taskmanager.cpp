#include "taskmanager.h"

#include <QVariantMap>

#include <utility>

TaskManager::TaskManager(QObject *parent)
    : QObject(parent)
{
}

QVariantList TaskManager::windows() const
{
    return m_windows;
}

QString TaskManager::lastUsed(const QVariantList &windows, const QString &previous)
{
    QString last = previous;
    for (const QVariant &entry : windows) {
        const QVariantMap window = entry.toMap();
        if (!window.value(QStringLiteral("active")).toBool())
            continue;
        const QString app = window.value(QStringLiteral("desktopFileName")).toString();
        if (!app.startsWith(QLatin1String("nashi-desktop")) && app != QLatin1String("org.nashi.desktop"))
            last = window.value(QStringLiteral("internalId")).toString();
    }
    return last;
}

void TaskManager::setWindows(const QVariantList &windows)
{
    m_snapshot = windows;

    QHash<QString, int> opened;
    for (const QVariant &entry : windows) {
        const QString id = entry.toMap().value(QStringLiteral("internalId")).toString();
        const auto known = m_opened.constFind(id);
        opened.insert(id, known != m_opened.constEnd() ? *known : m_nextOpened++);
    }
    m_opened = opened;
    publish();
}

void TaskManager::setSpatialEnabled(bool enabled)
{
    if (m_spatialEnabled == enabled)
        return;

    m_spatialEnabled = enabled;
    emit spatialEnabledChanged();
}

void TaskManager::setSpatialStates(const QVariantMap &states)
{
    if (m_spatialStates == states)
        return;

    m_spatialStates = states;
    publish();
}

void TaskManager::publish()
{
    QVariantList windows;
    windows.reserve(m_snapshot.size());

    for (const QVariant &entry : std::as_const(m_snapshot)) {
        QVariantMap window = entry.toMap();
        const QString id = window.value(QStringLiteral("internalId")).toString();
        window.insert(QStringLiteral("opened"), m_opened.value(id));
        const auto state = m_spatialStates.constFind(id);

        if (state != m_spatialStates.constEnd()) {
            const QVariantMap spatial = state->toMap();
            window.insert(QStringLiteral("spatial"), spatial.value(QStringLiteral("state")));
            window.insert(QStringLiteral("spatialLocked"), spatial.value(QStringLiteral("locked")));
        }

        windows.append(window);
    }

    m_windows = windows;
    emit windowsChanged();
}

void TaskManager::toggleWindow(const QString &internalId)
{
    // Affiche la fenêtre au premier plan (la restaure si elle est
    // réduite), comme le faisait le lanceur de fenêtres de KWin.
    restoreWindow(internalId);
}

void TaskManager::minimizeWindow(const QString &internalId)
{
    if (!internalId.isEmpty())
        emit windowCommandRequested(QStringLiteral("minimize"), internalId);
}

void TaskManager::restoreWindow(const QString &internalId)
{
    if (!internalId.isEmpty())
        emit windowCommandRequested(QStringLiteral("restore"), internalId);
}

void TaskManager::closeWindow(const QString &internalId)
{
    if (!internalId.isEmpty())
        emit windowCommandRequested(QStringLiteral("close"), internalId);
}

// Une fenêtre appartient à l'application si son fichier .desktop ou
// sa classe de ressource correspond à l'identifiant (sans casse).
static bool belongsTo(const QVariantMap &window, const QString &desktopId)
{
    // « window:<identifiant> » vise une seule fenêtre (une page Web, par exemple),
    // quand elle n'a pas d'application à elle
    if (desktopId.startsWith(QLatin1String("window:")))
        return window.value(QStringLiteral("internalId")).toString() == desktopId.mid(7);
    return window.value(QStringLiteral("desktopFileName")).toString()
               .compare(desktopId, Qt::CaseInsensitive) == 0
        || window.value(QStringLiteral("resourceClass")).toString()
               .compare(desktopId, Qt::CaseInsensitive) == 0;
}

QVariantList TaskManager::windowsForApp(const QString &desktopId) const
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

int TaskManager::Surface(const QString &action, const QString &desktopId)
{
    const bool global = action == QLatin1String("coexist") || action == QLatin1String("lock")
        || action == QLatin1String("unlock");
    if (global) {
        if (!m_spatialEnabled)
            return NeedsSpatial;
        return m_arranger && m_arranger(action, QString()) ? Done : Refused;
    }

    const QVariantList windows = windowsForApp(desktopId);
    if (windows.isEmpty())
        return NotOpen;

    // La fenêtre active, sinon la plus haute ; pour « restore », une réduite
    QVariantMap chosen = windows.last().toMap();
    for (const QVariant &entry : windows) {
        const QVariantMap window = entry.toMap();
        if (window.value(action == QLatin1String("restore") ? QStringLiteral("minimized")
                                                            : QStringLiteral("active")).toBool())
            chosen = window;
    }
    const QString id = chosen.value(QStringLiteral("internalId")).toString();

    if (action == QLatin1String("dormant")) {
        minimizeWindow(id);
    } else if (action == QLatin1String("restore")) {
        restoreWindow(id);
    } else if (m_spatialEnabled) {
        if (!m_arranger || !m_arranger(action, id))
            return Refused;
        // La mettre au premier plan : c'est elle qu'on retrouvera
        if (action == QLatin1String("focus"))
            restoreWindow(id);
    } else if (action == QLatin1String("focus")) {
        restoreWindow(id);
        emit windowCommandRequested(QStringLiteral("maximize"), id);
    } else {
        return NeedsSpatial;
    }
    return Done;
}

void TaskManager::focusAsk(const QString &screen)
{
    emit askFocusRequested(QStringLiteral("ask"), screen);
}

void TaskManager::focusRest(const QString &screen)
{
    emit askFocusRequested(QStringLiteral("rest"), screen);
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

bool TaskManager::isAppRunning(const QString &desktopId) const
{
    return !windowsForApp(desktopId).isEmpty();
}

bool TaskManager::isAppActive(const QString &desktopId) const
{
    const QVariantList windows = windowsForApp(desktopId);

    for (const QVariant &entry : windows) {
        if (entry.toMap().value(QStringLiteral("active")).toBool())
            return true;
    }

    return false;
}

QString TaskManager::windowForApp(const QString &desktopId) const
{
    const QVariantList windows = windowsForApp(desktopId);

    if (windows.isEmpty())
        return {};

    return windows.first().toMap()
        .value(QStringLiteral("internalId")).toString();
}
