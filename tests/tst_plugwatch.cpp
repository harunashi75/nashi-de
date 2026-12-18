#include "plugwatch.h"

#include <QSignalSpy>
#include <QTest>
#include <QVariantMap>

// Brancher ou retirer une clé se voit ; ce qui est déjà là au départ, non.
class PlugWatchTest : public QObject
{
    Q_OBJECT

    static QVariantMap stick(const QString &path, const QString &name, bool media = true)
    {
        return { { "path", path }, { "name", name }, { "bus", "usb" }, { "mediaAvailable", media },
            { "system", false }, { "kind", "disk" } };
    }

private slots:
    void startingStateIsSilent()
    {
        PlugWatch watch;
        QSignalSpy plugged(&watch, &PlugWatch::plugged);
        watch.update({ stick("/a", "Clé") });
        QCOMPARE(plugged.count(), 0);
    }

    void pluggingAndUnplugging()
    {
        PlugWatch watch;
        QSignalSpy plugged(&watch, &PlugWatch::plugged);
        QSignalSpy unplugged(&watch, &PlugWatch::unplugged);
        watch.update({});
        watch.update({ stick("/a", "Clé") });
        QCOMPARE(plugged.count(), 1);
        QCOMPARE(plugged.first().first().toString(), QStringLiteral("Clé"));
        watch.update({ stick("/a", "Clé") });
        QCOMPARE(plugged.count(), 1);
        watch.update({});
        QCOMPARE(unplugged.count(), 1);
        QCOMPARE(unplugged.first().first().toString(), QStringLiteral("Clé"));
    }

    void systemDisksAndEmptyReadersAreIgnored()
    {
        PlugWatch watch;
        QSignalSpy plugged(&watch, &PlugWatch::plugged);
        watch.update({});
        QVariantMap system = stick("/s", "SSD");
        system["system"] = true;
        watch.update({ system, stick("/r", "Lecteur", false) });
        QCOMPARE(plugged.count(), 0);
    }

    void aLabelWinsOverTheModel()
    {
        QVariantMap drive = stick("/a", "SanDisk Ultra");
        drive["volumes"] = QVariantList { QVariantMap { { "label", "PHOTOS" } } };
        QCOMPARE(PlugWatch::nameOf(drive), QStringLiteral("PHOTOS"));
    }
};

QTEST_MAIN(PlugWatchTest)
#include "tst_plugwatch.moc"
