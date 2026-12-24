// Les petits outils de texte du kit, partagés par tout Nashi

#include "foldtext.h"
#include "homepath.h"
#include "textfold.h"

#include <QTest>

using namespace Qt::StringLiterals;

class TestKitText : public QObject
{
    Q_OBJECT

private slots:
    void foldsAccentsAndCase()
    {
        QCOMPARE(Nashi::foldText(u"Éléphant ÇA"_s), u"elephant ca"_s);
        // Déjà décomposé
        QCOMPARE(Nashi::foldText(u"e\u0301te\u0301"_s), u"ete"_s);
        QCOMPARE(Nashi::foldText(QString()), QString());
        QCOMPARE(Nashi::foldText(u"l’été  2"_s), u"l’ete  2"_s);
    }

    // L'interface cherche avec les mêmes règles
    void interfaceFoldsAlike()
    {
        QCOMPARE(TextFold::fold(u"Français (Québec)"_s), u"francais (quebec)"_s);
    }

    void homeOnlyWithItsSlash()
    {
        const QString home = u"/home/haru"_s;
        QCOMPARE(Nashi::homeRelative(home, home), u"~"_s);
        QCOMPARE(Nashi::homeRelative(u"/home/haru/Documents"_s, home), u"~/Documents"_s);
        QCOMPARE(Nashi::homeRelative(u"/home/haru2"_s, home), u"/home/haru2"_s);
        QCOMPARE(Nashi::homeRelative(u"/etc"_s, home), u"/etc"_s);
    }
};

QTEST_GUILESS_MAIN(TestKitText)
#include "tst_kittext.moc"
