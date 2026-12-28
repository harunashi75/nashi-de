// Tests du format des messages entre Nashi et le script KWin
// (src/services/windowbridgelogic).

#include "services/windowbridgelogic.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

using namespace WindowBridge;

namespace
{
// Identifiant tel que KWin le donne (String(window.internalId))
const QString Konsole = QStringLiteral("{3f2c1a9e-8b7d-4e6f-9a0b-1c2d3e4f5a6b}");
const QString Dolphin = QStringLiteral("{0a1b2c3d-4e5f-6a7b-8c9d-0e1f2a3b4c5d}");
}

class TestWindowBridge : public QObject
{
    Q_OBJECT

private slots:
    // ------------------------------------------------------ commandes

    void commandsAreValidated_data()
    {
        QTest::addColumn<QString>("action");
        QTest::addColumn<QString>("window");
        QTest::addColumn<bool>("valid");

        QTest::newRow("minimize") << "minimize" << Konsole << true;
        QTest::newRow("restore") << "restore" << Konsole << true;
        QTest::newRow("close") << "close" << Konsole << true;
        QTest::newRow("action inconnue") << "kill" << Konsole << false;
        QTest::newRow("action vide") << "" << Konsole << false;
        QTest::newRow("casse différente") << "Close" << Konsole << false;
        QTest::newRow("fenêtre vide") << "close" << "" << false;
        QTest::newRow("fenêtre pas un UUID") << "close" << "42" << false;
        // L'ancien format « action|id » se cassait sur ce genre d'entrée
        QTest::newRow("séparateur injecté") << "close" << "x|minimize" << false;
        QTest::newRow("UUID sans accolades") << "close"
            << "3f2c1a9e-8b7d-4e6f-9a0b-1c2d3e4f5a6b" << true;
    }

    void commandsAreValidated()
    {
        QFETCH(QString, action);
        QFETCH(QString, window);
        QFETCH(bool, valid);

        QCOMPARE(makeCommand(action, window).has_value(), valid);
    }

    void commandsEncodeAsJsonArray()
    {
        const QByteArray json = encodeCommands({
            { QStringLiteral("minimize"), Konsole },
            { QStringLiteral("close"), Dolphin },
        });

        // Ce que lit runCommands() dans le script KWin
        const QJsonArray array = QJsonDocument::fromJson(json).array();

        QCOMPARE(array.size(), 2);
        QCOMPARE(array.at(0).toObject(), (QJsonObject {
            { "action", "minimize" }, { "window", Konsole } }));
        QCOMPARE(array.at(1).toObject(), (QJsonObject {
            { "action", "close" }, { "window", Dolphin } }));
    }

    // Emporter une fenêtre : dans un espace, ou un nouveau si aucun n'est dit
    void carryAWindow()
    {
        const QString desktop = QStringLiteral("espace-2");
        QVERIFY(makeCommand(QStringLiteral("carry"), Konsole));
        QVERIFY(!makeCommand(QStringLiteral("carry"), QString(), desktop));
        for (const QString &action : { QStringLiteral("spaces"), QStringLiteral("spaceLeft"), QStringLiteral("carryRight"),
                 QStringLiteral("spatialOn"), QStringLiteral("spatialOff") }) {
            QVERIFY(makeCommand(action, QString()));
            QVERIFY(!makeCommand(action, Konsole));
        }
        QVERIFY(!makeCommand(QStringLiteral("close"), Konsole, desktop));

        const auto move = makeCommand(QStringLiteral("carry"), Konsole, desktop);
        QVERIFY(move);
        QCOMPARE(QJsonDocument::fromJson(encodeCommands({ *move })).array().first().toObject(),
                 (QJsonObject { { "action", "carry" }, { "window", Konsole }, { "desktop", desktop } }));
    }

    void placementsCarryGeometry()
    {
        QVERIFY(!makePlacement(QStringLiteral("42"), QRect(0, 0, 10, 10)));
        QVERIFY(!makePlacement(Konsole, QRect()));
        QVERIFY(!makeCommand(QStringLiteral("sync"), Konsole));
        QVERIFY(makeCommand(QStringLiteral("sync"), QString()));

        // Le clavier : à la ligne, à l'écran de repos, puis rendu
        for (const QString &action : { QStringLiteral("ask"), QStringLiteral("rest"), QStringLiteral("askDone") }) {
            QVERIFY(makeCommand(action, QString(), QStringLiteral("DP-1")));
            QVERIFY(!makeCommand(action, Konsole));
        }

        const auto place = makePlacement(Konsole, QRect(12, 24, 800, 600));
        QVERIFY(place);
        QCOMPARE(QJsonDocument::fromJson(encodeCommands({ *place })).array().first().toObject(),
                 (QJsonObject { { "action", "place" }, { "window", Konsole },
                     { "x", 12 }, { "y", 24 }, { "width", 800 }, { "height", 600 } }));
    }

