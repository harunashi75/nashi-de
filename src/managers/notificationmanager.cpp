#include "notificationmanager.h"

#include <QDateTime>
#include <QDebug>
#include <QVariantMap>
#include <QTimer>
#include <QtGlobal>

NotificationManager::NotificationManager(QObject *parent)
    : QObject(parent)
{
    qDebug()
        << "Nashi NotificationManager:"
        << "development mode";
}

QVariantList NotificationManager::notifications() const
{
    return m_notifications;
}

int NotificationManager::count() const
{
    return m_notifications.size();
}

int NotificationManager::unreadCount() const
{
    int unread = 0;

    for (const QVariant &item : m_notifications) {
        const QVariantMap notification = item.toMap();

        if (!notification.value(
                QStringLiteral("read"),
                false
            ).toBool()) {
            ++unread;
        }
    }

    return unread;
}

uint NotificationManager::addNotification(
    const QString &appName,
    const QString &summary,
    const QString &body,
    const QString &icon,
    const QStringList &actions,
    const QVariantMap &hints
)
{
    QVariantMap notification;

    const uint id = m_nextId++;

    notification.insert(
        QStringLiteral("id"),
        id
    );

    notification.insert(
        QStringLiteral("appName"),
        appName
    );

    notification.insert(
        QStringLiteral("icon"),
        icon
    );

    notification.insert(
        QStringLiteral("summary"),
        summary
    );

    notification.insert(
        QStringLiteral("body"),
        body
    );

    notification.insert(
        QStringLiteral("timestamp"),
        QDateTime::currentDateTime()
    );

    notification.insert(
        QStringLiteral("read"),
        false
    );

    notification.insert(
        QStringLiteral("actions"),
        actions
    );

    int urgency = 1;

    if (hints.contains(QStringLiteral("urgency"))) {
        urgency =
            hints.value(
                QStringLiteral("urgency")
            ).toInt();
    }

    urgency = qBound(0, urgency, 2);

    notification.insert(
        QStringLiteral("urgency"),
        urgency
    );

    const QString category =
        hints.value(
            QStringLiteral("category")
        ).toString();

    const QString desktopEntry =
        hints.value(
            QStringLiteral("desktop-entry")
        ).toString();

    notification.insert(
        QStringLiteral("category"),
        category
    );

    notification.insert(
        QStringLiteral("desktopEntry"),
        desktopEntry
    );

    // « resident » : elle reste après le clic sur un de ses boutons
    notification.insert(
        QStringLiteral("resident"),
        hints.value(QStringLiteral("resident")).toBool()
    );

    m_notifications.prepend(notification);

    emit notificationsChanged();
    emit notificationAdded(notification);

    qDebug()
        << "Nashi Notification:"
        << id
        << appName
        << summary;

    return id;
}

bool NotificationManager::replaceNotification(
    uint id,
    const QString &appName,
    const QString &summary,
    const QString &body,
    const QString &icon,
    const QStringList &actions,
    const QVariantMap &hints
)
{
    if (id == 0)
        return false;

    for (qsizetype i = 0; i < m_notifications.size(); ++i) {
        QVariantMap notification =
            m_notifications.at(i).toMap();

        if (notification.value(
                QStringLiteral("id")
            ).toUInt() != id) {
            continue;
        }

        notification.insert(
            QStringLiteral("appName"),
            appName
        );

        // Un nouveau titre (« Téléchargement terminé ») mérite une bulle ;
        // une simple avancée du texte, non
        const bool retitled =
            notification.value(QStringLiteral("summary")).toString() != summary;

        notification.insert(
            QStringLiteral("summary"),
            summary
        );

        notification.insert(
            QStringLiteral("body"),
            body
        );

        notification.insert(
            QStringLiteral("icon"),
            icon
        );

        notification.insert(
            QStringLiteral("timestamp"),
            QDateTime::currentDateTime()
        );

        notification.insert(
            QStringLiteral("read"),
            false
        );

        notification.insert(
            QStringLiteral("actions"),
            actions
        );

        int urgency = 1;

        if (hints.contains(QStringLiteral("urgency"))) {
            urgency =
                hints.value(
                    QStringLiteral("urgency")
                ).toInt();
        }

        urgency = qBound(0, urgency, 2);

        notification.insert(
            QStringLiteral("urgency"),
            urgency
        );

        const QString category =
            hints.value(
                QStringLiteral("category")
            ).toString();

        const QString desktopEntry =
            hints.value(
                QStringLiteral("desktop-entry")
            ).toString();

        notification.insert(
            QStringLiteral("category"),
            category
        );

        notification.insert(
            QStringLiteral("desktopEntry"),
            desktopEntry
        );

        notification.insert(
            QStringLiteral("resident"),
            hints.value(QStringLiteral("resident")).toBool()
        );

        m_notifications[i] = notification;

        emit notificationsChanged();

        if (retitled)
            emit notificationAdded(notification);

        qDebug()
            << "Nashi Notification replaced:"
            << id
            << appName
            << summary;

        return true;
    }

    return false;
}

