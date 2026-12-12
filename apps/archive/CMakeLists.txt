# Nashi Archive : ouvrir, extraire et créer des archives (zip, tar, 7z…)
# par libarchive. Remplace Ark pour Files et pour l'ouverture des archives.

find_package(LibArchive REQUIRED)

add_library(nashi-archive-core STATIC
    archivebackend.h
    archivebackend.cpp
    archivesession.h
    archivesession.cpp
)
target_include_directories(nashi-archive-core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-archive-core PUBLIC
    Qt6::Core Qt6::Qml Qt6::Concurrent LibArchive::LibArchive
)

qt_add_executable(nashi-archive main.cpp)

qt_add_qml_module(nashi-archive
    URI NashiArchive
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/OrbitView.qml
        qml/ArchiveView.qml
        qml/ComposeView.qml
)

qt_add_resources(nashi-archive "nashi_archive_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Archive.svg
)

target_link_libraries(nashi-archive PRIVATE
    nashi-archive-core nashi-kitplugin Qt6::Quick Qt6::QuickControls2
)

nashi_add_translations(nashi-archive nashi-archive-core)

configure_file(org.nashi.Archive.desktop.in org.nashi.Archive.desktop @ONLY)
install(TARGETS nashi-archive RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Archive.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Archive.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
