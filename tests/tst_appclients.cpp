// Ce que le bureau lit chez Torrent : une copie, jamais une attente,
// relue quand l'application annonce un changement. Sur un bus privé.

#include "torrentclient.h"

#include <QDBusConnection>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;

class FakeTorrent : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nashi.Torrent")

public:
    QString json = u"[]"_s;

public slots:
    Q_SCRIPTABLE QString Transfers() { return json; }

signals:
    Q_SCRIPTABLE void Changed();
};

class TestAppClients : public QObject
{
    Q_OBJECT

    // L'application, sur sa propre connexion : un autre client du bus
    QDBusConnection m_app = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"application"_s);

private slots:
    void initTestCase()
    {
        if (!qEnvironmentVariableIsSet("NASHI_ISOLATED_BUS"))
            qFatal("Bus pas isolé : lancer par ctest (data/dbus-isolated.conf)");
    }

    void torrent()
    {
        TorrentClient client;
        QVERIFY(!client.transfers());

        FakeTorrent torrent;
        m_app.registerObject(u"/Torrent"_s, &torrent,
            QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportScriptableSignals);
        torrent.json = uR"([{"name":"ISO","state":"downloading"}])"_s;
        QVERIFY(m_app.registerService(u"org.nashi.Torrent"_s));
        QTRY_VERIFY(client.transfers() && client.transfers()->size() == 1);

        QSignalSpy changed(&client, &TorrentClient::changed);
        torrent.json = u"[]"_s;
        emit torrent.Changed();
        QTRY_COMPARE(client.transfers()->size(), 0);
        QCOMPARE(changed.count(), 1);

        m_app.unregisterService(u"org.nashi.Torrent"_s);
        QTRY_VERIFY(!client.transfers());
    }
};

QTEST_MAIN(TestAppClients)
#include "tst_appclients.moc"
