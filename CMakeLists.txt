cmake_minimum_required(VERSION 3.20)

project(nashi-desktop
    # Version de Nashi OS (paquets, Réglages › À propos, notifications) :
    # à changer ici seulement, et à noter dans CHANGELOG.md
    VERSION 0.4.3
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Avertissements du compilateur, toujours. Sans les champs non initialisés :
# les capacités et les listes de Core en laissent exprès à leur valeur par défaut
add_compile_options(-Wall -Wextra -Wshadow -Wno-missing-field-initializers)

# Pour la CI : un avertissement arrête la compilation, sauf une dépréciation
# (une mise à jour de Qt ou de KDE en apporte sans que Nashi ait changé)
option(NASHI_WERROR "Traiter les avertissements comme des erreurs" OFF)
if(NASHI_WERROR)
    add_compile_options(-Werror -Wno-error=deprecated-declarations)
endif()

# Les tests sous AddressSanitizer et UndefinedBehaviorSanitizer (jamais pour
# une version installée) : cmake -B build-asan -DNASHI_SANITIZE=ON
option(NASHI_SANITIZE "Compiler avec ASan et UBSan" OFF)
if(NASHI_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=undefined
        -fno-omit-frame-pointer -g1)
    add_link_options(-fsanitize=address,undefined)
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Quick
    QuickControls2
    Widgets
    DBus
    Concurrent
    Network
    LinguistTools
)

# 6.33 : syncNow()
find_package(KF6Config 6.33 REQUIRED)
find_package(KF6CoreAddons REQUIRED)
find_package(KF6CalendarCore REQUIRED)
find_package(KF6Service REQUIRED)
find_package(KF6KIO REQUIRED)
find_package(KF6GlobalAccel REQUIRED)
find_package(KF6GuiAddons REQUIRED)
find_package(KF6Screen REQUIRED)
find_package(KF6IdleTime REQUIRED)

# Dock, panneaux et lanceur : module QML org.kde.layershell, chargé
# seulement au lancement. Cherché ici pour qu'un oubli bloque la
# compilation plutôt que le démarrage du shell.
find_package(LayerShellQt REQUIRED)

# Imprimantes : libcups, que Qt utilise déjà pour imprimer
find_package(Cups REQUIRED)

# REQUIRES 6.5 : les modules QML sont embarqués sous qrc:/qt/qml/,
# chemin d'import par défaut. Sans ça, le qmldir finit sous :/NashiUI/
# et le binaire installé ne trouve plus Main.qml (écran noir).
# Traductions : le texte source est en français ; chaque cible qui appelle
# qt_add_translations() a un catalogue anglais dans son dossier i18n/.
# Mise à jour des .ts : cmake --build build --target update_translations
qt_standard_project_setup(REQUIRES 6.5
    I18N_SOURCE_LANGUAGE fr
    I18N_TRANSLATED_LANGUAGES en
)

# Catalogue d'une application, embarqué sous :/i18n et chargé par
# Nashi::loadTranslations(app, "<cible>") (kit/translations.h).
#   nashi_add_translations(<cible> [<cibles de logique>...])
# Les cibles en plus sont les bibliothèques de l'application dont le
# texte doit entrer dans le même catalogue.
function(nashi_add_translations target)
    target_link_libraries(${target} PRIVATE nashi-kit)
    qt_add_translations(${target}
        SOURCE_TARGETS ${target} ${ARGN}
        TS_FILE_BASE ${target}
        TS_FILE_DIR i18n
        RESOURCE_PREFIX /i18n
        # Un texte retiré du code quitte aussi les catalogues ; git le garde.
        # Sans les numéros de ligne : les .ts ne changent qu'avec les textes
        LUPDATE_OPTIONS -no-obsolete -locations none
    )
endfunction()

# Thème et composants partagés avec les apps (import NashiKit)
# Outils du kit (collation.h) visibles de toutes les cibles
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/kit)
add_subdirectory(kit)

