#include "positions.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class TestPositions : public QObject
{
    Q_OBJECT

private slots:
    void keeps_the_page()
    {
        QTemporaryDir directory;
        const QString path = directory.filePath(u"data/positions.json"_s);
        const QUrl file = QUrl::fromLocalFile(u"/home/x/thèse.pdf"_s);
        {
            Positions positions(path, nullptr);
            QCOMPARE(positions.page(file), 0);
            positions.setPage(file, 12);
        }
        Positions positions(path, nullptr);
        QCOMPARE(positions.page(file), 12);
        QCOMPARE(QFile::permissions(path) & (QFileDevice::ReadGroup | QFileDevice::ReadOther),
            QFileDevice::Permissions());
        // Revenu au début : oublié
        positions.setPage(file, 0);
        QCOMPARE(positions.page(file), 0);
        // Pas une adresse réseau
        positions.setPage(QUrl(u"sftp://maison/a.pdf"_s), 3);
        QCOMPARE(positions.page(QUrl(u"sftp://maison/a.pdf"_s)), 0);
    }

    void keeps_the_time_of_long_media_only()
    {
        QTemporaryDir directory;
        Positions positions(directory.filePath(u"positions.json"_s), nullptr);
        const QUrl film = QUrl::fromLocalFile(u"/v/film.mkv"_s);
        const qint64 hour = 60 * 60 * 1000;
        positions.setTime(film, 20 * 60 * 1000, hour);
        QCOMPARE(positions.time(film), 20 * 60 * 1000);
        // Durée pas encore connue : on ne touche à rien
        positions.setTime(film, 0, 0);
        QCOMPARE(positions.time(film), 20 * 60 * 1000);
        // Presque à la fin : la prochaine fois depuis le début
        positions.setTime(film, hour - 60 * 1000, hour);
        QCOMPARE(positions.time(film), 0);
        positions.setTime(film, 5000, hour);
        QCOMPARE(positions.time(film), 0);
        const QUrl song = QUrl::fromLocalFile(u"/m/chanson.mp3"_s);
        positions.setTime(song, 60 * 1000, 2 * 60 * 1000);
        QCOMPARE(positions.time(song), 0);
    }

    void keeps_the_caret_of_a_text()
    {
        QTemporaryDir directory;
        Positions positions(directory.filePath(u"positions.json"_s), nullptr);
        const QString file = u"/home/x/notes.txt"_s;
        QVERIFY(positions.caret(file).isEmpty());
        positions.setCaret(file, 40, 52, 52, 300);
        QCOMPARE(positions.caret(file), QVariantMap({ { u"start"_s, 40 }, { u"end"_s, 52 },
            { u"cursor"_s, 52 }, { u"scroll"_s, 300 } }));
        // Au tout début : oublié
        positions.setCaret(file, 0, 0, 0, 0);
        QVERIFY(positions.caret(file).isEmpty());
    }

    void forgets_the_oldest_files()
    {
        QTemporaryDir directory;
        Positions positions(directory.filePath(u"positions.json"_s), nullptr);
        for (int i = 0; i <= Positions::MaxFiles; ++i) {
            positions.setPage(QUrl::fromLocalFile(u"/d/%1.pdf"_s.arg(i)), 2);
            if (i == 0)
                QTest::qWait(5);
        }
        QCOMPARE(positions.page(QUrl::fromLocalFile(u"/d/0.pdf"_s)), 0);
        QCOMPARE(positions.page(QUrl::fromLocalFile(u"/d/%1.pdf"_s.arg(Positions::MaxFiles))), 2);
    }
};

QTEST_GUILESS_MAIN(TestPositions)
#include "tst_positions.moc"
