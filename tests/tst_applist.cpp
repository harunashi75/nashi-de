// La liste des applications suit ce qui s'installe et se retire, sans rouvrir
// la session
#include "appscanner.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class AppListTest : public QObject
{
    Q_OBJECT

public:
    // Avant l'application : ni les vrais logiciels, ni le vrai cache
    static void initMain()
    {
        static QTemporaryDir root;
        s_root = root.path();
        qputenv("XDG_DATA_HOME", (s_root + u"/home"_s).toUtf8());
        qputenv("XDG_DATA_DIRS", (s_root + u"/system"_s).toUtf8());
        qputenv("XDG_CACHE_HOME", (s_root + u"/cache"_s).toUtf8());
        qputenv("XDG_CONFIG_HOME", (s_root + u"/config"_s).toUtf8());
    }

private slots:
    void followsInstalls_data()
    {
        QTest::addColumn<QString>("folder");
        QTest::addColumn<bool>("exists");
        QTest::newRow("dossier déjà là") << u"/system/applications"_s << true;
        QTest::newRow("dossier créé après") << u"/home/applications"_s << false;
    }

    void followsInstalls()
    {
        QFETCH(QString, folder);
        QFETCH(bool, exists);
        if (exists)
            QVERIFY(QDir().mkpath(s_root + folder));
        AppListModel model;
        QVERIFY(model.appByDesktopId(u"essai"_s).isEmpty());

        QVERIFY(QDir().mkpath(s_root + folder));
        QFile file(s_root + folder + u"/essai.desktop"_s);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("[Desktop Entry]\nType=Application\nName=Essai\nExec=true\n");
        file.close();
        QTRY_VERIFY_WITH_TIMEOUT(!model.appByDesktopId(u"essai"_s).isEmpty(), 10000);

        QVERIFY(file.remove());
        QTRY_VERIFY_WITH_TIMEOUT(model.appByDesktopId(u"essai"_s).isEmpty(), 10000);
    }

private:
    inline static QString s_root;
};

QTEST_GUILESS_MAIN(AppListTest)
#include "tst_applist.moc"
