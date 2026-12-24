#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QDBusMessage;

// Comptes de l'ordinateur, par AccountsService (org.freedesktop.Accounts),
// comme le module « Utilisateurs » de KDE mais sans lui. Les changements
// réservés aux administrateurs passent par polkit : l'agent de la session
// demande le mot de passe.
class AccountSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // { path, uid, userName, realName, iconFile, admin, current, locked } ;
    // le compte de la session en premier
    Q_PROPERTY(QVariantList users READ users NOTIFY usersChanged)
    Q_PROPERTY(QVariantMap currentUser READ currentUser NOTIFY usersChanged)
    // Une demande est en cours (attente de polkit par exemple)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool available READ available NOTIFY usersChanged)

public:
    explicit AccountSettings(QObject *parent = nullptr);
    // Pour les tests : un autre bus et un autre nom de service
    AccountSettings(const QDBusConnection &bus, const QString &service, uint currentUid, QObject *parent = nullptr);

    QVariantList users() const { return m_users; }
    QVariantMap currentUser() const;
    bool busy() const { return m_pending > 0; }
    bool available() const { return m_available; }

    Q_INVOKABLE void reload();

    Q_INVOKABLE void setRealName(const QString &path, const QString &realName);
    Q_INVOKABLE void setPassword(const QString &path, const QString &password);
    Q_INVOKABLE void setAdmin(const QString &path, bool admin);
    // Image choisie : recadrée au carré, réduite, puis confiée au service
    Q_INVOKABLE void setPicture(const QString &path, const QUrl &image);
    Q_INVOKABLE void createUser(const QString &userName, const QString &realName,
                                const QString &password, bool admin);
    Q_INVOKABLE void deleteUser(const QString &path, bool removeFiles);

    // Message d'erreur, ou chaîne vide si le nom convient
    Q_INVOKABLE static QString checkUserName(const QString &userName);
    // Nom proposé à partir du nom complet (« Marie Curie » → « marie »)
    Q_INVOKABLE static QString suggestUserName(const QString &realName);
    // Empreinte au format de /etc/shadow (yescrypt par défaut)
    static QString hashPassword(const QString &password);

signals:
    void usersChanged();
    void busyChanged();
    void failed(const QString &message);
    // Une demande a réussi (pour fermer un dialogue)
    void done(const QString &action);

private:
    QVariantMap readUser(const QString &path) const;
    void call(const QString &path, const QString &interface, const QString &method,
              const QVariantList &args, const QString &action,
              std::function<void(const QDBusMessage &)> then = {});
    void watchUser(const QString &path);
    static QString errorText(const QString &action, const QString &dbusError, const QString &detail);

    QDBusConnection m_bus;
    QString m_service;
    uint m_currentUid;
    QVariantList m_users;
    QStringList m_watched;
    int m_pending = 0;
    bool m_available = false;
};
