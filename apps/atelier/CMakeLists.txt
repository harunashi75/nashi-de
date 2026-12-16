# L'Atelier (Calme) : créer. Une page (.odt) ou un tableau (.ods), chacun
# dans sa surface. Le Lecteur consulte, Lieux retrouve, l'Atelier crée.
qt_add_executable(nashi-atelier main.cpp)

qt_add_qml_module(nashi-atelier
    URI NashiAtelier
    VERSION 1.0
    SOURCES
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
        qml/PageWindow.qml
        qml/TableWindow.qml
)

qt_add_resources(nashi-atelier "nashi_atelier_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Atelier.svg
)

# Les tableaux .ods et les pages .odt sont des zip
find_package(LibArchive REQUIRED)

target_link_libraries(nashi-atelier PRIVATE
    nashi-kitplugin Qt6::Quick Qt6::QuickControls2 Qt6::DBus LibArchive::LibArchive
)

nashi_add_translations(nashi-atelier)

configure_file(org.nashi.Atelier.desktop.in org.nashi.Atelier.desktop @ONLY)
install(TARGETS nashi-atelier RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Atelier.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Atelier.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
