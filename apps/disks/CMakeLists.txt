# Nashi Disques : voir les disques, monter, formater, partitionner et
# éjecter, par UDisks2 (D-Bus). Le client UDisks sert aussi à nashi-usb.

add_library(nashi-disks-core STATIC
    udisksclient.h
    udisksclient.cpp
)
target_include_directories(nashi-disks-core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-disks-core PUBLIC Qt6::Core Qt6::DBus)

qt_add_executable(nashi-disks main.cpp)

qt_add_qml_module(nashi-disks
    URI NashiDisks
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/OrbitView.qml
        qml/DriveList.qml
        qml/DriveView.qml
        qml/VolumeBar.qml
        qml/VolumeDetails.qml
        qml/FormatDialog.qml
        qml/PartitionDialog.qml
        qml/TextDialog.qml
        qml/ConfirmDialog.qml
)

qt_add_resources(nashi-disks "nashi_disks_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Disks.svg
)

target_link_libraries(nashi-disks PRIVATE
    nashi-disks-core nashi-kitplugin Qt6::Quick Qt6::QuickControls2
)

nashi_add_translations(nashi-disks nashi-disks-core)

configure_file(org.nashi.Disks.desktop.in org.nashi.Disks.desktop @ONLY)
install(TARGETS nashi-disks RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Disks.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Disks.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
