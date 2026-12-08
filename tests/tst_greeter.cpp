// Écran de connexion : comptes, sessions, et le dialogue avec un faux
// greetd sur un vrai socket. Aucun mot de passe réel, rien n'est lancé.

#include "greetdclient.h"
#include "greeterlogic.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <cstring>

using namespace Qt::StringLiterals;

namespace {

QByteArray frame(const QJsonObject &object)
{
    const QByteArray json = QJsonDocument(object).toJson(QJsonDocument::Compact);
    const quint32 length = json.size();
    return QByteArray(reinterpret_cast<const char *>(&length), sizeof length) + json;
}

const QJsonObject Success { { u"type"_s, u"success"_s } };

QJsonObject ask(const QString &kind, const QString &text)
{
    return { { u"type"_s, u"auth_message"_s }, { u"auth_message_type"_s, kind },
             { u"auth_message"_s, text } };
}

// Répond à chaque requête par la réponse suivante de la liste
class FakeGreetd : public QObject
{
public:
    QList<QJsonObject> replies;
    QList<QJsonObject> requests;
    QString path;

    FakeGreetd()
    {
        path = m_dir.filePath(u"greetd.sock"_s);
        m_server.listen(path);
        connect(&m_server, &QLocalServer::newConnection, this, [this] {
            QLocalSocket *socket = m_server.nextPendingConnection();
            connect(socket, &QLocalSocket::readyRead, this, [this, socket] {
                m_buffer += socket->readAll();
                quint32 length = 0;
                while (m_buffer.size() >= 4) {
                    std::memcpy(&length, m_buffer.constData(), 4);
                    if (m_buffer.size() < qsizetype(4 + length))
                        break;
                    requests << QJsonDocument::fromJson(m_buffer.mid(4, length)).object();
                    m_buffer.remove(0, 4 + length);
                    if (replies.isEmpty()) {
                        socket->disconnectFromServer();
                        return;
                    }
                    socket->write(frame(replies.takeFirst()));
                }
            });
        });
    }

    QStringList types() const
    {
        QStringList list;
        for (const QJsonObject &request : requests)
            list << request.value(u"type"_s).toString();
        return list;
    }

private:
    QTemporaryDir m_dir;
    QLocalServer m_server;
    QByteArray m_buffer;
};

}

class TestGreeter : public QObject
{
    Q_OBJECT

private slots:
    void listsOnlyPeople()
    {
        const auto users = GreeterLogic::parseUsers(
            "root:x:0:0::/root:/bin/bash\n"
            "greeter:x:968:968::/var/lib/greetd:/usr/bin/nologin\n"
            "haru:x:1000:1000:Haru Nashi,,,:/home/haru:/bin/bash\n"
            "invite:x:1001:1001::/home/invite:/bin/zsh\n"
            "service:x:1002:1002::/srv:/usr/bin/nologin\n"
            "nobody:x:65534:65534::/:/usr/bin/nologin\n"
            "ligne abîmée\n");
        QCOMPARE(users.size(), 2);
        QCOMPARE(users[0].login, u"haru"_s);
        QCOMPARE(users[0].name, u"Haru Nashi"_s);
        QCOMPARE(users[1].name, u"invite"_s);
    }

    void readsSessions()
    {
        QTemporaryDir local, system;
        auto write = [](const QString &path, const QByteArray &content) {
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write("[Desktop Entry]\n" + content);
        };
        write(system.filePath(u"labwc.desktop"_s), "Name=labwc\nExec=labwc %U\n");
        write(system.filePath(u"nashi.desktop"_s),
              "Name=Nashi DE\nName[en]=Other\nExec=/usr/bin/startnashi\nDesktopNames=Nashi;KDE;\n");
        write(system.filePath(u"hidden.desktop"_s), "Name=Hidden\nExec=x\nHidden=true\n");
        write(system.filePath(u"missing.desktop"_s), "Name=Missing\nExec=x\nTryExec=/nowhere/x\n");
        write(local.filePath(u"labwc.desktop"_s), "Name=Local labwc\nExec=labwc -s \"foot -e top\"\n");

        const auto sessions = GreeterLogic::readSessions({ local.path(), system.path() });
        QCOMPARE(sessions.size(), 2);
        QCOMPARE(sessions[0].id, u"nashi"_s);
        QCOMPARE(sessions[0].name, u"Nashi DE"_s);
        QCOMPARE(GreeterLogic::sessionEnvironment(sessions[0]),
                 QStringList({ u"XDG_SESSION_TYPE=wayland"_s, u"XDG_SESSION_DESKTOP=nashi"_s,
                               u"XDG_CURRENT_DESKTOP=Nashi:KDE"_s }));
        QCOMPARE(sessions[1].name, u"Local labwc"_s);
        QCOMPARE(GreeterLogic::shellQuoted(sessions[1].command),
                 QStringList({ u"labwc"_s, u"-s"_s, u"'foot -e top'"_s }));
        QCOMPARE(GreeterLogic::shellQuoted({ u"it's;rm"_s }), QStringList({ u"'it'\\''s;rm'"_s }));
    }

