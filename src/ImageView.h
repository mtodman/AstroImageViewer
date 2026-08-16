#pragma once

#include <QGraphicsView>

class QGraphicsScene;
class QGraphicsPixmapItem;

// Pan/zoom capable image display widget, backed by QGraphicsView.
class ImageView : public QGraphicsView {
    Q_OBJECT

public:
    explicit ImageView(QWidget *parent = nullptr);

    void setImage(const QImage &image);
    void clear();

    double currentZoom() const { return m_zoom; }

public slots:
    void zoomIn();
    void zoomOut();
    void zoomToFit();
    void zoomActualSize();

signals:
    // Emitted as the mouse moves over the image. (x, y) are in *displayed*
    // image pixel coordinates (origin top-left), valid=false when the
    // cursor is outside the image bounds.
    void pixelHovered(int x, int y, bool valid);
    void zoomChanged(double zoomFactor);

protected:
    void wheelEvent(QWheelEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void applyZoom(double factor);
    void setZoomAbsolute(double zoom);

    QGraphicsScene *m_scene;
    QGraphicsPixmapItem *m_pixmapItem;
    double m_zoom = 1.0;
    bool m_hasImage = false;
    bool m_fitMode = true;
};
