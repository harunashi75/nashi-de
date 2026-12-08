#pragma once

#include "loginconfig.h"

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <functional>

// Écran de connexion Nashi (greetd). Les réglages se lisent dans
// /etc/greetd et s'écrivent par nashi-login-config, lancé avec pkexec.
// Les changements s'accumulent, puis apply() les enregistre en une fois
// (un seul mot de passe).
class LoginSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Réglages en cours : autologinUser, autologinSession, preselectedUser,
    // preselectedSession, showClock, wallpaper (image choisie ou copie en
    // place, "" = fond Nashi), wallpaperName
    Q_PROPERTY(QVariantMap settings READ settings NOTIFY settingsChanged)
    Q_PROPERTY(bool dirty READ dirty NOTIFY settingsChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    // Paquet nashi-greeter-git installé
    Q_PROPERTY(bool available READ available CONSTANT)
    // Sessions installées : { id, name }, comme l'écran de connexion
    Q_PROPERTY(QVariantList sessions READ sessions CONSTANT)

public:
    using Runner = std::function<void(const QByteArray &request,
                                      std::function<void(const QString &error)> done)>;

    explicit LoginSettings(QObject *parent = nullptr);
    // Pour les tests : autres chemins, et un exécutant à la place de pkexec
    LoginSettings(const LoginConfig::Paths &paths, bool available, Runner runner, QObject *parent = nullptr);

    QVariantMap settings() const { return m_settings; }
    bool dirty() const { return m_settings != m_saved; }
    bool busy() const { return m_busy; }
    bool available() const { return m_available; }
    QVariantList sessions() const;

    Q_INVOKABLE void set(const QString &key, const QVariant &value);
    Q_INVOKABLE void revert();
    Q_INVOKABLE void apply();

signals:
    void settingsChanged();
    void busyChanged();
    void failed(const QString &message);
    void applied();

private:
    void load();

    LoginConfig::Paths m_paths;
    Runner m_runner;
    QVariantMap m_settings;
    QVariantMap m_saved;
    bool m_busy = false;
    bool m_available = false;
};
