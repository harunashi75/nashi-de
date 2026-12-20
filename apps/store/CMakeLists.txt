# Store (design/calme/logiciels.html) : les logiciels de Flathub et d'Arch.
# Le Nashi Store de la maquette 1.3.5, repensé en Calme.

# Ce qui se décide sur du texte : partagé avec l'assistant root et les tests
add_library(nashi-store-logic STATIC storelogic.h storelogic.cpp)
target_include_directories(nashi-store-logic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-store-logic PUBLIC Qt6::Core)

# Le catalogue et les deux sources
add_library(nashi-store-core STATIC
    catalog.h catalog.cpp
    flatpakbackend.h flatpakbackend.cpp
    pacmanbackend.h pacmanbackend.cpp
    store.h store.cpp
)
target_include_directories(nashi-store-core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(nashi-store-core PUBLIC
    nashi-store-logic Qt6::Core Qt6::Qml AppStreamQt PkgConfig::FLATPAK
    KF6::KIOGui KF6::Service KF6::CoreAddons
)
target_compile_definitions(nashi-store-core PRIVATE
    NASHI_STORE_PACMAN="${CMAKE_INSTALL_FULL_LIBEXECDIR}/nashi-store-pacman"
)
set_target_properties(nashi-store-core PROPERTIES AUTOMOC ON)

# Installer et retirer des paquets d'Arch, en root (pkexec)
add_executable(nashi-store-pacman pacman-main.cpp)
target_link_libraries(nashi-store-pacman PRIVATE nashi-store-logic)

configure_file(org.nashi.store.policy.in org.nashi.store.policy @ONLY)
install(TARGETS nashi-store-pacman RUNTIME DESTINATION ${CMAKE_INSTALL_LIBEXECDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.store.policy"
    DESTINATION ${CMAKE_INSTALL_DATADIR}/polkit-1/actions)
