#include "notificationservice.h"

#include "managers/notificationmanager.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusError>
#include <QDebug>
#include <QTimer>

namespace
{
constexpr auto ServiceName =
    "org.freedesktop.Notifications";

constexpr auto ObjectPath =
    "/org/freedesktop/Notifications";
}

NotificationService::NotificationService(
    NotificationManager *manager,
    QObject *parent
)
    : QObject(parent),
      m_manager(manager)
{
    // Un bouton cliqué dans le bureau : l'application en est avertie
    if (m_manager) {
        connect(m_manager, &NotificationManager::actionInvoked, this,
            [this](uint id, const QString &key, bool closed) {
                invokeAction(id, key);
                if (closed)
                    emit NotificationClosed(id, 2);
            });
    }
    qDebug()
        << "Nashi NotificationService:"
        << "prepared";
}

bool NotificationService::isRegistered() const
{
    return m_registered;
}

bool NotificationService::registerService()
{
    if (m_registered)
        return true;

    QDBusConnection bus =
        QDBusConnection::sessionBus();

    if (!bus.isConnected()) {
        qWarning()
            << "Nashi NotificationService:"
            << "session D-Bus unavailable";

        return false;
    }

    if (!bus.registerService(
            QString::fromLatin1(ServiceName)
        )) {

        qWarning()
            << "Nashi NotificationService:"
            << "cannot register"
            << ServiceName
            << "-"
            << bus.lastError().message();

        return false;
    }

    if (!bus.registerObject(
            QString::fromLatin1(ObjectPath),
            this,
            QDBusConnection::ExportAllSlots
                | QDBusConnection::ExportAllSignals
        )) {

        qWarning()
            << "Nashi NotificationService:"
            << "cannot register object"
            << ObjectPath
            << "-"
            << bus.lastError().message();

        bus.unregisterService(
            QString::fromLatin1(ServiceName)
        );

        return false;
    }

    m_registered = true;

    qDebug()
        << "Nashi NotificationService:"
        << "registered on D-Bus";

    return true;
}

void NotificationService::unregisterService()
{
    if (!m_registered)
        return;

    QDBusConnection bus =
        QDBusConnection::sessionBus();

    bus.unregisterObject(
        QString::fromLatin1(ObjectPath)
    );

    bus.unregisterService(
        QString::fromLatin1(ServiceName)
    );

    m_registered = false;

    qDebug()
        << "Nashi NotificationService:"
        << "unregistered from D-Bus";
}

uint NotificationService::Notify(
    const QString &appName,
    uint replacesId,
    const QString &appIcon,
    const QString &summary,
    const QString &body,
    const QStringList &actions,
    const QVariantMap &hints,
    int expireTimeout
)
{
    if (!m_manager)
        return 0;

    uint notificationId = 0;

    if (replacesId != 0) {
        const bool replaced =
            m_manager->replaceNotification(
                replacesId,
                appName,
                summary,
                body,
                appIcon,
                actions,
                hints
            );

        if (replaced) {
            notificationId = replacesId;
        }
    }

    if (notificationId == 0) {
        notificationId =
            m_manager->addNotification(
                appName,
                summary,
                body,
                appIcon,
                actions,
                hints
            );
    }

    if (expireTimeout > 0) {
        m_manager->scheduleExpiration(
            notificationId,
            expireTimeout
        );
    } else {
        m_manager->cancelExpiration(
            notificationId
        );
    }

    return notificationId;
}

void NotificationService::runDevelopmentTest()
{
    if (!m_manager) {
        qWarning()
            << "Nashi NotificationService test:"
            << "NotificationManager unavailable";

        return;
    }

    qDebug()
        << "Nashi NotificationService test:"
        << "starting";

    // ============================================================
    // Étape 1 — création
    // ============================================================

    const uint notificationId =
        Notify(
            QStringLiteral("Nashi Test"),
            0,
            QStringLiteral("dialog-information"),
            QStringLiteral("Development test"),
            QStringLiteral(
                "Notification créée par NotificationService."
            ),
            {},
            {},
            0
        );

    qDebug()
        << "Nashi NotificationService test:"
        << "created notification"
        << notificationId;

    if (notificationId == 0) {
        qWarning()
            << "Nashi NotificationService test:"
            << "creation failed";

        return;
    }

    // ============================================================
    // Étape 2 — remplacement après 2 secondes
    // ============================================================

    QTimer::singleShot(
        2000,
        this,
        [this, notificationId]() {

            const uint replacedId =
                Notify(
                    QStringLiteral("Nashi Test"),
                    notificationId,
                    QStringLiteral("dialog-information"),
                    QStringLiteral("Development test updated"),
                    QStringLiteral(
                        "La même notification vient d'être remplacée."
                    ),
                    {},
                    {},
                    3000
                );

            qDebug()
                << "Nashi NotificationService test:"
                << "replaced notification"
                << replacedId
                << "- expiration scheduled in 3000 ms";
        }
    );
}

void NotificationService::CloseNotification(uint id)
{
    if (!m_manager)
        return;

    m_manager->removeNotification(id);

    emit NotificationClosed(
        id,
        3
    );
}

QStringList NotificationService::GetCapabilities()
{
    return {
        QStringLiteral("body"),
        QStringLiteral("actions")
    };
}

void NotificationService::GetServerInformation(
    QString &name,
    QString &vendor,
    QString &version,
    QString &specVersion
)
{
    name = QStringLiteral("Nashi Desktop");
    vendor = QStringLiteral("Nashi");
    version = QCoreApplication::applicationVersion();
    specVersion = QStringLiteral("1.2");
}

void NotificationService::invokeAction(
    uint id,
    const QString &actionKey
)
{
    if (id == 0 || actionKey.isEmpty())
        return;

    qDebug()
        << "Nashi Notification action:"
        << id
        << actionKey;

    emit ActionInvoked(
        id,
        actionKey
    );
}