# nashi-install : installe Nashi OS sur un disque entier, depuis l'ISO
# live. L'interface choisit ; nashi-install-run, lancé en root par
# pkexec, efface le disque et installe.

add_library(nashi-install-logic STATIC installlogic.h installlogic.cpp)
target_include_directories(nashi-install-logic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-install-logic PUBLIC Qt6::Core)

qt_add_executable(nashi-install main.cpp)

# L'anneau d'Airi, partagé avec l'écran de chargement (apps/splash)
set(splash "${PROJECT_SOURCE_DIR}/apps/splash")
set_source_files_properties(${splash}/qml/AiriEnergy.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/AiriEnergy.qml)

qt_add_qml_module(nashi-install
    URI NashiInstall
    VERSION 1.0
    SOURCES
        installer.h installer.cpp
    QML_FILES
        qml/Main.qml
        qml/ChoiceList.qml
        qml/HoldButton.qml
        ${splash}/qml/AiriEnergy.qml
)

qt_add_shaders(nashi-install "nashi_install_shaders"
    PREFIX "/qt/qml/NashiSplash"
    BASE ${splash}
    FILES ${splash}/energy.frag
)

qt_add_resources(nashi-install "nashi_install_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Install.svg
)

target_link_libraries(nashi-install PRIVATE
    nashi-install-logic nashi-logic nashi-kitplugin Qt6::Quick Qt6::QuickControls2
)
target_compile_definitions(nashi-install PRIVATE
    NASHI_INSTALL_RUN="${CMAKE_INSTALL_FULL_LIBEXECDIR}/nashi-install-run"
)

nashi_add_translations(nashi-install nashi-install-logic)

configure_file(org.nashi.Install.desktop.in org.nashi.Install.desktop @ONLY)
# Paquet à part (nashi-install-git) : seulement sur la clé live, retiré
# du système installé
install(TARGETS nashi-install RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT nashi-install)
install(PROGRAMS nashi-install-run DESTINATION ${CMAKE_INSTALL_LIBEXECDIR} COMPONENT nashi-install)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Install.desktop"
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications COMPONENT nashi-install)
install(FILES org.nashi.Install.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps COMPONENT nashi-install)
