#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>

class NotificationManager;

class NotificationService : public QObject
{
    Q_OBJECT

    Q_CLASSINFO(
        "D-Bus Interface",
        "org.freedesktop.Notifications"
    )

public:
    explicit NotificationService(
        NotificationManager *manager,
        QObject *parent = nullptr
    );

    bool isRegistered() const;

    bool registerService();
    void unregisterService();

public slots:
    uint Notify(
        const QString &appName,
        uint replacesId,
        const QString &appIcon,
        const QString &summary,
        const QString &body,
        const QStringList &actions,
        const QVariantMap &hints,
        int expireTimeout
    );

    void runDevelopmentTest();

    void CloseNotification(uint id);

    QStringList GetCapabilities();

    void GetServerInformation(
        QString &name,
        QString &vendor,
        QString &version,
        QString &specVersion
    );

    void invokeAction(
        uint id,
        const QString &actionKey
    );

signals:
    void NotificationClosed(
        uint id,
        uint reason
    );

    void ActionInvoked(
        uint id,
        const QString &actionKey
    );

private:
    NotificationManager *m_manager = nullptr;
    bool m_registered = false;
};