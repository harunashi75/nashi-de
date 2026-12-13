# Le cœur des archives (zip, tar, 7z…) par libarchive : lister, extraire,
# créer. Lieux (apps/places) y entre comme dans un dossier ; l'interface de
# l'ancienne app Archives est dans old/apps/archive.

find_package(LibArchive REQUIRED)

add_library(nashi-archive-core STATIC
    archivebackend.h
    archivebackend.cpp
    archivesession.h
    archivesession.cpp
)
target_include_directories(nashi-archive-core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nashi-archive-core PUBLIC
    Qt6::Core Qt6::Qml Qt6::Concurrent LibArchive::LibArchive
)
