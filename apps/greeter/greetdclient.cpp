#include "greetdclient.h"

#include <QJsonArray>
#include <QJsonDocument>

#include <cstring>

using namespace Qt::StringLiterals;

namespace {
// Bien au-delà de toute réponse réelle
constexpr quint32 MaxReply = 64 * 1024;
}

GreetdClient::GreetdClient(const QString &socketPath, QObject *parent)
    : QObject(parent)
    , m_socketPath(socketPath)
{
    connect(&m_socket, &QLocalSocket::readyRead, this, &GreetdClient::readReplies);
    connect(&m_socket, &QLocalSocket::errorOccurred, this, [this] {
        connectionLost(m_socket.errorString());
    });
}

void GreetdClient::login(const QString &user, const QString &password,
                         const QStringList &command, const QStringList &environment)
{
    if (busy())
        return;

    if (m_socket.state() != QLocalSocket::ConnectedState) {
        m_buffer.clear();
        m_socket.abort();
        m_socket.connectToServer(m_socketPath);
        if (!m_socket.waitForConnected(3000)) {
            // errorOccurred n'a rien signalé : l'état est encore Idle
            emit failed(false, m_socket.errorString());
            return;
        }
    }

    m_state = State::Authenticating;
    m_password = password;
    m_passwordSent = false;
    m_command = command;
    m_environment = environment;
    send({ { u"type"_s, u"create_session"_s }, { u"username"_s, user } });
}

void GreetdClient::send(const QJsonObject &request)
{
    const QByteArray json = QJsonDocument(request).toJson(QJsonDocument::Compact);
    const quint32 length = json.size();
    m_socket.write(reinterpret_cast<const char *>(&length), sizeof length);
    m_socket.write(json);
}

void GreetdClient::readReplies()
{
    m_buffer += m_socket.readAll();
    while (m_buffer.size() >= qsizetype(sizeof(quint32))) {
        quint32 length = 0;
        std::memcpy(&length, m_buffer.constData(), sizeof length);
        if (length > MaxReply) {
            connectionLost(u"reply too long"_s);
            return;
        }
        if (m_buffer.size() < qsizetype(sizeof length + length))
            return;

        const QByteArray json = m_buffer.mid(sizeof length, length);
        m_buffer.remove(0, sizeof length + length);
        handle(QJsonDocument::fromJson(json).object());
    }
}

void GreetdClient::handle(const QJsonObject &reply)
{
    const QString type = reply.value(u"type"_s).toString();

    if (m_state == State::Cancelling) {
        // Quelle que soit la réponse à cancel_session, la tentative est close
        m_state = State::Idle;
        emit failed(m_wrongPassword, m_detail);
        return;
    }
    if (m_state == State::Idle)
        return;

    if (type == u"success"_s) {
        if (m_state == State::Starting) {
            m_state = State::Idle;
            emit started();
            return;
        }
        m_state = State::Starting;
        m_password.clear();
        send({ { u"type"_s, u"start_session"_s },
               { u"cmd"_s, QJsonArray::fromStringList(m_command) },
               { u"env"_s, QJsonArray::fromStringList(m_environment) } });
        return;
    }

    if (type == u"auth_message"_s && m_state == State::Authenticating) {
        const QString kind = reply.value(u"auth_message_type"_s).toString();
        const QString text = reply.value(u"auth_message"_s).toString();
        if (kind == u"info"_s || kind == u"error"_s) {
            emit message(text);
            send({ { u"type"_s, u"post_auth_message_response"_s } });
        } else if (!m_passwordSent) {
            m_passwordSent = true;
            send({ { u"type"_s, u"post_auth_message_response"_s }, { u"response"_s, m_password } });
        } else {
            // Une deuxième question (code à usage unique, nouveau mot de
            // passe) : l'écran ne sait pas encore la poser
            abort(false, text);
        }
        return;
    }

    if (type == u"error"_s) {
        abort(reply.value(u"error_type"_s).toString() == u"auth_error"_s,
              reply.value(u"description"_s).toString());
        return;
    }

    abort(false, u"unexpected reply"_s);
}

void GreetdClient::abort(bool wrongPassword, const QString &detail)
{
    m_password.clear();
    m_wrongPassword = wrongPassword;
    m_detail = detail;
    m_state = State::Cancelling;
    send({ { u"type"_s, u"cancel_session"_s } });
}

void GreetdClient::connectionLost(const QString &detail)
{
    const bool wasBusy = busy();
    m_state = State::Idle;
    m_password.clear();
    m_buffer.clear();
    m_socket.abort();
    if (wasBusy)
        emit failed(false, detail);
}
