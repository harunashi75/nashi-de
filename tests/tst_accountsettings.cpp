#include "accountsettings.h"

#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QFile>
#include <QImage>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <crypt.h>

using namespace Qt::StringLiterals;

// Faux AccountsService, sur le bus de session privé du test
// (dbus-run-session) : jamais les vrais comptes de la machine
class FakeUser : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Accounts.User")
    Q_PROPERTY(qulonglong Uid MEMBER uid)
    Q_PROPERTY(QString UserName MEMBER userName)
    Q_PROPERTY(QString RealName MEMBER realName)
    Q_PROPERTY(int AccountType MEMBER accountType)
    Q_PROPERTY(QString IconFile MEMBER iconFile)
    Q_PROPERTY(bool Locked MEMBER locked)
    Q_PROPERTY(bool SystemAccount MEMBER systemAccount)

public:
    qulonglong uid = 0;
    QString userName;
    QString realName;
    int accountType = 0;
    QString iconFile;
    bool locked = false;
    bool systemAccount = false;
    QString passwordHash;
    QString path;
    // Refuser comme polkit quand personne ne s'authentifie
    static inline bool denied = false;

public slots:
    void SetRealName(const QString &name)
    {
        if (refuse())
            return;
        realName = name;
        emit Changed();
    }
    void SetPassword(const QString &hash, const QString &)
    {
        if (refuse())
            return;
        passwordHash = hash;
        locked = false;
        emit Changed();
    }
    void SetAccountType(int type)
    {
        if (refuse())
            return;
        accountType = type;
        emit Changed();
    }
    void SetIconFile(const QString &file)
    {
        if (refuse())
            return;
        iconFile = file;
        emit Changed();
    }

signals:
    void Changed();

private:
    bool refuse()
    {
        if (denied)
            sendErrorReply(u"org.freedesktop.Accounts.Error.PermissionDenied"_s, u"Not authorized"_s);
        return denied;
    }
};

class FakeAccounts : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Accounts")

public:
    ~FakeAccounts() override { qDeleteAll(users); }

    QList<FakeUser *> users;

    FakeUser *add(qulonglong uid, const QString &name, const QString &real, int type = 0, bool system = false)
    {
        auto *user = new FakeUser;
        user->uid = uid;
        user->userName = name;
        user->realName = real;
        user->accountType = type;
        user->systemAccount = system;
        user->path = u"/org/freedesktop/Accounts/User"_s + QString::number(uid);
        QDBusConnection::sessionBus().registerObject(user->path, user,
            QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals | QDBusConnection::ExportAllProperties);
        users.append(user);
        return user;
    }

    FakeUser *byUid(qulonglong uid) const
    {
        for (FakeUser *user : users) {
            if (user->uid == uid)
                return user;
        }
        return nullptr;
    }

public slots:
    QList<QDBusObjectPath> ListCachedUsers()
    {
        QList<QDBusObjectPath> paths;
        for (FakeUser *user : std::as_const(users))
            paths.append(QDBusObjectPath(user->path));
        return paths;
    }
    QDBusObjectPath FindUserById(qlonglong uid)
    {
        if (FakeUser *user = byUid(uid))
            return QDBusObjectPath(user->path);
        sendErrorReply(u"org.freedesktop.Accounts.Error.Failed"_s, u"No such user"_s);
        return {};
    }
    QDBusObjectPath CreateUser(const QString &name, const QString &real, int type)
    {
        for (FakeUser *user : std::as_const(users)) {
            if (user->userName == name) {
                sendErrorReply(u"org.freedesktop.Accounts.Error.UserExists"_s, u"exists"_s);
                return {};
            }
        }
        FakeUser *user = add(2000 + users.size(), name, real, type);
        user->locked = true;
        emit UserAdded(QDBusObjectPath(user->path));
        return QDBusObjectPath(user->path);
    }
    void DeleteUser(qlonglong uid, bool removeFiles)
    {
        FakeUser *user = byUid(uid);
        lastRemoveFiles = removeFiles;
        users.removeAll(user);
        QDBusConnection::sessionBus().unregisterObject(user->path);
        emit UserDeleted(QDBusObjectPath(user->path));
        user->deleteLater();
    }

signals:
    void UserAdded(const QDBusObjectPath &user);
    void UserDeleted(const QDBusObjectPath &user);

public:
    bool lastRemoveFiles = false;
};

class TestAccountSettings : public QObject
{
    Q_OBJECT

    const QString service = u"org.nashi.test.Accounts"_s;
    FakeAccounts fake;

    static QStringList names(const AccountSettings &accounts)
    {
        QStringList list;
        for (const QVariant &user : accounts.users())
            list.append(user.toMap().value(u"userName"_s).toString());
        return list;
    }

    static QVariantMap find(const AccountSettings &accounts, const QString &name)
    {
        for (const QVariant &user : accounts.users()) {
            if (user.toMap().value(u"userName"_s) == name)
                return user.toMap();
        }
        return {};
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        auto bus = QDBusConnection::sessionBus();
        QVERIFY2(bus.isConnected(), "lancer le test dans dbus-run-session");
        QVERIFY(bus.registerService(service));
        QVERIFY(bus.registerObject(u"/org/freedesktop/Accounts"_s, &fake, QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals));
        fake.add(1001, u"zoe"_s, u"Zoé"_s);
        fake.add(1000, u"haru"_s, u"Haru"_s, 1);
        fake.add(1002, u"alice"_s, QString());
        fake.add(970, u"gdm"_s, QString(), 0, true);
    }

