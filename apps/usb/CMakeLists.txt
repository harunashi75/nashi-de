# Écrire une image (ISO…) sur une clé, ou formater une clé. L'écriture passe
# par UDisks (OpenDevice) : pas besoin d'être root, polkit demande l'accord à
# l'agent de la session. Lieux (apps/places) s'en sert pour « grave une
# image » et « formate » ; l'app Clé USB d'avant est dans old/apps/usb.

add_library(nashi-usb-core STATIC
    imageio.h
    imageio.cpp
    usbsession.h
    usbsession.cpp
)
target_include_directories(nashi-usb-core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-usb-core PUBLIC nashi-disks-core Qt6::Core Qt6::Concurrent)
