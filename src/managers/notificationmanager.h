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

    Q_PROPERTY(QVariantList notifications READ notifications NOTIFY notificationsChanged)

    Q_PROPERTY(int count READ count NOTIFY notificationsChanged)

    Q_PROPERTY(int unreadCount READ unreadCount NOTIFY notificationsChanged)

public:
    // Ce que le bureau garde en mémoire, au plus
    static constexpr int MaximumKept = 100;

    explicit NotificationManager(QObject *parent = nullptr);

    QVariantList notifications() const;
    int count() const;
    int unreadCount() const;

    Q_INVOKABLE uint addNotification(const QString &appName, const QString &summary, const QString &body,
        const QString &icon = QString(), const QStringList &actions = {}, const QVariantMap &hints = {});

    Q_INVOKABLE bool replaceNotification(uint id, const QString &appName, const QString &summary,
        const QString &body, const QString &icon = QString(), const QStringList &actions = {},
        const QVariantMap &hints = {});

    Q_INVOKABLE void scheduleExpiration(uint id, int timeoutMs);

    Q_INVOKABLE void cancelExpiration(uint id);

    Q_INVOKABLE void removeNotification(uint id);
    // Un bouton de la notification (« default » : un clic sur elle). Elle est
    // retirée, sauf si l'application l'a voulue « resident »
    Q_INVOKABLE void invokeAction(uint id, const QString &key);
    Q_INVOKABLE void markAsRead(uint id);
    Q_INVOKABLE void markAllAsRead();
    Q_INVOKABLE void clearAll();

    // Développement uniquement
    Q_INVOKABLE void addTestNotification();

signals:
    void notificationsChanged();

    void notificationAdded(const QVariantMap &notification);

    // closed : la notification a été retirée après l'action
    void actionInvoked(uint id, const QString &key, bool closed);

    // Le même clic, pour ce que le bureau ouvre lui-même : l'application qui
    // a notifié a pu se fermer
    void entryActivated(const QString &desktopEntry, const QString &key);

    // Retirée faute de place
    void notificationDropped(uint id);

private:
    QVariantList m_notifications;
    uint m_nextId = 1;
    QHash<uint, quint64> m_expirationGenerations;
};