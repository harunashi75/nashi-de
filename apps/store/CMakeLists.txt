# Store (design/calme/logiciels.html) : les logiciels de Flathub, d'Arch et de l'AUR.
# Le Nashi Store de la maquette 1.3.5, repensé en Calme.

# Ce qui se décide sur du texte : partagé avec l'assistant root et les tests
add_library(nashi-store-logic STATIC storelogic.h storelogic.cpp)
target_include_directories(nashi-store-logic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-store-logic PUBLIC Qt6::Core)

# Le catalogue et les sources (Flathub, Arch, l'AUR)
add_library(nashi-store-core STATIC
    aurbackend.h aurbackend.cpp
    catalog.h catalog.cpp
    flatpakbackend.h flatpakbackend.cpp
    pacmanbackend.h pacmanbackend.cpp
    recipe.h recipe.cpp
    store.h store.cpp
    storeaur.cpp storelists.cpp storesystem.cpp storesources.h
    systemupdater.h systemupdater.cpp
    updatenotice.h updatenotice.cpp
)
target_include_directories(nashi-store-core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(nashi-store-core PUBLIC
    nashi-store-logic Qt6::Core Qt6::Network Qt6::Qml AppStreamQt PkgConfig::FLATPAK
    KF6::KIOGui KF6::Service KF6::CoreAddons
)
target_compile_definitions(nashi-store-core PRIVATE
    NASHI_STORE_PACMAN="${CMAKE_INSTALL_FULL_LIBEXECDIR}/nashi-store-pacman"
    NASHI_STORE_UPDATE="${CMAKE_INSTALL_FULL_LIBEXECDIR}/nashi-store-update"
)
set_target_properties(nashi-store-core PROPERTIES AUTOMOC ON)

# Installer et retirer des paquets d'Arch, en root (pkexec)
add_executable(nashi-store-pacman pacman-main.cpp)
target_link_libraries(nashi-store-pacman PRIVATE nashi-store-logic)

# Mettre tout le système à jour, en root (pkexec), dans un service à part
add_executable(nashi-store-update update-main.cpp)

configure_file(org.nashi.store.policy.in org.nashi.store.policy @ONLY)
install(TARGETS nashi-store-pacman nashi-store-update RUNTIME DESTINATION ${CMAKE_INSTALL_LIBEXECDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.store.policy"
    DESTINATION ${CMAKE_INSTALL_DATADIR}/polkit-1/actions)

# La surface
qt_add_executable(nashi-store main.cpp storeservice.h storeservice.cpp)

qt_add_qml_module(nashi-store
    URI NashiStore
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/StoreRow.qml
        qml/StoreCard.qml
        qml/StoreNote.qml
        qml/UpdatesSentence.qml
        qml/StoreHeading.qml
        qml/ListHeader.qml
        qml/AppSheet.qml
        qml/RecipeReview.qml
        qml/StoreWord.qml
        qml/UpdatesHeader.qml
)

qt_add_resources(nashi-store "nashi_store_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Store.svg
)

target_link_libraries(nashi-store PRIVATE
    nashi-store-core nashi-permissions nashi-kitplugin Qt6::Quick Qt6::QuickControls2 Qt6::DBus
)

# Seuls le bureau et Réglages lui font installer ou retirer
target_compile_definitions(nashi-store PRIVATE
    NASHI_DESKTOP_BIN="${CMAKE_INSTALL_FULL_BINDIR}/nashi-desktop"
    NASHI_DESKTOP_BUILD_BIN="$<TARGET_FILE:nashi-desktop>"
    NASHI_SETTINGS_BIN="${CMAKE_INSTALL_FULL_BINDIR}/nashi-settings"
    NASHI_SETTINGS_BUILD_BIN="$<TARGET_FILE:nashi-settings>"
)

nashi_add_translations(nashi-store nashi-store-core nashi-store-logic)

configure_file(org.nashi.Store.desktop.in org.nashi.Store.desktop @ONLY)
configure_file(org.nashi.Store.service.in org.nashi.Store.service @ONLY)
install(TARGETS nashi-store RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Store.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Store.service" DESTINATION ${CMAKE_INSTALL_DATADIR}/dbus-1/services)
install(FILES org.nashi.Store.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
