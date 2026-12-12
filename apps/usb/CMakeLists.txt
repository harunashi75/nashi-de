# Nashi USB : écrire une image (ISO…) sur une clé USB, ou formater une clé.
# L'écriture passe par UDisks (OpenDevice) : pas besoin d'être root, polkit
# demande l'accord à l'agent de la session.

add_library(nashi-usb-core STATIC
    imageio.h
    imageio.cpp
)
target_include_directories(nashi-usb-core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-usb-core PUBLIC Qt6::Core)

qt_add_executable(nashi-usb
    main.cpp
    usbsession.h
    usbsession.cpp
)


qt_add_qml_module(nashi-usb
    URI NashiUsb
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/OrbitView.qml
        qml/ConfirmDialog.qml
        qml/TargetPicker.qml
        qml/WritePage.qml
        qml/FormatPage.qml
)

qt_add_resources(nashi-usb "nashi_usb_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Usb.svg
)

target_link_libraries(nashi-usb PRIVATE
    nashi-usb-core nashi-disks-core nashi-kitplugin
    Qt6::Quick Qt6::QuickControls2 Qt6::Concurrent
)

# nashi-disks-core : messages du client UDisks partagé avec Disques
nashi_add_translations(nashi-usb nashi-usb-core nashi-disks-core)

configure_file(org.nashi.Usb.desktop.in org.nashi.Usb.desktop @ONLY)
install(TARGETS nashi-usb RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Usb.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Usb.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
