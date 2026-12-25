# Nashi Corners : un effet KWin en C++ (les coins des applications tierces).
# Lié à la version de KWin pour laquelle il est compilé : après une mise à
# jour de KWin, il faut le recompiler (comme tout effet C++ hors de KWin).
add_library(nashi-corners MODULE corners.h corners.cpp main.cpp)
set_target_properties(nashi-corners PROPERTIES PREFIX "")
# Les accents de Nashi (accents.h), sans se lier au kit
target_include_directories(nashi-corners PRIVATE "${PROJECT_SOURCE_DIR}/kit")
target_link_libraries(nashi-corners PRIVATE KWin::kwin Qt6::Core Qt6::Gui)
# KWin les cherche dans kwin/effects/plugins des dossiers de plugins de Qt ;
# sous /usr/local, la session ajoute le sien à QT_PLUGIN_PATH
# Dans le dossier de compilation : build/plugins/kwin/effects/plugins, pour
# l'essayer dans un KWin imbriqué (QT_PLUGIN_PATH=build/plugins)
set_target_properties(nashi-corners PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/plugins/kwin/effects/plugins")
set_property(TARGET nashi-corners APPEND PROPERTY AUTOMOC_MACRO_NAMES KWIN_EFFECT_FACTORY_SUPPORTED)
install(TARGETS nashi-corners LIBRARY DESTINATION "${NASHI_QT_PLUGIN_DIR}/kwin/effects/plugins")
