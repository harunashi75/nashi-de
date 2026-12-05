#include "loginsettings.h"

#include <KConfig>
#include <KConfigGroup>

#include <QDBusUnixFileDescriptor>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

// Assistant KAuth simulé : écrit le fichier reçu comme le vrai, sans root
struct FakeHelper
{
    QString configFile;
    QString error;
    QString lastAction;
    QVariantMap lastArgs;
    QByteArray wallpaperBytes;

    LoginSettings::Runner runner()
    {
        return [this](const QString &action, const QVariantMap &args, std::function<void(const QString &)> done) {
            lastAction = action;
            lastArgs = args;
            if (error.isEmpty() && action == u"save"_s) {
                QFile file(configFile);
                if (file.open(QIODevice::WriteOnly | QIODevice::Truncate))
                    file.write(args.value(u"config"_s).toString().toUtf8());
                // Lit l'image par le descripteur, comme l'assistant
                for (const QString &name : args.value(u"wallpapers"_s).toStringList()) {
                    const auto fd = args.value(u"_fd_"_s + name).value<QDBusUnixFileDescriptor>();
                    QFile in;
                    if (fd.isValid() && in.open(fd.fileDescriptor(), QIODevice::ReadOnly))
                        wallpaperBytes = in.readAll();
                }
            }
            done(error);
        };
    }
};

class TestLoginSettings : public QObject
{
    Q_OBJECT

    QTemporaryDir dir;
    QString configFile;
    QString greeterHome;
    QString image;

