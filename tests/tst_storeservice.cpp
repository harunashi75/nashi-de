#include "catalog.h"
#include "store.h"
#include "storeservice.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;

// Le service D-Bus du Store : tout le monde peut chercher et montrer, seuls
// les composants de Nashi installent, retirent ou mettent à jour. Le catalogue
// est vide : une demande acceptée ne fait rien.
class StoreServiceTest : public QObject
{
    Q_OBJECT

    // Une autre connexion au bus : l'appel passe vraiment par le bus
    static QDBusMessage call(const QString &method, const QVariantList &arguments = {})
    {
        static const QDBusConnection client = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"client"_s);
        auto message = QDBusMessage::createMethodCall(QLatin1String(StoreService::Service),
            QLatin1String(StoreService::Path), QLatin1String(StoreService::Service), method);
        message.setArguments(arguments);
        QDBusPendingCallWatcher watcher(client.asyncCall(message, 5000));
        QSignalSpy finished(&watcher, &QDBusPendingCallWatcher::finished);
        if (!watcher.isFinished())
            finished.wait(6000);
        return watcher.reply();
    }

    static void actions()
    {
        QTest::addColumn<QString>("method");
        QTest::addColumn<QVariantList>("arguments");
        const QString id = u"org.example.App"_s;
        QTest::newRow("Install") << u"Install"_s << QVariantList { id, QString() };
        QTest::newRow("Remove") << u"Remove"_s << QVariantList { id };
        QTest::newRow("Update") << u"Update"_s << QVariantList { id };
        QTest::newRow("UpdateAll") << u"UpdateAll"_s << QVariantList {};
        QTest::newRow("InstallSet") << u"InstallSet"_s << QVariantList { u"inconnu"_s };
        QTest::newRow("Launch") << u"Launch"_s << QVariantList { id };
        QTest::newRow("Cancel") << u"Cancel"_s << QVariantList { id };
    }

private slots:
    void other_programs_cannot_act_data()
    {
        actions();
        // Seulement refusés : acceptés, ils attendraient le catalogue
        QTest::newRow("UpdateSystem") << u"UpdateSystem"_s << QVariantList {};
        QTest::newRow("UpdateEverything") << u"UpdateEverything"_s << QVariantList {};
        QTest::newRow("CheckUpdates") << u"CheckUpdates"_s << QVariantList {};
    }
    void other_programs_cannot_act()
    {
        QFETCH(QString, method);
        QFETCH(QVariantList, arguments);
        StoreCatalog catalog;
        Store store(&catalog, nullptr, nullptr);
        StoreService service(&store, { u"/usr/bin/nashi-desktop"_s });
        QVERIFY(service.registerOnBus());

        const QDBusMessage reply = call(method, arguments);
        QCOMPARE(reply.type(), QDBusMessage::ErrorMessage);
        QCOMPARE(reply.errorName(), u"org.freedesktop.DBus.Error.AccessDenied"_s);
    }

    void nashi_can_act_data() { actions(); }
    void nashi_can_act()
    {
        QFETCH(QString, method);
        QFETCH(QVariantList, arguments);
        StoreCatalog catalog;
        Store store(&catalog, nullptr, nullptr);
        StoreService service(&store, { QCoreApplication::applicationFilePath() });
        QVERIFY(service.registerOnBus());

        const QDBusMessage reply = call(method, arguments);
        QVERIFY2(reply.type() == QDBusMessage::ReplyMessage, qPrintable(reply.errorMessage()));
    }

    void everyone_can_look()
    {
        StoreCatalog catalog;
        Store store(&catalog, nullptr, nullptr);
        StoreService service(&store, {});
        QVERIFY(service.registerOnBus());
        QSignalSpy shown(&service, &StoreService::showRequested);

        QCOMPARE(call(u"UpdateCount"_s).type(), QDBusMessage::ReplyMessage);
        QCOMPARE(call(u"Details"_s, { u"org.example.App"_s }).type(), QDBusMessage::ReplyMessage);
        QCOMPARE(call(u"Show"_s, { u"updates"_s, QString(), QString() }).type(), QDBusMessage::ReplyMessage);
        QCOMPARE(shown.size(), 1);
    }

    void cleanup()
    {
        QDBusConnection::sessionBus().unregisterObject(QLatin1String(StoreService::Path));
        QDBusConnection::sessionBus().unregisterService(QLatin1String(StoreService::Service));
    }
};

QTEST_GUILESS_MAIN(StoreServiceTest)
#include "tst_storeservice.moc"
