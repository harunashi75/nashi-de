#include "workspacecontrol.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QDebug>

#include <algorithm>
#include <utility>
#include <vector>

namespace {

const QString KWinService = QStringLiteral("org.kde.KWin");
const QString ManagerPath = QStringLiteral("/VirtualDesktopManager");
const QString ManagerInterface =
    QStringLiteral("org.kde.KWin.VirtualDesktopManager");
const QString PropertiesInterface =
    QStringLiteral("org.freedesktop.DBus.Properties");

// "desktops" est un tableau a(uss) : position, identifiant, nom
QStringList desktopIdsFrom(const QVariant &value)
{
    std::vector<std::pair<uint, QString>> desktops;

    const QDBusArgument arg = value.value<QDBusArgument>();

    arg.beginArray();

    while (!arg.atEnd()) {
        uint position = 0;
        QString id;
        QString name;

        arg.beginStructure();
        arg >> position >> id >> name;
        arg.endStructure();

        desktops.emplace_back(position, id);
    }

    arg.endArray();

    std::sort(desktops.begin(), desktops.end());

    QStringList ids;

    for (const auto &desktop : desktops)
        ids.append(desktop.second);

    return ids;
}

} // namespace

WorkspaceControl::WorkspaceControl(QObject *parent)
    : QObject(parent)
{
    auto bus = QDBusConnection::sessionBus();

    // Ajout, suppression, changement de bureau : on relit tout, c'est
    // une poignée de valeurs.
    bus.connect(KWinService, ManagerPath, ManagerInterface,
                QStringLiteral("currentChanged"),
                this, SLOT(onDesktopChanged(QString)));

    bus.connect(KWinService, ManagerPath, ManagerInterface,
                QStringLiteral("desktopRemoved"),
                this, SLOT(onDesktopChanged(QString)));

    bus.connect(KWinService, ManagerPath, ManagerInterface,
                QStringLiteral("countChanged"),
                this, SLOT(onCountChanged(uint)));

    refresh();
}

void WorkspaceControl::onDesktopChanged(const QString &)
{
    refresh();
}

void WorkspaceControl::onCountChanged(uint)
{
    refresh();
}

QStringList WorkspaceControl::desktopIds() const
{
    return m_desktopIds;
}

int WorkspaceControl::count() const
{
    return int(m_desktopIds.size());
}

int WorkspaceControl::currentIndex() const
{
    return int(m_desktopIds.indexOf(m_currentId));
}

void WorkspaceControl::activate(int index)
{
    if (index < 0 || index >= m_desktopIds.size())
        return;

    QDBusMessage message = QDBusMessage::createMethodCall(
        KWinService,
        ManagerPath,
        PropertiesInterface,
        QStringLiteral("Set")
    );

    message << ManagerInterface
            << QStringLiteral("current")
            << QVariant::fromValue(QDBusVariant(m_desktopIds.at(index)));

    QDBusConnection::sessionBus().asyncCall(message);
}

void WorkspaceControl::add()
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        KWinService,
        ManagerPath,
        ManagerInterface,
        QStringLiteral("createDesktop")
    );

    // La liste se met à jour avec le signal countChanged de KWin
    message << uint(m_desktopIds.size())
            << QStringLiteral("Espace %1").arg(m_desktopIds.size() + 1);

    QDBusConnection::sessionBus().asyncCall(message);
}

void WorkspaceControl::remove(int index)
{
    if (m_desktopIds.size() < 2 || index < 0 || index >= m_desktopIds.size())
        return;

    QDBusMessage message = QDBusMessage::createMethodCall(
        KWinService,
        ManagerPath,
        ManagerInterface,
        QStringLiteral("removeDesktop")
    );

    message << m_desktopIds.at(index);

    QDBusConnection::sessionBus().asyncCall(message);
}

void WorkspaceControl::next()
{
    if (m_desktopIds.size() < 2)
        return;

    activate((qMax(0, currentIndex()) + 1) % int(m_desktopIds.size()));
}

void WorkspaceControl::refresh()
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        KWinService,
        ManagerPath,
        PropertiesInterface,
        QStringLiteral("GetAll")
    );

    message << ManagerInterface;

    const quint64 generation = ++m_generation;

    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::sessionBus().asyncCall(message),
        this
    );

    connect(
        watcher,
        &QDBusPendingCallWatcher::finished,
        this,
        [this, generation](QDBusPendingCallWatcher *call)
        {
            call->deleteLater();

            if (generation != m_generation)
                return;

            const QDBusPendingReply<QVariantMap> reply = *call;

            if (reply.isError())
                return;

            applyProperties(reply.value());
        }
    );
}

void WorkspaceControl::applyProperties(const QVariantMap &properties)
{
    const QStringList ids =
        desktopIdsFrom(properties.value(QStringLiteral("desktops")));
    const QString current =
        properties.value(QStringLiteral("current")).toString();

    const bool desktopsDiffer = ids != m_desktopIds;
    const int oldIndex = currentIndex();

    m_desktopIds = ids;
    m_currentId = current;

    if (desktopsDiffer)
        emit desktopsChanged();

    if (desktopsDiffer || currentIndex() != oldIndex)
        emit currentChanged();
}
