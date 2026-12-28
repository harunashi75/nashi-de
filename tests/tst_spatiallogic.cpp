#include "spatial/spatialcontroller.h"

#include <QtTest>

using Spatial::Space;

class SpatialLogicTest : public QObject
{
    Q_OBJECT

    const QRect area { 0, 40, 1920, 1000 };

    static QRect rectOf(const Spatial::Arrangement &arrangement, const QString &id)
    {
        for (const auto &placement : arrangement.placed) {
            if (placement.id == id)
                return placement.rect;
        }
        return {};
    }

    static QVariantMap window(const QString &id, const QRect &rect, bool active = false)
    {
        return { { "internalId", id }, { "x", rect.x() }, { "y", rect.y() },
            { "width", rect.width() }, { "height", rect.height() }, { "active", active },
            { "minimized", false }, { "desktops", QStringList { "1" } }, { "screen", "A" },
            { "area", QRect(0, 0, 1000, 800) }, { "tileable", true } };
    }

    static Space space(int count)
    {
        Space result;
        for (int i = 0; i < count; ++i)
            result.add(QString(QChar(u'a' + i)));
        return result;
    }

private slots:
    void automaticLayouts()
    {
        QCOMPARE(rectOf(space(1).arrange(area, 10), "a"), area);

        auto two = space(2).arrange(area, 10);
        QCOMPARE(rectOf(two, "a"), QRect(0, 40, 955, 1000));
        QCOMPARE(rectOf(two, "b"), QRect(965, 40, 955, 1000));

        auto three = space(3).arrange(area, 10);
        QCOMPARE(rectOf(three, "a"), QRect(0, 40, 1146, 1000));
        QCOMPARE(rectOf(three, "b"), QRect(1156, 40, 764, 495));
        QCOMPARE(rectOf(three, "c"), QRect(1156, 545, 764, 495));

        auto four = space(4).arrange(area, 10);
        QCOMPARE(rectOf(four, "b"), QRect(965, 40, 955, 495));
        QCOMPARE(rectOf(four, "c"), QRect(0, 545, 955, 495));
    }

    // Jamais de chevauchement ni de débordement
    void surfacesStayApart()
    {
        for (int count = 1; count <= 9; ++count) {
            const auto placed = space(count).arrange(area, 10).placed;
            QCOMPARE(placed.size(), count);
            for (int i = 0; i < count; ++i) {
                QVERIFY(area.contains(placed[i].rect));
                for (int j = i + 1; j < count; ++j)
                    QVERIFY(!placed[i].rect.intersects(placed[j].rect));
            }
        }
    }

    void focusAndCoexistence()
    {
        Space s = space(3);
        QVERIFY(s.focus("b"));
        QCOMPARE(rectOf(s.arrange(area, 10), "b"), area);
        QCOMPARE(s.arrange(area, 10).hidden, QStringList({ "a", "c" }));

        s.coexist();
        QCOMPARE(s.arrange(area, 10).placed.size(), 3);

        s.focus("b");
        s.add("d");
        QVERIFY(s.focused().isEmpty());
        QVERIFY(!s.focus("inconnue"));
    }

    void dormantAndRestore()
    {
        Space s = space(2);
        QVERIFY(s.setDormant("a"));
        auto arrangement = s.arrange(area, 10);
        QCOMPARE(rectOf(arrangement, "b"), area);
        QVERIFY(arrangement.hidden.isEmpty());

        QVERIFY(s.restore("a"));
        QCOMPARE(s.arrange(area, 10).placed.size(), 2);

        s.remove("a");
        QVERIFY(!s.contains("a"));
    }

    void priorityAndLock()
    {
        Space s = space(2);
        QVERIFY(s.setPriority("b", 9));
        auto arrangement = s.arrange(area, 10);
        QCOMPARE(rectOf(arrangement, "b").x(), 0);
        QVERIFY(rectOf(arrangement, "b").width() > rectOf(arrangement, "a").width());

        s.setLocked(true);
        QVERIFY(!s.setPriority("a", 2));
        s.add("c");
        QCOMPARE(rectOf(s.arrange(area, 10), "b").x(), 0);
    }

    void minimumSizes()
    {
        Space s;
        s.add("a");
        s.add("b", QSize(1200, 400));
        auto arrangement = s.arrange(area, 10);
        QCOMPARE(rectOf(arrangement, "b").width(), 1200);
        QCOMPARE(rectOf(arrangement, "a").width(), 710);

        // Les deux ne tiennent pas : la dernière ouverte reste
        s.remove("b");
        s.add("b", QSize(1200, 600));
        s.add("c", QSize(1200, 600));
        arrangement = s.arrange(area, 10);
        QVERIFY(!rectOf(arrangement, "c").isNull());
        QCOMPARE(arrangement.hidden, QStringList({ "b" }));
    }

