#include "shellwiring.h"

#include "applauncher.h"
#include "controls/audiocontrol.h"
#include "controls/displaycontrol.h"
#include "controls/mediacontrol.h"
#include "managers/notificationmanager.h"
#include "services/kwinbridge.h"
#include "services/shortcutmanager.h"
#include "spatial/spatialcontroller.h"
#include "taskmanager.h"
#include "thememanager.h"

#include <QProcess>
#include <QStandardPaths>

void Wiring::windows(KWinBridge &bridge, TaskManager &tasks)
{
    QObject::connect(&bridge, &KWinBridge::windowsReceived, &tasks, &TaskManager::setWindows);

    QObject::connect(
        &tasks,
        &TaskManager::windowCommandRequested,
        &bridge,
        [&bridge](const QString &action, const QString &window) {
            bridge.sendCommand(action, window);
        }
    );

    QObject::connect(&tasks, &TaskManager::askFocusRequested, &bridge,
        [&bridge](const QString &action, const QString &screen) {
            bridge.sendCommand(action, QString(), screen);
        });

    QObject::connect(
        &tasks,
        &TaskManager::windowMoveRequested,
        &bridge,
        [&bridge](const QString &window, const QString &desktop) {
            bridge.sendCommand(QStringLiteral("carry"), window, desktop);
        }
    );
}

void Wiring::spaces(KWinBridge &bridge, ShortcutManager &shortcuts)
{
    bridge.sendCommand(QStringLiteral("spaces"), QString());
    QObject::connect(&shortcuts, &ShortcutManager::spaceStepRequested, &bridge,
        [&bridge](int step, bool carry) {
            bridge.sendCommand(carry ? step < 0 ? QStringLiteral("carryLeft") : QStringLiteral("carryRight")
                                     : step < 0 ? QStringLiteral("spaceLeft") : QStringLiteral("spaceRight"),
                               QString());
        });
}

void Wiring::spatial(QObject *app, Spatial::Controller &spatial, KWinBridge &bridge, TaskManager &tasks,
                     ThemeManager &preferences)
{
    tasks.setArranger([&spatial](const QString &action, const QString &window) {
        return spatial.command(action, window);
    });
    QObject::connect(&spatial, &Spatial::Controller::statesChanged, &tasks, &TaskManager::setSpatialStates);
    QObject::connect(&spatial, &Spatial::Controller::restoreRequested, &tasks, &TaskManager::restoreWindow);
    QObject::connect(&tasks, &TaskManager::spatialFocusRequested, &spatial, &Spatial::Controller::toggleFocus);
    QObject::connect(&bridge, &KWinBridge::windowsReceived, &spatial, &Spatial::Controller::setWindows);
    QObject::connect(&spatial, &Spatial::Controller::placementRequested, &bridge, &KWinBridge::placeWindow);
    QObject::connect(&spatial, &Spatial::Controller::bareRequested, &bridge,
        [&bridge](const QString &window) { bridge.sendCommand(QStringLiteral("bare"), window); });
    QObject::connect(&spatial, &Spatial::Controller::releaseRequested, &bridge,
        [&bridge](const QString &window) { bridge.sendCommand(QStringLiteral("release"), window); });
    QObject::connect(&spatial, &Spatial::Controller::syncRequested, &bridge,
        [&bridge] { bridge.sendCommand(QStringLiteral("sync"), QString()); });
    // Transitions des surfaces : l'effet KWin n'est chargé qu'avec Spatial
    const auto followMotion = [&preferences, &bridge] {
        bridge.setSurfaceAnimations(preferences.spatial() && !preferences.reduceMotion());
    };
    QObject::connect(&preferences, &ThemeManager::spatialChanged, app, followMotion);
    QObject::connect(&preferences, &ThemeManager::reduceMotionChanged, app, followMotion);
    followMotion();
    const auto followSpatial = [&preferences, &spatial, &tasks, &bridge] {
        bridge.sendCommand(preferences.spatial() ? QStringLiteral("spatialOn") : QStringLiteral("spatialOff"),
                           QString());
        spatial.setEnabled(preferences.spatial());
        tasks.setSpatialEnabled(preferences.spatial());
    };
    QObject::connect(&preferences, &ThemeManager::spatialChanged, app, followSpatial);
    followSpatial();
}

void Wiring::spatialControls(QObject *app, Spatial::Controller &spatial, TaskManager &tasks, ShortcutManager &shortcuts,
                             ThemeManager &preferences, NotificationManager &notifications)
{
    const auto spatialMessage = [&notifications](const QString &message) {
        notifications.addNotification(QStringLiteral("Nashi"), QStringLiteral("Nashi Spatial"),
            message, QStringLiteral("org.nashi.Settings"));
    };
    const auto resizeSurface = [&spatial, spatialMessage](const QString &window, int step) {
        if (!spatial.changePriority(window, step) && spatial.isLocked(window))
            spatialMessage(QObject::tr("La disposition est verrouillée"));
    };
    const auto lockLayout = [&spatial, spatialMessage](const QString &window) {
        if (spatial.toggleLock(window))
            spatialMessage(spatial.isLocked(window) ? QObject::tr("Disposition verrouillée")
                                                    : QObject::tr("Disposition libérée"));
    };
    QObject::connect(&tasks, &TaskManager::spatialResizeRequested, app, resizeSurface);
    QObject::connect(&tasks, &TaskManager::spatialLockRequested, app, lockLayout);
    QObject::connect(&shortcuts, &ShortcutManager::spatialFocusRequested, app,
        [&spatial] { spatial.toggleFocus(spatial.activeSurface()); });
    QObject::connect(&shortcuts, &ShortcutManager::spatialResizeRequested, app,
        [&spatial, resizeSurface](int step) { resizeSurface(spatial.activeSurface(), step); });
    QObject::connect(&shortcuts, &ShortcutManager::spatialLockRequested, app,
        [&spatial, lockLayout] { lockLayout(spatial.activeSurface()); });
    QObject::connect(&shortcuts, &ShortcutManager::spatialToggleRequested, app,
        [&preferences, spatialMessage] {
            const bool enabled = !preferences.spatial();
            preferences.setSpatial(enabled);
            spatialMessage(enabled ? QObject::tr("Spatial est activé") : QObject::tr("Spatial est désactivé"));
        });
}

void Wiring::shortcuts(QObject *app, ShortcutManager &shortcuts, AppLauncher &launcher, AudioControl &audio,
                       MediaControl &media, DisplayControl &display)
{
    QObject::connect(&shortcuts, &ShortcutManager::appRequested, &launcher,
        [&launcher](const QString &desktopId) { launcher.launch(desktopId); });
    QObject::connect(&shortcuts, &ShortcutManager::screenshotRequested, app,
        [](const QStringList &arguments) {
            QProcess::startDetached(QStandardPaths::findExecutable(QStringLiteral("nashi-shot")), arguments);
        });
    QObject::connect(&shortcuts, &ShortcutManager::microphoneToggleRequested, &audio, &AudioControl::toggleMicrophone);
    QObject::connect(&shortcuts, &ShortcutManager::mediaPlayPauseRequested, &media, &MediaControl::playPause);
    QObject::connect(&shortcuts, &ShortcutManager::mediaNextRequested, &media, &MediaControl::next);
    QObject::connect(&shortcuts, &ShortcutManager::mediaPreviousRequested, &media, &MediaControl::previous);
    QObject::connect(&shortcuts, &ShortcutManager::mediaStopRequested, &media, &MediaControl::stop);
    QObject::connect(&shortcuts, &ShortcutManager::brightnessStepRequested,
        &display, &DisplayControl::stepBrightness);
}
