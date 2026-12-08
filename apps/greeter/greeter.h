#ifndef GREETER_H
#define GREETER_H

#include "greeterlogic.h"
#include "loginconfig.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

#include <memory>

class GreetdClient;

// Ce que voit l'écran de connexion : comptes, sessions, tentative en cours
// et alimentation.
class Greeter : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("fourni par main.cpp")

    Q_PROPERTY(QStringList userNames READ userNames CONSTANT)
    Q_PROPERTY(QStringList sessionNames READ sessionNames CONSTANT)
    // Compte et session proposés : ceux de Réglages, sinon les derniers
    Q_PROPERTY(int lastUser READ lastUser CONSTANT)
    Q_PROPERTY(int lastSession READ lastSession CONSTANT)
    Q_PROPERTY(bool showClock READ showClock CONSTANT)
    // Image choisie dans Réglages, vide : fond Nashi
    Q_PROPERTY(QUrl wallpaper READ wallpaper CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    // Aperçu dans une fenêtre : mot de passe « nashi », rien n'est lancé
    Q_PROPERTY(bool demo READ demo CONSTANT)

public:
    struct Options {
        QString socketPath; // vide : mode aperçu
        QString passwdPath;
        QStringList sessionDirectories;
        QString statePath;  // souvenir du dernier choix
        QString configDirectory; // réglages (loginconfig.h)
    };

    explicit Greeter(const Options &options, QObject *parent = nullptr);
    ~Greeter() override;

    QStringList userNames() const;
    QStringList sessionNames() const;
    int lastUser() const;
    int lastSession() const;
    bool showClock() const { return m_settings.showClock; }
    QUrl wallpaper() const;
    bool busy() const { return m_busy; }
    QString error() const { return m_error; }
    bool demo() const { return !m_client; }

    Q_INVOKABLE void login(int user, int session, const QString &password);
    // « suspend », « reboot » ou « poweroff »
    Q_INVOKABLE void power(const QString &action);

signals:
    void busyChanged();
    void errorChanged();
    void rejected(); // l'écran vide le champ du mot de passe
    void started();  // il ne reste qu'à fermer l'écran

private:
    void setBusy(bool busy);
    void setError(const QString &error);
    void remember();

    Options m_options;
    LoginConfig::Settings m_settings;
    QList<GreeterLogic::User> m_users;
    QList<GreeterLogic::Session> m_sessions;
    std::unique_ptr<GreetdClient> m_client;
    bool m_busy = false;
    QString m_error;
    QString m_pendingUser;
    QString m_pendingSession;
};

#endif // GREETER_H
