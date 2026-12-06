# Style Qt « Nashi » (QStyle sur la base de Fusion) pour les applications
# Qt Widgets et Kirigami tierces, à la place de Breeze. Chargé par Qt
# depuis plugins/styles ; la session l'ajoute à QT_PLUGIN_PATH.

qt_add_plugin(nashistyle
    CLASS_NAME NashiStylePlugin
    PLUGIN_TYPE styles
)

target_sources(nashistyle PRIVATE
    nashistyle.h
    nashistyle.cpp
    nashistyleplugin.cpp
)

target_link_libraries(nashistyle PRIVATE Qt6::Widgets)

# Dans le dossier de compilation : build/plugins/styles, pour les tests
set_target_properties(nashistyle PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/plugins/styles"
)

install(TARGETS nashistyle
    LIBRARY DESTINATION "${NASHI_QT_PLUGIN_DIR}/styles"
)
