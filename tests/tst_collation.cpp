#include "collation.h"

#include <QTest>

using namespace Qt::StringLiterals;

class TestCollation : public QObject
{
    Q_OBJECT

private slots:
    // Locale C : le live démarre en C.UTF-8, et Qt y ignore les réglages
    // du comparateur (ordre par octets). Nashi.collator() doit trier
    // comme un système configuré.
    void sortsNaturallyInCLocale()
    {
        QLocale::setDefault(QLocale::c());
        QVERIFY(Nashi::collator().compare(u"photo2.PNG"_s, u"photo10.png"_s) < 0);
        QVERIFY(Nashi::collator().compare(u"alice"_s, u"Zoe"_s) < 0);
        QVERIFY(Nashi::compareNames(u"alice"_s, u"Zoe"_s) < 0);
        QCOMPARE(Nashi::collator().compare(u"Notes.TXT"_s, u"notes.txt"_s), 0);
    }

    void sortsNaturallyInOtherLocales()
    {
        QLocale::setDefault(QLocale(QLocale::French, QLocale::Canada));
        QVERIFY(Nashi::collator().compare(u"piste2"_s, u"piste10"_s) < 0);
        QVERIFY(Nashi::collator().compare(u"alice"_s, u"Zoe"_s) < 0);
    }
};

QTEST_GUILESS_MAIN(TestCollation)
#include "tst_collation.moc"
