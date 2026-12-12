# Nashi Settings : première app de la suite Nashi. Même thème que le
# shell (NashiKit), même logique de contrôle que le shell (nashi-logic).

find_package(KF6Screen REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Network)

qt_add_executable(nashi-settings
    main.cpp

    systeminfo.h
    systeminfo.cpp

    settingssingletons.h
    airisettings.h
    airisettings.cpp
    permissionsettings.h
    permissionsettings.cpp

    settingscommand.h
    settingscommand.cpp
    regionsettings.h
    regionsettings.cpp
    networksettings.h
    networksettings.cpp
    defaultapps.h
    defaultapps.cpp
    printersettings.h
    printersettings.cpp
    printerbackend.h
    cupsbackend.cpp
    updatesettings.h
    updatesettings.cpp

    audiosettings.h
    audiosettings.cpp

    inputsettings.h
    inputsettings.cpp

    powersettings.h
    powersettings.cpp

    screensettings.h
    screensettings.cpp

    nightlightsettings.h
    nightlightsettings.cpp

    windowsettings.h
    windowsettings.cpp

    windowrules.h
    windowrules.cpp
    gesturesettings.h
    gesturesettings.cpp

    welcomesettings.h
    welcomesettings.cpp

    wallpaperlibrary.h
    wallpaperlibrary.cpp

    shortcuthelper.h
    shortcuthelper.cpp
    globalshortcuts.h
    globalshortcuts.cpp
    inputmethodsettings.h
    inputmethodsettings.cpp

    loginsettings.h
    loginsettings.cpp

    locksettings.h
    locksettings.cpp

    accountsettings.h
    accountsettings.cpp

    autostartsettings.h
    autostartsettings.cpp
    ${PROJECT_SOURCE_DIR}/src/services/autostartrules.h
    ${PROJECT_SOURCE_DIR}/src/services/autostartrules.cpp
)

# L'anneau d'Airi, partagé avec l'écran de chargement (apps/splash)
set(splash "${PROJECT_SOURCE_DIR}/apps/splash")
set_source_files_properties(${splash}/qml/AiriEnergy.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/AiriEnergy.qml)

qt_add_qml_module(nashi-settings
    URI NashiSettings
    VERSION 1.0

    QML_FILES
        qml/Main.qml
        qml/Orbit.qml
        qml/OrbitScene.qml
        qml/OrbitLight.qml
        qml/OrbitSound.qml
        qml/OrbitLinks.qml
        qml/OrbitEnergy.qml
        qml/OrbitMood.qml
        qml/OrbitSpace.qml
        qml/OrbitSky.qml
        qml/OrbitSwitch.qml
        qml/OrbitSlider.qml
        qml/OrbitCard.qml
        qml/OrbitPill.qml
        qml/OrbitField.qml
        qml/Constellation.qml
        qml/NavItem.qml
        qml/SettingsGroup.qml
        qml/DesktopPage.qml
        qml/NotificationsPage.qml
        qml/AiriPage.qml
        qml/PermissionsPage.qml
        qml/KeyboardPage.qml
        qml/AccountPage.qml
        qml/PageHeader.qml
        qml/SectionLabel.qml
        qml/SettingRow.qml
        qml/AppearancePage.qml
        qml/SoundPage.qml
        qml/AudioDirection.qml
        qml/SettingCombo.qml
        qml/SettingSlider.qml
        qml/DisplayPage.qml
        qml/WindowsPage.qml
        qml/WindowRuleDialog.qml
        qml/ScreenArrangement.qml
        qml/PowerPage.qml
        qml/StartupPage.qml
        qml/AboutPage.qml
        qml/NetworkPage.qml
        qml/NetworkDetails.qml
        qml/RegionPage.qml
        qml/DefaultAppsPage.qml
        qml/PrintersPage.qml
        qml/UpdatesPage.qml
        qml/BluetoothPage.qml
        qml/WallpaperSection.qml
        qml/ShortcutsPage.qml
        qml/AccessibilityPage.qml
        qml/ErrorBanner.qml
        qml/ShortcutRecorder.qml
        qml/Welcome.qml
        qml/ModeChooser.qml
        qml/AccentChooser.qml
        qml/Avatar.qml
        qml/PasswordDialog.qml
        qml/NewUserDialog.qml
        qml/UserDialog.qml
        qml/AutostartAppDialog.qml
        qml/AddPrinterDialog.qml
        qml/PrinterDialog.qml
        ${splash}/qml/AiriEnergy.qml
)

qt_add_shaders(nashi-settings "nashi_settings_shaders"
    PREFIX "/qt/qml/NashiSplash"
    BASE ${splash}
    FILES ${splash}/energy.frag
)

qt_add_resources(nashi-settings "nashi_settings_icon"
    PREFIX "/nashi/icons"
    BASE "icons"
    FILES icons/org.nashi.Settings.svg icons/org.nashi.Welcome.svg
)

target_link_libraries(nashi-settings
    PRIVATE
        nashi-logic
        nashi-airi-logic
        nashi-permissions
        nashi-kitplugin
        Qt6::Core
        Qt6::Gui
        Qt6::DBus
        Qt6::Network
        Qt6::Quick
        Qt6::QuickControls2
        KF6::GlobalAccel
        KF6::ConfigCore
        KF6::Service
        KF6::Screen
        nashi-greeter-logic
        Qt6::Concurrent
        Cups::Cups
        KF6::CoreAddons
)

target_compile_features(nashi-settings PRIVATE cxx_std_20)

target_compile_definitions(nashi-settings
    PRIVATE
        NASHI_VERSION="${PROJECT_VERSION}"
)

nashi_add_translations(nashi-settings nashi-logic)

# Entrée de menu : l'app apparaît dans la Library et la recherche
set(NASHI_SETTINGS_BIN_PATH "${CMAKE_INSTALL_FULL_BINDIR}/nashi-settings")

configure_file(
    org.nashi.Settings.desktop.in
    ${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Settings.desktop
    @ONLY
)

configure_file(
    org.nashi.Welcome.desktop.in
    ${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Welcome.desktop
    @ONLY
)

install(TARGETS nashi-settings
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Settings.desktop
          ${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Welcome.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)

install(FILES icons/org.nashi.Settings.svg icons/org.nashi.Welcome.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
)
