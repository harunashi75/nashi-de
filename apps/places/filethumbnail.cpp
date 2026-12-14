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
    // Recadrée au centre : toutes les vignettes ont la même forme
    const QSizeF part = boundingRect().size().scaled(m_image.size(), Qt::KeepAspectRatio);
    const QRectF source(QPointF((m_image.width() - part.width()) / 2, (m_image.height() - part.height()) / 2), part);
    painter->setRenderHint(QPainter::SmoothPixmapTransform);
    painter->drawImage(boundingRect(), m_image, source);
}