    // Trop hautes pour deux étages, assez étroites pour trois colonnes
    void tallSurfacesGoSideBySide()
    {
        Space s;
        for (const auto *id : { "a", "b", "c" })
            s.add(id, QSize(400, 600));
        const auto arrangement = s.arrange(area, 10);
        QVERIFY(arrangement.hidden.isEmpty());
        QCOMPARE(rectOf(arrangement, "c").height(), area.height());
    }

    void airiCommands()
    {
        Spatial::Controller controller;
        QSignalSpy placed(&controller, &Spatial::Controller::placementRequested);
        QVERIFY(!controller.command("focus", "a"));

        controller.setEnabled(true);
        controller.setWindows({ window("a", {}, true), window("b", {}) });
        placed.clear();

        // « a » est à gauche : l'envoyer à droite échange les deux
        QVERIFY(controller.command("right", "a"));
        QVERIFY(!placed.isEmpty());
        QVERIFY(controller.command("focus", "b"));
        QVERIFY(controller.command("coexist", {}));
        QVERIFY(controller.command("larger", "b"));
        QVERIFY(controller.command("lock", {}));
        QVERIFY(!controller.command("left", "a"));
        QVERIFY(controller.command("unlock", {}));
        QVERIFY(controller.command("left", "a"));
        QVERIFY(!controller.command("focus", "inconnue"));
    }

    void maximizedBecomesFocus()
    {
        Spatial::Controller controller;
        QVariantMap states;
        connect(&controller, &Spatial::Controller::statesChanged,
                [&states](const QVariantMap &value) { states = value; });
        controller.setEnabled(true);
        controller.setWindows({ window("a", {}, true), window("b", {}) });

        QVariantMap maximized = window("b", QRect(0, 0, 1000, 800));
        maximized.insert("maximized", true);
        maximized.insert("active", true);
        controller.setWindows({ window("a", QRect(12, 12, 482, 776)), maximized });
        QCOMPARE(states.value("b").toMap().value("state").toString(), QStringLiteral("focus"));
    }

    // LibreOffice s'ouvre agrandi : il se range à côté, sans prendre le Focus
    void openingMaximizedStaysInTheLayout()
    {
        Spatial::Controller controller;
        QVariantMap states;
        connect(&controller, &Spatial::Controller::statesChanged,
                [&states](const QVariantMap &value) { states = value; });
        QHash<QString, QRect> placed;
        connect(&controller, &Spatial::Controller::placementRequested,
                [&placed](const QString &id, const QRect &rect) { placed[id] = rect; });
        const auto state = [&states] { return states.value("b").toMap().value("state").toString(); };
        controller.setEnabled(true);
        controller.setWindows({ window("a", {}, true) });

        QVariantMap opened = window("b", QRect(0, 0, 1000, 800));
        opened.insert("maximized", true);
        opened.insert("active", true);
        const QVariantMap a = window("a", QRect(12, 12, 482, 776));
        controller.setWindows({ a, opened });
        QCOMPARE(state(), QStringLiteral("coexist"));
        QVERIFY(placed.value("b").width() < 600);
        // Un instantané parti avant que KWin ne l'ait remise à sa place, ou une
        // demande que l'application a ignorée : on redemande, pas sans fin
        placed.clear();
        controller.setWindows({ a, opened });
        QCOMPARE(state(), QStringLiteral("coexist"));
        QVERIFY(placed.contains("b"));
        for (int i = 0; i < 50; ++i)
            controller.setWindows({ a, opened });
        placed.clear();
        controller.setWindows({ a, opened });
        QVERIFY(!placed.contains("b"));

        // Le fichier est chargé : LibreOffice s'agrandit une seconde fois
        opened.insert("maximized", false);
        controller.setWindows({ a, opened });
        opened.insert("maximized", true);
        placed.clear();
        controller.setWindows({ a, opened });
        QCOMPARE(state(), QStringLiteral("coexist"));
        QVERIFY(placed.contains("b"));

        // Meta+↑ plus tard : le Focus, comme d'habitude
        controller.setOpeningTime(0);
        QTest::qWait(5);
        opened.insert("maximized", false);
        controller.setWindows({ a, opened });
        opened.insert("maximized", true);
        controller.setWindows({ a, opened });
        QCOMPARE(state(), QStringLiteral("focus"));
    }

    void titleBarsAreGivenBack()
    {
        Spatial::Controller controller;
        QSignalSpy released(&controller, &Spatial::Controller::releaseRequested);
        QVariantMap bare = window("b", QRect(100, 100, 300, 200));
        bare.insert("noBorder", true);

        QSignalSpy stripped(&controller, &Spatial::Controller::bareRequested);

        controller.setEnabled(true);
        controller.setWindows({ window("a", QRect(100, 100, 300, 200), true), bare });
        QCOMPARE(stripped.size(), 1);
        QCOMPARE(released.size(), 0);

        // Seule « a » avait une barre de titre ; « b » n'en veut pas
        controller.setEnabled(false);
        QCOMPARE(released.size(), 1);
        QCOMPARE(released.takeFirst().at(0).toString(), QStringLiteral("a"));

        // Réactivé avant que KWin ait rendu la barre : on s'en souvient
        QVariantMap stillBare = window("a", QRect(100, 100, 300, 200), true);
        stillBare.insert("noBorder", true);
        controller.setWindows({ stillBare, bare });
        controller.setEnabled(true);
        controller.setEnabled(false);
        QCOMPARE(released.size(), 1);
    }