# Style Qt des applications tierces
include(GNUInstallDirs)
set(NASHI_QT_PLUGIN_DIR "${CMAKE_INSTALL_LIBDIR}/qt6/plugins")
set(NASHI_QT_PLUGIN_FULL_DIR "${CMAKE_INSTALL_FULL_LIBDIR}/qt6/plugins")
add_subdirectory(style)

# Avant le shell, qui reprend sa lecture de /proc
add_subdirectory(libs/monitor)
# Le shell et Lieux reprennent son client UDisks
add_subdirectory(libs/disks)

# Logique sans interface (contrôles système, pont KWin, fenêtres),
# partagée avec les tests
add_library(nashi-logic STATIC
    src/controls/controllogic.h
    src/controls/controllogic.cpp

    src/spatial/spatiallogic.h
    src/spatial/spatiallogic.cpp
    src/spatial/spatialcontroller.h
    src/spatial/spatialcontroller.cpp
    src/services/windowbridgelogic.h
    src/services/windowbridgelogic.cpp

    src/taskmanager.h
    src/taskmanager.cpp

    # Contrôles système, partagés avec l'app Réglages
    src/controls/audiocontrol.h
    src/controls/audiocontrol.cpp
    src/controls/pactlprocess.h
    src/controls/pactlprocess.cpp

    src/controls/displaycontrol.h
    src/controls/displaycontrol.cpp
    src/controls/mediacontrol.h
    src/controls/mediacontrol.cpp

    src/controls/networkcontrol.h
    src/controls/networkcontrol.cpp

    src/controls/wifinetworks.h
    src/controls/wifinetworks.cpp

    src/controls/bluetoothcontrol.h
    src/controls/bluetoothcontrol.cpp
    src/controls/bluetoothagent.h
    src/controls/bluetoothagent.cpp

    src/controls/powercontrol.h
    src/controls/powercontrol.cpp
    src/controls/powerpolicy.h
    src/controls/powerpolicy.cpp

    src/controls/workspacecontrol.h
    src/controls/workspacecontrol.cpp

    # Recherche du lanceur : calculs et fichiers
    src/launchersearch.h
    src/launchersearch.cpp
    src/linewords.h
    src/linewords.cpp

    # Écran principal et ordre des écrans du shell
    src/services/screenorderlogic.h
    src/services/screenorderlogic.cpp

    # Assistant au premier lancement
    src/welcomestate.h
    src/welcomestate.cpp
    # Réglages et nashi-install : claviers XKB, mots de passe chiffrés
    src/services/xkbregistry.h
    src/services/xkbregistry.cpp
    src/services/passwordhash.h
    src/services/passwordhash.cpp
)

target_include_directories(nashi-logic
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/session
)

target_link_libraries(nashi-logic
    PUBLIC
        Qt6::Core
        Qt6::DBus
    PRIVATE
        crypt
        # powerpolicy : powerdevilrc
        KF6::ConfigCore
)

# TaskManager est exposé au QML (qmlsingletons.h) : ses métadonnées
# doivent être visibles de l'enregistrement des types QML.
qt_extract_metatypes(nashi-logic)

# Adresses et noms de sites, partagés par Nashi Core et Réglages
add_library(nashi-weblogic STATIC src/core/weblogic.h src/core/weblogic.cpp)
target_include_directories(nashi-weblogic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/core)
target_link_libraries(nashi-weblogic PUBLIC Qt6::Core)

# Permissions : qui appelle par D-Bus, et ce que l'utilisateur lui a permis.
# Partagé par Nashi Core, Airi et Réglages › Permissions
add_library(nashi-permissions STATIC
    src/core/caller.h
    src/core/caller.cpp
    src/core/permissionstore.h
    src/core/permissionstore.cpp
)
target_include_directories(nashi-permissions PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/core)
target_link_libraries(nashi-permissions PUBLIC Qt6::Core Qt6::DBus)

