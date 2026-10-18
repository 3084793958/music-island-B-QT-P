#ifndef FFMPEG_VIDEO_ITEM_H
#define FFMPEG_VIDEO_ITEM_H

#include <QGraphicsObject>
#include <QImage>
#include <QSizeF>
#include <QPointF>
#include <QRectF>
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QWidget>
#include <QMutex>
#include <QTimer>

class Ffmpeg_Video_Item : public QGraphicsObject
{
    Q_OBJECT
public:
    explicit Ffmpeg_Video_Item(QGraphicsItem *parent = nullptr);
    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget = nullptr) override;

    QSizeF nativeSize() const;
    Qt::AspectRatioMode aspectRatioMode() const;
    void setAspectRatioMode(Qt::AspectRatioMode mode);
    QPointF offset() const;
    void setOffset(const QPointF &offset);
    QSizeF size() const;
    void setSize(const QSizeF &size);

    void resetForNewMedia();
    void setImageThreadSafe(QImage image);

public slots:
    void setImage(const QImage &image);

signals:
    void nativeSizeChanged(const QSizeF &size);

private slots:
    void refreshFromPending();

private:
    QImage m_image;
    QSizeF m_nativeSize = QSizeF(0, 0);
    QSizeF m_size = QSizeF(0, 0);
    QPointF m_offset = QPoint(0, 0);
    Qt::AspectRatioMode m_aspectRatioMode = Qt::KeepAspectRatio;
    bool m_sizeExplicitlySet = false;

    QMutex m_pendingImageMutex;
    QImage m_pendingImage;
    QTimer *m_refreshTimer = nullptr;
};

#endif // FFMPEG_VIDEO_ITEM_H