    void noCommandsIsEmptyArray()
    {
        // Réponse d'attente expirée : le script relance simplement
        QCOMPARE(encodeCommands({}), QByteArray("[]"));
    }

    // -------------------------------------------------------- fenêtres

    void windowsSnapshot()
    {
        // Instantané au format exact de syncWindows() dans le script
        const QByteArray json = QJsonDocument(QJsonArray {
            QJsonObject {
                { "internalId", Konsole },
                { "desktopFileName", "org.kde.konsole" },
                { "resourceClass", "konsole" },
                { "title", "~ : bash — Konsole" },
                { "pid", "4242" },
                { "active", true },
                { "desktops", QJsonArray { "espace-1", "espace-2" } },
                { "minimized", false },
                { "x", 10 }, { "y", 80 }, { "width", 800 }, { "height", 600 },
            },
            QJsonObject {
                { "internalId", Dolphin },
                { "desktopFileName", "org.kde.dolphin" },
                { "resourceClass", "dolphin" },
                { "title", "Téléchargements — Dolphin" },
                { "pid", "4343" },
                { "active", false },
                { "minimized", true },
            },
        }).toJson();

        const std::optional<QVariantList> windows = parseWindows(json);

        QVERIFY(windows.has_value());
        QCOMPARE(windows->size(), 2);

        const QVariantMap konsole = windows->at(0).toMap();
        QCOMPARE(konsole.value("internalId").toString(), Konsole);
        QCOMPARE(konsole.value("desktopFileName").toString(), QStringLiteral("org.kde.konsole"));
        QCOMPARE(konsole.value("title").toString(), QStringLiteral("~ : bash — Konsole"));
        QCOMPARE(konsole.value("pid").toString(), QStringLiteral("4242"));
        QCOMPARE(konsole.value("active").toBool(), true);
        QCOMPARE(konsole.value("y").toInt(), 80);
        QCOMPARE(konsole.value("width").toInt(), 800);
        QCOMPARE(windows->at(1).toMap().value("minimized").toBool(), true);

        QCOMPARE(konsole.value("desktops").toStringList(), (QStringList { "espace-1", "espace-2" }));
        QVERIFY(windows->at(1).toMap().value("desktops").toStringList().isEmpty());

        // Clés lues par TaskManager et le QML
        QCOMPARE(konsole.keys(), (QStringList {
            "active", "area", "desktopFileName", "desktops", "fullScreen", "height",
            "internalId", "maximized", "minimized", "minimum", "noBorder", "pid", "resourceClass", "screen",
            "tileable", "title", "width", "x", "y" }));
    }

    void windowsWithoutValidIdAreSkipped()
    {
        const QByteArray json = QJsonDocument(QJsonArray {
            QJsonObject { { "internalId", Konsole }, { "title", "gardée" } },
            QJsonObject { { "title", "sans identifiant" } },
            QJsonObject { { "internalId", "pas-un-uuid" } },
            QJsonValue("pas un objet"),
            QJsonValue(42),
        }).toJson();

        const std::optional<QVariantList> windows = parseWindows(json);

        QVERIFY(windows.has_value());
        QCOMPARE(windows->size(), 1);
        QCOMPARE(windows->first().toMap().value("title").toString(), QStringLiteral("gardée"));
    }

    void emptySnapshot()
    {
        // Plus aucune fenêtre : liste vide, pas une erreur
        const std::optional<QVariantList> windows = parseWindows("[]");

        QVERIFY(windows.has_value());
        QVERIFY(windows->isEmpty());
    }

    void invalidSnapshots_data()
    {
        QTest::addColumn<QByteArray>("json");

        QTest::newRow("vide") << QByteArray();
        QTest::newRow("JSON cassé") << QByteArray("[{\"internalId\":");
        QTest::newRow("objet au lieu d'un tableau") << QByteArray("{\"internalId\":\"x\"}");
        QTest::newRow("chaîne") << QByteArray("\"minimize|{uuid}\"");
    }

    void invalidSnapshots()
    {
        QFETCH(QByteArray, json);

        QString error;

        QVERIFY(!parseWindows(json, &error).has_value());
        QVERIFY(!error.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestWindowBridge)

#include "tst_windowbridge.moc"
