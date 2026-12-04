#include "pdffolder.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

class PdfFolderTest : public QObject
{
    Q_OBJECT

private slots:
    void listsFoldersThenPdfs()
    {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString root = temporary.filePath(QStringLiteral("Dossier #1 é ?"));
        QVERIFY(QDir().mkpath(root + QStringLiteral("/zeta")));
        for (const char *name : { "Rapport 100% #2.PDF", "notes.pdf", "image.png", ".cache.pdf" }) {
            QFile file(root + QLatin1Char('/') + QString::fromUtf8(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }

        const QUrl folder = QUrl::fromLocalFile(root);
        QStringList names;
        for (const QVariant &entry : PdfFolder::entries(folder, QString()))
            names << entry.toMap().value(QStringLiteral("name")).toString();
        QCOMPARE(names, QStringList({ "zeta", "notes.pdf", "Rapport 100% #2.PDF" }));

        const auto filtered = PdfFolder::entries(folder, QStringLiteral("rapport"));
        QCOMPARE(filtered.size(), 1);
        QCOMPARE(filtered.first().toMap().value(QStringLiteral("url")).toUrl().toLocalFile(),
            root + QStringLiteral("/Rapport 100% #2.PDF"));

        QCOMPARE(PdfFolder::parentFolder(folder).toLocalFile(), temporary.path());
        QVERIFY(PdfFolder::entries(QUrl(), QString()).isEmpty());
    }
};

QTEST_GUILESS_MAIN(PdfFolderTest)
#include "tst_pdffolder.moc"
