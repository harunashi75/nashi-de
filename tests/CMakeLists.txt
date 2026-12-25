find_package(Qt6 REQUIRED COMPONENTS Test)

add_executable(tst_controllogic
    tst_controllogic.cpp
)

target_link_libraries(tst_controllogic
    PRIVATE
        nashi-logic
        Qt6::Test
)

target_compile_definitions(tst_controllogic
    PRIVATE
        NASHI_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/pactl"
)

add_test(NAME controllogic COMMAND tst_controllogic)

add_executable(tst_windowbridge
    tst_windowbridge.cpp
)

target_link_libraries(tst_windowbridge
    PRIVATE
        nashi-logic
        Qt6::Test
)

add_test(NAME windowbridge COMMAND tst_windowbridge)

add_executable(tst_spatiallogic
    tst_spatiallogic.cpp
)

target_link_libraries(tst_spatiallogic
    PRIVATE
        nashi-logic
        Qt6::Test
)

add_test(NAME spatiallogic COMMAND tst_spatiallogic)

add_executable(tst_taskmanager
    tst_taskmanager.cpp
)

target_link_libraries(tst_taskmanager
    PRIVATE
        nashi-logic
        Qt6::Test
)

add_test(NAME taskmanager COMMAND tst_taskmanager)

# Messages en anglais et pas d'affichage nécessaire
set_tests_properties(controllogic windowbridge taskmanager PROPERTIES
    ENVIRONMENT "LC_ALL=C;QT_QPA_PLATFORM=offscreen"
)

add_executable(tst_thememanager
    tst_thememanager.cpp
)

target_link_libraries(tst_thememanager
    PRIVATE
        nashi-kit
        Qt6::Test
)

target_include_directories(tst_thememanager
    PRIVATE
        ${PROJECT_SOURCE_DIR}/kit
)

