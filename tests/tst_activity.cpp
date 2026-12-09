// Journal d'activité lu par l'écran de verrouillage (activityfile.h).

#include "services/activityfile.h"

#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class TestActivity : public QObject
{
    Q_OBJECT

private slots:
    void keepsTheLastEntries()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"activity.json"_s);
        QVERIFY(Nashi::Activity::read(path).isEmpty());

        for (int i = 0; i < 8; ++i)
            QVERIFY(Nashi::Activity::record(path, u"notification"_s, u"App%1"_s.arg(i), 1000 + i, 5));
        const auto entries = Nashi::Activity::read(path);
        QCOMPARE(entries.size(), 5);
        QCOMPARE(entries.first().name, u"App3"_s);
        QCOMPARE(entries.last().at, qint64(1007));
        // Lisible par l'utilisateur seul
        QCOMPARE(QFile::permissions(path) & (QFileDevice::ReadGroup | QFileDevice::ReadOther),
                 QFileDevice::Permissions());
    }

    void summarisesSinceTheLock()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"activity.json"_s);
        using namespace Nashi::Activity;
        record(path, u"notification"_s, u"Avant"_s, 100);
        record(path, u"notification"_s, u"Discord"_s, 1000);
        record(path, u"notification"_s, u"Discord"_s, 1100);
        record(path, u"notification"_s, u"Firefox"_s, 1200);
        record(path, u"download"_s, u"arch.iso"_s, 1300);
        record(path, u"download"_s, u"arch.iso"_s, 1400);

        const QVariantMap result = summary(read(path), 1000);
        QCOMPARE(result.value(u"notifications"_s).toInt(), 3);
        QCOMPARE(result.value(u"apps"_s).toStringList(), (QStringList { u"Discord"_s, u"Firefox"_s }));
        QCOMPARE(result.value(u"downloads"_s).toStringList(), QStringList { u"arch.iso"_s });

        const QVariantMap none = summary(read(path), 5000);
        QCOMPARE(none.value(u"notifications"_s).toInt(), 0);
        QVERIFY(none.value(u"downloads"_s).toStringList().isEmpty());
    }

    void toleratesGarbage()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"activity.json"_s);
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("pas du JSON");
        file.close();
        QVERIFY(Nashi::Activity::read(path).isEmpty());
        QVERIFY(Nashi::Activity::record(path, u"download"_s, u"a"_s, 1));
        QCOMPARE(Nashi::Activity::read(path).size(), 1);
        // Sans dossier d'exécution, rien n'est écrit
        QVERIFY(!Nashi::Activity::record(QString(), u"download"_s, u"a"_s, 1));
    }
};

QTEST_GUILESS_MAIN(TestActivity)
#include "tst_activity.moc"
