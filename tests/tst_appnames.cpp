// Noms d'une application dans ses fichiers .desktop, toutes langues.

#include "appnames.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class TestAppNames : public QObject
{
    Q_OBJECT

private slots:
    void originalNameAndKeywordsInAnyLanguage()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"calc.desktop"_s);
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("[Desktop Entry]\nType=Application\nName=Calculator\nName[ja]=電卓\nName[fr]=Calculatrice\n"
                   "GenericName=Calculator\nGenericName[es]=Calculadora\n"
                   "Keywords=math;arithmetic;\nKeywords[ja]=計算;数学;\nKeywords[es]=cálculo;\nExec=calc\n");
        file.close();

        // Le nom d'origine, quelle que soit la langue du menu
        QVERIFY(AppNames::matches(path, u"calculator"_s));
        QVERIFY(AppNames::matches(path, u"calc"_s));
        // Les mots-clés de toutes les langues, sans accents ni majuscules
        QVERIFY(AppNames::matches(path, u"計算"_s));
        QVERIFY(AppNames::matches(path, u"calculo"_s));
        QVERIFY(AppNames::matches(path, u"arithmetic"_s));
        // Pas de hasard : trop court ou absent
        QVERIFY(!AppNames::matches(path, u"ca"_s));
        QVERIFY(!AppNames::matches(path, u"éditeur"_s));
        // Un fichier absent ne correspond à rien
        QVERIFY(!AppNames::matches(dir.filePath(u"absent.desktop"_s), u"calculator"_s));
    }
};

QTEST_GUILESS_MAIN(TestAppNames)
#include "tst_appnames.moc"
