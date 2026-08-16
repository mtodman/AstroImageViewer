#include "ImageView.h"

#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QWheelEvent>
#include <QScrollBar>
#include <algorithm>
#include <cmath>

ImageView::ImageView(QWidget *parent)
    : QGraphicsView(parent)
    , m_scene(new QGraphicsScene(this))
{
    setScene(m_scene);
    m_pixmapItem = m_scene->addPixmap(QPixmap());

    setDragMode(QGraphicsView::ScrollHandDrag);
    setRenderHint(QPainter::SmoothPixmapTransform, false);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setBackgroundBrush(QBrush(QColor(30, 30, 30)));
    setMouseTracking(true);
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
}

void ImageView::setImage(const QImage &image)
{
    m_pixmapItem->setPixmap(QPixmap::fromImage(image));
    m_scene->setSceneRect(image.rect());
    m_hasImage = !image.isNull();
    if (m_hasImage && m_fitMode)
        zoomToFit();
}

void ImageView::clear()
{
    m_pixmapItem->setPixmap(QPixmap());
    m_scene->setSceneRect(QRectF());
    m_hasImage = false;
}

void ImageView::setZoomAbsolute(double zoom)
{
    zoom = std::clamp(zoom, 0.01, 32.0);
    QTransform t;
    t.scale(zoom, zoom);
    setTransform(t);
    m_zoom = zoom;
    emit zoomChanged(m_zoom);
}

void ImageView::applyZoom(double factor)
{
    m_fitMode = false;
    setZoomAbsolute(m_zoom * factor);
}

void ImageView::zoomIn() { applyZoom(1.25); }
void ImageView::zoomOut() { applyZoom(0.8); }

void ImageView::zoomActualSize()
{
    m_fitMode = false;
    setZoomAbsolute(1.0);
}

void ImageView::zoomToFit()
{
    if (!m_hasImage)
        return;
    m_fitMode = true;
    fitInView(m_pixmapItem, Qt::KeepAspectRatio);
    m_zoom = transform().m11();
    emit zoomChanged(m_zoom);
}

void ImageView::wheelEvent(QWheelEvent *event)
{
    if (!m_hasImage) {
        QGraphicsView::wheelEvent(event);
        return;
    }
    const double factor = event->angleDelta().y() > 0 ? 1.15 : (1.0 / 1.15);
    applyZoom(factor);
    event->accept();
}

void ImageView::mouseMoveEvent(QMouseEvent *event)
{
    QGraphicsView::mouseMoveEvent(event);
    if (!m_hasImage) {
        emit pixelHovered(0, 0, false);
        return;
    }
    QPointF scenePos = mapToScene(event->pos());
    QRectF bounds = m_scene->sceneRect();
    if (bounds.contains(scenePos)) {
        emit pixelHovered(static_cast<int>(scenePos.x()), static_cast<int>(scenePos.y()), true);
    } else {
        emit pixelHovered(0, 0, false);
    }
}

void ImageView::leaveEvent(QEvent *event)
{
    QGraphicsView::leaveEvent(event);
    emit pixelHovered(0, 0, false);
}

void ImageView::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    if (m_hasImage && m_fitMode) {
        fitInView(m_pixmapItem, Qt::KeepAspectRatio);
        m_zoom = transform().m11();
        emit zoomChanged(m_zoom);
    }
}
