qt_add_executable(nashi-terminal main.cpp terminalwindow.cpp terminalwindow.h)

qt_add_resources(nashi-terminal "nashi_terminal_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Terminal.svg
)

target_link_libraries(nashi-terminal PRIVATE nashi-kit Qt6::Widgets KF6::Parts)
target_include_directories(nashi-terminal PRIVATE ${PROJECT_SOURCE_DIR}/kit)

configure_file(org.nashi.Terminal.desktop.in org.nashi.Terminal.desktop @ONLY)
install(TARGETS nashi-terminal RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Terminal.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Terminal.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(DIRECTORY profiles/ DESTINATION ${CMAKE_INSTALL_DATADIR}/konsole)