void NotificationManager::scheduleExpiration(
    uint id,
    int timeoutMs
)
{
    if (id == 0)
        return;

    // -1 = expiration laissée au serveur.
    //  0 = ne pas expirer automatiquement.
    if (timeoutMs <= 0)
        return;

    const quint64 generation =
        m_expirationGenerations.value(id, 0) + 1;

    m_expirationGenerations.insert(
        id,
        generation
    );

    QTimer::singleShot(
        timeoutMs,
        this,
        [this, id, generation]() {
            if (
                m_expirationGenerations.value(id, 0)
                != generation
            ) {
                return;
            }

            m_expirationGenerations.remove(id);

            removeNotification(id);

            qDebug()
                << "Nashi Notification expired:"
                << id;
        }
    );
}

void NotificationManager::cancelExpiration(uint id)
{
    ++m_expirationGenerations[id];
}

void NotificationManager::removeNotification(uint id)
{
    for (qsizetype i = 0; i < m_notifications.size(); ++i) {
        const QVariantMap notification =
            m_notifications.at(i).toMap();

        if (notification.value(
                QStringLiteral("id")
            ).toUInt() == id) {

            m_expirationGenerations.remove(id);
            m_notifications.removeAt(i);

            emit notificationsChanged();

            return;
        }
    }
}

void NotificationManager::invokeAction(uint id, const QString &key)
{
    if (id == 0 || key.isEmpty())
        return;

    bool resident = false;
    bool found = false;
    for (const QVariant &entry : std::as_const(m_notifications)) {
        const QVariantMap notification = entry.toMap();
        if (notification.value(QStringLiteral("id")).toUInt() != id)
            continue;
        found = true;
        resident = notification.value(QStringLiteral("resident")).toBool();
        // Seulement les boutons que l'application a proposés
        const QStringList actions = notification.value(QStringLiteral("actions")).toStringList();
        bool offered = false;
        for (qsizetype at = 0; at + 1 < actions.size(); at += 2)
            offered = offered || actions.at(at) == key;
        if (!offered)
            return;
        break;
    }
    if (!found)
        return;

    // Comme les autres serveurs : une notification qui a servi s'en va
    if (!resident)
        removeNotification(id);
    emit actionInvoked(id, key, !resident);
}

void NotificationManager::markAsRead(uint id)
{
    for (qsizetype i = 0; i < m_notifications.size(); ++i) {
        QVariantMap notification =
            m_notifications.at(i).toMap();

        if (notification.value(
                QStringLiteral("id")
            ).toUInt() != id) {
            continue;
        }

        if (notification.value(
                QStringLiteral("read"),
                false
            ).toBool()) {
            return;
        }

        notification.insert(
            QStringLiteral("read"),
            true
        );

        m_notifications[i] = notification;

        emit notificationsChanged();

        return;
    }
}

void NotificationManager::markAllAsRead()
{
    bool changed = false;

    for (qsizetype i = 0; i < m_notifications.size(); ++i) {
        QVariantMap notification =
            m_notifications.at(i).toMap();

        if (notification.value(
                QStringLiteral("read"),
                false
            ).toBool()) {
            continue;
        }

        notification.insert(
            QStringLiteral("read"),
            true
        );

        m_notifications[i] = notification;

        changed = true;
    }

    if (changed) {
        emit notificationsChanged();
    }
}

void NotificationManager::clearAll()
{
    if (m_notifications.isEmpty())
        return;

    m_expirationGenerations.clear();
    m_notifications.clear();

    emit notificationsChanged();
}

void NotificationManager::addTestNotification()
{
    addNotification(
        QStringLiteral("Firefox"),
        QStringLiteral("Téléchargement terminé"),
        QStringLiteral("nashi-desktop.zip")
    );
}