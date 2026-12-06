# Calcul et historique, partagés avec les tests
add_library(nashi-calculator-logic STATIC calculator.h calculator.cpp)
target_include_directories(nashi-calculator-logic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-calculator-logic PUBLIC Qt6::Core)

qt_add_executable(nashi-calculator main.cpp)

qt_add_qml_module(nashi-calculator
    URI NashiCalculator
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/CalcKey.qml
)

qt_add_resources(nashi-calculator "nashi_calculator_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Calculator.svg
)

target_link_libraries(nashi-calculator PRIVATE
    nashi-calculator-logic nashi-kit nashi-kitplugin Qt6::Quick Qt6::QuickControls2
)

# Catalogue anglais, embarqué sous :/i18n (chargé par Nashi::loadTranslations).
# SOURCE_TARGETS : la logique (calculator.cpp) est dans une autre cible.
qt_add_translations(nashi-calculator
    SOURCE_TARGETS nashi-calculator nashi-calculator-logic
    TS_FILE_BASE nashi-calculator
    TS_FILE_DIR i18n
    RESOURCE_PREFIX /i18n
)

configure_file(org.nashi.Calculator.desktop.in org.nashi.Calculator.desktop @ONLY)
install(TARGETS nashi-calculator RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Calculator.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Calculator.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