add_test(NAME thememanager COMMAND tst_thememanager)
set_tests_properties(thememanager PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(tst_terminal tst_terminal.cpp)
target_link_libraries(tst_terminal PRIVATE nashi-terminal-ui Qt6::Test)
add_test(NAME terminal COMMAND tst_terminal)
set_tests_properties(terminal PROPERTIES
    ENVIRONMENT "LC_ALL=C.UTF-8;QT_QPA_PLATFORM=offscreen;DBUS_SESSION_BUS_ADDRESS=unix:path=/dev/null"
    TIMEOUT 45
)

add_executable(tst_calendar tst_calendar.cpp)
target_link_libraries(tst_calendar PRIVATE nashi-calendar-store Qt6::Test)
add_test(NAME calendar COMMAND tst_calendar)


add_executable(tst_monitor tst_monitor.cpp)
target_link_libraries(tst_monitor PRIVATE nashi-monitor-logic Qt6::Test)
add_test(NAME monitor COMMAND tst_monitor)

add_test(NAME session_supervisor
    COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/tst_session_supervisor.sh $<TARGET_FILE:nashi-session-supervisor>)
set_tests_properties(session_supervisor PROPERTIES TIMEOUT 15)

# Installer à côté d'un autre système : la table de partitions, sur des
# fichiers image (sauté sans sgdisk, paquet gptfdisk)
add_test(NAME install_partitions
    COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tst_install_partitions.sh ${PROJECT_SOURCE_DIR}/apps/install/nashi-install-run)
set_tests_properties(install_partitions PROPERTIES TIMEOUT 60 SKIP_RETURN_CODE 77)

find_package(KF6Solid REQUIRED)
add_executable(tst_placelogic tst_placelogic.cpp
    ${PROJECT_SOURCE_DIR}/apps/places/placelogic.cpp
    ${PROJECT_SOURCE_DIR}/apps/places/placelogic.h
    ${PROJECT_SOURCE_DIR}/apps/places/placewords.cpp
    ${PROJECT_SOURCE_DIR}/apps/places/placewords.h)
target_include_directories(tst_placelogic PRIVATE ${PROJECT_SOURCE_DIR}/apps/places)
target_link_libraries(tst_placelogic PRIVATE Qt6::Core Qt6::Qml Qt6::Test)
add_test(NAME placelogic COMMAND tst_placelogic)

# La liste de Lieux et NList gardent leur place quand le contenu change
add_executable(tst_directorymodel tst_directorymodel.cpp
    ${PROJECT_SOURCE_DIR}/apps/places/directorymodel.cpp
    ${PROJECT_SOURCE_DIR}/apps/places/directorymodel.h
    ${PROJECT_SOURCE_DIR}/apps/places/filethumbnail.cpp
    ${PROJECT_SOURCE_DIR}/apps/places/filethumbnail.h
    ${PROJECT_SOURCE_DIR}/apps/places/placewords.cpp
    ${PROJECT_SOURCE_DIR}/apps/places/placewords.h)
target_include_directories(tst_directorymodel PRIVATE
    ${PROJECT_SOURCE_DIR}/apps/places ${PROJECT_SOURCE_DIR}/kit)
target_compile_definitions(tst_directorymodel PRIVATE NASHI_KIT_DIR="${PROJECT_SOURCE_DIR}/kit")
target_link_libraries(tst_directorymodel PRIVATE Qt6::Test Qt6::Widgets Qt6::Quick
    KF6::KIOCore KF6::KIOGui KF6::KIOWidgets KF6::Solid KF6::CoreAddons)
add_test(NAME directorymodel COMMAND tst_directorymodel)
set_tests_properties(directorymodel PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(tst_fileactions tst_fileactions.cpp
    ${PROJECT_SOURCE_DIR}/apps/places/fileactions.cpp
    ${PROJECT_SOURCE_DIR}/apps/places/filedevices.cpp
    ${PROJECT_SOURCE_DIR}/apps/places/filetransfers.cpp
    ${PROJECT_SOURCE_DIR}/apps/places/fileactions.h
    ${PROJECT_SOURCE_DIR}/apps/places/fileconflicts.cpp
    ${PROJECT_SOURCE_DIR}/apps/places/fileconflicts.h
)
target_include_directories(tst_fileactions PRIVATE ${PROJECT_SOURCE_DIR}/apps/places)
target_link_libraries(tst_fileactions PRIVATE Qt6::Test Qt6::Widgets Qt6::Qml Qt6::DBus
    KF6::KIOCore KF6::KIOGui KF6::KIOWidgets KF6::Solid KF6::ConfigCore KF6::Service KF6::CoreAddons
)
target_compile_definitions(tst_fileactions PRIVATE NASHI_TERMINAL_BIN="nashi-terminal")
add_test(NAME fileactions COMMAND tst_fileactions)
set_tests_properties(fileactions PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 90)

add_executable(tst_pdffolder tst_pdffolder.cpp
    ${PROJECT_SOURCE_DIR}/apps/reader/pdffolder.cpp
    ${PROJECT_SOURCE_DIR}/apps/reader/pdffolder.h
)
target_include_directories(tst_pdffolder PRIVATE ${PROJECT_SOURCE_DIR}/apps/reader)
target_link_libraries(tst_pdffolder PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME pdffolder COMMAND tst_pdffolder)

add_executable(tst_positions tst_positions.cpp
    ${PROJECT_SOURCE_DIR}/kit/positions.cpp
    ${PROJECT_SOURCE_DIR}/kit/positions.h
)
target_include_directories(tst_positions PRIVATE ${PROJECT_SOURCE_DIR}/kit)
target_link_libraries(tst_positions PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME positions COMMAND tst_positions)

add_executable(tst_photofolder tst_photofolder.cpp
    ${PROJECT_SOURCE_DIR}/apps/reader/photofolder.cpp
    ${PROJECT_SOURCE_DIR}/apps/reader/photofolder.h
)
target_include_directories(tst_photofolder PRIVATE ${PROJECT_SOURCE_DIR}/apps/reader)
target_link_libraries(tst_photofolder PRIVATE Qt6::Test Qt6::Gui Qt6::Qml)
add_test(NAME photofolder COMMAND tst_photofolder)

add_executable(tst_shot tst_shot.cpp
    ${PROJECT_SOURCE_DIR}/apps/shot/shotdocument.cpp
    ${PROJECT_SOURCE_DIR}/apps/shot/shotdocument.h
    ${PROJECT_SOURCE_DIR}/apps/shot/kwincapture.cpp
    ${PROJECT_SOURCE_DIR}/apps/shot/kwincapture.h
)
target_include_directories(tst_shot PRIVATE ${PROJECT_SOURCE_DIR}/apps/shot)
target_link_libraries(tst_shot PRIVATE Qt6::Test Qt6::Gui Qt6::Qml Qt6::DBus KF6::GuiAddons)
add_test(NAME shot COMMAND tst_shot)
set_tests_properties(shot PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(tst_notes tst_notes.cpp)
target_link_libraries(tst_notes PRIVATE nashi-notes-store Qt6::Test)
add_test(NAME notes COMMAND tst_notes)

# Le sélecteur du Lecteur : aperçus déjà gardés, choses d'un dossier
add_executable(tst_readerfiles tst_readerfiles.cpp
    ${PROJECT_SOURCE_DIR}/apps/reader/readerfiles.cpp
    ${PROJECT_SOURCE_DIR}/apps/reader/readerfiles.h
)
target_include_directories(tst_readerfiles PRIVATE ${PROJECT_SOURCE_DIR}/apps/reader)
target_link_libraries(tst_readerfiles PRIVATE Qt6::Test Qt6::Gui Qt6::Qml)
add_test(NAME readerfiles COMMAND tst_readerfiles)

add_executable(tst_mediafolder tst_mediafolder.cpp
    ${PROJECT_SOURCE_DIR}/apps/reader/mediafolder.cpp
    ${PROJECT_SOURCE_DIR}/apps/reader/mediafolder.h
    ${PROJECT_SOURCE_DIR}/apps/reader/subtitlefile.cpp
    ${PROJECT_SOURCE_DIR}/apps/reader/subtitlefile.h
)
target_include_directories(tst_mediafolder PRIVATE ${PROJECT_SOURCE_DIR}/apps/reader)
target_link_libraries(tst_mediafolder PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME mediafolder COMMAND tst_mediafolder)

add_executable(tst_subtitlefile tst_subtitlefile.cpp
    ${PROJECT_SOURCE_DIR}/apps/reader/subtitlefile.cpp
    ${PROJECT_SOURCE_DIR}/apps/reader/subtitlefile.h
)
target_include_directories(tst_subtitlefile PRIVATE ${PROJECT_SOURCE_DIR}/apps/reader)
target_link_libraries(tst_subtitlefile PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME subtitlefile COMMAND tst_subtitlefile)

find_package(LibArchive REQUIRED)
add_executable(tst_table tst_table.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/tableformula.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/zipfile.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/odsfile.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/exportcopy.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/tabledocument.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/tabledocument.h
    ${PROJECT_SOURCE_DIR}/src/controls/tableclient.cpp
)
target_include_directories(tst_table PRIVATE ${PROJECT_SOURCE_DIR}/apps/workshop ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(tst_table PRIVATE Qt6::Test Qt6::Qml Qt6::DBus LibArchive::LibArchive)
add_test(NAME table COMMAND tst_table)

add_executable(tst_page tst_page.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/zipfile.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/odtfile.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/exportcopy.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/pagedocument.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/pagedocument.h
)
target_include_directories(tst_page PRIVATE ${PROJECT_SOURCE_DIR}/apps/workshop)
target_link_libraries(tst_page PRIVATE Qt6::Test Qt6::Quick Qt6::Qml LibArchive::LibArchive)
add_test(NAME page COMMAND tst_page)
set_tests_properties(page PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(tst_editor tst_editor.cpp)
target_link_libraries(tst_editor PRIVATE nashi-editor-core Qt6::Test)
add_test(NAME editor COMMAND tst_editor)
set_tests_properties(editor PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(tst_linewords tst_linewords.cpp
    ${PROJECT_SOURCE_DIR}/src/linewords.cpp
    ${PROJECT_SOURCE_DIR}/src/linewords.h)
target_include_directories(tst_linewords PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(tst_linewords PRIVATE Qt6::Core Qt6::Test)
add_test(NAME linewords COMMAND tst_linewords)

add_executable(tst_launchersearch tst_launchersearch.cpp)
target_link_libraries(tst_launchersearch PRIVATE nashi-logic Qt6::Test)
add_test(NAME launchersearch COMMAND tst_launchersearch)

add_executable(tst_nightlight tst_nightlight.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/display/nightlightsettings.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/display/nightlightsettings.h
)
target_include_directories(tst_nightlight PRIVATE ${PROJECT_SOURCE_DIR}/apps/settings/display)
target_link_libraries(tst_nightlight PRIVATE Qt6::Test Qt6::DBus Qt6::Qml KF6::ConfigCore)
add_test(NAME nightlight COMMAND tst_nightlight)

add_executable(tst_windowsettings tst_windowsettings.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/windows/windowsettings.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/windows/windowsettings.h
)
target_include_directories(tst_windowsettings PRIVATE ${PROJECT_SOURCE_DIR}/apps/settings/windows)
target_link_libraries(tst_windowsettings PRIVATE Qt6::Test Qt6::DBus Qt6::Qml KF6::ConfigCore)
add_test(NAME windowsettings COMMAND tst_windowsettings)

add_executable(tst_windowrules tst_windowrules.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/windows/windowrules.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/windows/windowrules.h
)
target_include_directories(tst_windowrules PRIVATE ${PROJECT_SOURCE_DIR}/apps/settings/windows)
target_link_libraries(tst_windowrules PRIVATE Qt6::Test Qt6::DBus Qt6::Qml KF6::ConfigCore KF6::Service)
add_test(NAME windowrules COMMAND tst_windowrules)

add_executable(tst_gesturesettings tst_gesturesettings.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/input/gesturesettings.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/input/gesturesettings.h
)
target_include_directories(tst_gesturesettings PRIVATE ${PROJECT_SOURCE_DIR}/apps/settings/input)
target_link_libraries(tst_gesturesettings PRIVATE Qt6::Test Qt6::DBus Qt6::Qml KF6::ConfigCore)
add_test(NAME gesturesettings COMMAND tst_gesturesettings)

add_executable(tst_screenorder tst_screenorder.cpp)
target_link_libraries(tst_screenorder PRIVATE nashi-logic Qt6::Test)
add_test(NAME screenorder COMMAND tst_screenorder)

add_executable(tst_welcomestate tst_welcomestate.cpp)
target_link_libraries(tst_welcomestate PRIVATE nashi-logic Qt6::Test)
add_test(NAME welcomestate COMMAND tst_welcomestate)

# Faux AccountsService sur un bus de session privé
add_executable(tst_accountsettings tst_accountsettings.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/account/accountsettings.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/account/accountsettings.h
)
target_include_directories(tst_accountsettings PRIVATE ${PROJECT_SOURCE_DIR}/apps/settings/account)
target_link_libraries(tst_accountsettings PRIVATE nashi-logic Qt6::Test Qt6::DBus Qt6::Gui Qt6::Qml)
add_test(NAME accountsettings COMMAND dbus-run-session -- $<TARGET_FILE:tst_accountsettings>)

add_executable(tst_autostartsettings tst_autostartsettings.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/startup/autostartsettings.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/startup/autostartsettings.h
    ${PROJECT_SOURCE_DIR}/src/services/autostartrules.cpp
)
target_include_directories(tst_autostartsettings PRIVATE ${PROJECT_SOURCE_DIR}/apps/settings/startup ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(tst_autostartsettings PRIVATE Qt6::Test Qt6::Qml KF6::ConfigCore KF6::Service)
add_test(NAME autostartsettings COMMAND tst_autostartsettings)

# Écran de connexion : nashi-login-config appelé sans pkexec
add_executable(tst_loginsettings tst_loginsettings.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/startup/loginsettings.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/startup/loginsettings.h
)
target_include_directories(tst_loginsettings PRIVATE ${PROJECT_SOURCE_DIR}/apps/settings/startup)
target_link_libraries(tst_loginsettings PRIVATE nashi-greeter-logic Qt6::Test Qt6::Qml)
target_compile_definitions(tst_loginsettings PRIVATE NASHI_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
add_test(NAME loginsettings COMMAND tst_loginsettings)

add_executable(tst_locksettings tst_locksettings.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/startup/locksettings.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/startup/locksettings.h
)
target_include_directories(tst_locksettings PRIVATE ${PROJECT_SOURCE_DIR}/apps/settings/startup)
target_link_libraries(tst_locksettings PRIVATE Qt6::Test Qt6::DBus Qt6::Qml KF6::ConfigCore)
add_test(NAME locksettings COMMAND tst_locksettings)

# Service d'impression simulé (aucun CUPS nécessaire)
add_executable(tst_printersettings tst_printersettings.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/printers/printersettings.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/printers/printersettings.h
    ${PROJECT_SOURCE_DIR}/apps/settings/printers/printerbackend.h
    ${PROJECT_SOURCE_DIR}/apps/settings/printers/cupsbackend.cpp
)
target_include_directories(tst_printersettings PRIVATE ${PROJECT_SOURCE_DIR}/apps/settings/printers)
target_link_libraries(tst_printersettings PRIVATE Qt6::Test Qt6::Gui Qt6::Qml Qt6::Concurrent Cups::Cups)
add_test(NAME printersettings COMMAND tst_printersettings)
set_tests_properties(printersettings PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(tst_colorscheme tst_colorscheme.cpp
    ${PROJECT_SOURCE_DIR}/kit/colorscheme.cpp
    ${PROJECT_SOURCE_DIR}/kit/colorscheme.h
)
target_include_directories(tst_colorscheme PRIVATE ${PROJECT_SOURCE_DIR}/kit)
target_compile_definitions(tst_colorscheme PRIVATE NASHI_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(tst_colorscheme PRIVATE Qt6::Test Qt6::DBus KF6::ConfigCore)
add_test(NAME colorscheme COMMAND tst_colorscheme)

add_executable(tst_gtktheme tst_gtktheme.cpp
    ${PROJECT_SOURCE_DIR}/kit/gtktheme.cpp
    ${PROJECT_SOURCE_DIR}/kit/gtktheme.h
)
target_include_directories(tst_gtktheme PRIVATE ${PROJECT_SOURCE_DIR}/kit)
target_link_libraries(tst_gtktheme PRIVATE Qt6::Test)
add_test(NAME gtktheme COMMAND tst_gtktheme)

add_executable(tst_firefoxtheme tst_firefoxtheme.cpp
    ${PROJECT_SOURCE_DIR}/kit/firefoxtheme.cpp
    ${PROJECT_SOURCE_DIR}/kit/firefoxtheme.h
)
target_include_directories(tst_firefoxtheme PRIVATE ${PROJECT_SOURCE_DIR}/kit)
target_link_libraries(tst_firefoxtheme PRIVATE Qt6::Test)
add_test(NAME firefoxtheme COMMAND tst_firefoxtheme)

find_package(KF6ColorScheme REQUIRED)
add_executable(tst_nashistyle tst_nashistyle.cpp)
target_compile_definitions(tst_nashistyle PRIVATE NASHI_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(tst_nashistyle PRIVATE Qt6::Test Qt6::Widgets KF6::ColorScheme)
add_dependencies(tst_nashistyle nashistyle)
add_test(NAME nashistyle COMMAND tst_nashistyle)
set_tests_properties(nashistyle PROPERTIES ENVIRONMENT
    "QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${PROJECT_BINARY_DIR}/plugins")

add_executable(tst_archive tst_archive.cpp)
target_link_libraries(tst_archive PRIVATE nashi-archive-core Qt6::Test)
add_test(NAME archive COMMAND tst_archive)

# Faux kglobalaccel sur un bus de session privé : jamais les raccourcis réels
add_executable(tst_globalshortcuts tst_globalshortcuts.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/input/globalshortcuts.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/input/globalshortcuts.h
)
target_include_directories(tst_globalshortcuts PRIVATE ${PROJECT_SOURCE_DIR}/apps/settings/input)
target_link_libraries(tst_globalshortcuts PRIVATE Qt6::Test Qt6::DBus Qt6::Gui Qt6::Qml KF6::GlobalAccel)
add_test(NAME globalshortcuts COMMAND dbus-run-session -- $<TARGET_FILE:tst_globalshortcuts>)
set_tests_properties(globalshortcuts PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

add_executable(tst_inputmethodsettings tst_inputmethodsettings.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/input/inputmethodsettings.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/input/inputmethodsettings.h
)
target_include_directories(tst_inputmethodsettings PRIVATE ${PROJECT_SOURCE_DIR}/apps/settings/input)
target_link_libraries(tst_inputmethodsettings PRIVATE Qt6::Test Qt6::Qml KF6::ConfigCore)
add_test(NAME inputmethodsettings COMMAND tst_inputmethodsettings)


# Disques et Clé USB : lecture d'UDisks sur un instantané fabriqué, copie
# d'image sur de simples fichiers (jamais sur un vrai disque)
add_executable(tst_disks tst_disks.cpp)
target_link_libraries(tst_disks PRIVATE nashi-disks-core nashi-usb-core Qt6::Test Qt6::Concurrent)
add_test(NAME disks COMMAND tst_disks)

add_executable(tst_install tst_install.cpp)
target_link_libraries(tst_install PRIVATE nashi-install-logic Qt6::Test)
add_test(NAME install COMMAND tst_install)

add_executable(tst_collation tst_collation.cpp)
target_link_libraries(tst_collation PRIVATE Qt6::Test Qt6::Core)
add_test(NAME collation COMMAND tst_collation)

add_executable(tst_greeter tst_greeter.cpp)
target_link_libraries(tst_greeter PRIVATE nashi-greeter-logic Qt6::Test)
add_test(NAME greeter COMMAND tst_greeter)

# Écran de verrouillage : mêmes fichiers côte à côte qu'une fois installé
set(lock_dir "${CMAKE_CURRENT_BINARY_DIR}/lockscreen")
file(GLOB lock_files CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/data/lockscreen/org.nashi.shell/contents/lockscreen/*.qml")
foreach(file ${lock_files})
    get_filename_component(name ${file} NAME)
    configure_file(${file} ${lock_dir}/${name} COPYONLY)
endforeach()
foreach(file ${NASHI_LOCK_QML})
    get_filename_component(name ${file} NAME)
    configure_file(${PROJECT_SOURCE_DIR}/${file} ${lock_dir}/${name} COPYONLY)
endforeach()

add_executable(tst_lockscreen tst_lockscreen.cpp)
target_link_libraries(tst_lockscreen PRIVATE Qt6::Quick Qt6::Test)
target_compile_definitions(tst_lockscreen PRIVATE
    NASHI_LOCK_DIR="${lock_dir}"
    NASHI_QML_DIR="${CMAKE_BINARY_DIR}/qml"
)
target_include_directories(tst_lockscreen PRIVATE ${PROJECT_SOURCE_DIR}/src)
add_dependencies(tst_lockscreen nashilock)
add_test(NAME lockscreen COMMAND tst_lockscreen)
# Le style que la session impose, et que KScreenLocker hérite
set_tests_properties(lockscreen PROPERTIES ENVIRONMENT
    "QT_QPA_PLATFORM=offscreen;LANGUAGE=fr;LC_ALL=C.UTF-8;QT_QUICK_CONTROLS_STYLE=org.kde.desktop")

add_executable(tst_homeinfo tst_homeinfo.cpp
    ${PROJECT_SOURCE_DIR}/src/homeinfo.cpp
    ${PROJECT_SOURCE_DIR}/src/homeinfo.h
    ${PROJECT_SOURCE_DIR}/apps/calendar/eventstore.cpp
    ${PROJECT_SOURCE_DIR}/apps/calendar/eventstore.h
)
target_include_directories(tst_homeinfo PRIVATE ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}/apps/calendar)
target_link_libraries(tst_homeinfo PRIVATE Qt6::Core Qt6::Gui Qt6::Test)
add_test(NAME homeinfo COMMAND tst_homeinfo)

add_executable(tst_activity tst_activity.cpp)
target_include_directories(tst_activity PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(tst_activity PRIVATE Qt6::Core Qt6::Test)
add_test(NAME activity COMMAND tst_activity)

add_executable(tst_busyprocess tst_busyprocess.cpp
    ${PROJECT_SOURCE_DIR}/src/controls/busyprocess.cpp
    ${PROJECT_SOURCE_DIR}/src/controls/busyprocess.h)
target_include_directories(tst_busyprocess PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(tst_busyprocess PRIVATE nashi-monitor-logic Qt6::Test)
add_test(NAME busyprocess COMMAND tst_busyprocess)

add_executable(tst_machine tst_machine.cpp
    ${PROJECT_SOURCE_DIR}/src/machinecapabilities.cpp
    ${PROJECT_SOURCE_DIR}/src/machinecapabilities.h
    ${PROJECT_SOURCE_DIR}/src/controls/busyprocess.cpp
    ${PROJECT_SOURCE_DIR}/src/controls/busyprocess.h)
target_include_directories(tst_machine PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(tst_machine PRIVATE nashi-core nashi-monitor-logic Qt6::Test)
add_test(NAME machine COMMAND tst_machine)

add_executable(tst_tray tst_tray.cpp
    ${PROJECT_SOURCE_DIR}/src/services/trayservice.cpp
    ${PROJECT_SOURCE_DIR}/src/services/trayservice.h)
target_include_directories(tst_tray PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(tst_tray PRIVATE Qt6::DBus Qt6::Gui Qt6::Test)
add_test(NAME tray COMMAND tst_tray)

add_executable(tst_intents tst_intents.cpp)
target_link_libraries(tst_intents PRIVATE nashi-intents Qt6::Test)
target_compile_definitions(tst_intents PRIVATE NASHI_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_include_directories(tst_intents PRIVATE ${PROJECT_SOURCE_DIR}/apps/airi/intents)
add_test(NAME intents COMMAND tst_intents)

# Ces tests lisent et écrivent les mêmes fichiers de configuration (le mode
# test de Qt partage ~/.qttest : kwinrc, NashiDesktop.conf…) : sous « ctest
# -j », ils s'écrasaient les uns les autres et échouaient au hasard.
set_property(TEST autostartsettings nightlight colorscheme inputmethodsettings nashistyle
    terminal thememanager gesturesettings accountsettings windowsettings locksettings
    windowrules welcomestate PROPERTY RESOURCE_LOCK nashi-test-config)

add_executable(tst_workspacenames tst_workspacenames.cpp
    ${PROJECT_SOURCE_DIR}/src/controls/workspacecontrol.cpp
    ${PROJECT_SOURCE_DIR}/src/controls/workspacecontrol.h
)
target_include_directories(tst_workspacenames PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(tst_workspacenames PRIVATE Qt6::Test Qt6::DBus)
add_test(NAME workspacenames COMMAND tst_workspacenames)

add_executable(tst_airi tst_airi.cpp)
target_link_libraries(tst_airi PRIVATE nashi-airi-logic Qt6::Test)
add_test(NAME airi COMMAND tst_airi)
set_tests_properties(airi PROPERTIES ENVIRONMENT "LC_ALL=C.UTF-8")

# Torrents : vrais .torrent et transfert entre deux sessions locales
if(TARGET nashi-torrent-core)
    add_executable(tst_torrent tst_torrent.cpp)
    target_link_libraries(tst_torrent PRIVATE nashi-torrent-core Qt6::Test)
    add_test(NAME torrent COMMAND tst_torrent)
endif()

add_executable(tst_core tst_core.cpp)
target_link_libraries(tst_core PRIVATE nashi-core Qt6::Test)
target_compile_definitions(tst_core PRIVATE NASHI_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
add_test(NAME core COMMAND tst_core)

# Le registre des actions contre les sources, les règles et les lexiques
add_executable(tst_actionregistry tst_actionregistry.cpp)
target_link_libraries(tst_actionregistry PRIVATE nashi-core Qt6::Test)
target_compile_definitions(tst_actionregistry PRIVATE NASHI_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
add_test(NAME actionregistry COMMAND tst_actionregistry)

add_executable(tst_kittext tst_kittext.cpp)
target_link_libraries(tst_kittext PRIVATE Qt6::Core Qt6::Test)
add_test(NAME kittext COMMAND tst_kittext)

# Disques, clés et transferts, avec des données fabriquées
add_executable(tst_devicecapabilities tst_devicecapabilities.cpp
    ${PROJECT_SOURCE_DIR}/src/devicecapabilities.cpp)
target_include_directories(tst_devicecapabilities PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(tst_devicecapabilities PRIVATE nashi-core Qt6::Test)
add_test(NAME devicecapabilities COMMAND tst_devicecapabilities)

add_executable(tst_web tst_web.cpp)
target_link_libraries(tst_web PRIVATE nashi-core nashi-weblogic Qt6::Test)
add_test(NAME web COMMAND tst_web)

# Ce qu'une app dit montrer, pour reprendre une activité
add_executable(tst_openstate tst_openstate.cpp
    ${PROJECT_SOURCE_DIR}/kit/openfiles.h ${PROJECT_SOURCE_DIR}/kit/openfiles.cpp)
target_include_directories(tst_openstate PRIVATE ${PROJECT_SOURCE_DIR}/kit)
target_link_libraries(tst_openstate PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME openstate COMMAND tst_openstate)

# Les activités, avec un bureau imité
add_executable(tst_activities tst_activities.cpp)
target_link_libraries(tst_activities PRIVATE nashi-core nashi-kit Qt6::Test)
add_test(NAME activities COMMAND tst_activities)

# La mémoire, avec une horloge et un bureau imités
add_executable(tst_memory tst_memory.cpp)
target_link_libraries(tst_memory PRIVATE nashi-core Qt6::Test)
add_test(NAME memory COMMAND tst_memory)

# Le journal de confiance : qui, pourquoi, défaire, refus
add_executable(tst_journal tst_journal.cpp)
target_link_libraries(tst_journal PRIVATE nashi-core Qt6::Test)
add_test(NAME journal COMMAND tst_journal)

# Les objets et les verbes : « ça », renommer, ranger, corbeille
add_executable(tst_objects tst_objects.cpp)
target_link_libraries(tst_objects PRIVATE nashi-core Qt6::Test)
add_test(NAME objects COMMAND tst_objects)

# Permissions de Nashi Core : mémoire, appelant, questions et D-Bus
add_executable(tst_permissions tst_permissions.cpp)
target_link_libraries(tst_permissions PRIVATE nashi-core Qt6::Test Qt6::DBus)
add_test(NAME permissions COMMAND dbus-run-session -- $<TARGET_FILE:tst_permissions>)
set_tests_properties(permissions PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)

# Notifications : boutons des applications et ce que D-Bus n'expose pas
add_executable(tst_notifications tst_notifications.cpp
    ${PROJECT_SOURCE_DIR}/src/managers/notificationmanager.cpp
    ${PROJECT_SOURCE_DIR}/src/managers/notificationmanager.h
    ${PROJECT_SOURCE_DIR}/src/services/notificationservice.cpp
    ${PROJECT_SOURCE_DIR}/src/services/notificationservice.h
)
target_include_directories(tst_notifications PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(tst_notifications PRIVATE Qt6::Test Qt6::DBus)
add_test(NAME notifications COMMAND dbus-run-session -- $<TARGET_FILE:tst_notifications>)

# Interface : la vraie barre « Demande » avec de faux objets du bureau
# (askbar/fakes.h) ; les cas sont dans askbar/tst_askbar.qml
find_package(Qt6 REQUIRED COMPONENTS QuickTest)
set(askbar_ui
    ${PROJECT_SOURCE_DIR}/ui/AskBar.qml
    ${PROJECT_SOURCE_DIR}/ui/AskRow.qml
    ${PROJECT_SOURCE_DIR}/ui/AskLists.qml
    ${PROJECT_SOURCE_DIR}/ui/AskActions.qml
    ${PROJECT_SOURCE_DIR}/ui/AiriLight.qml
    ${PROJECT_SOURCE_DIR}/ui/WindowDots.qml
    ${PROJECT_SOURCE_DIR}/ui/NoteLine.qml
    ${PROJECT_SOURCE_DIR}/ui/CornerNotes.qml
    ${PROJECT_SOURCE_DIR}/ui/Calme.qml
)
set_source_files_properties(${PROJECT_SOURCE_DIR}/ui/Calme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
foreach(file IN LISTS askbar_ui)
    get_filename_component(name ${file} NAME)
    set_source_files_properties(${file} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()
qt_add_executable(tst_askbar askbar/tst_askbar.cpp)
qt_add_qml_module(tst_askbar
    URI NashiUI
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/askbar/NashiUI
    QML_FILES ${askbar_ui}
    SOURCES askbar/fakes.h askbar/fakes.cpp
)
target_include_directories(tst_askbar PRIVATE ${PROJECT_SOURCE_DIR}/src ${CMAKE_CURRENT_SOURCE_DIR}/askbar)
target_link_libraries(tst_askbar PRIVATE
    nashi-core nashi-intents nashi-kit nashi-kitplugin
    Qt6::QuickTest Qt6::Quick Qt6::QuickControls2
)
target_compile_definitions(tst_askbar PRIVATE QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/askbar")
add_test(NAME askbar COMMAND tst_askbar)
set_tests_properties(askbar PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_CONTROLS_STYLE=Basic" TIMEOUT 120)

add_executable(tst_aura tst_aura.cpp
    ${PROJECT_SOURCE_DIR}/kit/aura.h ${PROJECT_SOURCE_DIR}/kit/aura.cpp)
target_include_directories(tst_aura PRIVATE ${PROJECT_SOURCE_DIR}/kit)
target_link_libraries(tst_aura PRIVATE Qt6::Quick Qt6::Test)
add_test(NAME aura COMMAND tst_aura)
set_tests_properties(aura PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(tst_plugwatch tst_plugwatch.cpp
    ${PROJECT_SOURCE_DIR}/src/plugwatch.h ${PROJECT_SOURCE_DIR}/src/plugwatch.cpp)
target_include_directories(tst_plugwatch PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(tst_plugwatch PRIVATE Qt6::Core Qt6::Test)
add_test(NAME plugwatch COMMAND tst_plugwatch)

add_executable(tst_sky tst_sky.cpp
    ${PROJECT_SOURCE_DIR}/kit/sky.h ${PROJECT_SOURCE_DIR}/kit/sky.cpp)
target_include_directories(tst_sky PRIVATE ${PROJECT_SOURCE_DIR}/kit)
target_link_libraries(tst_sky PRIVATE Qt6::Quick Qt6::Test)
add_test(NAME sky COMMAND tst_sky)
set_tests_properties(sky PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(tst_appcontrols tst_appcontrols.cpp
    ${PROJECT_SOURCE_DIR}/kit/appcontrols.cpp
    ${PROJECT_SOURCE_DIR}/kit/appcontrols.h
    ${PROJECT_SOURCE_DIR}/src/controls/appcontrolsclient.cpp
    ${PROJECT_SOURCE_DIR}/src/controls/appcontrolsclient.h
)
target_include_directories(tst_appcontrols PRIVATE ${PROJECT_SOURCE_DIR}/kit ${PROJECT_SOURCE_DIR}/src)
target_compile_features(tst_appcontrols PRIVATE cxx_std_20)
target_link_libraries(tst_appcontrols PRIVATE Qt6::Test Qt6::Qml Qt6::DBus)
add_test(NAME appcontrols COMMAND tst_appcontrols)

# Chemins tapés dans la ligne : « /home/downloads/archnashi », « downloads/x »
add_executable(tst_pathresolve tst_pathresolve.cpp)
target_link_libraries(tst_pathresolve PRIVATE nashi-core Qt6::Test)
add_test(NAME pathresolve COMMAND tst_pathresolve)

# Énergie sans PowerDevil : secteur ou batterie, réglages de powerdevilrc
add_executable(tst_powerpolicy tst_powerpolicy.cpp)
target_link_libraries(tst_powerpolicy PRIVATE nashi-logic Qt6::Test)
add_test(NAME powerpolicy COMMAND tst_powerpolicy)

# Retrouver une application par son nom d'origine ou ses mots-clés (.desktop)
add_executable(tst_appnames tst_appnames.cpp)
target_link_libraries(tst_appnames PRIVATE nashi-core Qt6::Test)
add_test(NAME appnames COMMAND tst_appnames)

# La liste des applications suit les installations (dossiers jetables)
add_executable(tst_applist tst_applist.cpp ${PROJECT_SOURCE_DIR}/src/appscanner.cpp ${PROJECT_SOURCE_DIR}/src/appscanner.h)
target_include_directories(tst_applist PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(tst_applist PRIVATE nashi-logic KF6::CoreAddons KF6::Service Qt6::Test)
add_test(NAME applist COMMAND tst_applist)

# La langue de Nashi : réglage, annonce de Nashi Core, retraduction à chaud
# (bus privé, configuration jetable)
add_executable(tst_language tst_language.cpp)
target_link_libraries(tst_language PRIVATE nashi-core nashi-kit Qt6::Quick Qt6::DBus Qt6::Test)
add_test(NAME language COMMAND dbus-run-session -- $<TARGET_FILE:tst_language>)
set_tests_properties(language PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;LANG=fr_FR.UTF-8")

# Les traductions : %1 et pluriels de chaque catalogue, anglais complet,
# repli sur l'anglais, catalogues dans le programme (sans bus de session)
add_executable(tst_translations tst_translations.cpp)
target_link_libraries(tst_translations PRIVATE nashi-kit Qt6::Test)
target_compile_definitions(tst_translations PRIVATE NASHI_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
    NASHI_BINARY_DIR="${PROJECT_BINARY_DIR}")
add_dependencies(tst_translations nashi-desktop)
add_test(NAME translations COMMAND tst_translations)
set_tests_properties(translations PROPERTIES ENVIRONMENT
    "DBUS_SESSION_BUS_ADDRESS=unix:path=/dev/null;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/translations-config")

# La recherche des mises à jour, une fois par jour
add_executable(tst_updatewatch tst_updatewatch.cpp
    ${PROJECT_SOURCE_DIR}/src/updatewatch.h
    ${PROJECT_SOURCE_DIR}/src/updatewatch.cpp)
target_include_directories(tst_updatewatch PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(tst_updatewatch PRIVATE Qt6::Core Qt6::Test)
add_test(NAME updatewatch COMMAND tst_updatewatch)

# Le Store : la logique, le catalogue et un faux pacman (data/store)
if(TARGET nashi-store-core)
    add_executable(tst_store tst_store.cpp)
    target_link_libraries(tst_store PRIVATE nashi-store-core Qt6::Test)
    target_compile_definitions(tst_store PRIVATE NASHI_STORE_FAKE="${CMAKE_CURRENT_SOURCE_DIR}/data/store")
    add_test(NAME store COMMAND tst_store)
    set_tests_properties(store PROPERTIES ENVIRONMENT "LC_ALL=fr_FR.UTF-8;LANG=fr_FR.UTF-8")

    # Le Store sur D-Bus : qui peut lui faire installer quelque chose
    add_executable(tst_storeservice tst_storeservice.cpp
        ${PROJECT_SOURCE_DIR}/apps/store/storeservice.h
        ${PROJECT_SOURCE_DIR}/apps/store/storeservice.cpp)
    target_link_libraries(tst_storeservice PRIVATE nashi-store-core nashi-permissions Qt6::Test Qt6::DBus)
    add_test(NAME storeservice COMMAND dbus-run-session -- $<TARGET_FILE:tst_storeservice>)
    set_tests_properties(storeservice PROPERTIES TIMEOUT 60)
endif()

# La ligne et le Store, avec un faux Store
add_executable(tst_storecapabilities tst_storecapabilities.cpp
    ${PROJECT_SOURCE_DIR}/src/storecapabilities.cpp)
target_include_directories(tst_storecapabilities PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(tst_storecapabilities PRIVATE nashi-core Qt6::Test)
add_test(NAME storecapabilities COMMAND tst_storecapabilities)
set_tests_properties(storecapabilities PROPERTIES ENVIRONMENT "LC_ALL=fr_FR.UTF-8;LANG=fr_FR.UTF-8")

# Le client D-Bus du Store, devant un Store lent : le bureau n'attend pas
add_executable(tst_storeclient tst_storeclient.cpp
    ${PROJECT_SOURCE_DIR}/src/storeclient.h
    ${PROJECT_SOURCE_DIR}/src/storeclient.cpp
    ${PROJECT_SOURCE_DIR}/src/storecapabilities.cpp)
target_include_directories(tst_storeclient PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(tst_storeclient PRIVATE nashi-core Qt6::Test Qt6::DBus KF6::CoreAddons)
# Un bus sans service activable : jamais le vrai Store installé
add_test(NAME storeclient COMMAND dbus-run-session
    --config-file=${CMAKE_CURRENT_SOURCE_DIR}/data/dbus-isolated.conf -- $<TARGET_FILE:tst_storeclient>)
set_tests_properties(storeclient PROPERTIES TIMEOUT 60)

add_executable(tst_appclients tst_appclients.cpp
    ${PROJECT_SOURCE_DIR}/src/torrentclient.cpp
    ${PROJECT_SOURCE_DIR}/src/torrentclient.h
    ${PROJECT_SOURCE_DIR}/src/controls/tableclient.cpp
    ${PROJECT_SOURCE_DIR}/src/controls/tableclient.h
    # Le vrai côté de l'Atelier
    ${PROJECT_SOURCE_DIR}/apps/workshop/tableremote.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/tableremote.h
    ${PROJECT_SOURCE_DIR}/apps/workshop/tabledocument.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/tabledocument.h
    ${PROJECT_SOURCE_DIR}/apps/workshop/tableformula.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/pagedocument.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/pagedocument.h
    ${PROJECT_SOURCE_DIR}/apps/workshop/zipfile.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/odsfile.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/odtfile.cpp
    ${PROJECT_SOURCE_DIR}/apps/workshop/exportcopy.cpp
)
target_include_directories(tst_appclients PRIVATE ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}/kit
    ${PROJECT_SOURCE_DIR}/apps/workshop)
target_link_libraries(tst_appclients PRIVATE Qt6::Test Qt6::DBus Qt6::Quick Qt6::Qml LibArchive::LibArchive)
add_test(NAME appclients COMMAND dbus-run-session
    --config-file=${CMAKE_CURRENT_SOURCE_DIR}/data/dbus-isolated.conf -- $<TARGET_FILE:tst_appclients>)
set_tests_properties(appclients PROPERTIES ENVIRONMENT "NASHI_ISOLATED_BUS=1" TIMEOUT 60)

# Aucun réseau : la réponse du service est fournie par le test
add_executable(tst_weather tst_weather.cpp
    ${PROJECT_SOURCE_DIR}/src/weather.h ${PROJECT_SOURCE_DIR}/src/weather.cpp
    ${PROJECT_SOURCE_DIR}/apps/settings/appearance/citysearch.h
    ${PROJECT_SOURCE_DIR}/apps/settings/appearance/citysearch.cpp)
target_include_directories(tst_weather PRIVATE
    ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}/kit ${PROJECT_SOURCE_DIR}/apps/settings/appearance)
target_link_libraries(tst_weather PRIVATE Qt6::Core Qt6::Network Qt6::Qml Qt6::Test)
add_test(NAME weather COMMAND tst_weather)
