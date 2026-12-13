#pragma once

// Objets C++ du shell exposés au QML, enregistrés à la compilation
// dans le module NashiUI. Le QML les utilise sous leur nom
// (AudioControl.volume) après « import NashiUI », et qmllint / le
// compilateur QML connaissent leurs propriétés.
//
// Chaque instance est créée par main() puis confiée au QML avec
// setInstance(), avant le chargement de l'interface. Les classes
// elles-mêmes ne dépendent pas de QML.
//
// La déclaration passe par QML_FOREIGN : sans elle, Qt construirait
// sa propre instance de toute classe constructible par défaut, au lieu
// d'utiliser celle de main().

#include "core/activities.h"
#include "core/memory.h"
#include "core/journal.h"
#include "core/nashicore.h"
#include "core/permissions.h"
#include "homeinfo.h"
#include "intentengine.h"
#include "qmlsingleton.h"

#include "appfiltermodel.h"
#include "applauncher.h"
#include "appscanner.h"
#include "controls/airiremote.h"
#include "controls/reminderlist.h"
#include "controls/appremote.h"
#include "controls/audiocontrol.h"
#include "controls/busyprocess.h"
#include "controls/bluetoothcontrol.h"
#include "controls/displaycontrol.h"
#include "controls/mediacontrol.h"
#include "controls/networkcontrol.h"
#include "controls/powercontrol.h"
#include "controls/wifinetworks.h"
#include "controls/workspacecontrol.h"
#include "favoritesmanager.h"
#include "launchersearch.h"
#include "managers/clipboardhistory.h"
#include "managers/notificationmanager.h"
#include "services/screenorder.h"
#include "services/updatewatcher.h"
#include "services/shortcutmanager.h"
#include "services/trayservice.h"
#include "systemstats.h"
#include "taskmanager.h"

#include <QtQml/qqmlregistration.h>

struct IntentEngineSingleton : QmlSingleton<IntentEngine>
{
    Q_GADGET
    QML_FOREIGN(IntentEngine)
    QML_SINGLETON
    QML_NAMED_ELEMENT(IntentEngine)
};

struct NashiCoreSingleton : QmlSingleton<Core::NashiCore>
{
    Q_GADGET
    QML_FOREIGN(Core::NashiCore)
    QML_SINGLETON
    QML_NAMED_ELEMENT(NashiCore)
};

struct ActivitiesSingleton : QmlSingleton<Core::Activities>
{
    Q_GADGET
    QML_FOREIGN(Core::Activities)
    QML_SINGLETON
    QML_NAMED_ELEMENT(Activities)
};

struct MemorySingleton : QmlSingleton<Core::Memory>
{
    Q_GADGET
    QML_FOREIGN(Core::Memory)
    QML_SINGLETON
    QML_NAMED_ELEMENT(Memory)
};

struct JournalSingleton : QmlSingleton<Core::Journal>
{
    Q_GADGET
    QML_FOREIGN(Core::Journal)
    QML_SINGLETON
    QML_NAMED_ELEMENT(Journal)
};

struct PermissionsSingleton : QmlSingleton<Core::Permissions>
{
    Q_GADGET
    QML_FOREIGN(Core::Permissions)
    QML_SINGLETON
    QML_NAMED_ELEMENT(Permissions)
};

struct MediaControlSingleton : QmlSingleton<MediaControl>
{
    Q_GADGET
    QML_FOREIGN(MediaControl)
    QML_SINGLETON
    QML_NAMED_ELEMENT(MediaControl)
};

// Applications

struct AppLauncherSingleton : QmlSingleton<AppLauncher>
{
    Q_GADGET
    QML_FOREIGN(AppLauncher)
    QML_SINGLETON
    QML_NAMED_ELEMENT(AppLauncher)
};

struct LauncherSearchSingleton : QmlSingleton<LauncherSearch>
{
    Q_GADGET
    QML_FOREIGN(LauncherSearch)
    QML_SINGLETON
    QML_NAMED_ELEMENT(LauncherSearch)
};

struct AppListModelSingleton : QmlSingleton<AppListModel>
{
    Q_GADGET
    QML_FOREIGN(AppListModel)
    QML_SINGLETON
    QML_NAMED_ELEMENT(AppListModel)
};

struct AppFilterModelSingleton : QmlSingleton<AppFilterModel>
{
    Q_GADGET
    QML_FOREIGN(AppFilterModel)
    QML_SINGLETON
    QML_NAMED_ELEMENT(AppFilterModel)
};

struct AppSearchModelSingleton : QmlSingleton<AppSearchModel>
{
    Q_GADGET
    QML_FOREIGN(AppSearchModel)
    QML_SINGLETON
    QML_NAMED_ELEMENT(AppSearchModel)
};

struct FavoritesManagerSingleton : QmlSingleton<FavoritesManager>
{
    Q_GADGET
    QML_FOREIGN(FavoritesManager)
    QML_SINGLETON
    QML_NAMED_ELEMENT(FavoritesManager)
};

