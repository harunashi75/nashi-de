#include "subtitlefile.h"

#include <QTest>

class TestSubtitleFile : public QObject
{
    Q_OBJECT

private slots:
    void parsesSrtWithStyles()
    {
        const QString srt = QStringLiteral(
            "1\r\n00:00:01,000 --> 00:00:03,500\r\nBonjour <i>le monde</i>\r\n<font color=\"red\">Deux</font> & trois\r\n\r\n"
            "2\r\n00:01:00,000 --> 00:01:02,000\r\nFin\r\n");
        const auto cues = SubtitleFile::parse(srt, QStringLiteral("srt"));
        QCOMPARE(cues.size(), 2);
        QCOMPARE(cues[0].start, 1000);
        QCOMPARE(cues[0].end, 3500);
        QCOMPARE(cues[0].text, QStringLiteral("Bonjour <i>le monde</i><br>Deux &amp; trois"));
        QCOMPARE(cues[1].start, 60000);
    }

    void parsesVttAndAss()
    {
        const auto vtt = SubtitleFile::parse(QStringLiteral(
            "WEBVTT\n\n00:01.000 --> 00:02.000 align:start\nSalut\n"), QStringLiteral("vtt"));
        QCOMPARE(vtt.size(), 1);
        QCOMPARE(vtt[0].start, 1000);

        const auto ass = SubtitleFile::parse(QStringLiteral(
            "[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n"
            "Dialogue: 0,0:00:02.50,0:00:04.00,Default,,0,0,0,,{\\an8}Un, deux\\Ntrois\n"), QStringLiteral("ass"));
        QCOMPARE(ass.size(), 1);
        QCOMPARE(ass[0].start, 2500);
        QCOMPARE(ass[0].text, QStringLiteral("Un, deux<br>trois"));
    }

    void parsesLrcAndMicroDvd()
    {
        const auto lrc = SubtitleFile::parse(QStringLiteral("[ti:x]\n[00:10.50]Première\n[00:15.00]Seconde\n"), QStringLiteral("lrc"));
        QCOMPARE(lrc.size(), 2);
        QCOMPARE(lrc[0].start, 10500);
        QCOMPARE(lrc[0].end, 15000);

        const auto sub = SubtitleFile::parse(QStringLiteral("{25}{50}Un|Deux\n"), QStringLiteral("sub"), 25);
        QCOMPARE(sub.size(), 1);
        QCOMPARE(sub[0].start, 1000);
        QCOMPARE(sub[0].text, QStringLiteral("Un<br>Deux"));
    }

    void decodesLegacyEncodings()
    {
        QCOMPARE(SubtitleFile::decode("caf\xC3\xA9"), QStringLiteral("café"));
        QCOMPARE(SubtitleFile::decode("caf\xE9"), QStringLiteral("café"));
        QCOMPARE(SubtitleFile::decode("\xEF\xBB\xBF" "ok"), QStringLiteral("ok"));
    }

    void findsTextAtTime()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QFile file(dir.filePath(QStringLiteral("a.srt")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("1\n00:00:01,000 --> 00:00:02,000\nA\n\n2\n00:00:05,000 --> 00:00:06,000\nB\n");
        file.close();

        SubtitleFile subtitles;
        QVERIFY(subtitles.load(QUrl::fromLocalFile(file.fileName())));
        QCOMPARE(subtitles.textAt(500), QString());
        QCOMPARE(subtitles.textAt(1500), QStringLiteral("A"));
        QCOMPARE(subtitles.textAt(3000), QString());
        QCOMPARE(subtitles.textAt(5999), QStringLiteral("B"));
        QCOMPARE(subtitles.textAt(6000), QString());
        QVERIFY(!subtitles.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("absent.srt")))));
        QVERIFY(!subtitles.loaded());
    }
};

QTEST_GUILESS_MAIN(TestSubtitleFile)
#include "tst_subtitlefile.moc"
