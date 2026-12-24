// Ce que le bureau lit chez Torrent et l'Atelier : une copie, jamais une attente,
// relue quand l'application annonce un changement. Sur un bus privé.

#include "controls/tableclient.h"
#include "tableremote.h"
#include "torrentclient.h"

#include <QDBusConnection>
#include <QElapsedTimer>
#include <QSignalSpy>
#include <QTemporaryDir>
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

class FakeTable : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nashi.Table")
    Q_PROPERTY(QString Name MEMBER name SCRIPTABLE true)
    Q_PROPERTY(QStringList Columns MEMBER columns SCRIPTABLE true)
    Q_PROPERTY(qlonglong Stamp MEMBER stamp SCRIPTABLE true)

public:
    QString name = u"cartes"_s;
    QStringList columns { u"nom"_s };
    qlonglong stamp = 1;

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

    void table()
    {
        TableClient client;
        FakeTable table;
        m_app.registerObject(u"/org/nashi/Table"_s, &table,
            QDBusConnection::ExportScriptableProperties | QDBusConnection::ExportScriptableSignals);
        QVERIFY(m_app.registerService(u"org.nashi.Table.instance7"_s));
        QTRY_COMPARE(client.current().name, u"cartes"_s);

        table.columns << u"prix"_s;
        emit table.Changed();
        QTRY_COMPARE(client.current().columns.size(), 2);

        // Lire ne fait aucun appel : un Atelier figé ne fige pas le bureau
        QElapsedTimer timer;
        timer.start();
        for (int i = 0; i < 1000; ++i)
            client.current();
        QVERIFY(timer.elapsed() < 200);

        m_app.unregisterService(u"org.nashi.Table.instance7"_s);
        QTRY_VERIFY(client.current().name.isEmpty());
    }

    // Le vrai Atelier : ce qu'on change dans un tableau arrive au bureau
    void workshop_announces_changes()
    {
        QTemporaryDir folder;
        TableClient client;
        TableRemote remote;
        TableDocument table;
        table.create(u"notes"_s, folder.path());
        remote.activated(&table);
        QTRY_COMPARE(client.current().name, u"Notes"_s);
        const qsizetype columns = client.current().columns.size();
        QVERIFY(table.addColumn(u"prix"_s));
        QTRY_COMPARE(client.current().columns.size(), columns + 1);
        const qsizetype rows = client.current().rows.size();
        table.addRow();
        QTRY_COMPARE(client.current().rows.size(), rows + 1);
    }
};

QTEST_MAIN(TestAppClients)
#include "tst_appclients.moc"
