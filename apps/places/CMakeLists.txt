# Lieux (design/calme/apps.html) : dossiers, archives, clés et disques, tous
# des lieux. Réunit Fichiers, Archives, Disques et Clé USB ; leurs cœurs
# (libs/archive, libs/disks, libs/usb) restent des bibliothèques.

find_package(KF6Solid REQUIRED)
find_package(KF6Config REQUIRED)
find_package(KF6Service REQUIRED)

qt_add_executable(nashi-places main.cpp)

qt_add_qml_module(nashi-places
    URI NashiPlaces
    VERSION 1.0
    SOURCES
        placewords.h placewords.cpp
        placelogic.h placelogic.cpp
        directorymodel.h directorymodel.cpp
        filelocation.h
        fileactions.h fileactions.cpp
        filedevices.cpp filetransfers.cpp fileactions_p.h
        fileconflicts.h fileconflicts.cpp
        filethumbnail.h filethumbnail.cpp
        fileproperties.h fileproperties.cpp
    QML_FILES
        qml/Main.qml
        qml/PlaceRow.qml
        qml/HomeView.qml
        qml/ShelfView.qml
        qml/ShelfItem.qml
        qml/PlaceTrail.qml
        qml/PlacesMenu.qml
        qml/ThingMenu.qml
        qml/ArchiveJobs.qml
        qml/NameDialog.qml
        qml/GoDialog.qml
        qml/ServerDialog.qml
        qml/ArchivePasswordDialog.qml
        qml/DeleteDialog.qml
        qml/EmptyTrashDialog.qml
        qml/TransfersDialog.qml
        qml/PropertiesDialog.qml
        qml/OpenWithDialog.qml
        qml/ConflictDialog.qml
        qml/DiskSheet.qml
        qml/DriveView.qml
        qml/VolumeBar.qml
        qml/VolumeDetails.qml
        qml/FormatDialog.qml
        qml/PartitionDialog.qml
        qml/TextDialog.qml
        qml/ConfirmDialog.qml
        qml/KeySheet.qml
        qml/WritePage.qml
        qml/FormatPage.qml
        qml/TargetPicker.qml
)

qt_add_resources(nashi-places "nashi_places_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.Places.svg
)

target_link_libraries(nashi-places PRIVATE
    nashi-archive-core nashi-disks-core nashi-usb-core nashi-kitplugin
    Qt6::Quick Qt6::QuickControls2 Qt6::Widgets Qt6::DBus Qt6::Concurrent
    KF6::KIOCore KF6::KIOGui KF6::KIOWidgets KF6::Solid KF6::ConfigCore KF6::Service KF6::CoreAddons
)
target_compile_definitions(nashi-places PRIVATE
    NASHI_TERMINAL_BIN="${CMAKE_INSTALL_FULL_BINDIR}/nashi-terminal"
)

# Les messages des cœurs (archives, UDisks, clé) avec ceux de Lieux
nashi_add_translations(nashi-places nashi-archive-core nashi-disks-core nashi-usb-core)

configure_file(org.nashi.Places.desktop.in org.nashi.Places.desktop @ONLY)
install(TARGETS nashi-places RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.Places.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.Places.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
