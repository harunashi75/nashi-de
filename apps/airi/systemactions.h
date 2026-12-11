#pragma once

#include "actions.h"

#include "controls/audiocontrol.h"
#include "controls/bluetoothcontrol.h"
#include "controls/displaycontrol.h"
#include "controls/mediacontrol.h"
#include "controls/networkcontrol.h"
#include "controls/powercontrol.h"
#include "controls/workspacecontrol.h"
#include "thememanager.h"

#include <QCoreApplication>

// Les actions sur la session, par les mêmes contrôles que le bureau
class SystemActions : public Actions
{
    Q_DECLARE_TR_FUNCTIONS(SystemActions)

public:
    ActionResult run(const Intent &intent) override;

private:
    ActionResult openApplication(const QString &name);
    ActionResult launch(const QString &desktopId);
    ActionResult findFiles(const QString &query);
    ActionResult surface(QString action, const QString &value);
    ActionResult openFile(const QString &name);
    ActionResult openPath(const QString &path);
    ActionResult closeApplication(const QString &name);
    ActionResult closeDesktopId(const QString &desktopId);

    AudioControl m_audio;
    BluetoothControl m_bluetooth;
    DisplayControl m_display;
    MediaControl m_media;
    NetworkControl m_network;
    PowerControl m_power;
    WorkspaceControl m_spaces;
    ThemeManager m_theme;
};
