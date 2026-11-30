#pragma once

// Objets C++ confiés au QML de Réglages, sur le modèle du shell
// (voir src/qmlsingletons.h) : créés par main(), puis exposés sous leur
// nom (AudioControl.volume…) après « import NashiSettings ».

#include "qmlsingleton.h"

#include "controls/audiocontrol.h"
#include "controls/displaycontrol.h"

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
