# Lecture de /proc, partagée avec le shell et les tests
add_library(nashi-monitor-logic STATIC
    systemstats.h systemstats.cpp
    processmodel.h processmodel.cpp
    resourcemonitor.h resourcemonitor.cpp
)
target_include_directories(nashi-monitor-logic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-monitor-logic PUBLIC Qt6::Core Qt6::Network)
# SystemStats est exposé au QML par le shell
qt_extract_metatypes(nashi-monitor-logic)

qt_add_executable(nashi-monitor main.cpp)

set_source_files_properties(qml/Fmt.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(nashi-monitor
    URI NashiMonitor
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/OrbitView.qml
        qml/Fmt.qml
        qml/Graph.qml
        qml/Stat.qml
        qml/StatFlow.qml
        qml/DetailFrame.qml
        qml/GraphCard.qml
        qml/ResourceTile.qml
        qml/PerformancePage.qml
        qml/CpuDetail.qml
        qml/MemoryDetail.qml
        qml/DiskDetail.qml
        qml/NetworkDetail.qml
        qml/GpuDetail.qml
        qml/ProcessesPage.qml
)

qt_add_resources(nashi-monitor "nashi_monitor_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Monitor.svg
)

target_link_libraries(nashi-monitor PRIVATE
    nashi-monitor-logic nashi-kitplugin Qt6::Quick Qt6::QuickControls2
)

nashi_add_translations(nashi-monitor nashi-monitor-logic)

configure_file(org.nashi.Monitor.desktop.in org.nashi.Monitor.desktop @ONLY)
install(TARGETS nashi-monitor RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Monitor.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Monitor.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