# Nashi Core : registre des capacités, confirmations, contexte et D-Bus.
# Les capacités du bureau agissent par les contrôles de nashi-logic.
add_library(nashi-core STATIC
    src/core/actionregistry.h
    src/core/actionregistry.cpp
    src/core/capability.h
    src/core/controls.h
    src/core/nashicore.h
    src/core/nashicore.cpp
    src/core/coreservice.h
    src/core/coreservice.cpp
    src/core/permissions.h
    src/core/permissions.cpp
    src/core/systemcapabilities.h
    src/core/systemcapabilities.cpp
    src/core/systemcommon.h
    src/core/systemapps.cpp
    src/core/systemfiles.cpp
    src/core/systemspatial.cpp
    src/core/appnames.h
    src/core/appnames.cpp
    src/pathresolve.h
    src/pathresolve.cpp
    src/core/settingscapabilities.cpp
    src/core/settingspages.h
    src/core/settingspages.cpp
    src/core/webcapabilities.h
    src/core/webcapabilities.cpp
    src/core/activities.h
    src/core/activities.cpp
    src/core/activityrequests.cpp
    src/core/memory.h
    src/core/memory.cpp
    src/core/objects.h
    src/core/objects.cpp
    src/core/journal.h
    src/core/journal.cpp
    src/core/journaltexts.cpp
)
target_include_directories(nashi-core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/core)
target_compile_features(nashi-core PUBLIC cxx_std_20)
target_link_libraries(nashi-core
    PUBLIC
        nashi-intents
        nashi-logic
        nashi-permissions
        nashi-weblogic
        Qt6::Core
        Qt6::DBus
    PRIVATE
        nashi-kit
        Qt6::Gui
        KF6::Service
        KF6::KIOGui
)

qt_add_executable(nashi-desktop
    # Veilleuse de KWin, pour Pulse (même classe que Réglages)
    apps/settings/display/nightlightsettings.h
    apps/settings/display/nightlightsettings.cpp
    # Accueil du bureau : prénom et prochain événement
    src/homeinfo.h
    src/homeinfo.cpp
    # Le temps qu'il fait, dans la ville choisie
    src/weather.h
    src/weather.cpp
    # Mises à jour en attente, processus gourmand, journal d'activité
    src/services/activityfile.h
    src/controls/busyprocess.h
    src/controls/busyprocess.cpp
    src/controls/appcontrolsclient.h
    src/controls/appcontrolsclient.cpp
    src/controls/appremote.h
    src/controls/appremote.cpp
    src/officefile.h
    src/officefile.cpp
    src/controls/airiremote.h
    src/controls/airiremote.cpp
    src/controls/reminderlist.h
    src/controls/reminderlist.cpp
    apps/calendar/eventstore.h
    apps/calendar/eventstore.cpp
    apps/notes/notestore.h
    apps/notes/notestore.cpp
    src/main.cpp
    src/shellwiring.h
    src/shellwiring.cpp
    src/desktopcapabilities.h
    src/desktopcapabilities.cpp
    src/machinecapabilities.h
    src/machinecapabilities.cpp
    src/devicecapabilities.h
    src/devicecapabilities.cpp
    src/storecapabilities.h
    src/storecapabilities.cpp
    src/storeclient.h
    src/storeclient.cpp
    src/updatewatch.h
    src/updatewatch.cpp
    src/torrentclient.h
    src/torrentclient.cpp

    src/applauncher.h
    src/applauncher.cpp

    src/appscanner.h
    src/appscanner.cpp

    src/qmlsingleton.h
    src/qmlsingletons.h
    src/windowmask.h

    src/idlewatch.h
    src/idlewatch.cpp
    src/plugwatch.h
    src/plugwatch.cpp

    src/appfiltermodel.h
    src/appfiltermodel.cpp


    src/managers/clipboardhistory.h
    src/managers/clipboardhistory.cpp

    src/managers/notificationmanager.h
    src/managers/notificationmanager.cpp

    src/services/notificationservice.h
    src/services/notificationservice.cpp

    src/services/kwinbridge.h
    src/services/kwinbridge.cpp

    src/services/shortcutmanager.h
    src/services/shortcutmanager.cpp
    src/services/powerfallback.h
    src/services/powerfallback.cpp

    src/services/screenorder.h
    src/services/screenorder.cpp

    src/services/decorationtheme.h
    src/services/decorationtheme.cpp

    src/services/trayservice.h
    src/services/trayservice.cpp
)

