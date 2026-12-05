#include "printersettings.h"

#include <QFile>
#include <QSignalSpy>
#include <QTest>

#include <mutex>

using namespace Qt::StringLiterals;

// Service d'impression simulé : les appels arrivent d'un autre fil
class FakeBackend : public PrinterBackend
{
public:
    std::mutex lock;
    Snapshot snapshot;
    QList<Device> found;
    QString error;
    QStringList calls;
    QByteArray printed;

    Snapshot read() override
    {
        std::lock_guard guard(lock);
        return snapshot;
    }
    QString setDefault(const QString &printer) override
    {
        std::lock_guard guard(lock);
        calls << u"default "_s + printer;
        if (error.isEmpty())
            snapshot.defaultPrinter = printer;
        return error;
    }
    QString cancelJob(int id) override
    {
        std::lock_guard guard(lock);
        calls << u"cancel "_s + QString::number(id);
        return error;
    }
    QString setPaused(const QString &printer, bool paused) override
    {
        std::lock_guard guard(lock);
        calls << (paused ? u"pause "_s : u"resume "_s) + printer;
        return error;
    }
    QString remove(const QString &printer) override
    {
        std::lock_guard guard(lock);
        calls << u"remove "_s + printer;
        return error;
    }
    QString printFile(const QString &printer, const QString &file, const QString &title) override
    {
        std::lock_guard guard(lock);
        calls << u"print "_s + printer + u' ' + title;
        QFile pdf(file);
        if (pdf.open(QIODevice::ReadOnly))
            printed = pdf.readAll();
        return error;
    }
    QList<Device> discover(int) override
    {
        std::lock_guard guard(lock);
        return found;
    }
    QString add(const QString &name, const QString &uri, const QString &info, const QString &location) override
    {
        std::lock_guard guard(lock);
        calls << u"add "_s + name + u' ' + uri + u" ["_s + info + u"] ["_s + location + u']';
        return error;
    }
};

class TestPrinterSettings : public QObject
{
    Q_OBJECT

    std::shared_ptr<FakeBackend> fake;
    std::unique_ptr<PrinterSettings> settings;

    void load()
    {
        QSignalSpy changed(settings.get(), &PrinterSettings::changed);
        settings->refresh();
        QVERIFY(changed.wait());
    }

    void waitDone()
    {
        QSignalSpy done(settings.get(), &PrinterSettings::done);
        QVERIFY(done.wait());
    }

private slots:
    void init()
    {
        fake = std::make_shared<FakeBackend>();
        fake->snapshot.available = true;
        fake->snapshot.printers = {
            { u"Bureau"_s, u"Imprimante du bureau"_s, u"Étage"_s, u"HP LaserJet"_s, u"ipp://hp.local/ipp/print"_s, 3, {}, true },
            { u"Salon"_s, {}, {}, u"Brother"_s, u"ipp://brother.local/ipp/print"_s, 5, {}, true },
        };
        fake->snapshot.defaultPrinter = u"Bureau"_s;
        fake->snapshot.jobs = { { 42, u"Bureau"_s, QString(), u"haru"_s, 1764900000, 5 } };
        settings = std::make_unique<PrinterSettings>(fake);
    }

    void unavailableService()
    {
        fake->snapshot = {};
        load();
        QVERIFY(settings->ready());
        QVERIFY(!settings->available());
        QVERIFY(settings->printers().isEmpty());
    }

    void listsPrintersAndJobs()
    {
        load();
        QVERIFY(settings->available());
        QCOMPARE(settings->printers().size(), 2);
        const QVariantMap office = settings->printers().at(0).toMap();
        QCOMPARE(office.value(u"label"_s).toString(), u"Imprimante du bureau"_s);
        QCOMPARE(office.value(u"isDefault"_s).toBool(), true);
        QCOMPARE(office.value(u"status"_s).toString(), u"Disponible"_s);
        const QVariantMap living = settings->printers().at(1).toMap();
        QCOMPARE(living.value(u"label"_s).toString(), u"Salon"_s);
        QCOMPARE(living.value(u"paused"_s).toBool(), true);
        QCOMPARE(living.value(u"status"_s).toString(), u"En pause"_s);

        const QVariantMap job = settings->jobs().at(0).toMap();
        QCOMPARE(job.value(u"id"_s).toInt(), 42);
        QCOMPARE(job.value(u"title"_s).toString(), u"Document sans titre"_s);
        QCOMPARE(job.value(u"status"_s).toString(), u"En cours"_s);
    }

