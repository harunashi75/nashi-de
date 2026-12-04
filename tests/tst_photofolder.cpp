#include "photofolder.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

namespace {

QStringList names(const QList<QUrl> &urls)
{
    QStringList result;
    for (const QUrl &url : urls)
        result << url.fileName();
    return result;
}

}

class PhotoFolderTest : public QObject
{
    Q_OBJECT

private slots:
    void listsImagesInNaturalOrder()
    {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString root = temporary.filePath(QStringLiteral("Vacances #1 é ?"));
        QVERIFY(QDir().mkpath(root + QStringLiteral("/zoo")));
        for (const char *name : { "photo10.png", "photo2.PNG", "notes.pdf", ".cache.png" }) {
            QFile file(root + QLatin1Char('/') + QString::fromUtf8(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        const auto url = [&root](const QString &name) { return QUrl::fromLocalFile(root + QLatin1Char('/') + name); };
        const QStringList visible { "photo2.PNG", "photo10.png" };

        const auto entries = PhotoFolder::entries(QUrl::fromLocalFile(root), QString());
        QCOMPARE(entries.size(), 3);
        QCOMPARE(entries.first().toMap().value(QStringLiteral("name")).toString(), QStringLiteral("zoo"));

        // Une image amène ses voisines, un dossier son contenu
        QCOMPARE(names(PhotoFolder::album({ url("photo10.png") })), visible);
        QCOMPARE(names(PhotoFolder::album({ QUrl::fromLocalFile(root) })), visible);
        QCOMPARE(names(PhotoFolder::album({ url(".cache.png") })),
            QStringList({ ".cache.png", "photo2.PNG", "photo10.png" }));
        // Plusieurs images : seulement celles-là, dans l'ordre donné
        QCOMPARE(names(PhotoFolder::album({ url("photo10.png"), url("notes.pdf"), url("photo2.PNG") })),
            QStringList({ "photo10.png", "photo2.PNG" }));
        QVERIFY(PhotoFolder::album({ url("notes.pdf") }).isEmpty());
        QVERIFY(PhotoFolder::album({ url("absente.png") }).isEmpty());
        QVERIFY(PhotoFolder::entries(QUrl(), QString()).isEmpty());
    }
};

QTEST_GUILESS_MAIN(PhotoFolderTest)
#include "tst_photofolder.moc"