    void listsAccountsSessionFirst()
    {
        AccountSettings accounts(QDBusConnection::sessionBus(), service, 1000);
        QVERIFY(accounts.available());
        // Session en tête, puis ordre du nom affiché ; comptes système cachés
        QCOMPARE(names(accounts), (QStringList{ u"haru"_s, u"alice"_s, u"zoe"_s }));
        QCOMPARE(accounts.currentUser().value(u"admin"_s).toBool(), true);
        QCOMPARE(find(accounts, u"zoe"_s).value(u"current"_s).toBool(), false);
    }

    void unavailableWithoutService()
    {
        AccountSettings accounts(QDBusConnection::sessionBus(), u"org.nashi.test.Missing"_s, 1000);
        QVERIFY(!accounts.available());
        QVERIFY(accounts.users().isEmpty());
    }

    void changesOwnAccount()
    {
        AccountSettings accounts(QDBusConnection::sessionBus(), service, 1000);
        QSignalSpy done(&accounts, &AccountSettings::done);
        const QString path = accounts.currentUser().value(u"path"_s).toString();

        accounts.setRealName(path, u"  Haru N.  "_s);
        QVERIFY(done.wait());
        QCOMPARE(accounts.currentUser().value(u"realName"_s).toString(), u"Haru N."_s);

        accounts.setPassword(path, u"secret été"_s);
        QVERIFY(done.wait());
        const QByteArray hash = fake.byUid(1000)->passwordHash.toLatin1();
        QVERIFY(hash.startsWith('$'));
        crypt_data data {};
        QCOMPARE(QByteArray(crypt_r("secret été", hash.constData(), &data)), hash);

        // Photo : recadrée au carré, 256 px au plus
        QTemporaryDir dir;
        QImage wide(800, 400, QImage::Format_RGB32);
        wide.fill(Qt::red);
        const QString source = dir.filePath(u"wide.png"_s);
        QVERIFY(wide.save(source));
        accounts.setPicture(path, QUrl::fromLocalFile(source));
        QVERIFY(done.wait());
        const QImage stored(fake.byUid(1000)->iconFile);
        QCOMPARE(stored.size(), QSize(256, 256));
        QVERIFY(accounts.currentUser().value(u"iconFile"_s).toString().startsWith(u"file://"_s));
    }

    void reportsRefusal()
    {
        AccountSettings accounts(QDBusConnection::sessionBus(), service, 1000);
        QSignalSpy failed(&accounts, &AccountSettings::failed);
        FakeUser::denied = true;
        accounts.setAdmin(find(accounts, u"zoe"_s).value(u"path"_s).toString(), true);
        QVERIFY(failed.wait());
        FakeUser::denied = false;
        QVERIFY(failed.first().first().toString().contains(u"administrateur"_s));
        QCOMPARE(fake.byUid(1001)->accountType, 0);
        QVERIFY(!accounts.busy());
    }

    void createsChangesAndDeletes()
    {
        AccountSettings accounts(QDBusConnection::sessionBus(), service, 1000);
        QSignalSpy done(&accounts, &AccountSettings::done);
        QSignalSpy failed(&accounts, &AccountSettings::failed);

        accounts.createUser(u"Bad Name"_s, QString(), u"x"_s, false);
        QCOMPARE(failed.size(), 1);

        accounts.createUser(u"marie"_s, u"Marie Curie"_s, u"radium"_s, true);
        QVERIFY(done.wait());
        QCOMPARE(done.last().first().toString(), u"create"_s);
        const QVariantMap marie = find(accounts, u"marie"_s);
        QCOMPARE(marie.value(u"realName"_s).toString(), u"Marie Curie"_s);
        QCOMPARE(marie.value(u"admin"_s).toBool(), true);
        // Mot de passe posé juste après la création : compte utilisable
        QCOMPARE(marie.value(u"locked"_s).toBool(), false);

        accounts.createUser(u"marie"_s, QString(), u"x"_s, false);
        QVERIFY(failed.wait());
        QCOMPARE(failed.last().first().toString(), u"Ce nom d’utilisateur est déjà pris."_s);

        accounts.setAdmin(marie.value(u"path"_s).toString(), false);
        QVERIFY(done.wait());
        QCOMPARE(find(accounts, u"marie"_s).value(u"admin"_s).toBool(), false);

        // Le compte de la session ne se supprime pas
        failed.clear();
        accounts.deleteUser(accounts.currentUser().value(u"path"_s).toString(), true);
        QCOMPARE(failed.size(), 1);

        accounts.deleteUser(marie.value(u"path"_s).toString(), true);
        QVERIFY(done.wait());
        QVERIFY(fake.lastRemoveFiles);
        QVERIFY(find(accounts, u"marie"_s).isEmpty());
    }

    void userNames()
    {
        QVERIFY(AccountSettings::checkUserName(u"marie-2_b"_s).isEmpty());
        QVERIFY(!AccountSettings::checkUserName(QString()).isEmpty());
        QVERIFY(!AccountSettings::checkUserName(u"2marie"_s).isEmpty());
        QVERIFY(!AccountSettings::checkUserName(u"Marie"_s).isEmpty());
        QVERIFY(!AccountSettings::checkUserName(u"marié"_s).isEmpty());
        QVERIFY(!AccountSettings::checkUserName(QString(33, u'a')).isEmpty());

        QCOMPARE(AccountSettings::suggestUserName(u"Élodie Martin"_s), u"elodie"_s);
        QCOMPARE(AccountSettings::suggestUserName(u"  42 Zoë"_s), QString());
        QCOMPARE(AccountSettings::suggestUserName(u"Jean-Luc"_s), u"jean-luc"_s);
        QVERIFY(AccountSettings::hashPassword(QString()).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestAccountSettings)
#include "tst_accountsettings.moc"
