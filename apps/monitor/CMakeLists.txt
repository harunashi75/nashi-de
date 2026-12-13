# Lecture de /proc, partagée avec le shell et les tests. L'application
# Nashi Monitor est partie dans old/apps/monitor (Calme) : « cpu » ou
# « la machine » dans la ligne montre un contrôle éphémère.
add_library(nashi-monitor-logic STATIC
    systemstats.h systemstats.cpp
    processmodel.h processmodel.cpp
    resourcemonitor.h resourcemonitor.cpp
)
target_include_directories(nashi-monitor-logic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-monitor-logic PUBLIC Qt6::Core Qt6::Network)
# SystemStats est exposé au QML par le shell
qt_extract_metatypes(nashi-monitor-logic)
