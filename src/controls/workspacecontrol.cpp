#include "workspacecontrol.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QDebug>
#include <QRegularExpression>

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

constexpr int MaxNameLength = 24;

struct Desktop
{
    uint position = 0;
    QString id;
    QString name;
};

// "desktops" est un tableau a(uss) (a(iss) selon la version de KWin) :
// position, identifiant, nom. Trié par position.
std::vector<Desktop> desktopsFrom(const QVariant &value)
{
    std::vector<Desktop> desktops;

    const QDBusArgument arg = value.value<QDBusArgument>();

    arg.beginArray();

    while (!arg.atEnd()) {
        Desktop desktop;

        arg.beginStructure();
        arg >> desktop.position >> desktop.id >> desktop.name;
        arg.endStructure();

        desktops.push_back(desktop);
    }

    arg.endArray();

    std::sort(desktops.begin(), desktops.end(),
        [](const Desktop &a, const Desktop &b) { return a.position < b.position; });

    return desktops;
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

    // Renommage, depuis ici ou depuis les réglages de KDE
    bus.connect(KWinService, ManagerPath, ManagerInterface,
                QStringLiteral("desktopDataChanged"),
                this, SLOT(onDesktopChanged(QString)));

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

QString WorkspaceControl::displayName(const QString &name, int index)
{
    const QString trimmed = name.trimmed();
    static const QRegularExpression original(
        QStringLiteral("^(Desktop|Bureau) \\d+$"));

    if (trimmed.isEmpty() || original.match(trimmed).hasMatch())
        return tr("Espace %1").arg(index + 1);

    return trimmed;
}

QStringList WorkspaceControl::names() const
{
    return m_names;
}

QString WorkspaceControl::currentName() const
{
    const int index = currentIndex();

    return index >= 0 && index < m_names.size() ? m_names.at(index) : QString();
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
    createDesktop(tr("Espace %1").arg(m_desktopIds.size() + 1));
}

void WorkspaceControl::create(const QString &name)
{
    // Le nom d'un espace tient dans la pastille et la vue d'ensemble
    const QString trimmed = name.trimmed().left(MaxNameLength);

    m_activateNew = true;
    createDesktop(trimmed.isEmpty() ? tr("Espace %1").arg(m_desktopIds.size() + 1) : trimmed);
}

void WorkspaceControl::rename(int index, const QString &name)
{
    if (index < 0 || index >= m_desktopIds.size())
        return;

    const QString trimmed = name.trimmed().left(MaxNameLength);

    QDBusMessage message = QDBusMessage::createMethodCall(
        KWinService,
        ManagerPath,
        ManagerInterface,
        QStringLiteral("setDesktopName")
    );

    message << m_desktopIds.at(index)
            << (trimmed.isEmpty() ? tr("Espace %1").arg(index + 1) : trimmed);

    QDBusConnection::sessionBus().asyncCall(message);
}

void WorkspaceControl::createDesktop(const QString &name)
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        KWinService,
        ManagerPath,
        ManagerInterface,
        QStringLiteral("createDesktop")
    );

    // La liste se met à jour avec le signal countChanged de KWin
    message << uint(m_desktopIds.size()) << name;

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
    const auto desktops = desktopsFrom(properties.value(QStringLiteral("desktops")));
    const QString current =
        properties.value(QStringLiteral("current")).toString();

    QStringList ids;
    QStringList names;

    for (const auto &desktop : desktops) {
        names.append(displayName(desktop.name, int(ids.size())));
        ids.append(desktop.id);
    }

    const bool desktopsDiffer = ids != m_desktopIds;
    const bool namesDiffer = names != m_names;
    const int oldIndex = currentIndex();

    // Un espace créé par create() : on s'y rend dès qu'il existe
    QString created;
    if (m_activateNew && ids.size() > m_desktopIds.size()) {
        m_activateNew = false;
        for (const QString &id : ids) {
            if (!m_desktopIds.contains(id))
                created = id;
        }
    }

    m_desktopIds = ids;
    m_names = names;
    m_currentId = current;

    if (desktopsDiffer)
        emit desktopsChanged();

    if (namesDiffer || desktopsDiffer)
        emit namesChanged();

    if (desktopsDiffer || currentIndex() != oldIndex)
        emit currentChanged();

    if (!created.isEmpty())
        activate(int(m_desktopIds.indexOf(created)));
}
