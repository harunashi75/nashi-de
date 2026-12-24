# Lecture, écriture et coloration, partagées avec les tests
add_library(nashi-editor-core STATIC
    editorio.h editorio.cpp
    syntaxhighlighter.h syntaxhighlighter.cpp
)
target_include_directories(nashi-editor-core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-editor-core PUBLIC Qt6::Core Qt6::Gui)

qt_add_executable(nashi-editor main.cpp)

qt_add_qml_module(nashi-editor
    URI NashiEditor
    VERSION 1.0
    SOURCES
        editorbackend.h editorbackend.cpp
    QML_FILES
        qml/Main.qml
        qml/EditorView.qml
        qml/ProjectPanel.qml
        qml/Palette.qml
        qml/SearchBar.qml
        qml/LineMenu.qml
        qml/EditorMenu.qml
        qml/SaveDialog.qml
        qml/LineDialog.qml
        qml/EditorWord.qml
        qml/EditorField.qml
)

qt_add_resources(nashi-editor "nashi_editor_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Editor.svg
)

target_link_libraries(nashi-editor PRIVATE
    nashi-editor-core nashi-kitplugin Qt6::Quick Qt6::QuickControls2
)

nashi_add_translations(nashi-editor nashi-editor-core)

configure_file(org.nashi.Editor.desktop.in org.nashi.Editor.desktop @ONLY)
install(TARGETS nashi-editor RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Editor.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Editor.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
