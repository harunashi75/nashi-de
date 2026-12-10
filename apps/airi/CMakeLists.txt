# Données et commandes d'Airi, partagées avec les tests
add_library(nashi-airi-logic STATIC airistore.h airistore.cpp assistant.h assistant.cpp)
target_include_directories(nashi-airi-logic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(nashi-airi-logic PUBLIC cxx_std_20)
target_link_libraries(nashi-airi-logic PUBLIC Qt6::Core)

qt_add_executable(nashi-airi main.cpp)

qt_add_qml_module(nashi-airi
    URI NashiAiri
    VERSION 1.0
    QML_FILES
        qml/Main.qml
)

qt_add_resources(nashi-airi "nashi_airi_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Airi.svg
)

target_link_libraries(nashi-airi PRIVATE
    nashi-airi-logic nashi-kitplugin Qt6::Quick Qt6::QuickControls2
)

nashi_add_translations(nashi-airi nashi-airi-logic)

configure_file(org.nashi.Airi.desktop.in org.nashi.Airi.desktop @ONLY)
install(TARGETS nashi-airi RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Airi.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Airi.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
