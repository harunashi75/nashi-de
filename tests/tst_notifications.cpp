// Serveur de notifications du bureau : boutons des applications, notifications
// remplacées, et ce que D-Bus n'expose pas.

#include "managers/notificationmanager.h"
#include "services/notificationservice.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;

class TestNotifications : public QObject
{
    Q_OBJECT

private slots:
    void actions_reach_the_application()
    {
        NotificationManager manager;
        NotificationService service(&manager);
        QSignalSpy invoked(&service, &NotificationService::ActionInvoked);
        QSignalSpy closed(&service, &NotificationService::NotificationClosed);

        const uint id = service.Notify(u"Nashi Web"_s, 0, {}, u"Téléchargement terminé"_s, u"essai.txt"_s,
            { u"default"_s, u"Ouvrir"_s, u"folder"_s, u"Afficher dans le dossier"_s }, {}, -1);
        QCOMPARE(manager.count(), 1);

        // Une clé que l'application n'a pas proposée : rien
        manager.invokeAction(id, u"supprimer"_s);
        QCOMPARE(invoked.count(), 0);
        QCOMPARE(manager.count(), 1);

        manager.invokeAction(id, u"folder"_s);
        QCOMPARE(invoked.count(), 1);
        QCOMPARE(invoked.first().at(0).toUInt(), id);
        QCOMPARE(invoked.first().at(1).toString(), u"folder"_s);
        // Elle a servi : retirée, et l'application le sait (raison 2)
        QCOMPARE(manager.count(), 0);
        QCOMPARE(closed.count(), 1);
        QCOMPARE(closed.first().at(1).toUInt(), 2u);

        // Plus là : un second clic ne fait rien
        manager.invokeAction(id, u"default"_s);
        QCOMPARE(invoked.count(), 1);
    }

    void newest_first()
    {
        NotificationManager manager;
        NotificationService service(&manager);
        const auto titles = [&manager] {
            QStringList list;
            for (const QVariant &item : manager.notifications())
                list << item.toMap().value(u"summary"_s).toString();
            return list;
        };
        const uint first = service.Notify(u"A"_s, 0, {}, u"Première"_s, {}, {}, {}, 0);
        service.Notify(u"B"_s, 0, {}, u"Deuxième"_s, {}, {}, {}, 0);
        QCOMPARE(titles(), (QStringList { u"Deuxième"_s, u"Première"_s }));
        // Une avancée du texte garde sa place, un nouveau titre remonte
        service.Notify(u"A"_s, first, {}, u"Première"_s, u"50 %"_s, {}, {}, 0);
        QCOMPARE(titles(), (QStringList { u"Deuxième"_s, u"Première"_s }));
        service.Notify(u"A"_s, first, {}, u"Terminé"_s, {}, {}, {}, 0);
        QCOMPARE(titles(), (QStringList { u"Terminé"_s, u"Deuxième"_s }));
    }

    void only_the_latest_are_kept()
    {
        NotificationManager manager;
        NotificationService service(&manager);
        QSignalSpy closed(&service, &NotificationService::NotificationClosed);
        const uint first = service.Notify(u"A"_s, 0, {}, u"Première"_s, {}, {}, {}, 0);
        for (int i = 0; i < NotificationManager::MaximumKept; ++i)
            service.Notify(u"A"_s, 0, {}, u"Suite"_s, {}, {}, {}, 0);
        QCOMPARE(manager.count(), NotificationManager::MaximumKept);
        // La plus ancienne est partie, et son application le sait
        QCOMPARE(closed.count(), 1);
        QCOMPARE(closed.first().at(0).toUInt(), first);
        QCOMPARE(closed.first().at(1).toUInt(), 4u);
    }

    void resident_notifications_stay()
    {
        NotificationManager manager;
        NotificationService service(&manager);
        QSignalSpy invoked(&service, &NotificationService::ActionInvoked);
        const uint id = service.Notify(u"Lecteur"_s, 0, {}, u"Titre"_s, {}, { u"next"_s, u"Suivant"_s },
            { { u"resident"_s, true } }, -1);
        manager.invokeAction(id, u"next"_s);
        manager.invokeAction(id, u"next"_s);
        QCOMPARE(invoked.count(), 2);
        QCOMPARE(manager.count(), 1);
    }

    void a_new_title_shows_again()
    {
        NotificationManager manager;
        NotificationService service(&manager);
        QSignalSpy added(&manager, &NotificationManager::notificationAdded);
        const uint id = service.Notify(u"Nashi Web"_s, 0, {}, u"Téléchargement en cours"_s, u"a.iso"_s, {}, {}, -1);
        QCOMPARE(added.count(), 1);
        // L'avancée du texte seul : pas de nouvelle bulle
        QCOMPARE(service.Notify(u"Nashi Web"_s, id, {}, u"Téléchargement en cours"_s, u"a.iso 50 %"_s, {}, {}, -1), id);
        QCOMPARE(added.count(), 1);
        QCOMPARE(service.Notify(u"Nashi Web"_s, id, {}, u"Téléchargement terminé"_s, u"a.iso"_s,
            { u"default"_s, u"Ouvrir"_s }, {}, -1), id);
        QCOMPARE(added.count(), 2);
        QCOMPARE(added.last().first().toMap().value(u"actions"_s).toStringList().size(), 2);
        QCOMPARE(manager.count(), 1);
    }

    void announces_actions()
    {
        NotificationManager manager;
        NotificationService service(&manager);
        QVERIFY(service.GetCapabilities().contains(u"actions"_s));
    }

    // Un autre programme ne peut pas cliquer à la place de l'utilisateur
    void clicks_are_not_on_dbus()
    {
        if (!QDBusConnection::sessionBus().isConnected())
            QSKIP("pas de bus de session");
        NotificationManager manager;
        NotificationService service(&manager);
        QVERIFY(service.registerService());
        QDBusInterface remote(u"org.freedesktop.Notifications"_s, u"/org/freedesktop/Notifications"_s,
            u"org.freedesktop.Notifications"_s);
        const QDBusReply<uint> id = remote.call(u"Notify"_s, u"Essai"_s, 0u, QString(), u"Titre"_s, QString(),
            QStringList { u"default"_s, u"Ouvrir"_s }, QVariantMap(), -1);
        QVERIFY(id.isValid());
        QSignalSpy invoked(&service, &NotificationService::ActionInvoked);
        const QDBusMessage click = remote.call(u"invokeAction"_s, id.value(), u"default"_s);
        QCOMPARE(click.type(), QDBusMessage::ErrorMessage);
        QCOMPARE(invoked.count(), 0);
        service.unregisterService();
    }
};

QTEST_GUILESS_MAIN(TestNotifications)
#include "tst_notifications.moc"
