# nashi-greeter : écran de connexion de Nashi, au-dessus de greetd.
# greetd vérifie le mot de passe et ouvre la session ; ici, seulement
# l'écran. Paquet à part (nashi-greeter-git), inactif tant que le service
# nashi-login n'est pas activé.

add_library(nashi-greeter-logic STATIC
    greeterlogic.h greeterlogic.cpp
    greetdclient.h greetdclient.cpp
    loginconfig.h loginconfig.cpp
)
target_include_directories(nashi-greeter-logic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-greeter-logic PUBLIC Qt6::Core Qt6::Network)
target_compile_definitions(nashi-greeter-logic PUBLIC NASHI_LIBEXECDIR="${CMAKE_INSTALL_FULL_LIBEXECDIR}")

qt_add_executable(nashi-greeter main.cpp)

qt_add_qml_module(nashi-greeter
    URI NashiGreeter
    VERSION 1.0
    SOURCES
        greeter.h greeter.cpp
        # Wi-Fi par NetworkManager, le même que le verrouillage
        ${PROJECT_SOURCE_DIR}/data/lockscreen/module/locksystem.h
        ${PROJECT_SOURCE_DIR}/data/lockscreen/module/locksystem.cpp
    QML_FILES
        qml/Main.qml
        qml/GreeterButton.qml
        qml/GreeterCombo.qml
)

target_include_directories(nashi-greeter PRIVATE
    ${PROJECT_SOURCE_DIR}/data/lockscreen/module ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(nashi-greeter PRIVATE
    nashi-greeter-logic nashi-kitplugin Qt6::Quick Qt6::QuickControls2 Qt6::DBus
)

nashi_add_translations(nashi-greeter nashi-greeter-logic)

# Écriture des réglages en root, pour Nashi Settings (pkexec)
add_executable(nashi-login-config login-config-main.cpp)
target_link_libraries(nashi-login-config PRIVATE nashi-greeter-logic)

configure_file(nashi-greeter-session.in nashi-greeter-session @ONLY)
configure_file(greetd.toml.in greetd.toml @ONLY)
configure_file(nashi-login.service.in nashi-login.service @ONLY)
configure_file(org.nashi.login.policy.in org.nashi.login.policy @ONLY)

install(TARGETS nashi-greeter RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT nashi-greeter)
install(PROGRAMS "${CMAKE_CURRENT_BINARY_DIR}/nashi-greeter-session"
    DESTINATION ${CMAKE_INSTALL_LIBEXECDIR} COMPONENT nashi-greeter)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/greetd.toml"
    DESTINATION ${CMAKE_INSTALL_DATADIR}/nashi-greeter COMPONENT nashi-greeter)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/nashi-login.service"
    DESTINATION lib/systemd/system COMPONENT nashi-greeter)
install(TARGETS nashi-login-config RUNTIME DESTINATION ${CMAKE_INSTALL_LIBEXECDIR} COMPONENT nashi-greeter)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.login.policy"
    DESTINATION ${CMAKE_INSTALL_DATADIR}/polkit-1/actions COMPONENT nashi-greeter)
# PAM ne lit rien sous /usr/local : dossier fixe quel que soit le préfixe
set(NASHI_PAM_DIR "/usr/lib/pam.d" CACHE PATH "Dossier des services PAM fournis par les paquets")
install(FILES nashi-greeter.pam
    DESTINATION ${NASHI_PAM_DIR} RENAME nashi-greeter COMPONENT nashi-greeter)
install(FILES nashi-greeter.tmpfiles
    DESTINATION lib/tmpfiles.d RENAME nashi-greeter.conf COMPONENT nashi-greeter)
