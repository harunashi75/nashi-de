// Ce que la ligne comprend d'elle-même (src/linewords.cpp)

#include "linewords.h"

#include <QTest>
#include <QVariantMap>

using namespace Qt::StringLiterals;

class TestLineWords : public QObject
{
    Q_OBJECT

    static QVariantMap action(const QString &id, const QString &title, const QString &keywords, bool available = true)
    {
        return { { u"id"_s, id }, { u"title"_s, title }, { u"keywords"_s, keywords }, { u"available"_s, available } };
    }

    static QStringList ids(const QVariantList &actions)
    {
        QStringList result;
        for (const QVariant &value : actions)
            result.append(value.toMap().value(u"id"_s).toString());
        return result;
    }

private slots:
    void simplifies()
    {
        QCOMPARE(LineWords::simplify(u"Éteindre l’Écran"_s), u"eteindre l’ecran"_s);
        QCOMPARE(LineWords::simplify(u"ÇA"_s), u"ca"_s);
    }

    void lists_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("list");

        QTest::newRow("apps") << u"apps"_s << u"apps"_s;
        QTest::newRow("toutes") << u"  Toutes les apps "_s << u"apps"_s;
        QTest::newRow("arrière-plan") << u"Arrière-plan"_s << u"tray"_s;
        QTest::newRow("arriere plan") << u"en arriere plan"_s << u"tray"_s;
        QTest::newRow("background") << u"background"_s << u"tray"_s;
        QTest::newRow("presse-papiers") << u"presse-papiers"_s << u"clipboard"_s;
        QTest::newRow("clipboard") << u"Clipboard"_s << u"clipboard"_s;
        QTest::newRow("phrase") << u"ouvre les apps"_s << QString();
        QTest::newRow("vide") << u"  "_s << QString();
    }

    void lists()
    {
        QFETCH(QString, text);
        QFETCH(QString, list);
        QCOMPARE(LineWords::listFor(text), list);
    }

    void matches_actions()
    {
        const QVariantList actions {
            action(u"off"_s, u"Éteindre"_s, u"eteindre arreter shutdown poweroff"_s),
            action(u"lock"_s, u"Verrouiller l’écran"_s, u"verrouiller lock ecran"_s),
            action(u"sleep"_s, u"Mettre en veille"_s, u"veille suspendre sleep"_s, false),
            action(u"settings:display"_s, u"Affichage"_s, u"affichage ecran ecrans resolution"_s),
        };
        // Chaque mot tapé commence un mot, accents et casse ignorés
        QCOMPARE(ids(LineWords::matchActions(u"Éte"_s, actions)), QStringList { u"off"_s });
        QCOMPARE(ids(LineWords::matchActions(u"écran"_s, actions)), QStringList({ u"lock"_s, u"settings:display"_s }));
        QCOMPARE(ids(LineWords::matchActions(u"verr ecr"_s, actions)), QStringList { u"lock"_s });
        // L'apostrophe sépare les mots du titre : « ongl » trouve « l’onglet »
        const QVariantList titled { action(u"t"_s, u"Fermer l’onglet"_s, QString()) };
        QCOMPARE(ids(LineWords::matchActions(u"ongl"_s, titled)), QStringList { u"t"_s });
        // Une action indisponible n'est jamais proposée
        QVERIFY(LineWords::matchActions(u"veille"_s, actions).isEmpty());
        // Une seule lettre ne suffit pas
        QVERIFY(LineWords::matchActions(u"e"_s, actions).isEmpty());
        QVERIFY(LineWords::matchActions(u"   "_s, actions).isEmpty());

        QVariantList many;
        for (int i = 0; i < 8; ++i)
            many.append(action(QString::number(i), u"Son %1"_s.arg(i), u"son"_s));
        QCOMPARE(LineWords::matchActions(u"son"_s, many).size(), 5);
    }

    void describes()
    {
        QCOMPARE(LineWords::describe(u"volume"_s, u"30"_s), u"Volume à 30 %"_s);
        QCOMPARE(LineWords::describe(u"note.add"_s, u"café"_s), u"Créer la note « café »"_s);
        QCOMPARE(LineWords::describe(u"session.lock"_s), u"Verrouiller l’écran"_s);
        // Inconnu : la phrase tapée reste plus claire
        QCOMPARE(LineWords::describe(u"chat"_s, u"bonjour"_s), QString());
    }
};

QTEST_GUILESS_MAIN(TestLineWords)

#include "tst_linewords.moc"
