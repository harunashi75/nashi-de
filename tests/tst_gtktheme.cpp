#include "gtktheme.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class TestGtkTheme : public QObject
{
    Q_OBJECT

    static QString read(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    }

private slots:
    void names()
    {
        QCOMPARE(NashiGtkTheme::themeName(true), u"Nashi"_s);
        QCOMPARE(NashiGtkTheme::themeName(false), u"NashiLight"_s);
    }

    void changesOnlyTheTheme()
    {
        QTemporaryDir config;
        QVERIFY(QDir(config.path()).mkpath(u"gtk-3.0"_s));
        QFile file(config.filePath(u"gtk-3.0/settings.ini"_s));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("[Settings]\ngtk-theme-name=Breeze-Dark\ngtk-font-name=Ubuntu,  10\n"
                   "gtk-icon-theme-name=Nashi\n");
        file.close();

        QCOMPARE(NashiGtkTheme::current(config.path()), u"Breeze-Dark"_s);
        QVERIFY(NashiGtkTheme::apply(config.path(), true));
        QCOMPARE(NashiGtkTheme::current(config.path()), u"Nashi"_s);
        const QString text = read(config.filePath(u"gtk-3.0/settings.ini"_s));
        QVERIFY(text.contains(u"gtk-font-name=Ubuntu,  10\n"_s));
        QVERIFY(text.contains(u"gtk-icon-theme-name=Nashi\n"_s));
        QVERIFY(text.contains(u"gtk-application-prefer-dark-theme=true\n"_s));
        QCOMPARE(text.count(u"gtk-theme-name"_s), 1);
        // GTK 4 n'avait pas de fichier : il le reçoit
        QVERIFY(read(config.filePath(u"gtk-4.0/settings.ini"_s)).contains(u"gtk-theme-name=Nashi"_s));

        // Rien à changer : rien n'est récrit
        QVERIFY(!NashiGtkTheme::apply(config.path(), true));
        QVERIFY(NashiGtkTheme::apply(config.path(), false));
        QCOMPARE(NashiGtkTheme::current(config.path()), u"NashiLight"_s);
        QVERIFY(read(config.filePath(u"gtk-3.0/settings.ini"_s)).contains(u"gtk-application-prefer-dark-theme=false\n"_s));
    }

    void noFileAtAll()
    {
        QTemporaryDir config;
        QCOMPARE(NashiGtkTheme::current(config.path()), QString());
        QVERIFY(NashiGtkTheme::apply(config.path(), true));
        QCOMPARE(read(config.filePath(u"gtk-3.0/settings.ini"_s)),
                 u"[Settings]\ngtk-theme-name=Nashi\ngtk-application-prefer-dark-theme=true\n"_s);
    }
};

QTEST_GUILESS_MAIN(TestGtkTheme)
#include "tst_gtktheme.moc"