    void controllerPlacesAndGivesBack()
    {
        Spatial::Controller controller;
        QSignalSpy placed(&controller, &Spatial::Controller::placementRequested);
        const QRect before(100, 100, 300, 200);
        const QRect full(12, 12, 976, 776);

        controller.setWindows({ window("a", before, true) });
        QCOMPARE(placed.size(), 0);

        controller.setEnabled(true);
        QCOMPARE(placed.size(), 1);
        QCOMPARE(placed.takeFirst().at(1).toRect(), full);

        // Une application qui refuse la taille n'est pas relancée sans fin
        const QRect refused(12, 12, 970, 770);
        controller.setWindows({ window("a", refused, true) });
        controller.setWindows({ window("a", refused, true) });
        QCOMPARE(placed.size(), 1);
        placed.clear();

        controller.setEnabled(false);
        QCOMPARE(placed.size(), 1);
        QCOMPARE(placed.first().at(1).toRect(), before);
    }

    void dormantWindowIsGivenBackWhenRestored()
    {
        Spatial::Controller controller;
        QSignalSpy placed(&controller, &Spatial::Controller::placementRequested);
        const QRect before(100, 100, 300, 200);

        controller.setWindows({ window("a", before, true) });
        controller.setEnabled(true);
        QVariantMap dormant = window("a", QRect(12, 12, 976, 776));
        dormant.insert("minimized", true);
        controller.setWindows({ dormant });
        placed.clear();

        controller.setEnabled(false);
        QCOMPARE(placed.size(), 0);

        controller.setWindows({ window("a", QRect(100, 100, 976, 776), true) });
        QCOMPARE(placed.size(), 1);
        QCOMPARE(placed.first().at(1).toRect(), before);
    }

    void controllerStatesPriorityAndLock()
    {
        Spatial::Controller controller;
        QSignalSpy states(&controller, &Spatial::Controller::statesChanged);
        QSignalSpy restored(&controller, &Spatial::Controller::restoreRequested);

        controller.setWindows({ window("a", {}, true), window("b", {}) });
        controller.toggleFocus("a");
        QVERIFY(!controller.changePriority("a", 1));
        QCOMPARE(states.size(), 0);

        controller.setEnabled(true);
        const auto stateOf = [&states](const QString &id) {
            return states.last().at(0).toMap().value(id).toMap().value("state").toString();
        };
        QCOMPARE(stateOf("b"), QStringLiteral("coexist"));

        QVERIFY(controller.changePriority("b", 1));
        QVERIFY(controller.changePriority("b", 1));
        QVERIFY(!controller.changePriority("b", 1));
        QVERIFY(controller.toggleLock("a"));
        QVERIFY(controller.isLocked("b"));
        QVERIFY(!controller.changePriority("a", 1));

        // Le Focus d'une fenêtre en Dormant la restaure d'abord
        QVariantMap dormant = window("b", {});
        dormant.insert("minimized", true);
        controller.setWindows({ window("a", {}, true), dormant });
        QCOMPARE(stateOf("b"), QStringLiteral("dormant"));
        controller.toggleFocus("b");
        QCOMPARE(restored.size(), 1);
        controller.setWindows({ window("a", {}), window("b", {}, true) });
        QCOMPARE(stateOf("b"), QStringLiteral("focus"));

        controller.setEnabled(false);
        QVERIFY(states.last().at(0).toMap().isEmpty());
    }

    void controllerFocusAndDormant()
    {
        Spatial::Controller controller;
        QSignalSpy placed(&controller, &Spatial::Controller::placementRequested);
        const QRect left(12, 12, 482, 776);
        const QRect right(506, 12, 482, 776);

        controller.setEnabled(true);
        controller.setWindows({ window("b", {}), window("a", {}, true) });
        QCOMPARE(placed.size(), 2);
        // La fenêtre active devient la surface principale
        QCOMPARE(placed.first().at(0).toString(), QStringLiteral("a"));
        placed.clear();

        controller.setWindows({ window("a", left, true), window("b", right) });
        controller.toggleFocus(controller.activeSurface());
        QCOMPARE(placed.size(), 1);
        QCOMPARE(placed.takeFirst().at(1).toRect(), QRect(12, 12, 976, 776));

        // Réduite : l'autre prend toute la place
        QVariantMap dormant = window("a", left);
        dormant.insert("minimized", true);
        controller.setWindows({ dormant, window("b", right, true) });
        QCOMPARE(placed.size(), 1);
        QCOMPARE(placed.first().at(0).toString(), QStringLiteral("b"));
    }
};

QTEST_GUILESS_MAIN(SpatialLogicTest)
#include "tst_spatiallogic.moc"
