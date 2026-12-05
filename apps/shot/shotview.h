#pragma once

#include <QImage>
#include <QPainter>
#include <QQuickPaintedItem>
#include <QtQml/qqmlregistration.h>

// Affiche la capture à la taille de l'élément
class ShotView : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QImage image READ image WRITE setImage NOTIFY imageChanged)

public:
    using QQuickPaintedItem::QQuickPaintedItem;

    QImage image() const { return m_image; }
    void setImage(const QImage &image)
    {
        m_image = image;
        update();
        emit imageChanged();
    }

    void paint(QPainter *painter) override
    {
        painter->setRenderHint(QPainter::SmoothPixmapTransform);
        painter->drawImage(boundingRect(), m_image);
    }

signals:
    void imageChanged();

private:
    QImage m_image;
};
