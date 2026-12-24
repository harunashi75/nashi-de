find_package(PkgConfig REQUIRED)
pkg_check_modules(LibVTerm REQUIRED IMPORTED_TARGET vterm>=0.3)

add_library(nashi-terminal-ui STATIC
    terminalwindow.cpp terminalwindow.h
    terminallayout.cpp terminaltabs.cpp terminalpage.h
    intents.cpp intents.h
    terminalmenu.cpp terminalmenu.h
    terminalsettings.cpp terminalsettings.h
    terminalstyle.cpp terminalstyle.h
    settingsdialog.cpp settingsdialog.h
    ptysession.cpp ptysession.h
    outputview.cpp outputview.h
)

qt_add_resources(nashi-terminal-ui "nashi_terminal_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Terminal.svg glyph-terminal.svg
)

target_include_directories(nashi-terminal-ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/kit)
target_link_libraries(nashi-terminal-ui
    PUBLIC Qt6::Widgets PkgConfig::LibVTerm
    PRIVATE nashi-kit Qt6::DBus
)

qt_add_executable(nashi-terminal main.cpp)
target_link_libraries(nashi-terminal PRIVATE nashi-terminal-ui)
nashi_add_translations(nashi-terminal nashi-terminal-ui)

configure_file(org.nashi.Terminal.desktop.in org.nashi.Terminal.desktop @ONLY)
install(TARGETS nashi-terminal RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Terminal.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Terminal.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
