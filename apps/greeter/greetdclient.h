#ifndef GREETDCLIENT_H
#define GREETDCLIENT_H

#include <QByteArray>
#include <QJsonObject>
#include <QLocalSocket>
#include <QObject>
#include <QStringList>

// Dialogue avec greetd (protocole greetd-ipc) : chaque message est un
// objet JSON précédé de sa longueur sur 32 bits, dans l'ordre de la
// machine. greetd vérifie le mot de passe et ouvre la session ; ce
// programme ne fait que lui transmettre.
class GreetdClient : public QObject
{
    Q_OBJECT

public:
    explicit GreetdClient(const QString &socketPath, QObject *parent = nullptr);

    bool busy() const { return m_state != State::Idle; }

    // Une tentative à la fois : sans effet si une autre est en cours
    void login(const QString &user, const QString &password,
               const QStringList &command, const QStringList &environment);

signals:
    // greetd lancera la session dès que l'écran de connexion sera fermé
    void started();
    // wrongPassword : identifiants refusés ; sinon `detail` explique
    void failed(bool wrongPassword, const QString &detail);
    // Message de PAM à montrer (compte bientôt expiré, par exemple)
    void message(const QString &text);

private:
    enum class State { Idle, Authenticating, Starting, Cancelling };

    void send(const QJsonObject &request);
    void readReplies();
    void handle(const QJsonObject &reply);
    void abort(bool wrongPassword, const QString &detail);
    void connectionLost(const QString &detail);

    QString m_socketPath;
    QLocalSocket m_socket;
    QByteArray m_buffer;
    State m_state = State::Idle;
    QString m_password;
    bool m_passwordSent = false;
    QStringList m_command;
    QStringList m_environment;

    bool m_wrongPassword = false;
    QString m_detail;
};

#endif // GREETDCLIENT_H
