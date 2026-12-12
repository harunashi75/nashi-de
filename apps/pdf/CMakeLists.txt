qt_add_executable(nashi-pdf main.cpp)

qt_add_qml_module(nashi-pdf
    URI NashiPdf
    VERSION 1.0
    SOURCES
        pdffolder.h pdffolder.cpp
        pdfprinter.h pdfprinter.cpp
        pdfremote.h pdfremote.cpp
    QML_FILES
        qml/Main.qml
        qml/OrbitView.qml
        qml/PdfSidebar.qml
        qml/PdfOpenDialog.qml
        qml/PdfPrintDialog.qml
)

qt_add_resources(nashi-pdf "nashi_pdf_icon"
    PREFIX "/nashi/icons"
    BASE "."
    FILES org.nashi.PDF.svg
)

# Qt6::Pdf fournit le rendu ; le module QML QtQuick.Pdf est chargé à l'exécution
target_link_libraries(nashi-pdf PRIVATE
    nashi-kitplugin Qt6::Quick Qt6::QuickControls2 Qt6::Pdf Qt6::DBus
)

nashi_add_translations(nashi-pdf)

configure_file(org.nashi.PDF.desktop.in org.nashi.PDF.desktop @ONLY)
install(TARGETS nashi-pdf RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.nashi.PDF.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES org.nashi.PDF.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
