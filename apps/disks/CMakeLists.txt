# Le client UDisks2 (D-Bus) : disques, volumes, monter, formater,
# partitionner, éjecter. Servi au shell et à Lieux (apps/places) ; l'app
# Disques d'avant est dans old/apps/disks.

add_library(nashi-disks-core STATIC
    udisksclient.h
    udisksclient.cpp
)
target_include_directories(nashi-disks-core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-disks-core PUBLIC Qt6::Core Qt6::DBus)