# Calme : couleurs et mesures du shell, partagées par toutes ses surfaces
# (déclaré avant le module, sinon ce n'est pas un singleton)
set_source_files_properties(ui/Calme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(nashi-desktop
    URI NashiUI
    VERSION 1.0

    QML_FILES
        ui/Main.qml
        ui/Calme.qml
        ui/RestScreen.qml
        ui/Companion.qml
        ui/BackgroundWindow.qml
        ui/EdgeWindow.qml
        ui/CornersWindow.qml
        ui/CornerNotes.qml
        ui/EphemeralWindow.qml
        ui/JournalWindow.qml
        ui/AskWindow.qml
        ui/WindowDots.qml
        ui/NoteLine.qml
        ui/AskBar.qml
        ui/AskRow.qml
        ui/AskLists.qml
        ui/AskActions.qml
        ui/AiriLight.qml
        ui/PermissionPrompt.qml
        ui/SurfaceControls.qml
        ui/panel/PanelButton.qml
)

qt_add_resources(nashi-desktop "nashi_settings_icon"
    PREFIX "/nashi/icons"
    BASE "apps/settings/icons"
    FILES apps/settings/icons/org.nashi.Settings.svg
)

target_include_directories(nashi-desktop
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/session
)

target_include_directories(nashi-desktop PRIVATE
    ${PROJECT_SOURCE_DIR}/apps/calendar ${PROJECT_SOURCE_DIR}/apps/notes ${PROJECT_SOURCE_DIR}/apps/settings/display)

# Les en-têtes de libkscreen (ScreenOrder) demandent C++20
target_compile_features(nashi-desktop PRIVATE cxx_std_20)

# thememanager.h, pour la décoration des fenêtres
target_include_directories(nashi-desktop PRIVATE ${PROJECT_SOURCE_DIR}/kit)

target_link_libraries(nashi-desktop
    PRIVATE
        nashi-logic
        nashi-core
        nashi-intents
        nashi-disks-core
        nashi-reminders
        nashi-monitor-logic
        nashi-kit
        nashi-kitplugin
        Qt6::Core
        Qt6::Gui
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::DBus
        Qt6::Network
        KF6::ConfigCore
        KF6::CoreAddons
        KF6::Service
        KF6::KIOCore
        KF6::KIOGui
        KF6::GlobalAccel
        KF6::GuiAddons
        KF6::Screen
        KF6::ScreenDpms
        KF6::IdleTime
)

# Catalogue du shell : interface, contrôles système et statistiques
nashi_add_translations(nashi-desktop nashi-logic nashi-monitor-logic nashi-core nashi-disks-core)

# ============================================================
# Chemins et installation
#
#   cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/usr/local
#   cmake --build build -j
#   sudo cmake --install build
#
# Le préfixe (/usr/local par défaut) et chaque dossier GNU
# (CMAKE_INSTALL_BINDIR, CMAKE_INSTALL_LIBEXECDIR, ...) se règlent
# à la configuration. DESTDIR est respecté pour l'empaquetage.
# ============================================================

include(GNUInstallDirs)

set(NASHI_DATA_DIR "${CMAKE_INSTALL_DATADIR}/nashi")

# Les gestionnaires de connexion ne lisent pas tous /usr/local/share :
# par défaut, la session va dans /usr/share quel que soit le préfixe.
# Un paquet avec le préfixe /usr n'y voit aucune différence.
set(NASHI_WAYLAND_SESSIONS_DIR
    "/usr/share/wayland-sessions"
    CACHE PATH
    "Dossier des sessions Wayland lu par le gestionnaire de connexion"
)

# Indice pour l'agent polkit ; nashi-session-run essaie aussi les
# emplacements courants des distributions s'il n'est pas trouvé ici.
find_program(NASHI_POLKIT_AGENT
    NAMES polkit-kde-authentication-agent-1
    PATHS
        /usr/lib
        /usr/libexec
        /usr/libexec/kf6
        /usr/lib/${CMAKE_LIBRARY_ARCHITECTURE}/libexec
    NO_DEFAULT_PATH
)

if(NASHI_POLKIT_AGENT)
    set(NASHI_POLKIT_AGENT_HINT "${NASHI_POLKIT_AGENT}")
else()
    set(NASHI_POLKIT_AGENT_HINT "")
endif()

# Le shell cherche le script KWin d'abord dans les sources quand il
# tourne depuis ce dossier de build, puis à l'emplacement installé.
target_compile_definitions(nashi-desktop
    PRIVATE
        NASHI_VERSION="${PROJECT_VERSION}"
        NASHI_BUILD_DIR="${CMAKE_CURRENT_BINARY_DIR}"
        NASHI_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
        NASHI_INSTALL_DATA_DIR="${CMAKE_INSTALL_FULL_DATADIR}/nashi"
        # Airi est de confiance pour Nashi Core : installée, ou dans ce build
        NASHI_AIRI_BIN="${CMAKE_INSTALL_FULL_BINDIR}/nashi-airi"
        NASHI_AIRI_BUILD_BIN="$<TARGET_FILE:nashi-airi>"
        # Réglages aussi : la page Mémoire met en pause et oublie par Core
        NASHI_SETTINGS_BIN="${CMAKE_INSTALL_FULL_BINDIR}/nashi-settings"
        NASHI_SETTINGS_BUILD_BIN="$<TARGET_FILE:nashi-settings>"
)

add_executable(nashi-session-supervisor
    session/supervisor.cpp
    src/services/autostart.cpp
    src/services/autostartrules.cpp
)
set_target_properties(nashi-session-supervisor PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/session"
)
target_include_directories(nashi-session-supervisor PRIVATE src)
target_link_libraries(nashi-session-supervisor PRIVATE
    Qt6::Gui Qt6::DBus KF6::CoreAddons KF6::ConfigCore KF6::Service KF6::KIOGui
)
target_compile_definitions(nashi-session-supervisor PRIVATE
    NASHI_BUILD_DIR="${CMAKE_CURRENT_BINARY_DIR}"
    NASHI_PLACES_BIN="${CMAKE_INSTALL_FULL_BINDIR}/nashi-places"
)

# Scripts de session : les chemins installés y sont écrits ici.
set(NASHI_BIN_PATH "${CMAKE_INSTALL_FULL_BINDIR}/nashi-desktop")
set(NASHI_SPLASH_PATH "${CMAKE_INSTALL_FULL_BINDIR}/nashi-splash")
set(NASHI_SESSION_RUN_PATH "${CMAKE_INSTALL_FULL_LIBEXECDIR}/nashi-session-run")
set(NASHI_STARTNASHI_PATH "${CMAKE_INSTALL_FULL_BINDIR}/startnashi")

configure_file(
    session/startnashi.in
    ${CMAKE_CURRENT_BINARY_DIR}/session/startnashi
    @ONLY
)

configure_file(
    session/nashi-session-run.in
    ${CMAKE_CURRENT_BINARY_DIR}/session/nashi-session-run
    @ONLY
)

configure_file(
    session/nashi.desktop.in
    ${CMAKE_CURRENT_BINARY_DIR}/session/nashi.desktop
    @ONLY
)

install(TARGETS nashi-desktop
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/session/startnashi
    DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/session/nashi-session-run
    DESTINATION ${CMAKE_INSTALL_LIBEXECDIR}
)
install(TARGETS nashi-session-supervisor RUNTIME DESTINATION ${CMAKE_INSTALL_LIBEXECDIR})

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/session/nashi.desktop
    DESTINATION ${NASHI_WAYLAND_SESSIONS_DIR}
)

