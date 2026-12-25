# Le Lecteur (Calme) : Nashi PDF, Photos et Media en une application.
# Une page, une image ou un film : chacun dans sa surface. Les pages
# .odt et les tableaux .ods se créent dans l'Atelier.
qt_add_executable(nashi-reader main.cpp)

qt_add_qml_module(nashi-reader
    URI NashiReader
    VERSION 1.0
    SOURCES
        readerfiles.h readerfiles.cpp
        # Les dossiers où l'on va souvent, comme dans Lieux
        ${PROJECT_SOURCE_DIR}/apps/places/placelogic.h ${PROJECT_SOURCE_DIR}/apps/places/placelogic.cpp
        pdffolder.h pdffolder.cpp
        pdfprinter.h pdfprinter.cpp
        pdfremote.h pdfremote.cpp
        photofolder.h photofolder.cpp
        mediafolder.h mediafolder.cpp
        mpris.h mpris.cpp
        subtitlefile.h subtitlefile.cpp
    QML_FILES
        qml/Main.qml
        qml/ReaderWelcome.qml
        qml/PageWindow.qml
        qml/PdfSidebar.qml
        qml/OpenShelf.qml
        qml/PdfPrintDialog.qml
        qml/ImageWindow.qml
        qml/FilmWindow.qml
        qml/MediaButton.qml
        qml/MediaControls.qml
        qml/MediaMenu.qml
        qml/MediaPanel.qml
        qml/MediaTracks.qml
        qml/MediaKeys.qml
        qml/MediaAddressDialog.qml
        qml/MediaTopBar.qml
        qml/MediaWelcome.qml
)

qt_add_resources(nashi-reader "nashi_reader_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Reader.svg
)

qt_add_resources(nashi-reader "nashi_media_glyphs"
    PREFIX "/nashi/media"
    BASE "icons"
    FILES
        icons/previous.svg icons/next.svg icons/play.svg icons/pause.svg
        icons/volume.svg icons/mute.svg icons/add.svg icons/fullscreen.svg
        icons/exit-fullscreen.svg icons/playlist.svg icons/subtitles.svg icons/tracks.svg
        icons/speed.svg icons/shuffle.svg icons/repeat.svg icons/repeat-one.svg
        icons/close.svg icons/trash.svg icons/video.svg icons/up.svg icons/down.svg
)

target_include_directories(nashi-reader PRIVATE ${PROJECT_SOURCE_DIR}/apps/places)

# Qt PDF pour les pages, Qt Multimedia pour les films ; les modules QML
# QtQuick.Pdf et QtMultimedia sont chargés à l'exécution
target_link_libraries(nashi-reader PRIVATE
    nashi-kitplugin Qt6::Quick Qt6::QuickControls2 Qt6::DBus Qt6::Pdf Qt6::Multimedia
)

nashi_add_translations(nashi-reader)

configure_file(org.nashi.Reader.desktop.in org.nashi.Reader.desktop @ONLY)
install(TARGETS nashi-reader RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Reader.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Reader.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
