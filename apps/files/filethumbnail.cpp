#include "filethumbnail.h"

#include <QPainter>

FileThumbnail::FileThumbnail(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
}

QImage FileThumbnail::image() const { return m_image; }
bool FileThumbnail::hasImage() const { return !m_image.isNull(); }

void FileThumbnail::setImage(const QImage &image)
{
    if (image.cacheKey() == m_image.cacheKey())
        return;
    m_image = image;
    update();
    emit imageChanged();
}

void FileThumbnail::paint(QPainter *painter)
{
    if (!hasImage())
        return;
    const QSizeF size = QSizeF(m_image.size()).scaled(boundingRect().size(), Qt::KeepAspectRatio);
    const QRectF target(QPointF((width() - size.width()) / 2, (height() - size.height()) / 2), size);
    painter->setRenderHint(QPainter::SmoothPixmapTransform);
    painter->drawImage(target, m_image);
}
