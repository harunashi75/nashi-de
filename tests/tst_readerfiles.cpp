#include "readerfiles.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QTemporaryDir>
#include <QTest>

class TestReaderFiles : public QObject
{
    Q_OBJECT

private slots:
    // L'aperçu gardé sert tant que le film n'a pas changé
    void findsSavedPreview()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        qputenv("XDG_CACHE_HOME", QFile::encodeName(dir.path()));
        QFile film(dir.filePath(QStringLiteral("été à la mer.mkv")));
        QVERIFY(film.open(QIODevice::WriteOnly));
        film.close();
        const QUrl url = QUrl::fromLocalFile(film.fileName());
        QCOMPARE(ReaderFiles::savedPreview(url), QUrl());

        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("thumbnails/large")));
        const QString path = dir.filePath(QStringLiteral("thumbnails/large/")
            + QString::fromLatin1(QCryptographicHash::hash(url.toEncoded(), QCryptographicHash::Md5).toHex())
            + QStringLiteral(".png"));
        QImage image(8, 8, QImage::Format_RGB32);
        image.fill(Qt::red);
        const qint64 modified = QFileInfo(film.fileName()).lastModified().toSecsSinceEpoch();
        image.setText(QStringLiteral("Thumb::MTime"), QString::number(modified));
        QVERIFY(image.save(path));
        QCOMPARE(ReaderFiles::savedPreview(url), QUrl::fromLocalFile(path));

        image.setText(QStringLiteral("Thumb::MTime"), QString::number(modified - 50));
        QVERIFY(image.save(path));
        QCOMPARE(ReaderFiles::savedPreview(url), QUrl());
        QCOMPARE(ReaderFiles::savedPreview(QUrl(QStringLiteral("https://exemple.invalid/a.mkv"))), QUrl());
    }

    void countsWhatIsSeen()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkdir(QStringLiteral("dedans")));
        for (const char *name : { "a.pdf", ".caché" }) {
            QFile file(dir.filePath(QString::fromUtf8(name)));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        QCOMPARE(ReaderFiles::count(QUrl::fromLocalFile(dir.path())), 2);
        QCOMPARE(ReaderFiles::count(QUrl()), 0);
    }
};

QTEST_GUILESS_MAIN(TestReaderFiles)
#include "tst_readerfiles.moc"