# Le backend KDE des portails ne propose le partage d'écran que sous
# XDG_CURRENT_DESKTOP=KDE. systemd --user lit aussi <préfixe>/lib/systemd/user.
install(FILES session/nashi-portal-kde.conf
    DESTINATION lib/systemd/user/plasma-xdg-desktop-portal-kde.service.d
    RENAME nashi.conf
)

# Choix des backends pour XDG_CURRENT_DESKTOP=Nashi:KDE, lu avant
# kde-portals.conf (fourni par plasma-workspace)
install(FILES session/nashi-portals.conf
    DESTINATION ${CMAKE_INSTALL_DATADIR}/xdg-desktop-portal
)

install(DIRECTORY data/themes/cursor/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/Bibata-Modern-Classic
)

# Thème d'icônes Nashi, généré à partir de la base MIME du système
find_package(Python3 REQUIRED COMPONENTS Interpreter)
file(GLOB NASHI_GLYPHS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/kit/icons/*.svg)
set(NASHI_ICONS_STAMP "${CMAKE_CURRENT_BINARY_DIR}/icons/Nashi/index.theme")
add_custom_command(
    OUTPUT ${NASHI_ICONS_STAMP}
    COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/data/themes/icons/generate.py
        ${CMAKE_CURRENT_BINARY_DIR}/icons
    DEPENDS data/themes/icons/generate.py data/themes/icons/outline.py ${NASHI_GLYPHS}
    VERBATIM
)
add_custom_target(nashi-icons ALL DEPENDS ${NASHI_ICONS_STAMP})
install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/icons/Nashi
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons
)

install(DIRECTORY data/themes/decoration/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/aurorae/themes/Nashi
)
install(DIRECTORY data/themes/decoration-light/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/aurorae/themes/NashiLight
)

# Firefox en Calme : copié dans les profils au démarrage de la session
install(FILES data/themes/firefox/userChrome.css data/themes/firefox/userContent.css
    DESTINATION ${CMAKE_INSTALL_DATADIR}/nashi/firefox
)

# LibreOffice en Calme : des réglages par défaut, lus dans son propre dossier
# quel que soit le préfixe d'installation de Nashi
set(NASHI_LIBREOFFICE_DIR "/usr/lib/libreoffice" CACHE PATH "Dossier de LibreOffice")
install(FILES data/themes/libreoffice/nashi.xcd DESTINATION ${NASHI_LIBREOFFICE_DIR}/share/registry)

# Thème GTK (applications GTK, Firefox) : Nashi la nuit, NashiLight le jour
install(DIRECTORY data/themes/gtk/Nashi data/themes/gtk/NashiLight
    DESTINATION ${CMAKE_INSTALL_DATADIR}/themes
)

set(NASHI_AURORAE_LIBRARY "org.kde.kwin.aurorae")
if(EXISTS "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_PLUGINS}/org.kde.kdecoration3/org.kde.kwin.aurorae.v2.so")
    set(NASHI_AURORAE_LIBRARY "org.kde.kwin.aurorae.v2")
endif()
configure_file(data/themes/session/kwinrc.in ${CMAKE_CURRENT_BINARY_DIR}/session/theme/kwinrc @ONLY)
foreach(variant IN ITEMS light:NashiLight dark:Nashi)
    string(REPLACE ":" ";" variant "${variant}")
    list(GET variant 0 mode)
    list(GET variant 1 NASHI_DECORATION)
    configure_file(data/themes/session/decoration.in
        ${CMAKE_CURRENT_BINARY_DIR}/session/decoration/${mode}/kwinrc @ONLY)
endforeach()
install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/session/decoration
    DESTINATION ${NASHI_DATA_DIR}
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/session/theme/kwinrc
    data/themes/session/kcminputrc
    data/themes/session/kdeglobals
    DESTINATION ${NASHI_DATA_DIR}/session-config
)

# fastfetch : la poire et « Nashi OS », dans la langue de la session. Le
# français a son dossier, que startnashi place devant.
set(NASHI_DATA_FULL_DIR "${CMAKE_INSTALL_FULL_DATADIR}/nashi")
foreach(variant IN ITEMS en:session-config fr:session-config-fr)
    string(REPLACE ":" ";" variant "${variant}")
    list(GET variant 0 language)
    list(GET variant 1 directory)
    configure_file(data/fastfetch/config-${language}.jsonc.in
        ${CMAKE_CURRENT_BINARY_DIR}/session/fastfetch/${language}/config.jsonc @ONLY)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/session/fastfetch/${language}/config.jsonc
        DESTINATION ${NASHI_DATA_DIR}/${directory}/fastfetch
    )
endforeach()
install(FILES data/fastfetch/nashi-os.txt DESTINATION ${NASHI_DATA_DIR}/fastfetch)
# Le logo, pour qui le demande par son nom d'icône
install(FILES data/logo/nashi-os.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)

# Menu des applications (XDG_MENU_PREFIX=nashi-, voir session/startnashi.in)
install(FILES data/menus/nashi-applications.menu
    DESTINATION ${NASHI_DATA_DIR}/xdg/config/menus
)
# Applications par défaut de la session (nashi-mimeapps.list)
install(FILES data/mimeapps/nashi-mimeapps.list
    DESTINATION ${NASHI_DATA_DIR}/xdg/config
)
# Polices CJK selon la langue ; le paquet l'active dans /etc/fonts/conf.d
install(FILES data/fontconfig/64-nashi-cjk.conf
    DESTINATION ${CMAKE_INSTALL_DATADIR}/fontconfig/conf.avail
)
install(DIRECTORY data/desktop-directories
    DESTINATION ${NASHI_DATA_DIR}/xdg/data
)

install(DIRECTORY kwin/nashi-bridge
    DESTINATION ${NASHI_DATA_DIR}/kwin
)

# Transitions des surfaces de Nashi Spatial
# Les coins arrondis des applications tierces : un effet C++, compilé
# seulement si KWin se compile ici (paquet kwin, avec extra-cmake-modules et
# vulkan-headers). La CI et le paquet l'exigent : sans NASHI_REQUIRE_CORNERS,
# il manquerait sans la moindre erreur.
option(NASHI_REQUIRE_CORNERS "Échouer si l'effet nashi-corners ne peut pas être compilé" OFF)
if(NASHI_REQUIRE_CORNERS)
    find_package(KWin CONFIG REQUIRED)
else()
    find_package(KWin CONFIG QUIET)
endif()
if(KWin_FOUND)
    add_subdirectory(kwin/effects/nashi-corners)
else()
    message(STATUS "KWin introuvable : l'effet nashi-corners n'est pas compilé")
endif()

install(DIRECTORY kwin/effects/nashi-morph
    DESTINATION ${CMAKE_INSTALL_DATADIR}/kwin/effects
)

# Gestes du pavé tactile, activés par la session (session-config/kwinrc)
install(DIRECTORY kwin/scripts/nashi-gestures
    DESTINATION ${CMAKE_INSTALL_DATADIR}/kwin/scripts
)

# Sélecteur de fenêtres (Alt+Tab) sans dépendance à Plasma
install(DIRECTORY kwin/tabbox/nashi
    DESTINATION ${CMAKE_INSTALL_DATADIR}/kwin/tabbox
)

# Écran de verrouillage : KScreenLocker le charge dans le paquet de shell
# nommé par PLASMA_DEFAULT_SHELL (startnashi). Sans lui, il cherche celui
# de plasma-desktop et tombe sur son écran de secours (fond bleu).
install(DIRECTORY data/lockscreen/org.nashi.shell
    DESTINATION ${CMAKE_INSTALL_DATADIR}/plasma/shells
)
# Briques du kit communes avec l'écran de connexion, copiées à côté de lui
set(NASHI_LOCK_QML
    kit/NAiriLight.qml
    kit/NPear.qml
    kit/NSky.qml
    kit/NPasswordLine.qml
    kit/NCalmMenu.qml
)
install(FILES ${NASHI_LOCK_QML}
    DESTINATION ${CMAKE_INSTALL_DATADIR}/plasma/shells/org.nashi.shell/contents/lockscreen
)
add_subdirectory(data/lockscreen/module)

# Écran de démarrage et d'arrêt (Plymouth) : inactif tant que
# « nashi-boot-splash enable » n'a pas été lancé
install(DIRECTORY data/plymouth/nashi
    DESTINATION ${CMAKE_INSTALL_DATADIR}/plymouth/themes
)
# Le même en anglais : seuls les textes (des images) et le .plymouth changent
install(DIRECTORY data/plymouth/nashi/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/plymouth/themes/nashi-en
    REGEX "(plymouth|ask\\.png|bye\\.png|disk\\.png)$" EXCLUDE
)
install(DIRECTORY data/plymouth/nashi-en/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/plymouth/themes/nashi-en
)
install(PROGRAMS data/plymouth/nashi-boot-splash DESTINATION ${CMAKE_INSTALL_BINDIR})

# Schémas appliqués aux applications KDE par le changement de thème
install(FILES
        data/color-schemes/NashiDark.colors
        data/color-schemes/NashiLight.colors
    DESTINATION ${CMAKE_INSTALL_DATADIR}/color-schemes
)

install(FILES LICENSE
    DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/nashi-desktop
)

# ============================================================
# Apps Nashi (même thème que le shell, via NashiKit)
# ============================================================

# Avant Réglages, qui ajoute le texte du moteur d'Airi à son catalogue
add_subdirectory(apps/airi)
add_subdirectory(apps/settings)
add_subdirectory(apps/terminal)
# Lieux : dossiers, archives, clés et disques (Fichiers, Archives,
# Disques et Clé USB réunis) ; les cœurs des trois derniers d'abord
add_subdirectory(libs/archive)
add_subdirectory(libs/usb)
add_subdirectory(apps/places)
add_subdirectory(apps/calendar)
add_subdirectory(apps/shot)
add_subdirectory(apps/splash)
add_subdirectory(apps/notes)
add_subdirectory(apps/editor)
add_subdirectory(apps/install)
add_subdirectory(apps/greeter)

# Torrents : seulement si libtorrent est installé, avec les en-têtes de
# Boost que les siens incluent
find_package(Boost CONFIG QUIET)
if(Boost_FOUND)
    find_package(LibtorrentRasterbar CONFIG QUIET)
endif()
if(LibtorrentRasterbar_FOUND)
    # En Debug, sa configuration ajoute TORRENT_USE_ASSERTS, alors que la
    # bibliothèque installée est compilée sans : les structures échangées
    # n'ont plus la même forme et les états lus sont faux
    get_target_property(_torrent_defs LibtorrentRasterbar::torrent-rasterbar
        INTERFACE_COMPILE_DEFINITIONS)
    list(FILTER _torrent_defs EXCLUDE REGEX "TORRENT_USE_ASSERTS")
    set_target_properties(LibtorrentRasterbar::torrent-rasterbar PROPERTIES
        INTERFACE_COMPILE_DEFINITIONS "${_torrent_defs}")
    add_subdirectory(apps/torrent)
else()
    message(STATUS "libtorrent ou Boost absent : nashi-torrent ne sera pas compilé")
endif()

# Le Lecteur (pages, images, films) : seulement si Qt PDF et Qt Multimedia
# sont installés
find_package(Qt6 OPTIONAL_COMPONENTS Pdf Multimedia)
if(Qt6Pdf_FOUND AND Qt6Multimedia_FOUND)
    add_subdirectory(apps/reader)
else()
    message(STATUS "Qt PDF ou Qt Multimedia absent : nashi-reader ne sera pas compilé")
endif()

# Le Store : seulement avec AppStreamQt (le catalogue) et libflatpak
find_package(AppStreamQt QUIET)
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(FLATPAK QUIET IMPORTED_TARGET flatpak)
endif()
if(AppStreamQt_FOUND AND FLATPAK_FOUND)
    add_subdirectory(apps/store)
else()
    message(STATUS "AppStreamQt ou libflatpak absent : nashi-store ne sera pas compilé")
endif()

# ============================================================
# Tests : cmake --build build && ctest --test-dir build
# ============================================================

option(NASHI_BUILD_TESTS "Compiler les tests (Qt Test)" ON)

if(NASHI_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
