#include "storeclient.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusContext>
#include <QElapsedTimer>
#include <QSignalSpy>
#include <QTest>
#include <QTimer>

using namespace Qt::StringLiterals;
using namespace Core;

// Un Store lent sur le bus : chaque réponse attend un peu
class SlowStore : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nashi.Store")

public:
    static constexpr int Delay = 150;
    QStringList installed;

    void later(const QVariant &value)
    {
        setDelayedReply(true);
        QTimer::singleShot(Delay, this, [call = message(), bus = connection(), value]() mutable {
            bus.send(call.createReply(value));
        });
    }

public slots:
    QString Sets() { later(u"[]"_s); return {}; }
    QString Find(const QString &, int) { later(uR"([{"id":"org.example.fake","name":"Exemple","exact":true}])"_s); return {}; }
    QString Details(const QString &) { later(uR"({"id":"org.example.fake","name":"Exemple","sourceLabel":"Flathub"})"_s); return {}; }
    bool Install(const QString &id, const QString &) { installed.append(id); later(true); return false; }
};

// Le vrai client, sur un bus à part : le bureau n'attend jamais le Store
class StoreClientTest : public QObject
{
    Q_OBJECT

private slots:
    // Sur un bus ordinaire, D-Bus lancerait le vrai Store installé, et il
    // installerait pour de bon
    void initTestCase()
    {
        const auto names = QDBusConnection::sessionBus().interface()->activatableServiceNames();
        QVERIFY(names.isValid());
        if (names.value().contains(u"org.nashi.Store"_s))
            qFatal("Bus pas isolé : lancer par ctest (data/dbus-isolated.conf)");
    }

    void theDesktopKeepsMoving()
    {
        auto bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"store"_s);
        SlowStore slow;
        QVERIFY(bus.registerObject(u"/org/nashi/Store"_s, &slow, QDBusConnection::ExportAllSlots));
        QVERIFY(bus.registerService(u"org.nashi.Store"_s));

        NashiCore core(nullptr);
        StoreClient client;
        StoreCapabilities store(client.sources());
        store.registerIn(core);
        QSignalSpy responded(&core, &NashiCore::responded);

        QElapsedTimer clock;
        clock.start();
        QVERIFY(core.run({ u"store.install"_s, u"exemple"_s }).later);
        // Quatre réponses lentes suivent : l'appel, lui, est déjà rentré
        QVERIFY2(clock.elapsed() < SlowStore::Delay, qPrintable(QString::number(clock.elapsed())));

        QVERIFY(responded.wait(5000));
        QVERIFY2(responded.first().at(1).toBool(), qPrintable(responded.first().at(2).toString()));
        QCOMPARE(slow.installed, QStringList { u"org.example.fake"_s });
        QVERIFY(clock.elapsed() >= 4 * SlowStore::Delay);
        bus.unregisterService(u"org.nashi.Store"_s);
    }

    void noStoreIsSaid()
    {
        NashiCore core(nullptr);
        StoreClient client;
        StoreCapabilities store(client.sources());
        store.registerIn(core);
        QSignalSpy responded(&core, &NashiCore::responded);
        core.run({ u"store.install"_s, u"exemple"_s });
        QVERIFY(responded.size() == 1 || responded.wait(5000));
        QVERIFY(!responded.first().at(1).toBool());
        QVERIFY(!core.working());
    }
};

QTEST_GUILESS_MAIN(StoreClientTest)
#include "tst_storeclient.moc"
