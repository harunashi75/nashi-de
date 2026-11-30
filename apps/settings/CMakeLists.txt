# Réglages Nashi : première app de la suite Nashi. Même thème que le
# shell (NashiKit), même logique de contrôle que le shell (nashi-logic).

qt_add_executable(nashi-settings
    main.cpp

    systeminfo.h
    systeminfo.cpp

    settingssingletons.h
)

qt_add_qml_module(nashi-settings
    URI NashiSettings
    VERSION 1.0

    QML_FILES
        qml/Main.qml
        qml/NavItem.qml
        qml/PageHeader.qml
        qml/SectionLabel.qml
        qml/SettingRow.qml
        qml/PaletteCard.qml
        qml/AppearancePage.qml
        qml/SoundPage.qml
        qml/DisplayPage.qml
        qml/AboutPage.qml
)

target_link_libraries(nashi-settings
    PRIVATE
        nashi-logic
        nashi-kitplugin
        Qt6::Core
        Qt6::Gui
        Qt6::Quick
        Qt6::QuickControls2
)

target_compile_definitions(nashi-settings
    PRIVATE
        NASHI_VERSION="${PROJECT_VERSION}"
)

# Entrée de menu : l'app apparaît dans la Library et la recherche
set(NASHI_SETTINGS_BIN_PATH "${CMAKE_INSTALL_FULL_BINDIR}/nashi-settings")

configure_file(
    org.nashi.Settings.desktop.in
    ${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Settings.desktop
    @ONLY
)

install(TARGETS nashi-settings
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Settings.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)
