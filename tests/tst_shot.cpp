#include "kwincapture.h"
#include "shotdocument.h"

#include <QTemporaryDir>
#include <QTest>

#include <unistd.h>

class ShotTest : public QObject
{
    Q_OBJECT

private slots:
    void cropsUndoesAndSavesWithoutOverwriting()
    {
        ShotDocument document;
        QImage image(100, 50, QImage::Format_RGB32);
        image.fill(Qt::red);
        document.setImage(image);

        QVERIFY(!document.crop(10, 10, 1, 20));
        QVERIFY(document.crop(80, 40, 50, 50));
        QCOMPARE(document.image().size(), QSize(20, 10));
        document.undo();
        QCOMPARE(document.image().size(), QSize(100, 50));
        QVERIFY(!document.canUndo());

        QTemporaryDir temporary;
        const QString folder = temporary.filePath(QStringLiteral("Screenshots"));
        const QString first = document.saveTo(folder, QStringLiteral("capture"));
        const QString second = document.saveTo(folder, QStringLiteral("capture"));
        QCOMPARE(first, folder + QStringLiteral("/capture.png"));
        QCOMPARE(second, folder + QStringLiteral("/capture_2.png"));
        QCOMPARE(QImage(second).size(), QSize(100, 50));
        QVERIFY(document.saved());

        const QString chosen = temporary.filePath(QStringLiteral("autre/image"));
        QVERIFY(document.saveAs(chosen));
        QCOMPARE(QImage(chosen).size(), QSize(100, 50));
        QVERIFY(!document.saveAs(QString()));
    }

    void readsRawImageFromPipe()
    {
        QVariantMap description { { "type", "raw" }, { "width", 2 }, { "height", 2 },
            { "stride", 8 }, { "format", int(QImage::Format_RGB32) } };
        const QRgb pixels[4] = { qRgb(255, 0, 0), qRgb(0, 255, 0), qRgb(0, 0, 255), qRgb(1, 2, 3) };

        int channel[2];
        QCOMPARE(pipe(channel), 0);
        QCOMPARE(write(channel[1], pixels, sizeof pixels), ssize_t(sizeof pixels));
        close(channel[1]);
        const QImage image = KWinCapture::readImage(channel[0], description);
        QCOMPARE(image.size(), QSize(2, 2));
        QCOMPARE(image.pixel(1, 1), pixels[3]);

        // Image tronquée : refusée
        QCOMPARE(pipe(channel), 0);
        QCOMPARE(write(channel[1], pixels, 8), ssize_t(8));
        close(channel[1]);
        QVERIFY(KWinCapture::readImage(channel[0], description).isNull());
    }
};

QTEST_MAIN(ShotTest)
#include "tst_shot.moc"
