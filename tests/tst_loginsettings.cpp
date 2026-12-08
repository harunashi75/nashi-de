#include "loginsettings.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

class TestLoginSettings : public QObject
{
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> dir;
    LoginConfig::Paths paths;
    QString error;

    static void write(const QString &path, const QByteArray &content)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(content);
    }

    static QByteArray content(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    // nashi-login-config sans pkexec ni root
    LoginSettings::Runner runner()
    {
        return [this](const QByteArray &request, std::function<void(const QString &)> done) {
            done(error.isEmpty() ? LoginConfig::apply(request, paths) : error);
        };
    }

private slots:
    void init()
    {
        dir = std::make_unique<QTemporaryDir>();
        error.clear();
        paths = { dir->filePath(u"greetd"_s), dir->filePath(u"passwd"_s),
                  { dir->filePath(u"sessions"_s) }, u"/usr/lib/nashi-greeter-session"_s };
        QDir().mkpath(paths.directory);
        QDir().mkpath(paths.sessionDirectories.first());
        write(paths.passwd, "root:x:0:0::/root:/bin/bash\nharu:x:1000:1000:Haru:/home/haru:/bin/bash\n");
        write(dir->filePath(u"sessions/nashi.desktop"_s),
              "[Desktop Entry]\nName=Nashi DE\nExec=/bin/sh\nDesktopNames=Nashi;KDE;\n");
    }

    void defaults()
    {
        LoginSettings login(paths, true, runner());
        QCOMPARE(login.settings().value(u"autologinUser"_s).toString(), QString());
        QCOMPARE(login.settings().value(u"showClock"_s).toBool(), true);
        QCOMPARE(login.sessions().size(), 1);
        QVERIFY(!login.dirty());
    }

    // Fichier écrit par nashi-install ou la clé live : sans « env »
    void readsInstallerFile()
    {
        write(paths.directory + u"/nashi.toml"_s,
              "[default_session]\ncommand = \"x\"\nuser = \"greeter\"\n\n"
              "[initial_session]\ncommand = \"/bin/sh\"\nuser = \"haru\"\n");
        LoginSettings login(paths, true, runner());
        QCOMPARE(login.settings().value(u"autologinUser"_s).toString(), u"haru"_s);
        QCOMPARE(login.settings().value(u"autologinSession"_s).toString(), u"nashi"_s);
    }

    void autologinOnAndOff()
    {
        LoginSettings login(paths, true, runner());
        QSignalSpy applied(&login, &LoginSettings::applied);
        login.set(u"autologinUser"_s, u"haru"_s);
        login.set(u"autologinSession"_s, u"nashi"_s);
        login.apply();
        QCOMPARE(applied.size(), 1);
        QVERIFY(!login.dirty());
        const QByteArray toml = content(paths.directory + u"/nashi.toml"_s);
        QVERIFY(toml.contains("[initial_session]\ncommand = \"env XDG_SESSION_TYPE=wayland "
                              "XDG_SESSION_DESKTOP=nashi XDG_CURRENT_DESKTOP=Nashi:KDE /bin/sh\"\n"
                              "user = \"haru\""));
        QVERIFY(toml.startsWith("# ") && toml.contains("[general]\nservice = \"nashi-greeter\"\n"));

        login.set(u"autologinUser"_s, QString());
        login.apply();
        QVERIFY(!QFile::exists(paths.directory + u"/nashi.toml"_s));
    }

    // Sans « service », greetd prend son propre PAM : KWallet resterait fermé
    void everyConfigurationUsesNashiPam()
    {
        for (const auto *file : { "apps/greeter/greetd.toml.in", "apps/install/nashi-install-run",
                                  "packaging/iso/airootfs/etc/greetd/nashi.toml" }) {
            const QByteArray text = content(QStringLiteral(NASHI_SOURCE_DIR "/") + QLatin1StringView(file));
            QVERIFY2(text.contains("nashi-greeter\"") || text.contains("nashi-greeter\\\""), file);
            QVERIFY2(text.contains("[general]\nservice = "), file);
        }
        QVERIFY(QFile::exists(QStringLiteral(NASHI_SOURCE_DIR "/apps/greeter/nashi-greeter.pam")));
    }

    void greeterChoicesAndWallpaper()
    {
        const QString image = dir->filePath(u"montagne.png"_s);
        write(image, "image");
        LoginSettings login(paths, true, runner());
        login.set(u"preselectedUser"_s, u"haru"_s);
        login.set(u"showClock"_s, false);
        login.set(u"wallpaper"_s, QString(u"file://"_s + image));
        login.apply();

        const LoginConfig::Settings read = LoginConfig::read(paths);
        QCOMPARE(read.preselectedUser, u"haru"_s);
        QCOMPARE(read.showClock, false);
        QCOMPARE(read.wallpaperName, u"montagne.png"_s);
        QCOMPARE(content(read.wallpaper), QByteArray("image"));

        // Un autre réglage garde l'image
        login.set(u"showClock"_s, true);
        login.apply();
        QCOMPARE(content(LoginConfig::read(paths).wallpaper), QByteArray("image"));

        login.set(u"wallpaper"_s, QString());
        login.apply();
        QCOMPARE(LoginConfig::read(paths).wallpaper, QString());
        QVERIFY(!QFile::exists(read.wallpaper));
    }

    void refusesUnknownValues_data()
    {
        QTest::addColumn<QByteArray>("request");
        QTest::newRow("not json") << QByteArray("x");
        QTest::newRow("root") << QByteArray(R"({"autologinUser":"root","autologinSession":"nashi"})");
        QTest::newRow("session") << QByteArray(R"({"autologinUser":"haru","autologinSession":"../x"})");
        QTest::newRow("preselected") << QByteArray(R"({"preselectedUser":"nobody"})");
        QTest::newRow("image") << QByteArray(R"({"wallpaper":"set","wallpaperName":"a.sh","wallpaperData":"eA=="})");
    }

    void refusesUnknownValues()
    {
        QFETCH(QByteArray, request);
        QVERIFY(!LoginConfig::apply(request, paths).isEmpty());
        QVERIFY(QDir(paths.directory).isEmpty());
    }

    void failureKeepsChanges()
    {
        error = u"refusé"_s;
        LoginSettings login(paths, true, runner());
        QSignalSpy failed(&login, &LoginSettings::failed);
        login.set(u"showClock"_s, false);
        login.apply();
        QCOMPARE(failed.size(), 1);
        QVERIFY(login.dirty());
        QVERIFY(!login.busy());
    }
};

QTEST_GUILESS_MAIN(TestLoginSettings)
#include "tst_loginsettings.moc"
