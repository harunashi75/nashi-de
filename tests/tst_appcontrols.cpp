#include "appcontrols.h"
#include "controls/appcontrolsclient.h"

#include <QDBusConnection>
#include <QSignalSpy>
#include <QtTest>

using namespace Qt::StringLiterals;

// Une app déclare ses contrôles (kit/appcontrols.h), le bureau les trouve sur
// D-Bus et renvoie les gestes à elle seule. Sans bus de session : ignoré.
class TstAppControls : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        if (!QDBusConnection::sessionBus().isConnected())
            QSKIP("pas de bus de session");
    }

    void kindsRoundTrip()
    {
        AppControlsClient::Entry entry { u"org.nashi.Controls.p42x1"_s, u"lecture"_s, {}, true, {} };
        const QString kind = AppControlsClient::kind(entry, u"seek"_s);
        QCOMPARE(kind, u"appcontrol.lecture.p42x1.seek"_s);
        const auto [service, local] = AppControlsClient::split(kind);
        QCOMPARE(service, entry.service);
        QCOMPARE(local, u"seek"_s);
        // Un kind de l'app qui porte des points reste entier
        QCOMPARE(AppControlsClient::split(u"appcontrol.lecture.p42x1.a.b"_s).second, u"a.b"_s);
        QVERIFY(AppControlsClient::split(u"volume.up"_s).first.isEmpty());
        QVERIFY(AppControlsClient::split(u"appcontrol.lecture"_s).first.isEmpty());
    }

    void declaredControlsReachTheDesktop()
    {
        AppControlsClient client;
        QVERIFY(client.entries().isEmpty());

        AppControls controls;
        controls.setProperty("name", u"lecture"_s);
        controls.setProperty("title", u"Lecture"_s);
        // Rien à montrer tant que l'app n'a rien déclaré
        client.refresh();
        QTest::qWait(300);
        QVERIFY(client.entries().isEmpty());

        controls.setProperty("parts", QVariantList { QVariantMap {
            { u"type"_s, u"level"_s }, { u"id"_s, u"position"_s }, { u"value"_s, 40 }, { u"set"_s, u"seek"_s } } });
        controls.setProperty("active", true);
        client.refresh();
        QTRY_COMPARE(client.entries().size(), 1);
        const auto entry = client.entry(u"lecture"_s);
        QCOMPARE(entry.title, u"Lecture"_s);
        QVERIFY(entry.active);
        QCOMPARE(entry.parts.first().toMap().value(u"value"_s).toInt(), 40);
        QCOMPARE(entry.parts.first().toMap().value(u"set"_s).toString(), u"seek"_s);

        // Le geste revient à l'app, avec son kind et sa valeur
        QSignalSpy spy(&controls, &AppControls::activated);
        client.activate(entry.service, u"seek"_s, u"60"_s);
        QTRY_COMPARE(spy.size(), 1);
        QCOMPARE(spy.first().at(0).toString(), u"seek"_s);
        QCOMPARE(spy.first().at(1).toString(), u"60"_s);

        // Un service inconnu ne reçoit rien
        client.activate(u"org.nashi.Controls.nope"_s, u"seek"_s, u"1"_s);
        QTest::qWait(200);
        QCOMPARE(spy.size(), 1);
    }

    void withdrawnWhenTheAppGoes()
    {
        AppControlsClient client;
        {
            AppControls controls;
            controls.setProperty("name", u"page"_s);
            controls.setProperty("parts", QVariantList { QVariantMap { { u"type"_s, u"info"_s }, { u"text"_s, u"x"_s } } });
            client.refresh();
            QTRY_COMPARE(client.entries().size(), 1);
        }
        QTRY_VERIFY(client.entries().isEmpty());
    }
};

QTEST_MAIN(TstAppControls)
#include "tst_appcontrols.moc"
