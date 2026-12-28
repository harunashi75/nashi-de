#include "officefile.h"

#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class TestOfficeFile : public QObject
{
    Q_OBJECT

private slots:
    void neverOverwrites()
    {
        QTemporaryDir dir;
        const QString folder = dir.filePath(u"Documents"_s);
        const QString first = OfficeFile::create(folder, u"lettre à Paul"_s, u"odt"_s);
        QCOMPARE(QFileInfo(first).fileName(), u"lettre à Paul.odt"_s);
        QCOMPARE(QFileInfo(first).size(), 0);
        QCOMPARE(QFileInfo(OfficeFile::create(folder, u"lettre à Paul"_s, u"odt"_s)).fileName(), u"lettre à Paul 2.odt"_s);
        QVERIFY(OfficeFile::create(u"/proc/nashi"_s, u"x"_s, u"odt"_s).isEmpty());
    }

    void namesStayInTheFolder()
    {
        QCOMPARE(OfficeFile::cleanName(u"  ../budget  2027 "_s), u"-budget 2027"_s);
        QCOMPARE(OfficeFile::cleanName(u"..."_s), QString());
    }
};

QTEST_GUILESS_MAIN(TestOfficeFile)
#include "tst_officefile.moc"
