# L'écran de chargement, de la connexion jusqu'au bureau
qt_add_executable(nashi-splash main.cpp)

qt_add_qml_module(nashi-splash
    URI NashiSplash
    VERSION 1.0
    QML_FILES
        qml/Splash.qml
)

target_link_libraries(nashi-splash PRIVATE
    nashi-kitplugin Qt6::Quick Qt6::DBus LayerShellQt::Interface
)

nashi_add_translations(nashi-splash)

install(TARGETS nashi-splash RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
