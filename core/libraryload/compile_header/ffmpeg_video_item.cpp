#include "ffmpeg_video_item.h"

Ffmpeg_Video_Item::Ffmpeg_Video_Item(QGraphicsItem *parent)
    : QGraphicsObject(parent)
{
    m_refreshTimer = new QTimer(this);
    m_refreshTimer->setInterval(16);   // ~60Hz
    connect(m_refreshTimer, &QTimer::timeout, this, &Ffmpeg_Video_Item::refreshFromPending);
    m_refreshTimer->start();
}
QRectF Ffmpeg_Video_Item::boundingRect() const
{
    return QRectF(m_offset, m_size);
}
void Ffmpeg_Video_Item::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    (void) option;
    (void) widget;

    if (m_image.isNull())
    {
        return;
    }

    QSizeF effSize = m_size;
    if (effSize.width() <= 0.0 || effSize.height() <= 0.0)
    {
        effSize = m_nativeSize;
    }
    if (effSize.width() <= 0.0 || effSize.height() <= 0.0)
    {
        effSize = QSizeF(m_image.size());
    }

    QRectF box(m_offset, effSize);
    QRectF target = box;
    if (m_aspectRatioMode == Qt::KeepAspectRatio)
    {
        QSizeF scaled = m_image.size();
        scaled.scale(box.size(), Qt::KeepAspectRatio);
        target.setSize(scaled);
        target.moveCenter(box.center());
    }
    painter->drawImage(target, m_image);
}
QSizeF Ffmpeg_Video_Item::nativeSize() const
{
    return m_nativeSize;
}
Qt::AspectRatioMode Ffmpeg_Video_Item::aspectRatioMode() const
{
    return m_aspectRatioMode;
}
void Ffmpeg_Video_Item::setAspectRatioMode(Qt::AspectRatioMode mode)
{
    if (m_aspectRatioMode == mode)
    {
        return;
    }
    m_aspectRatioMode = mode;
    update();
}
QPointF Ffmpeg_Video_Item::offset() const
{
    return m_offset;
}
void Ffmpeg_Video_Item::setOffset(const QPointF &offset)
{
    if (m_offset == offset)
    {
        return;
    }
    prepareGeometryChange();
    m_offset = offset;
    update();
}
QSizeF Ffmpeg_Video_Item::size() const
{
    return m_size;
}
void Ffmpeg_Video_Item::setSize(const QSizeF &size)
{
    if (m_size == size && m_sizeExplicitlySet)
    {
        return;
    }
    prepareGeometryChange();
    m_size = size;
    m_sizeExplicitlySet = true;
    update();
}
void Ffmpeg_Video_Item::resetForNewMedia()
{
    prepareGeometryChange();
    m_image = QImage();
    m_nativeSize = QSizeF(0, 0);
    m_size = QSizeF(0, 0);
    m_sizeExplicitlySet = false;

    {
        QMutexLocker locker(&m_pendingImageMutex);
        m_pendingImage = QImage();
    }

    update();
}
void Ffmpeg_Video_Item::setImageThreadSafe(QImage image)
{
    QMutexLocker locker(&m_pendingImageMutex);
    m_pendingImage = std::move(image);
}
void Ffmpeg_Video_Item::refreshFromPending()
{
    QImage img;
    {
        QMutexLocker locker(&m_pendingImageMutex);
        if (m_pendingImage.isNull())
        {
            return;
        }
        img = std::move(m_pendingImage);
        m_pendingImage = QImage();
    }
    setImage(img);
}
void Ffmpeg_Video_Item::setImage(const QImage &image)
{
    m_image = image;

    QSizeF native = QSizeF(image.size());
    if (native != m_nativeSize)
    {
        m_nativeSize = native;
        emit nativeSizeChanged(m_nativeSize);
    }

    if (!m_sizeExplicitlySet || m_size.width() <= 0.0 || m_size.height() <= 0.0)
    {
        if (native != m_size)
        {
            prepareGeometryChange();
            m_size = native;
        }
    }

    update();
}
