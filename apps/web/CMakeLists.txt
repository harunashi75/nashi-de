# Nashi Web : le Web comme capacité du système. Pas de barre d'adresse ni
# d'onglets : la barre « Demande » ouvre, cherche et navigue (par Nashi Core),
# chaque page est une fenêtre sans chrome que Nashi Spatial dispose.

qt_add_executable(nashi-web main.cpp pagemanager.h pagemanager.cpp downloads.h downloads.cpp)

qt_add_qml_module(nashi-web
    URI NashiWeb
    VERSION 1.0
    QML_FILES
        qml/Page.qml
)

qt_add_resources(nashi-web "nashi_web_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Web.svg
)

target_link_libraries(nashi-web PRIVATE
    nashi-weblogic nashi-kitplugin
    Qt6::Quick Qt6::QuickControls2 Qt6::DBus Qt6::WebEngineQuick
)

nashi_add_translations(nashi-web)

configure_file(org.nashi.Web.desktop.in org.nashi.Web.desktop @ONLY)
configure_file(org.nashi.Web.service.in org.nashi.Web.service @ONLY)
install(TARGETS nashi-web RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Web.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Web.service" DESTINATION ${CMAKE_INSTALL_DATADIR}/dbus-1/services)
install(FILES org.nashi.Web.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
