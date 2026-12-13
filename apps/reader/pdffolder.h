#pragma once

#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Contenu d'un dossier pour le sélecteur de Nashi PDF. Remplace
// FolderListModel de Qt, qui voit vides les dossiers contenant « # ».
class PdfFolder : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    using QObject::QObject;

    // Dossiers puis PDF, sans les fichiers cachés, filtrés par nom
    Q_INVOKABLE static QVariantList entries(const QUrl &folder, const QString &filter);
    Q_INVOKABLE static QString path(const QUrl &folder);
    Q_INVOKABLE static QUrl parentFolder(const QUrl &folder);
};
