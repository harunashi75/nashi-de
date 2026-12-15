# Le Lecteur (Calme) : Nashi PDF, Photos et Media en une application.
# Une page, une image ou un film : chacun dans sa surface.
qt_add_executable(nashi-reader main.cpp)

qt_add_qml_module(nashi-reader
    URI NashiReader
    VERSION 1.0
    SOURCES
        readerfiles.h readerfiles.cpp
        pdffolder.h pdffolder.cpp
        pdfprinter.h pdfprinter.cpp
        pdfremote.h pdfremote.cpp
        photofolder.h photofolder.cpp
        mediafolder.h mediafolder.cpp
        mpris.h mpris.cpp
        subtitlefile.h subtitlefile.cpp
        tableformula.h tableformula.cpp
        zipfile.h zipfile.cpp
        odsfile.h odsfile.cpp
        odtfile.h odtfile.cpp
        filenames.h
        officeexport.h officeexport.cpp
        pagedocument.h pagedocument.cpp
        tabledocument.h tabledocument.cpp
        tableclipboard.h
        tableremote.h tableremote.cpp
    QML_FILES
        qml/Main.qml
        qml/ReaderWelcome.qml
        qml/ReaderCorner.qml
        qml/ReaderVerbs.qml
        qml/PageWindow.qml
        qml/PdfSidebar.qml
        qml/PdfOpenDialog.qml
        qml/PdfPrintDialog.qml
        qml/ImageWindow.qml
        qml/PhotoOpenDialog.qml
        qml/FilmWindow.qml
        qml/MediaButton.qml
        qml/MediaControls.qml
        qml/MediaMenu.qml
        qml/MediaOpenDialog.qml
        qml/MediaPanel.qml
        qml/MediaTopBar.qml
        qml/MediaWelcome.qml
        qml/TableWindow.qml
        qml/TextWindow.qml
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

# Les tableaux .ods et les pages .odt sont des zip
find_package(LibArchive REQUIRED)

# Qt PDF pour les pages, Qt Multimedia pour les films ; les modules QML
# QtQuick.Pdf et QtMultimedia sont chargés à l'exécution
target_link_libraries(nashi-reader PRIVATE
    nashi-kitplugin Qt6::Quick Qt6::QuickControls2 Qt6::DBus Qt6::Pdf Qt6::Multimedia LibArchive::LibArchive
)

nashi_add_translations(nashi-reader)

configure_file(org.nashi.Reader.desktop.in org.nashi.Reader.desktop @ONLY)
install(TARGETS nashi-reader RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Reader.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Reader.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
