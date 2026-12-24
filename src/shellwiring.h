#pragma once

#include <QString>
#include <QVariantList>

class AppLauncher;
class AudioControl;
class DisplayControl;
class KWinBridge;
class MediaControl;
class NotificationManager;
class QObject;
class ShortcutManager;
class TaskManager;
class ThemeManager;
namespace Spatial {
class Controller;
}

// Les branchements du bureau, sortis de main() : qui écoute qui. Tout ce qui
// est donné doit vivre jusqu'à la fin de « app ».
namespace Wiring {

// Fenêtres : KWin -> pont -> TaskManager ; commandes : TaskManager -> pont -> KWin
void windows(KWinBridge &bridge, TaskManager &tasks);

// Nashi Spatial entre le pont et les fenêtres, et ce que les Réglages en disent
void spatial(QObject *app, Spatial::Controller &spatial, KWinBridge &bridge, TaskManager &tasks,
             ThemeManager &preferences);

// Les espaces à la volée, dans la session Nashi seulement
void spaces(KWinBridge &bridge, ShortcutManager &shortcuts);

// Régler les surfaces depuis un raccourci ou un menu ; ce qui change se dit
// en notification
void spatialControls(QObject *app, Spatial::Controller &spatial, TaskManager &tasks, ShortcutManager &shortcuts,
                     ThemeManager &preferences, NotificationManager &notifications);

// Les autres raccourcis : applications, capture, son, lecture, luminosité
void shortcuts(QObject *app, ShortcutManager &shortcuts, AppLauncher &launcher, AudioControl &audio,
               MediaControl &media, DisplayControl &display);

}
