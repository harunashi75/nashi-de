# Module QML org.nashi.lock, chargé par l'écran de verrouillage
set(output "${CMAKE_BINARY_DIR}/qml/org/nashi/lock")

qt_add_qml_module(nashilock
    PLUGIN_TARGET nashilock
    URI org.nashi.lock
    VERSION 1.0
    OUTPUT_DIRECTORY ${output}
    SOURCES
        locksystem.h locksystem.cpp
)
target_include_directories(nashilock PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(nashilock PRIVATE Qt6::Qml Qt6::DBus)

set(destination ${CMAKE_INSTALL_LIBDIR}/qt6/qml/org/nashi/lock)
install(TARGETS nashilock LIBRARY DESTINATION ${destination})
install(FILES ${output}/qmldir ${output}/nashilock.qmltypes DESTINATION ${destination})
