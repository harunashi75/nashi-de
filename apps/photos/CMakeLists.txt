qt_add_executable(nashi-photos main.cpp)

qt_add_qml_module(nashi-photos
    URI NashiPhotos
    VERSION 1.0
    SOURCES
        photofolder.h photofolder.cpp
    QML_FILES
        qml/Main.qml
        qml/OrbitView.qml
        qml/PhotoOpenDialog.qml
)

qt_add_resources(nashi-photos "nashi_photos_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Photos.svg
)

target_link_libraries(nashi-photos PRIVATE
    nashi-kitplugin Qt6::Quick Qt6::QuickControls2
)

nashi_add_translations(nashi-photos)

configure_file(org.nashi.Photos.desktop.in org.nashi.Photos.desktop @ONLY)
install(TARGETS nashi-photos RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Photos.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Photos.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
