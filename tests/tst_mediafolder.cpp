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

    void expandsPlaylistsStreamsAndFindsSubtitles()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        for (const char *name : { "film.mkv", "film.fr.srt", "film.en.ass", "autre.srt", "son.opus", "clip.m2ts" }) {
            QFile file(dir.filePath(QString::fromLatin1(name)));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        QFile list(dir.filePath(QStringLiteral("liste.m3u")));
        QVERIFY(list.open(QIODevice::WriteOnly));
        list.write("#EXTM3U\nson.opus\nabsent.mp3\nhttp://example.org/radio\n");
        list.close();

        const QUrl folder = QUrl::fromLocalFile(dir.path());
        const auto url = [&](const char *name) { return QUrl::fromLocalFile(dir.filePath(QString::fromLatin1(name))); };
        const QList<QUrl> expected { url("son.opus"), QUrl(QStringLiteral("http://example.org/radio")) };
        QCOMPARE(MediaFolder::expand({ url("liste.m3u") }), expected);
        QCOMPARE(MediaFolder::expand({ QUrl(QStringLiteral("https://example.org/a.mp4")) }).size(), 1);
        QCOMPARE(MediaFolder::entries(folder, QStringLiteral("clip")).size(), 1);

        const QVariantList subtitles = MediaFolder::subtitlesFor(url("film.mkv"));
        QCOMPARE(subtitles.size(), 2);
        QCOMPARE(subtitles.at(0).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("en"));
        QCOMPARE(subtitles.at(1).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("fr"));
        QCOMPARE(MediaFolder::entries(folder, QString(), true).size(), 3);
    }
};

QTEST_GUILESS_MAIN(TestMediaFolder)
#include "tst_mediafolder.moc"