    void startsTheSession()
    {
        FakeGreetd greetd;
        greetd.replies = { ask(u"info"_s, u"Bonjour"_s), ask(u"secret"_s, u"Password:"_s), Success, Success };
        GreetdClient client(greetd.path);
        QSignalSpy started(&client, &GreetdClient::started);
        QSignalSpy message(&client, &GreetdClient::message);

        client.login(u"haru"_s, u"secret"_s, { u"startnashi"_s }, { u"A=1"_s });
        QVERIFY(started.wait());

        QCOMPARE(message.value(0).value(0).toString(), u"Bonjour"_s);
        QCOMPARE(greetd.types(), QStringList({ u"create_session"_s, u"post_auth_message_response"_s,
                                               u"post_auth_message_response"_s, u"start_session"_s }));
        QCOMPARE(greetd.requests[0].value(u"username"_s).toString(), u"haru"_s);
        // Le mot de passe répond à la question secrète, pas au message
        QVERIFY(!greetd.requests[1].contains(u"response"_s));
        QCOMPARE(greetd.requests[2].value(u"response"_s).toString(), u"secret"_s);
        QCOMPARE(greetd.requests[3].value(u"cmd"_s).toArray(), QJsonArray({ u"startnashi"_s }));
        QCOMPARE(greetd.requests[3].value(u"env"_s).toArray(), QJsonArray({ u"A=1"_s }));
    }

    void wrongPasswordThenRetry()
    {
        FakeGreetd greetd;
        greetd.replies = { ask(u"secret"_s, u"Password:"_s),
            { { u"type"_s, u"error"_s }, { u"error_type"_s, u"auth_error"_s },
              { u"description"_s, u"nope"_s } },
            Success,
            ask(u"secret"_s, u"Password:"_s), Success, Success };
        GreetdClient client(greetd.path);
        QSignalSpy failed(&client, &GreetdClient::failed);
        QSignalSpy started(&client, &GreetdClient::started);

        client.login(u"haru"_s, u"faux"_s, { u"x"_s }, {});
        QVERIFY(failed.wait());
        QCOMPARE(failed.first().value(0).toBool(), true);
        // La tentative refusée doit être annulée avant la suivante
        QCOMPARE(greetd.types().last(), u"cancel_session"_s);
        QVERIFY(!client.busy());

        client.login(u"haru"_s, u"juste"_s, { u"x"_s }, {});
        QVERIFY(started.wait());
    }

    void refusesASecondQuestion()
    {
        FakeGreetd greetd;
        greetd.replies = { ask(u"secret"_s, u"Password:"_s), ask(u"visible"_s, u"Code:"_s), Success };
        GreetdClient client(greetd.path);
        QSignalSpy failed(&client, &GreetdClient::failed);

        client.login(u"haru"_s, u"secret"_s, { u"x"_s }, {});
        QVERIFY(failed.wait());
        QCOMPARE(failed.first().value(0).toBool(), false);
        QCOMPARE(failed.first().value(1).toString(), u"Code:"_s);
    }

    void reportsALostConnection()
    {
        FakeGreetd greetd; // aucune réponse : il raccroche
        GreetdClient client(greetd.path);
        QSignalSpy failed(&client, &GreetdClient::failed);
        client.login(u"haru"_s, u"secret"_s, { u"x"_s }, {});
        QVERIFY(failed.wait());
        QVERIFY(!client.busy());

        GreetdClient nowhere(u"/nonexistent/greetd.sock"_s);
        QSignalSpy refused(&nowhere, &GreetdClient::failed);
        nowhere.login(u"haru"_s, u"secret"_s, { u"x"_s }, {});
        QCOMPARE(refused.size(), 1);
        QVERIFY(!nowhere.busy());
    }
};

QTEST_GUILESS_MAIN(TestGreeter)
#include "tst_greeter.moc"
