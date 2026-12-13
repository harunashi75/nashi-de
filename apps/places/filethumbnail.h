#pragma once

#include <QImage>
#include <QQuickPaintedItem>
#include <QtQml/qqmlregistration.h>

class FileThumbnail : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QImage image READ image WRITE setImage NOTIFY imageChanged)
    Q_PROPERTY(bool hasImage READ hasImage NOTIFY imageChanged)

public:
    explicit FileThumbnail(QQuickItem *parent = nullptr);

    QImage image() const;
    void setImage(const QImage &image);
    bool hasImage() const;
    void paint(QPainter *painter) override;

signals:
    void imageChanged();

private:
    QImage m_image;
};
