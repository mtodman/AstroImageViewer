#pragma once

#include <QMainWindow>
#include "ImageData.h"
#include "ImageProcessor.h"

class ImageView;
class HeaderPanel;
class AdjustPanel;
class QLabel;
class QTimer;
class QDockWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    void openFile(const QString &path);

private slots:
    void onOpenTriggered();
    void onZoomIn();
    void onZoomOut();
    void onZoomFit();
    void onZoomActual();
    void onParamsChanged(const StretchParams &params);
    void onAutoStretchRequested();
    void onPixelHovered(int x, int y, bool valid);
    void onZoomChanged(double zoom);
    void refreshRender();

private:
    void buildUi();
    void buildMenusAndToolbar();
    void updateWindowTitleForImage();

    ImageView *m_imageView;
    HeaderPanel *m_headerPanel;
    AdjustPanel *m_adjustPanel;
    QDockWidget *m_headerDock;
    QDockWidget *m_adjustDock;

    QLabel *m_statusDims;
    QLabel *m_statusPixel;
    QLabel *m_statusZoom;

    ImageData m_image;
    ImageStats m_stats;
    QTimer *m_renderDebounce;
};
