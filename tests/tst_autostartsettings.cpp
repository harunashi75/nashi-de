#include "autostartsettings.h"

#include <KConfigGroup>
#include <KDesktopFile>

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class TestAutostartSettings : public QObject
{
    Q_OBJECT

    QTemporaryDir systemDir;
    QString userDir;

    void writeEntry(const QString &dir, const QString &id, const QString &body)
    {
        QDir().mkpath(dir);
        QFile file(dir + u'/' + id);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("[Desktop Entry]\nType=Application\n" + body.toUtf8());
    }

    static QVariantMap find(const AutostartSettings &settings, const QString &id)
    {
        for (const QVariant &entry : settings.entries()) {
            if (entry.toMap().value(u"id"_s) == id)
                return entry.toMap();
        }
        return {};
    }

    static QStringList ids(const AutostartSettings &settings)
    {
        QStringList list;
        for (const QVariant &entry : settings.entries())
            list.append(entry.toMap().value(u"id"_s).toString());
        return list;
    }

private slots:
    void initTestCase()
    {
        // Dossiers du test : jamais ceux de la session
        QStandardPaths::setTestModeEnabled(true);
        qputenv("XDG_CONFIG_DIRS", systemDir.path().toUtf8());
        userDir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/autostart"_s;
        QDir(userDir).removeRecursively();
        QFile::remove(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/kwinrc"_s);

        const QString system = systemDir.path() + u"/autostart"_s;
        writeEntry(system, u"zeal.desktop"_s, u"Name=Zeal\nComment=Documentation\nExec=zeal\nIcon=zeal\n"_s);
        writeEntry(system, u"applet.desktop"_s, u"Name=Applet\nExec=applet\n"_s);
        // Pas montrés : service, réservé à Plasma, géré par Nashi, absent
        writeEntry(system, u"wallet.desktop"_s, u"Name=Wallet\nExec=wallet\nNoDisplay=true\n"_s);
        writeEntry(system, u"plasma-only.desktop"_s, u"Name=Plasma only\nExec=x\nOnlyShowIn=KDE;\n"_s);
        writeEntry(system, u"powerdevil.desktop"_s, u"Name=PowerDevil\nExec=powerdevil\n"_s);
        writeEntry(system, u"missing.desktop"_s, u"Name=Missing\nExec=missing\nTryExec=/nonexistent/nashi-tool\n"_s);
        writeEntry(system, u"nashi-only.desktop"_s, u"Name=Nashi only\nExec=x\nOnlyShowIn=Nashi;\n"_s);
    }

    void listsWhatNashiStarts()
    {
        AutostartSettings settings;
        QCOMPARE(ids(settings), (QStringList{ u"applet.desktop"_s, u"nashi-only.desktop"_s, u"zeal.desktop"_s }));
        const QVariantMap zeal = find(settings, u"zeal.desktop"_s);
        QCOMPARE(zeal.value(u"comment"_s).toString(), u"Documentation"_s);
        QCOMPARE(zeal.value(u"enabled"_s).toBool(), true);
        QCOMPARE(zeal.value(u"removable"_s).toBool(), false);
    }

    void disablesAndRestoresSystemEntry()
    {
        AutostartSettings settings;
        QVERIFY(settings.setEnabled(u"zeal.desktop"_s, false));
        const QString copy = userDir + u"/zeal.desktop"_s;
        QVERIFY(QFile::exists(copy));
        QCOMPARE(KDesktopFile(copy).desktopGroup().readEntry("Hidden", false), true);
        QCOMPARE(find(settings, u"zeal.desktop"_s).value(u"enabled"_s).toBool(), false);
        // Toujours décrite par l'entrée du système, et pas supprimable
        QCOMPARE(find(settings, u"zeal.desktop"_s).value(u"name"_s).toString(), u"Zeal"_s);

        QSignalSpy failed(&settings, &AutostartSettings::failed);
        QVERIFY(!settings.remove(u"zeal.desktop"_s));
        QCOMPARE(failed.size(), 1);

        QVERIFY(settings.setEnabled(u"zeal.desktop"_s, true));
        QVERIFY(!QFile::exists(copy));
        QCOMPARE(find(settings, u"zeal.desktop"_s).value(u"enabled"_s).toBool(), true);
    }

    void keepsUserOverride()
    {
        // Copie personnelle modifiée à la main : réactivée, pas effacée
        writeEntry(userDir, u"applet.desktop"_s, u"Name=My applet\nExec=applet --tray\nHidden=true\n"_s);
        AutostartSettings settings;
        QCOMPARE(find(settings, u"applet.desktop"_s).value(u"enabled"_s).toBool(), false);
        QVERIFY(settings.setEnabled(u"applet.desktop"_s, true));
        QVERIFY(QFile::exists(userDir + u"/applet.desktop"_s));
        const QVariantMap applet = find(settings, u"applet.desktop"_s);
        QCOMPARE(applet.value(u"enabled"_s).toBool(), true);
        QCOMPARE(applet.value(u"command"_s).toString(), u"applet --tray"_s);
        QFile::remove(userDir + u"/applet.desktop"_s);
    }

    void addsAndRemovesScript()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"Mon script $1.sh"_s);
        QFile script(path);
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\n");
        script.close();

        AutostartSettings settings;
        QSignalSpy failed(&settings, &AutostartSettings::failed);
        // Pas encore exécutable : refusé avec une explication
        QVERIFY(!settings.addScript(QUrl::fromLocalFile(path)));
        QVERIFY(failed.first().first().toString().contains(u"chmod +x"_s));

        script.setPermissions(script.permissions() | QFile::ExeOwner);
        QVERIFY(settings.addScript(QUrl::fromLocalFile(path)));
        QVERIFY(settings.addScript(QUrl::fromLocalFile(path)));
        const QVariantMap first = find(settings, u"nashi-script-mon-script-1.desktop"_s);
        QCOMPARE(first.value(u"name"_s).toString(), u"Mon script $1.sh"_s);
        QCOMPARE(first.value(u"removable"_s).toBool(), true);
        const QString exec = KDesktopFile(userDir + u"/nashi-script-mon-script-1.desktop"_s)
                                 .desktopGroup().readEntry("Exec", QString());
        QCOMPARE(exec, u"\""_s + QString(path).replace(u"$"_s, u"\\$"_s) + u"\""_s);
        QVERIFY(!find(settings, u"nashi-script-mon-script-1-2.desktop"_s).isEmpty());

        // Désactivé puis réactivé : reste une entrée personnelle
        QVERIFY(settings.setEnabled(u"nashi-script-mon-script-1.desktop"_s, false));
        QCOMPARE(find(settings, u"nashi-script-mon-script-1.desktop"_s).value(u"enabled"_s).toBool(), false);
        QVERIFY(settings.setEnabled(u"nashi-script-mon-script-1.desktop"_s, true));

        QVERIFY(settings.remove(u"nashi-script-mon-script-1.desktop"_s));
        QVERIFY(settings.remove(u"nashi-script-mon-script-1-2.desktop"_s));
        QVERIFY(find(settings, u"nashi-script-mon-script-1.desktop"_s).isEmpty());
        QVERIFY(!QFile::exists(userDir + u"/nashi-script-mon-script-1.desktop"_s));
    }

    void refusesUnknownIds()
    {
        AutostartSettings settings;
        QVERIFY(!settings.setEnabled(u"../kwinrc"_s, false));
        QVERIFY(!settings.setEnabled(u"nothing.desktop"_s, false));
    }
};

QTEST_GUILESS_MAIN(TestAutostartSettings)
#include "tst_autostartsettings.moc"
