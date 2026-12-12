qt_add_executable(nashi-media main.cpp)

qt_add_qml_module(nashi-media
    URI NashiMedia
    VERSION 1.0
    SOURCES
        mediafolder.h mediafolder.cpp
        mpris.h mpris.cpp
        subtitlefile.h subtitlefile.cpp
    QML_FILES
        qml/Main.qml
        qml/OrbitView.qml
        qml/MediaButton.qml
        qml/MediaControls.qml
        qml/MediaMenu.qml
        qml/MediaOpenDialog.qml
        qml/MediaPanel.qml
        qml/MediaTopBar.qml
        qml/MediaWelcome.qml
)

qt_add_resources(nashi-media "nashi_media_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Media.svg
)

qt_add_resources(nashi-media "nashi_media_glyphs"
    PREFIX "/nashi/media"
    BASE "icons"
    FILES
        icons/previous.svg icons/next.svg icons/play.svg icons/pause.svg
        icons/volume.svg icons/mute.svg icons/add.svg icons/fullscreen.svg
        icons/exit-fullscreen.svg icons/playlist.svg icons/subtitles.svg icons/tracks.svg
        icons/speed.svg icons/shuffle.svg icons/repeat.svg icons/repeat-one.svg
        icons/close.svg icons/trash.svg icons/video.svg icons/up.svg icons/down.svg
)

# Multimedia : le module QML QtMultimedia est chargé à l'exécution
target_link_libraries(nashi-media PRIVATE
    nashi-kitplugin Qt6::Quick Qt6::QuickControls2 Qt6::DBus Qt6::Multimedia
)

nashi_add_translations(nashi-media)

configure_file(org.nashi.Media.desktop.in org.nashi.Media.desktop @ONLY)
install(TARGETS nashi-media RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Media.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Media.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
