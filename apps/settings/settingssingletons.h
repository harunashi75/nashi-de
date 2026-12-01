#pragma once

// Objets C++ confiés au QML de Réglages, sur le modèle du shell
// (voir src/qmlsingletons.h) : créés par main(), puis exposés sous leur
// nom (AudioControl.volume…) après « import NashiSettings ».

#include "qmlsingleton.h"

#include "controls/audiocontrol.h"
#include "controls/bluetoothcontrol.h"
#include "controls/displaycontrol.h"
#include "controls/networkcontrol.h"
#include "controls/powercontrol.h"
#include "controls/wifinetworks.h"

#include <QtQml/qqmlregistration.h>

struct AudioControlSingleton : QmlSingleton<AudioControl>
{
    Q_GADGET
    QML_FOREIGN(AudioControl)
    QML_SINGLETON
    QML_NAMED_ELEMENT(AudioControl)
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