struct TaskManagerSingleton : QmlSingleton<TaskManager>
{
    Q_GADGET
    QML_FOREIGN(TaskManager)
    QML_SINGLETON
    QML_NAMED_ELEMENT(TaskManager)
};

// Contrôles système

struct AudioControlSingleton : QmlSingleton<AudioControl>
{
    Q_GADGET
    QML_FOREIGN(AudioControl)
    QML_SINGLETON
    QML_NAMED_ELEMENT(AudioControl)
};

struct WifiNetworksSingleton : QmlSingleton<WifiNetworks>
{
    Q_GADGET
    QML_FOREIGN(WifiNetworks)
    QML_SINGLETON
    QML_NAMED_ELEMENT(WifiNetworks)
};

struct NetworkControlSingleton : QmlSingleton<NetworkControl>
{
    Q_GADGET
    QML_FOREIGN(NetworkControl)
    QML_SINGLETON
    QML_NAMED_ELEMENT(NetworkControl)
};

struct BluetoothControlSingleton : QmlSingleton<BluetoothControl>
{
    Q_GADGET
    QML_FOREIGN(BluetoothControl)
    QML_SINGLETON
    QML_NAMED_ELEMENT(BluetoothControl)
};

struct DisplayControlSingleton : QmlSingleton<DisplayControl>
{
    Q_GADGET
    QML_FOREIGN(DisplayControl)
    QML_SINGLETON
    QML_NAMED_ELEMENT(DisplayControl)
};

struct PowerControlSingleton : QmlSingleton<PowerControl>
{
    Q_GADGET
    QML_FOREIGN(PowerControl)
    QML_SINGLETON
    QML_NAMED_ELEMENT(PowerControl)
};

struct WorkspaceControlSingleton : QmlSingleton<WorkspaceControl>
{
    Q_GADGET
    QML_FOREIGN(WorkspaceControl)
    QML_SINGLETON
    QML_NAMED_ELEMENT(WorkspaceControl)
};

// Shell

struct HomeInfoSingleton : QmlSingleton<HomeInfo>
{
    Q_GADGET
    QML_FOREIGN(HomeInfo)
    QML_SINGLETON
    QML_NAMED_ELEMENT(HomeInfo)
};

struct AiriRemoteSingleton : QmlSingleton<AiriRemote>
{
    Q_GADGET
    QML_FOREIGN(AiriRemote)
    QML_SINGLETON
    QML_NAMED_ELEMENT(AiriRemote)
};

struct ReminderListSingleton : QmlSingleton<ReminderList>
{
    Q_GADGET
    QML_FOREIGN(ReminderList)
    QML_SINGLETON
    QML_NAMED_ELEMENT(ReminderList)
};

struct AppRemoteSingleton : QmlSingleton<AppRemote>
{
    Q_GADGET
    QML_FOREIGN(AppRemote)
    QML_SINGLETON
    QML_NAMED_ELEMENT(AppRemote)
};

struct BusyProcessSingleton : QmlSingleton<BusyProcess>
{
    Q_GADGET
    QML_FOREIGN(BusyProcess)
    QML_SINGLETON
    QML_NAMED_ELEMENT(BusyProcess)
};

struct UpdateWatcherSingleton : QmlSingleton<UpdateWatcher>
{
    Q_GADGET
    QML_FOREIGN(UpdateWatcher)
    QML_SINGLETON
    QML_NAMED_ELEMENT(UpdateWatcher)
};

struct SystemStatsSingleton : QmlSingleton<SystemStats>
{
    Q_GADGET
    QML_FOREIGN(SystemStats)
    QML_SINGLETON
    QML_NAMED_ELEMENT(SystemStats)
};

struct TrayServiceSingleton : QmlSingleton<TrayService>
{
    Q_GADGET
    QML_FOREIGN(TrayService)
    QML_SINGLETON
    QML_NAMED_ELEMENT(TrayService)
};


struct ClipboardHistorySingleton : QmlSingleton<ClipboardHistory>
{
    Q_GADGET
    QML_FOREIGN(ClipboardHistory)
    QML_SINGLETON
    QML_NAMED_ELEMENT(ClipboardHistory)
};

struct NotificationManagerSingleton : QmlSingleton<NotificationManager>
{
    Q_GADGET
    QML_FOREIGN(NotificationManager)
    QML_SINGLETON
    QML_NAMED_ELEMENT(NotificationManager)
};

struct ShortcutsSingleton : QmlSingleton<ShortcutManager>
{
    Q_GADGET
    QML_FOREIGN(ShortcutManager)
    QML_SINGLETON
    QML_NAMED_ELEMENT(Shortcuts)
};

struct ScreenOrderSingleton : QmlSingleton<ScreenOrder>
{
    Q_GADGET
    QML_FOREIGN(ScreenOrder)
    QML_SINGLETON
    QML_NAMED_ELEMENT(ScreenOrder)
};
