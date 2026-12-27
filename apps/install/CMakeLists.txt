# nashi-install : installe Nashi OS depuis l'ISO live. L'interface choisit ;
# nashi-install-run, lancé en root par pkexec, prépare le disque et installe.

add_library(nashi-install-logic STATIC installlogic.h installlogic.cpp)
target_include_directories(nashi-install-logic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-install-logic PUBLIC Qt6::Core)

qt_add_executable(nashi-install main.cpp)

qt_add_qml_module(nashi-install
    URI NashiInstall
    VERSION 1.0
    SOURCES
        installer.h installer.cpp
    QML_FILES
        qml/Main.qml
        qml/ChoiceList.qml
        qml/HoldButton.qml
        qml/InstallChoices.qml
        qml/PlaceChoice.qml
        qml/KeyboardPage.qml
        qml/DiskPage.qml
        qml/DiskDrawing.qml
        qml/DiskBar.qml
        qml/EncryptChoice.qml
        qml/ManualPage.qml
        qml/ManualRow.qml
        qml/PageScroll.qml
        qml/TryPage.qml
        qml/NetworkPage.qml
        qml/AccountPage.qml
        qml/SummaryPage.qml
        qml/ProgressPage.qml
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
