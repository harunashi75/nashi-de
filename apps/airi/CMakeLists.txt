# Moteur d'intentions, partagé avec la barre « Demande » du bureau
add_library(nashi-intents STATIC intents/intentengine.h intents/intentengine.cpp
    intents/learnedphrases.h intents/learnedphrases.cpp)
target_include_directories(nashi-intents PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/intents)
target_include_directories(nashi-intents PRIVATE ${PROJECT_SOURCE_DIR}/kit)
target_compile_features(nashi-intents PUBLIC cxx_std_20)
target_link_libraries(nashi-intents PUBLIC Qt6::Core)
# Un lexique par langue (intents/lexicon/<langue>.json) : en ajouter un
# suffit, sans code (docs/TRANSLATING.md)
file(GLOB NASHI_LEXICONS CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/intents/lexicon/*.json)
qt_add_resources(nashi-intents "nashi_intents"
    PREFIX "/nashi/intents"
    BASE intents
    FILES intents/fr.json intents/en.json ${NASHI_LEXICONS}
)

# Rappels, notés par Airi et affichés par le bureau
add_library(nashi-reminders STATIC reminders.h reminders.cpp)
target_include_directories(nashi-reminders PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-reminders PUBLIC Qt6::Core nashi-intents)

# Données et commandes d'Airi, partagées avec les tests
add_library(nashi-airi-logic STATIC airistore.h airistore.cpp assistant.h assistant.cpp airiservice.h airiservice.cpp voice.h voice.cpp)
target_include_directories(nashi-airi-logic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(nashi-airi-logic PUBLIC cxx_std_20)
target_link_libraries(nashi-airi-logic PUBLIC Qt6::Core Qt6::DBus nashi-intents nashi-reminders nashi-permissions)
# Ses réponses, un fichier par langue (voice/<langue>.json) : en ajouter
# un suffit (docs/TRANSLATING.md)
file(GLOB NASHI_VOICES CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/voice/*.json)
qt_add_resources(nashi-airi-logic "nashi_voice"
    PREFIX "/nashi/voice"
    BASE voice
    FILES ${NASHI_VOICES}
)

qt_add_executable(nashi-airi main.cpp coreclient.h coreclient.cpp)

qt_add_qml_module(nashi-airi
    URI NashiAiri
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/PastSheet.qml
)

qt_add_resources(nashi-airi "nashi_airi_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Airi.svg
)

target_link_libraries(nashi-airi PRIVATE
    nashi-airi-logic nashi-logic nashi-kit nashi-kitplugin Qt6::Quick Qt6::QuickControls2 Qt6::DBus
    KF6::ConfigCore KF6::Service KF6::KIOGui
)

# Seul le bureau lui confie des phrases : installé, ou dans ce build
target_compile_definitions(nashi-airi PRIVATE
    NASHI_DESKTOP_BIN="${CMAKE_INSTALL_FULL_BINDIR}/nashi-desktop"
    NASHI_DESKTOP_BUILD_BIN="$<TARGET_FILE:nashi-desktop>"
)

nashi_add_translations(nashi-airi nashi-airi-logic nashi-reminders nashi-intents)

configure_file(org.nashi.Airi.desktop.in org.nashi.Airi.desktop @ONLY)
# Démarrage à la demande, par D-Bus et systemd --user
configure_file(org.nashi.Airi.service.in org.nashi.Airi.service @ONLY)
configure_file(nashi-airi.service.in nashi-airi.service @ONLY)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Airi.service" DESTINATION ${CMAKE_INSTALL_DATADIR}/dbus-1/services)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/nashi-airi.service" DESTINATION lib/systemd/user)
install(TARGETS nashi-airi RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Airi.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Airi.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
