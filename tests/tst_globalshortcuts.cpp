#include "globalshortcuts.h"

#include <KGlobalAccel>
#include <KGlobalShortcutInfo>

#include <QDBusConnection>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QSignalSpy>
#include <QTest>
#include <QThread>

using namespace Qt::StringLiterals;

// Faux service : une action « close » de KWin, dont les touches changent.
// KGlobalShortcutInfo ne se construit pas ici : la liste des actions et les
// conflits sont décrits par un jumeau de même signature D-Bus.
struct Info {
    QString id, label, component, componentLabel, context, contextLabel;
    QList<int> keys, defaultKeys;
};
Q_DECLARE_METATYPE(Info)

QDBusArgument &operator<<(QDBusArgument &argument, const Info &info)
{
    argument.beginStructure();
    argument << info.id << info.label << info.component << info.componentLabel << info.context
             << info.contextLabel << info.keys << info.defaultKeys;
    argument.endStructure();
    return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, Info &info)
{
    argument.beginStructure();
    argument >> info.id >> info.label >> info.component >> info.componentLabel >> info.context
        >> info.contextLabel >> info.keys >> info.defaultKeys;
    argument.endStructure();
    return argument;
}

const int DefaultKey = QKeySequence(u"Alt+F4"_s)[0].toCombined();
const int TakenKey = QKeySequence(u"Meta+E"_s)[0].toCombined();

class FakeComponent : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.kglobalaccel.Component")

public:
    int key = DefaultKey;

public slots:
    QList<Info> allShortcutInfos()
    {
        return { { u"close"_s, u"Fermer la fenêtre"_s, u"kwin"_s, u"KWin"_s, u"default"_s, u"default"_s,
            { key }, { DefaultKey } } };
    }
};

class FakeDaemon : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.KGlobalAccel")

public:
    FakeComponent *component = nullptr;

public slots:
    QList<QStringList> allMainComponents() { return { { u"kwin"_s, u"KWin"_s, {}, {} } }; }
    QDBusObjectPath getComponent(const QString &) { return QDBusObjectPath(u"/component/kwin"_s); }
    QList<Info> globalShortcutsByKey(const QKeySequence &key, const KGlobalAccel::MatchType &)
    {
        if (key[0].toCombined() != TakenKey)
            return {};
        return { { u"files"_s, u"Fichiers"_s, u"apps"_s, u"Applications"_s, u"default"_s, u"default"_s, {}, {} } };
    }
    void setForeignShortcutKeys(const QStringList &actionId, const QList<QKeySequence> &keys)
    {
        QCOMPARE(actionId.value(1), u"close"_s);
        component->key = keys.isEmpty() ? 0 : keys.first()[0].toCombined();
    }
};

class TestGlobalShortcuts : public QObject
{
    Q_OBJECT

    QThread m_thread;
    FakeDaemon m_daemon;
    FakeComponent m_component;

private slots:
    void initTestCase()
    {
        qDBusRegisterMetaType<Info>();
        qDBusRegisterMetaType<QList<Info>>();
        qDBusRegisterMetaType<QList<QStringList>>();
        qDBusRegisterMetaType<QKeySequence>();
        qDBusRegisterMetaType<QList<QKeySequence>>();
        qDBusRegisterMetaType<KGlobalAccel::MatchType>();

        // Les appels testés sont bloquants : le service vit à part, sur sa
        // propre connexion
        m_daemon.component = &m_component;
        m_daemon.moveToThread(&m_thread);
        m_component.moveToThread(&m_thread);
        m_thread.start();
        QDBusConnection bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"fake"_s);
        QVERIFY(bus.registerObject(u"/kglobalaccel"_s, &m_daemon, QDBusConnection::ExportAllSlots));
        QVERIFY(bus.registerObject(u"/component/kwin"_s, &m_component, QDBusConnection::ExportAllSlots));
        QVERIFY(bus.registerService(u"org.kde.kglobalaccel"_s));
    }

    void cleanupTestCase()
    {
        m_thread.quit();
        m_thread.wait();
    }

    void listsAssignsAndRestores()
    {
        GlobalShortcuts shortcuts;
        QSignalSpy failed(&shortcuts, &GlobalShortcuts::failed);
        const auto action = [&shortcuts] { return shortcuts.actions().value(0).toMap(); };

        QCOMPARE(shortcuts.component(), u"kwin"_s);
        QCOMPARE(action().value(u"keys"_s).toString(), u"Alt+F4"_s);
        QVERIFY(!action().value(u"custom"_s).toBool());

        shortcuts.assign(u"close"_s, u"Meta+Q"_s);
        QCOMPARE(action().value(u"keys"_s).toString(), u"Meta+Q"_s);
        QVERIFY(action().value(u"custom"_s).toBool());

        // Touches prises ailleurs : rien ne change
        shortcuts.assign(u"close"_s, u"Meta+E"_s);
        QCOMPARE(failed.size(), 1);
        QCOMPARE(action().value(u"keys"_s).toString(), u"Meta+Q"_s);

        shortcuts.assign(u"close"_s, QString());
        QVERIFY(action().value(u"keys"_s).toString().isEmpty());

        shortcuts.restoreDefault(u"close"_s);
        QCOMPARE(action().value(u"keys"_s).toString(), u"Alt+F4"_s);
        QCOMPARE(failed.size(), 1);
    }
};

QTEST_MAIN(TestGlobalShortcuts)
#include "tst_globalshortcuts.moc"
