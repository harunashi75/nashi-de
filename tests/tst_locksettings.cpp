#include "locksettings.h"

#include <KConfig>
#include <KConfigGroup>

#include <QFile>
#include <QStandardPaths>
#include <QTest>
#include <QUrl>

using namespace Qt::StringLiterals;

class TestLockSettings : public QObject
{
    Q_OBJECT

    QString path;

    void writeConfig(const QByteArray &text)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(text);
    }

    KConfigGroup daemon(KConfig &config) { return config.group(u"Daemon"_s); }

private slots:
    void initTestCase()
    {
        // ~/.qttest : jamais le kscreenlockerrc de la session
        QStandardPaths::setTestModeEnabled(true);
        path = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/kscreenlockerrc"_s;
    }

    void readsDefaults()
    {
        QFile::remove(path);
        LockSettings lock;
        const QVariantMap o = lock.options();
        QCOMPARE(o.value(u"timeout"_s).toInt(), 5);
        QCOMPARE(o.value(u"lockOnResume"_s).toBool(), true);
        QCOMPARE(o.value(u"grace"_s).toInt(), 5);
        QCOMPARE(o.value(u"wallpaper"_s).toString(), QString());
        QCOMPARE(o.value(u"otherWallpaper"_s).toBool(), false);
    }

    void readsSessionStyleFile()
    {
        // Comme sur la machine de test : seulement Timeout
        writeConfig("[Daemon]\nTimeout=10\n");
        LockSettings lock;
        QCOMPARE(lock.options().value(u"timeout"_s).toInt(), 10);

        writeConfig("[Daemon]\nAutolock=false\nTimeout=10\nRequirePassword=false\n"
                    "[Greeter]\nWallpaperPlugin=org.kde.color\n");
        LockSettings other;
        QCOMPARE(other.options().value(u"timeout"_s).toInt(), 0);
        QCOMPARE(other.options().value(u"grace"_s).toInt(), -1);
        QCOMPARE(other.options().value(u"otherWallpaper"_s).toBool(), true);
    }

    void writesWhatKScreenLockerReads()
    {
        writeConfig("[Daemon]\nTimeout=10\n");
        LockSettings lock;
        lock.setNotifyKWin(false);

        lock.setTimeout(0);
        {
            KConfig config(path, KConfig::SimpleConfig);
            QCOMPARE(daemon(config).readEntry("Autolock", true), false);
            // Le délai reste pour la prochaine activation
            QCOMPARE(daemon(config).readEntry("Timeout", 0), 10);
        }
        QCOMPARE(lock.options().value(u"timeout"_s).toInt(), 0);

        lock.setTimeout(15);
        lock.setLockOnResume(false);
        lock.setGrace(-1);
        {
            KConfig config(path, KConfig::SimpleConfig);
            QCOMPARE(daemon(config).readEntry("Autolock", false), true);
            QCOMPARE(daemon(config).readEntry("Timeout", 0), 15);
            QCOMPARE(daemon(config).readEntry("LockOnResume", true), false);
            QCOMPARE(daemon(config).readEntry("RequirePassword", true), false);
        }
        QCOMPARE(lock.options().value(u"grace"_s).toInt(), -1);

        lock.setGrace(30);
        {
            KConfig config(path, KConfig::SimpleConfig);
            QCOMPARE(daemon(config).readEntry("RequirePassword", false), true);
            QCOMPARE(daemon(config).readEntry("LockGrace", 0), 30);
        }
        QCOMPARE(lock.options().value(u"grace"_s).toInt(), 30);
    }

    void setsWallpaper()
    {
        writeConfig("[Greeter][Wallpaper][org.kde.image][General]\nPreviewImage=file:///tmp/p.jpg\n");
        LockSettings lock;
        lock.setNotifyKWin(false);

        lock.setWallpaper(u"file:///home/test/Images/lac.jpg"_s);
        {
            KConfig config(path, KConfig::SimpleConfig);
            QCOMPARE(config.group(u"Greeter"_s).readEntry("WallpaperPlugin", QString()), u"org.kde.image"_s);
            const KConfigGroup general = config.group(u"Greeter"_s).group(u"Wallpaper"_s)
                                             .group(u"org.kde.image"_s).group(u"General"_s);
            QCOMPARE(general.readEntry("Image", QString()), u"file:///home/test/Images/lac.jpg"_s);
            QVERIFY(!general.hasKey("PreviewImage"));
            // Lu par l'écran de verrouillage Nashi
            QCOMPARE(config.group(u"Greeter"_s).group(u"LnF"_s).group(u"General"_s)
                         .readEntry("wallpaperImage", QString()),
                     u"/home/test/Images/lac.jpg"_s);
        }
        QCOMPARE(lock.options().value(u"wallpaper"_s).toString(), u"/home/test/Images/lac.jpg"_s);

        lock.setWallpaper(QString());
        {
            KConfig config(path, KConfig::SimpleConfig);
            QVERIFY(!config.group(u"Greeter"_s).hasKey("WallpaperPlugin"));
            QVERIFY(!config.group(u"Greeter"_s).group(u"LnF"_s).group(u"General"_s).hasKey("wallpaperImage"));
        }
        QCOMPARE(lock.options().value(u"wallpaper"_s).toString(), QString());
    }
};

QTEST_GUILESS_MAIN(TestLockSettings)
#include "tst_locksettings.moc"
