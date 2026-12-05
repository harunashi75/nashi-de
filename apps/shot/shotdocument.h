#pragma once

#include <QImage>
#include <QList>
#include <QObject>
#include <QtQml/qqmlregistration.h>

// La capture en cours : recadrage, annulation, copie et enregistrement
class ShotDocument : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QImage image READ image NOTIFY imageChanged)
    Q_PROPERTY(bool empty READ empty NOTIFY imageChanged)
    Q_PROPERTY(int imageWidth READ imageWidth NOTIFY imageChanged)
    Q_PROPERTY(int imageHeight READ imageHeight NOTIFY imageChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY imageChanged)
    Q_PROPERTY(bool saved READ saved NOTIFY savedChanged)

public:
    using QObject::QObject;

    QImage image() const { return m_images.isEmpty() ? QImage() : m_images.last(); }
    bool empty() const { return m_images.isEmpty(); }
    int imageWidth() const { return image().width(); }
    int imageHeight() const { return image().height(); }
    bool canUndo() const { return m_images.size() > 1; }
    bool saved() const { return m_saved; }

    // Nouvelle capture : l'historique repart de zéro
    void setImage(const QImage &image);
    // En pixels de l'image ; faux si la zone est vide
    Q_INVOKABLE bool crop(int x, int y, int width, int height);
    Q_INVOKABLE void undo();
    Q_INVOKABLE void copy() const;
    // Copie, puis émet « clipboardReleased » quand une autre copie la remplace
    Q_INVOKABLE void copyAndHold();
    // Écrit au chemin choisi (PNG par défaut, ou selon l'extension)
    Q_INVOKABLE bool saveAs(const QString &path);
    // Notification de bureau annonçant l'enregistrement
    Q_INVOKABLE void notify(const QString &title, const QString &body) const;
    // Enregistre un PNG sans écraser ; renvoie son chemin, ou "" si échec
    Q_INVOKABLE QString save();
    // Chemin proposé par « Enregistrer sous »
    Q_INVOKABLE QString suggestedPath() const;
    QString saveTo(const QString &folder, const QString &baseName);

signals:
    void imageChanged();
    void savedChanged();
    void clipboardReleased();

private:
    void setSaved(bool saved);

    QList<QImage> m_images;
    bool m_saved = false;
};