    void writeConfig(const QByteArray &text)
    {
        QFile file(configFile);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(text);
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QFile::remove(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/nashisettingsrc"_s);
        configFile = dir.filePath(u"plasmalogin.conf"_s);
        greeterHome = dir.filePath(u"greeter"_s);
        QDir().mkpath(greeterHome);
        image = dir.filePath(u"montagne.png"_s);
        QImage picture(8, 8, QImage::Format_RGB32);
        picture.fill(Qt::blue);
        QVERIFY(picture.save(image));
    }

    void readsExistingConfig()
    {
        writeConfig("[Autologin]\nUser=haru\nSession=plasma.desktop\nRelogin=true\n\n"
                    "[Greeter]\nShowClock=false\nPreselectedSession=nashi.desktop\n\n"
                    "[Greeter][Wallpaper][org.kde.image][General]\nImage=file://" + greeterHome.toUtf8() + "/wallpapers/old.jpg\n");
        FakeHelper helper { configFile };
        LoginSettings login(configFile, greeterHome, helper.runner());
        const QVariantMap s = login.settings();
        QCOMPARE(s.value(u"autologinUser"_s).toString(), u"haru"_s);
        QCOMPARE(s.value(u"autologinSession"_s).toString(), u"plasma.desktop"_s);
        QCOMPARE(s.value(u"relogin"_s).toBool(), true);
        QCOMPARE(s.value(u"showClock"_s).toBool(), false);
        QCOMPARE(s.value(u"preselectedSession"_s).toString(), u"nashi.desktop"_s);
        // Image recopiée par KDE : l'original n'est pas connu
        QCOMPARE(s.value(u"wallpaperUnknown"_s).toBool(), true);
        QVERIFY(!login.dirty());
    }

    void savesKeepingOtherKeys()
    {
        writeConfig("[General]\nNumlock=on\n\n[Autologin]\nUser=haru\nSession=plasma.desktop\nRelogin=true\n\n"
                    "[Greeter][Wallpaper][org.kde.image][General]\nImage=file://" + greeterHome.toUtf8() + "/wallpapers/old.jpg\n"
                    "PreviewImage=file:///tmp/preview.jpg\n");
        FakeHelper helper { configFile };
        LoginSettings login(configFile, greeterHome, helper.runner());
        QSignalSpy applied(&login, &LoginSettings::applied);

        login.set(u"autologinUser"_s, QString());
        QCOMPARE(login.settings().value(u"relogin"_s).toBool(), false);
        login.set(u"showClock"_s, false);
        login.set(u"preselectedUser"_s, u"zoe"_s);
        login.set(u"wallpaper"_s, QUrl::fromLocalFile(image).toString());
        QVERIFY(login.dirty());

        login.apply();
        QCOMPARE(applied.size(), 1);
        QCOMPARE(helper.lastAction, u"save"_s);
        QCOMPARE(helper.lastArgs.value(u"wallpapers"_s).toStringList(), QStringList { u"montagne.png"_s });
        QFile original(image);
        QVERIFY(original.open(QIODevice::ReadOnly));
        QCOMPARE(helper.wallpaperBytes, original.readAll());

        KConfig written(configFile, KConfig::SimpleConfig);
        QCOMPARE(written.group(u"General"_s).readEntry("Numlock", QString()), u"on"_s);
        QVERIFY(!written.group(u"Autologin"_s).hasKey("User"));
        QVERIFY(!written.group(u"Autologin"_s).hasKey("Relogin"));
        const KConfigGroup greeter = written.group(u"Greeter"_s);
        QCOMPARE(greeter.readEntry("ShowClock", true), false);
        QCOMPARE(greeter.readEntry("PreselectedUser", QString()), u"zoe"_s);
        QCOMPARE(greeter.readEntry("WallpaperPluginId", QString()), u"org.kde.image"_s);
        const KConfigGroup imageGroup = greeter.group(u"Wallpaper"_s).group(u"org.kde.image"_s).group(u"General"_s);
        QCOMPARE(imageGroup.readEntry("Image", QString()), QUrl::fromLocalFile(greeterHome + u"/wallpapers/montagne.png"_s).toString());
        QVERIFY(!imageGroup.hasKey("PreviewImage"));

        // Relu : l'image d'origine est retenue, rien n'est en attente
        QVERIFY(!login.dirty());
        QCOMPARE(login.settings().value(u"wallpaper"_s).toString(), image);
        QCOMPARE(login.settings().value(u"wallpaperUnknown"_s).toBool(), false);

        // Nouvel enregistrement : l'image est renvoyée (l'assistant vide le dossier)
        login.set(u"showClock"_s, true);
        login.apply();
        QCOMPARE(helper.lastArgs.value(u"wallpapers"_s).toStringList(), QStringList { u"montagne.png"_s });
        QVERIFY(!KConfig(configFile, KConfig::SimpleConfig).group(u"Greeter"_s).hasKey("ShowClock"));

        // Fond par défaut : plus d'image
        login.set(u"wallpaper"_s, QString());
        login.apply();
        QVERIFY(!helper.lastArgs.contains(u"wallpapers"_s));
        QVERIFY(!KConfig(configFile, KConfig::SimpleConfig).group(u"Greeter"_s).hasKey("WallpaperPluginId"));
    }

    void enablesAutologin()
    {
        writeConfig("");
        FakeHelper helper { configFile };
        LoginSettings login(configFile, greeterHome, helper.runner());
        login.set(u"autologinUser"_s, u"haru"_s);
        login.set(u"autologinSession"_s, u"nashi.desktop"_s);
        login.set(u"relogin"_s, true);
        login.apply();
        const KConfig written(configFile, KConfig::SimpleConfig);
        const KConfigGroup autologin = written.group(u"Autologin"_s);
        QCOMPARE(autologin.readEntry("User", QString()), u"haru"_s);
        QCOMPARE(autologin.readEntry("Session", QString()), u"nashi.desktop"_s);
        QCOMPARE(autologin.readEntry("Relogin", false), true);
    }

    void keepsOtherWallpaperPlugin()
    {
        writeConfig("[Greeter]\nWallpaperPluginId=org.kde.color\n\n"
                    "[Greeter][Wallpaper][org.kde.color][General]\nColor=10,20,30\n");
        FakeHelper helper { configFile };
        LoginSettings login(configFile, greeterHome, helper.runner());
        QCOMPARE(login.settings().value(u"otherWallpaper"_s).toBool(), true);
        login.set(u"showClock"_s, false);
        login.apply();
        KConfig written(configFile, KConfig::SimpleConfig);
        QCOMPARE(written.group(u"Greeter"_s).readEntry("WallpaperPluginId", QString()), u"org.kde.color"_s);
        QCOMPARE(written.group(u"Greeter"_s).group(u"Wallpaper"_s).group(u"org.kde.color"_s).group(u"General"_s)
                     .readEntry("Color", QString()), u"10,20,30"_s);
    }

    void reportsRefusalAndKeepsChanges()
    {
        writeConfig("");
        FakeHelper helper { configFile, u"Autorisation refusée"_s };
        LoginSettings login(configFile, greeterHome, helper.runner());
        QSignalSpy failed(&login, &LoginSettings::failed);
        login.set(u"showClock"_s, false);
        login.apply();
        QCOMPARE(failed.size(), 1);
        QVERIFY(failed.first().first().toString().contains(u"Autorisation refusée"_s));
        QVERIFY(login.dirty());
        QVERIFY(!login.busy());

        login.revert();
        QVERIFY(!login.dirty());
    }

    void syncsUserFiles()
    {
        const QString config = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
        QDir().mkpath(config);
        QFile kxkb(config + u"/kxkbrc"_s);
        QVERIFY(kxkb.open(QIODevice::WriteOnly));
        kxkb.write("[Layout]\nLayoutList=fr\n");
        kxkb.close();

        FakeHelper helper { configFile };
        LoginSettings login(configFile, greeterHome, helper.runner());
        QSignalSpy synced(&login, &LoginSettings::synced);
        login.syncUserSettings();
        QCOMPARE(synced.size(), 1);
        QCOMPARE(helper.lastAction, u"sync"_s);
        QVERIFY(helper.lastArgs.value(u"kxkbrc"_s).toString().contains(u"LayoutList=fr"_s));
        QVERIFY(helper.lastArgs.contains(u"NightColor"_s));
    }
};

QTEST_GUILESS_MAIN(TestLoginSettings)
#include "tst_loginsettings.moc"
