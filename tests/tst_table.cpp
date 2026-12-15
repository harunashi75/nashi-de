#include "controls/tableclient.h"
#include "odsfile.h"
#include "tabledocument.h"

#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class TableTest : public QObject
{
    Q_OBJECT

private slots:
    void calculs()
    {
        const Table::Rows rows { { u"12"_s, u"=a1*2"_s }, { u"2,5"_s, u"=somme(a)"_s },
                                 { u"mot"_s, u"=somme(b)"_s }, { u"=b4"_s, u"=a4"_s }, { u"=1/0"_s, u"=(1+2)*-3"_s } };
        Table::Evaluator cells(rows);
        QCOMPARE(cells.shown(0, 1), u"24"_s);
        QCOMPARE(cells.shown(2, 0), u"mot"_s);
        QCOMPARE(cells.shown(3, 0), u"?"_s);
        QCOMPARE(cells.shown(4, 0), u"?"_s);
        QCOMPARE(cells.shown(4, 1), u"-9"_s);
    }

    void formulesDuFichier()
    {
        QCOMPARE(Table::toOdf(u"=a1*2"_s, 0, 1, 3), u"of:=[.A2]*2"_s);
        QCOMPARE(Table::toOdf(u"=somme(b)"_s, 1, 1, 3), u"of:=SUM([.B2:.B2];[.B4:.B4])"_s);
        QCOMPARE(Table::fromOdf(u"of:=SUM([.B2:.B2];[.B4:.B4])"_s, 1, 1, 3), u"=somme(b)"_s);
        QCOMPARE(Table::fromOdf(u"of:=SUM([.A2:.A3])"_s, 0, 1, 5), u"=somme(a1:a2)"_s);
        QCOMPARE(Table::fromOdf(u"of:=[.A2]*2"_s, 0, 1, 3), u"=a1*2"_s);
        QCOMPARE(Table::fromOdf(u"of:=SUM([.D2])"_s, 1, 3, 2), u"=somme(d)"_s);
        QVERIFY(Table::fromOdf(u"of:=AVERAGE([.A2:.A3])"_s, 0, 1, 3).isEmpty());
        QVERIFY(Table::toOdf(u"=bonjour"_s, 0, 0, 1).isEmpty());
    }

    void allerRetour()
    {
        QTemporaryDir folder;
        const QString path = folder.filePath(u"a.ods"_s);
        Ods::Sheet written;
        written.columns = { u"nom"_s, u"défense"_s, u"double"_s };
        written.rows = { { u"Cuirasse <du> & voyageur"_s, u"12"_s, u"=b1*2"_s }, { QString(), QString(), QString() },
                         { u"  deux  espaces"_s, u"007"_s, u"=somme(b)"_s } };
        QVERIFY(Ods::write(path, written, u"a"_s));
        Ods::Sheet read;
        QVERIFY(Ods::read(path, read));
        QVERIFY(read.ours);
        QVERIFY(read.complete);
        QCOMPARE(read.columns, written.columns);
        QCOMPARE(read.rows, written.rows);
    }

    void gestes()
    {
        QTemporaryDir folder;
        TableDocument table;
        table.create(u"armures"_s, folder.path());
        QCOMPARE(table.name(), u"Armures"_s);
        QVERIFY(!QFile::exists(table.url().toLocalFile()));
        table.set(0, 0, u"Écailles"_s);
        table.set(0, 1, u"légendaire"_s);
        table.addRow();
        table.set(1, 0, u"Cuirasse"_s);
        table.set(1, 1, u"commun"_s);
        table.addColumn(u"copie"_s);
        table.set(0, 2, u"=a1"_s);
        table.sortBy(1);
        const auto row = [&table](int r, int role) { return table.data(table.index(r), role).toStringList(); };
        QCOMPARE(row(0, TableDocument::RawRole).at(0), u"Cuirasse"_s);
        // Le calcul suit sa ligne
        QCOMPARE(row(1, TableDocument::RawRole).at(2), u"=a2"_s);
        table.removeRow(0);
        QCOMPARE(row(0, TableDocument::RawRole).at(2), u"=a1"_s);
        QVERIFY(table.undo());
        QCOMPARE(table.count(), 2);
        QVERIFY(table.paste(1, 0, u"A\tB\nC\tD\n"_s));
        QCOMPARE(table.count(), 3);
        QVERIFY(!table.paste(0, 0, u"mot"_s));
        table.flush();
        QCOMPARE(table.state(), TableDocument::Kept);
        Ods::Sheet read;
        QVERIFY(Ods::read(table.url().toLocalFile(), read));
        QCOMPARE(read.rows.size(), 3);
        QVERIFY(table.rename(u"Reliques"_s));
        QVERIFY(QFile::exists(folder.filePath(u"Reliques.ods"_s)));
    }

    void demandesDeLaLigne()
    {
        const QStringList columns { u"nom"_s, u"rareté"_s };
        QCOMPARE(TableClient::column(columns, u"Rarete"_s), 1);
        QCOMPARE(TableClient::column(columns, u"rar"_s), 1);
        QCOMPARE(TableClient::column(columns, u"prix"_s), -1);
        const QStringList rows { u"Cuirasse\tcommun"_s, u"Aube\tépique"_s, u"Fer\tcommun"_s };
        QCOMPARE(TableClient::count(rows, u"communs"_s), 2);
        QCOMPARE(TableClient::count(rows, u"epiques"_s), 1);
    }

    // Un fichier venu d'ailleurs n'est récrit qu'après avoir gardé l'original
    void originalGarde()
    {
        QTemporaryDir folder;
        const QString path = folder.filePath(u"autre.ods"_s);
        const QString source = qEnvironmentVariable("NASHI_FOREIGN_ODS");
        if (source.isEmpty())
            QSKIP("NASHI_FOREIGN_ODS : un .ods écrit par LibreOffice");
        QVERIFY(QFile::copy(source, path));
        TableDocument table;
        QVERIFY(table.open(QUrl::fromLocalFile(path)));
        qInfo() << table.columns() << table.data(table.index(0), TableDocument::RawRole)
                << table.data(table.index(1), TableDocument::RawRole);
        table.set(0, 0, u"changé"_s);
        table.flush();
        QVERIFY(QFile::exists(folder.filePath(u"autre (original).ods"_s)));
    }
};

QTEST_GUILESS_MAIN(TableTest)
#include "tst_table.moc"
