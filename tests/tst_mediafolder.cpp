#include "mediafolder.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QVariantMap>

class TestMediaFolder : public QObject
{
    Q_OBJECT

private slots:
    void listsAndExpandsMedia()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkdir(QStringLiteral("album")));
        for (const char *name : { "piste10.mp3", "piste2.FLAC", "film.mkv", "notes.txt", ".cache.mp3" }) {
            QFile file(dir.filePath(QString::fromLatin1(name)));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        const QUrl folder = QUrl::fromLocalFile(dir.path());
        const auto url = [&dir](const char *name) {
            return QUrl::fromLocalFile(dir.filePath(QString::fromLatin1(name)));
        };

        const QVariantList entries = MediaFolder::entries(folder, {});
        QCOMPARE(entries.size(), 4);
        QCOMPARE(entries.first().toMap().value(QStringLiteral("isDir")).toBool(), true);
        QCOMPARE(MediaFolder::entries(folder, QStringLiteral("FILM")).size(), 1);

        const QList<QUrl> expected { url("film.mkv"), url("piste2.FLAC"), url("piste10.mp3") };
        QCOMPARE(MediaFolder::expand({ folder }), expected);
        QCOMPARE(MediaFolder::expand({ url("notes.txt"), url("absent.mp3"), url("film.mkv") }),
            QList<QUrl> { url("film.mkv") });
        QVERIFY(MediaFolder::expand({ QUrl() }).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestMediaFolder)
#include "tst_mediafolder.moc"