    void actionsCallServiceAndRefresh()
    {
        load();
        settings->setDefault(u"Salon"_s);
        waitDone();
        QTRY_COMPARE(settings->defaultPrinter(), u"Salon"_s);

        settings->setPaused(u"Salon"_s, false);
        waitDone();
        settings->cancelJob(42);
        waitDone();
        settings->remove(u"Bureau"_s);
        waitDone();
        QCOMPARE(fake->calls, (QStringList { u"default Salon"_s, u"resume Salon"_s, u"cancel 42"_s, u"remove Bureau"_s }));
    }

    void reportsErrors()
    {
        load();
        fake->error = u"Autorisation refusée"_s;
        QSignalSpy failed(settings.get(), &PrinterSettings::failed);
        settings->remove(u"Bureau"_s);
        QVERIFY(failed.wait());
        QCOMPARE(failed.first().first().toString(), u"Autorisation refusée"_s);
        QVERIFY(!settings->busy());
    }

    void printsTestPage()
    {
        load();
        QSignalSpy done(settings.get(), &PrinterSettings::done);
        settings->printTestPage(u"Bureau"_s);
        QVERIFY(done.wait());
        QCOMPARE(done.first().at(1).toString(), u"Page de test envoyée à Bureau."_s);
        QVERIFY(fake->printed.startsWith("%PDF"));
        QCOMPARE(fake->calls.last(), u"print Bureau Page de test Nashi"_s);
    }

    void discoversAndAdds()
    {
        load();
        fake->found = {
            { u"ipp"_s, u"Internet Printing Protocol (ipp)"_s, u"Unknown"_s, u"network"_s },
            { u"dnssd://Canon%20TS5300._ipp._tcp.local/"_s, u"Canon TS5300 série"_s, u"Canon TS5300"_s, u"network"_s },
            { u"ipp://hp.local/ipp/print"_s, u"HP LaserJet"_s, u"HP LaserJet"_s, u"network"_s },
            { u"usb://Brother/HL-L2350DW?serial=1"_s, QString(), u"Brother HL-L2350DW"_s, u"direct"_s },
        };
        QSignalSpy devices(settings.get(), &PrinterSettings::devicesChanged);
        settings->discover();
        QTRY_VERIFY(!settings->discovering());
        const QVariantList found = settings->devices();
        QCOMPARE(found.size(), 3);
        const QVariantMap canon = found.at(0).toMap();
        QCOMPARE(canon.value(u"name"_s).toString(), u"Canon_TS5300_serie"_s);
        QCOMPARE(canon.value(u"added"_s).toBool(), false);
        QCOMPARE(found.at(1).toMap().value(u"added"_s).toBool(), true);
        const QVariantMap brother = found.at(2).toMap();
        QCOMPARE(brother.value(u"label"_s).toString(), u"Brother HL-L2350DW"_s);
        QCOMPARE(brother.value(u"network"_s).toBool(), false);

        // Nom invalide : refusé avant d'appeler CUPS
        QSignalSpy failed(settings.get(), &PrinterSettings::failed);
        settings->add(u"Bureau"_s, canon.value(u"uri"_s).toString(), {}, {});
        QCOMPARE(failed.size(), 1);

        settings->add(u"Canon"_s, u"192.168.1.20"_s, u" Canon du salon "_s, u"Salon"_s);
        waitDone();
        QCOMPARE(fake->calls.last(), u"add Canon ipp://192.168.1.20/ipp/print [Canon du salon] [Salon]"_s);
    }

    void namesAndAddresses()
    {
        load();
        QCOMPARE(settings->suggestName(u"Imprimante du bureau"_s), u"Imprimante_du_bureau"_s);
        QCOMPARE(settings->suggestName(u"bureau"_s), u"bureau_2"_s);
        QCOMPARE(settings->suggestName(u"###"_s), u"Imprimante"_s);
        QVERIFY(settings->checkName(u"Nouvelle-1"_s).isEmpty());
        QVERIFY(!settings->checkName(u"avec espace"_s).isEmpty());
        QVERIFY(!settings->checkName(u"salon"_s).isEmpty());

        QCOMPARE(PrinterSettings::normalizeUri(u" ipps://x.local/ipp/print "_s), u"ipps://x.local/ipp/print"_s);
        QCOMPARE(PrinterSettings::normalizeUri(u"imprimante.local"_s), u"ipp://imprimante.local/ipp/print"_s);
        QVERIFY(PrinterSettings::normalizeUri(u"pas une adresse"_s).isEmpty());
        QVERIFY(PrinterSettings::normalizeUri(QString()).isEmpty());
    }
};

QTEST_MAIN(TestPrinterSettings)
#include "tst_printersettings.moc"
