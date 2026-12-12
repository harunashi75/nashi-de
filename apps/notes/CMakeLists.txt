# Stockage des notes, partagé avec les tests
add_library(nashi-notes-store STATIC notestore.h notestore.cpp)
target_include_directories(nashi-notes-store PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-notes-store PUBLIC Qt6::Core Qt6::Gui)

qt_add_executable(nashi-notes main.cpp)

qt_add_qml_module(nashi-notes
    URI NashiNotes
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/OrbitView.qml
)

qt_add_resources(nashi-notes "nashi_notes_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Notes.svg
)

target_link_libraries(nashi-notes PRIVATE
    nashi-notes-store nashi-kitplugin Qt6::Quick Qt6::QuickControls2
)

nashi_add_translations(nashi-notes nashi-notes-store)

configure_file(org.nashi.Notes.desktop.in org.nashi.Notes.desktop @ONLY)
install(TARGETS nashi-notes RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Notes.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Notes.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
