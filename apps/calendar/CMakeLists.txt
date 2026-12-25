# Stockage des événements, partagé avec les tests
add_library(nashi-calendar-store STATIC eventstore.h eventstore.cpp icsimport.h icsimport.cpp)
target_include_directories(nashi-calendar-store PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-calendar-store PUBLIC Qt6::Core Qt6::Gui KF6::CalendarCore)

qt_add_executable(nashi-calendar main.cpp)

qt_add_qml_module(nashi-calendar
    URI NashiCalendar
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/EventDialog.qml
        qml/DayThread.qml
        qml/ComingEvent.qml
)

qt_add_resources(nashi-calendar "nashi_calendar_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Calendar.svg
)

target_link_libraries(nashi-calendar PRIVATE
    nashi-calendar-store nashi-kitplugin Qt6::Quick Qt6::QuickControls2
)

nashi_add_translations(nashi-calendar nashi-calendar-store)

configure_file(org.nashi.Calendar.desktop.in org.nashi.Calendar.desktop @ONLY)
install(TARGETS nashi-calendar RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Calendar.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Calendar.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
