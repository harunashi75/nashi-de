#pragma once

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QObject>
#include <QtQml/qqmlregistration.h>

// Frappe hors d'un champ de saisie dans une application Nashi : envoyée à la
// barre « Demande » du shell, comme dans la maquette. Sans shell Nashi (sous
// Plasma), il ne se passe rien.
class ShellAsk : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    Q_INVOKABLE void ask(const QString &text)
    {
        QDBusMessage message = QDBusMessage::createMethodCall(QStringLiteral("org.nashi.Desktop"),
            QStringLiteral("/Windows"), QString(), QStringLiteral("Ask"));
        message.setAutoStartService(false);
        message << text;
        QDBusConnection::sessionBus().asyncCall(message);
    }
};
