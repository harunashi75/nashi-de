# Nashi Torrent : télécharger par lien magnet ou fichier .torrent, avec
# libtorrent. La logique est à part pour les tests.

add_library(nashi-torrent-core STATIC
    torrentsession.h
    torrentsession.cpp
)
target_include_directories(nashi-torrent-core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-torrent-core PUBLIC Qt6::Core Qt6::Gui LibtorrentRasterbar::torrent-rasterbar)

qt_add_executable(nashi-torrent
    main.cpp
    torrentremote.h
)

qt_add_qml_module(nashi-torrent
    URI NashiTorrent
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/TorrentRow.qml
        qml/ArrivedTorrent.qml
        qml/TorrentVerbs.qml
)

qt_add_resources(nashi-torrent "nashi_torrent_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Torrent.svg
)

target_link_libraries(nashi-torrent PRIVATE
    nashi-torrent-core nashi-kitplugin
    Qt6::Quick Qt6::QuickControls2 Qt6::DBus
)

nashi_add_translations(nashi-torrent nashi-torrent-core)

configure_file(org.nashi.Torrent.desktop.in org.nashi.Torrent.desktop @ONLY)
install(TARGETS nashi-torrent RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Torrent.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Torrent.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
