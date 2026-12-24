// Noms des espaces (bureaux virtuels de KWin).

#include "controls/workspacecontrol.h"

#include <QTest>

using namespace Qt::StringLiterals;

class TestWorkspaceNames : public QObject
{
    Q_OBJECT

private slots:
    void displayName_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<int>("index");
        QTest::addColumn<QString>("expected");

        QTest::newRow("nom choisi") << u"Lecture"_s << 1 << u"Lecture"_s;
        QTest::newRow("espaces autour") << u"  Musique "_s << 0 << u"Musique"_s;
        QTest::newRow("vide") << QString() << 2 << u"Espace 3"_s;
        QTest::newRow("nom d'origine") << u"Desktop 4"_s << 0 << u"Espace 1"_s;
        QTest::newRow("origine française") << u"Bureau 2"_s << 1 << u"Espace 2"_s;
        QTest::newRow("nom retiré, en anglais") << u"Space 3"_s << 0 << u"Espace 1"_s;
        QTest::newRow("origine japonaise") << u"デスクトップ 2"_s << 1 << u"Espace 2"_s;
        QTest::newRow("proche de l'origine") << u"Desktop 4 bis"_s << 0 << u"Desktop 4 bis"_s;
    }

    void displayName()
    {
        QFETCH(QString, name);
        QFETCH(int, index);
        QFETCH(QString, expected);

        QCOMPARE(WorkspaceControl::displayName(name, index), expected);
    }
};

QTEST_GUILESS_MAIN(TestWorkspaceNames)
#include "tst_workspacenames.moc"
