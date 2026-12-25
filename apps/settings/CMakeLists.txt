# Nashi Settings : première app de la suite Nashi. Même thème que le
# shell (NashiKit), même logique de contrôle que le shell (nashi-logic).

find_package(KF6Screen REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Network)

# Un dossier par domaine : ses pages et le C++ qu'elles pilotent, ensemble.
# Un domaine ne se sert que de lui-même et de common/ ; home/ les réunit.
qt_add_executable(nashi-settings
    main.cpp
    settingssingletons.h

    home/welcomesettings.h
    home/welcomesettings.cpp

    common/settingscommand.h
    common/settingscommand.cpp

    windows/windowsettings.h
    windows/windowsettings.cpp
    windows/windowrules.h
    windows/windowrules.cpp

    network/networksettings.h
    network/networksettings.cpp
    network/websettings.h
    network/websettings.cpp

    display/screensettings.h
    display/screensettings.cpp
    display/nightlightsettings.h
    display/nightlightsettings.cpp

    sound/audiosettings.h
    sound/audiosettings.cpp

    printers/printersettings.h
    printers/printersettings.cpp
    printers/printerbackend.h
    printers/cupsbackend.cpp

    input/inputsettings.h
    input/inputsettings.cpp
    input/gesturesettings.h
    input/gesturesettings.cpp
    input/inputmethodsettings.h
    input/inputmethodsettings.cpp
    input/shortcuthelper.h
    input/shortcuthelper.cpp
    input/globalshortcuts.h
    input/globalshortcuts.cpp

    power/powersettings.h
    power/powersettings.cpp

    account/accountsettings.h
    account/accountsettings.cpp

    startup/autostartsettings.h
    startup/autostartsettings.cpp
    startup/loginsettings.h
    startup/loginsettings.cpp
    startup/locksettings.h
    startup/locksettings.cpp

    appearance/citysearch.h
    appearance/citysearch.cpp

    airi/airisettings.h
    airi/airisettings.cpp
    airi/memorysettings.h
    airi/memorysettings.cpp
    airi/permissionsettings.h
    airi/permissionsettings.cpp

    system/regionsettings.h
    system/regionsettings.cpp
    system/defaultapps.h
    system/defaultapps.cpp
    system/appupdates.h
    system/appupdates.cpp
    system/systeminfo.h
    system/systeminfo.cpp

    ${PROJECT_SOURCE_DIR}/src/services/autostartrules.h
    ${PROJECT_SOURCE_DIR}/src/services/autostartrules.cpp
)

# L'enregistrement des types QML inclut les en-têtes par leur seul nom
target_include_directories(nashi-settings PRIVATE
    home
    common
    appearance
    windows
    network
    display
    sound
    printers
    input
    power
    account
    startup
    airi
    system
)

qt_add_qml_module(nashi-settings
    URI NashiSettings
    VERSION 1.0

    QML_FILES
        home/Main.qml
        home/Sentences.qml
        home/Welcome.qml

        common/PageHeader.qml
        common/SectionLabel.qml
        common/SettingsGroup.qml
        common/SettingRow.qml
        common/SettingSentence.qml
        common/SettingCombo.qml
        common/SettingSlider.qml
        common/ErrorBanner.qml

        appearance/AppearancePage.qml
        appearance/AccentChooser.qml
        appearance/ModeChooser.qml
        appearance/BackgroundChooser.qml
        appearance/CityChooser.qml
        appearance/DesktopPage.qml
        appearance/NotificationsPage.qml
        appearance/AccessibilityPage.qml

        windows/WindowsPage.qml
        windows/WindowRuleDialog.qml

        network/NetworkPage.qml
        network/NetworkDetails.qml
        network/BluetoothPage.qml
        network/WebPage.qml

        display/DisplayPage.qml
        display/ScreenArrangement.qml

        sound/SoundPage.qml
        sound/AudioDirection.qml

        printers/PrintersPage.qml
        printers/AddPrinterDialog.qml
        printers/PrinterDialog.qml

        input/KeyboardPage.qml
        input/ShortcutsPage.qml
        input/ShortcutRecorder.qml

        power/PowerPage.qml

        account/AccountPage.qml
        account/Avatar.qml
        account/PasswordDialog.qml
        account/NewUserDialog.qml
        account/UserDialog.qml

        startup/StartupPage.qml
        startup/AutostartAppDialog.qml

        airi/AiriPage.qml
        airi/MemoryPage.qml
        airi/PermissionsPage.qml

        system/RegionPage.qml
        system/DefaultAppsPage.qml
        system/UpdatesPage.qml
        system/AboutPage.qml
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
        nashi-weblogic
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

nashi_add_translations(nashi-settings nashi-logic nashi-intents)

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
