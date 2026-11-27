#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QString>
#include <QStringList>
#include <QHash>

class NotificationManager : public QObject
{
    Q_OBJECT

    Q_PROPERTY(
        QVariantList notifications
        READ notifications
        NOTIFY notificationsChanged
    )

    Q_PROPERTY(
        int count
        READ count
        NOTIFY notificationsChanged
    )

    Q_PROPERTY(
        int unreadCount
        READ unreadCount
        NOTIFY notificationsChanged
    )

public:
    explicit NotificationManager(QObject *parent = nullptr);

    QVariantList notifications() const;
    int count() const;
    int unreadCount() const;

    Q_INVOKABLE uint addNotification(
        const QString &appName,
        const QString &summary,
        const QString &body,
        const QString &icon = QString(),
        const QStringList &actions = {},
        const QVariantMap &hints = {}
    );

    Q_INVOKABLE bool replaceNotification(
        uint id,
        const QString &appName,
        const QString &summary,
        const QString &body,
        const QString &icon = QString(),
        const QStringList &actions = {},
        const QVariantMap &hints = {}
    );

    Q_INVOKABLE void scheduleExpiration(
        uint id,
        int timeoutMs
    );

    Q_INVOKABLE void cancelExpiration(
        uint id
    );

    Q_INVOKABLE void removeNotification(uint id);
    Q_INVOKABLE void markAsRead(uint id);
    Q_INVOKABLE void markAllAsRead();
    Q_INVOKABLE void clearAll();

    // Développement uniquement
    Q_INVOKABLE void addTestNotification();

signals:
    void notificationsChanged();

    void notificationAdded(
        const QVariantMap &notification
    );

private:
    QVariantList m_notifications;
    uint m_nextId = 1;
    QHash<uint, quint64> m_expirationGenerations;
};