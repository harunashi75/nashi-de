find_package(KF6Solid REQUIRED)
find_package(KF6Config REQUIRED)
find_package(KF6Service REQUIRED)

qt_add_executable(nashi-files main.cpp)

qt_add_qml_module(nashi-files
    URI NashiFiles
    VERSION 1.0
    SOURCES
        directorymodel.h directorymodel.cpp
        filelocation.h
        fileactions.h fileactions.cpp
        fileconflicts.h fileconflicts.cpp
        filethumbnail.h filethumbnail.cpp
        fileproperties.h fileproperties.cpp
    QML_FILES
        qml/Main.qml
        qml/OrbitView.qml
        qml/FolderPane.qml
        qml/FilesButton.qml
        qml/PropertiesDialog.qml
        qml/OpenWithDialog.qml
        qml/ConflictDialog.qml
        qml/Toolbar.qml
        qml/PlaceList.qml
        qml/StatusBar.qml
        qml/FileMenuSeparator.qml
        qml/FolderMenu.qml
        qml/ViewMenu.qml
        qml/VolumeMenu.qml
        qml/BackgroundMenu.qml
        qml/ItemMenu.qml
)

qt_add_resources(nashi-files "nashi_files_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Files.svg
)

target_link_libraries(nashi-files PRIVATE
    nashi-kitplugin Qt6::Quick Qt6::QuickControls2 Qt6::Widgets Qt6::DBus
    KF6::KIOCore KF6::KIOGui KF6::KIOWidgets KF6::Solid KF6::ConfigCore KF6::Service KF6::CoreAddons
)
target_compile_definitions(nashi-files PRIVATE
    NASHI_TERMINAL_BIN="${CMAKE_INSTALL_FULL_BINDIR}/nashi-terminal"
)

nashi_add_translations(nashi-files)

configure_file(org.nashi.Files.desktop.in org.nashi.Files.desktop @ONLY)
install(TARGETS nashi-files RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Files.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Files.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
