#include "appupdates.h"

#include <QTest>

using namespace Qt::StringLiterals;

// Réglages › Mises à jour : la réponse du Store (ses rangées en JSON)
class AppUpdatesTest : public QObject
{
    Q_OBJECT

private slots:
    void rows()
    {
        const QVariantList rows = AppUpdates::rows(uR"([
            {"id":"org.kde.krita","name":"Krita","sourceLabel":"Flathub","busy":false,"kind":"dessin"},
            {"id":"aur:ventoy-bin","name":"ventoy-bin","sourceLabel":"AUR","busy":true},
            {"name":"sans id"}
        ])"_s);
        QCOMPARE(rows.size(), 2);
        QCOMPARE(rows.at(0).toMap().value(u"name"_s), u"Krita"_s);
        QCOMPARE(rows.at(0).toMap().value(u"source"_s), u"Flathub"_s);
        QCOMPARE(rows.at(1).toMap().value(u"busy"_s).toBool(), true);
        QVERIFY(AppUpdates::rows(u"pas du json"_s).isEmpty());
    }
};

QTEST_GUILESS_MAIN(AppUpdatesTest)
#include "tst_appupdates.moc"
