qt_add_executable(nashi-shot main.cpp)

qt_add_qml_module(nashi-shot
    URI NashiShot
    VERSION 1.0
    SOURCES
        shotdocument.h shotdocument.cpp
        kwincapture.h kwincapture.cpp
        shotview.h
    QML_FILES
        qml/Main.qml
        qml/OrbitView.qml
        qml/CropArea.qml
)

target_include_directories(nashi-shot PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

qt_add_resources(nashi-shot "nashi_shot_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Shot.svg
)

target_link_libraries(nashi-shot PRIVATE
    nashi-kitplugin Qt6::Quick Qt6::QuickControls2 Qt6::DBus KF6::GuiAddons
)

nashi_add_translations(nashi-shot)

configure_file(org.nashi.Shot.desktop.in org.nashi.Shot.desktop @ONLY)
install(TARGETS nashi-shot RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Shot.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Shot.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
