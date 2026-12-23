#include "firefoxtheme.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class TestFirefoxTheme : public QObject
{
    Q_OBJECT

    static void put(const QString &path, const QByteArray &content)
    {
        QDir().mkpath(QFileInfo(path).path());
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(content);
    }

    static QByteArray get(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

private slots:
    void installsAndUpdatesWithoutTouchingYourOwn()
    {
        QTemporaryDir dir;
        const QString source = dir.filePath(u"source"_s);
        const QString firefox = dir.filePath(u"firefox"_s);
        put(source + u"/userChrome.css"_s, "/* Nashi : 1 */");
        put(source + u"/userContent.css"_s, "/* Nashi : 1 */");
        put(firefox + u"/profiles.ini"_s,
            "[Profile0]\nPath=a\nIsRelative=1\n[Profile1]\nPath=b\nIsRelative=1\n[Profile2]\nPath=absent\n");
        put(firefox + u"/a/user.js"_s, "user_pref(\"x\", 1);");
        put(firefox + u"/b/chrome/userChrome.css"_s, "/* la mienne */");

        QVERIFY(NashiFirefoxTheme::apply(firefox, source));
        QCOMPARE(get(firefox + u"/a/chrome/userChrome.css"_s), QByteArray("/* Nashi : 1 */"));
        QCOMPARE(get(firefox + u"/a/user.js"_s), QByteArray("user_pref(\"x\", 1);\n"
            "user_pref(\"toolkit.legacyUserProfileCustomizations.stylesheets\", true);\n"));
        // Une feuille à toi : rien ne change dans ce profil
        QCOMPARE(get(firefox + u"/b/chrome/userChrome.css"_s), QByteArray("/* la mienne */"));
        QVERIFY(!QFile::exists(firefox + u"/b/user.js"_s));
        QVERIFY(!QDir(firefox + u"/absent"_s).exists());

        QVERIFY(!NashiFirefoxTheme::apply(firefox, source));
        put(source + u"/userChrome.css"_s, "/* Nashi : 2 */");
        QVERIFY(NashiFirefoxTheme::apply(firefox, source));
        QCOMPARE(get(firefox + u"/a/chrome/userChrome.css"_s), QByteArray("/* Nashi : 2 */"));
    }

    void withoutFirefoxNothingHappens()
    {
        QTemporaryDir dir;
        QVERIFY(!NashiFirefoxTheme::apply(dir.filePath(u"rien"_s), dir.path()));
        QVERIFY(!QDir(dir.filePath(u"rien"_s)).exists());
    }
};

QTEST_GUILESS_MAIN(TestFirefoxTheme)
#include "tst_firefoxtheme.moc"
