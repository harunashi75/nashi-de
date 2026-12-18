#pragma once

// Objets C++ confiés au QML de Réglages, sur le modèle du shell
// (voir src/qmlsingletons.h) : créés par main(), puis exposés sous leur
// nom (DisplayControl.brightness…) après « import NashiSettings ».

#include "qmlsingleton.h"

#include "airisettings.h"
#include "permissionsettings.h"
#include "websettings.h"
#include "memorysettings.h"
#include "controls/bluetoothcontrol.h"
#include "controls/displaycontrol.h"
#include "controls/networkcontrol.h"
#include "controls/powercontrol.h"
#include "controls/wifinetworks.h"

#include <QtQml/qqmlregistration.h>

struct AiriSettingsSingleton : QmlSingleton<AiriSettings>
{
    Q_GADGET
    QML_FOREIGN(AiriSettings)
    QML_SINGLETON
    QML_NAMED_ELEMENT(AiriSettings)
};

struct WebSettingsSingleton : QmlSingleton<WebSettings>
{
    Q_GADGET
    QML_FOREIGN(WebSettings)
    QML_SINGLETON
    QML_NAMED_ELEMENT(WebSettings)
};

struct MemorySettingsSingleton : QmlSingleton<MemorySettings>
{
    Q_GADGET
    QML_FOREIGN(MemorySettings)
    QML_SINGLETON
    QML_NAMED_ELEMENT(MemorySettings)
};

struct PermissionSettingsSingleton : QmlSingleton<PermissionSettings>
{
    Q_GADGET
    QML_FOREIGN(PermissionSettings)
    QML_SINGLETON
    QML_NAMED_ELEMENT(PermissionSettings)
};

struct DisplayControlSingleton : QmlSingleton<DisplayControl>
{
    Q_GADGET
    QML_FOREIGN(DisplayControl)
    QML_SINGLETON
    QML_NAMED_ELEMENT(DisplayControl)
};

struct NetworkControlSingleton : QmlSingleton<NetworkControl>
{
    Q_GADGET
    QML_FOREIGN(NetworkControl)
    QML_SINGLETON
    QML_NAMED_ELEMENT(NetworkControl)
};

struct WifiNetworksSingleton : QmlSingleton<WifiNetworks>
{
    Q_GADGET
    QML_FOREIGN(WifiNetworks)
    QML_SINGLETON
    QML_NAMED_ELEMENT(WifiNetworks)
};

struct BluetoothControlSingleton : QmlSingleton<BluetoothControl>
{
    Q_GADGET
    QML_FOREIGN(BluetoothControl)
    QML_SINGLETON
    QML_NAMED_ELEMENT(BluetoothControl)
};

struct PowerControlSingleton : QmlSingleton<PowerControl>
{
    Q_GADGET
    QML_FOREIGN(PowerControl)
    QML_SINGLETON
    QML_NAMED_ELEMENT(PowerControl)
};
