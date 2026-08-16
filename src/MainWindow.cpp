#include "MainWindow.h"
#include "ImageView.h"
#include "HeaderPanel.h"
#include "AdjustPanel.h"
#include "FitsReader.h"
#include "XisfReader.h"

#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QDockWidget>
#include <QLabel>
#include <QFileDialog>
#include <QMessageBox>
#include <QTimer>
#include <QFileInfo>
#include <QApplication>
#include <algorithm>
#include <utility>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    buildUi();
    buildMenusAndToolbar();

    m_renderDebounce = new QTimer(this);
    m_renderDebounce->setSingleShot(true);
    m_renderDebounce->setInterval(80);
    connect(m_renderDebounce, &QTimer::timeout, this, &MainWindow::refreshRender);

    setWindowTitle(tr("AstroImageViewer"));
    resize(1400, 900);
    statusBar()->showMessage(tr("Open a FITS or XISF file to begin."));
}

void MainWindow::buildUi()
{
    m_imageView = new ImageView(this);
    setCentralWidget(m_imageView);
    connect(m_imageView, &ImageView::pixelHovered, this, &MainWindow::onPixelHovered);
    connect(m_imageView, &ImageView::zoomChanged, this, &MainWindow::onZoomChanged);

    m_headerPanel = new HeaderPanel(this);
    m_headerDock = new QDockWidget(tr("Header / Metadata"), this);
    m_headerDock->setWidget(m_headerPanel);
    m_headerDock->setObjectName("HeaderDock");
    addDockWidget(Qt::RightDockWidgetArea, m_headerDock);

    m_adjustPanel = new AdjustPanel(this);
    m_adjustDock = new QDockWidget(tr("Adjustments"), this);
    m_adjustDock->setWidget(m_adjustPanel);
    m_adjustDock->setObjectName("AdjustDock");
    addDockWidget(Qt::LeftDockWidgetArea, m_adjustDock);
    connect(m_adjustPanel, &AdjustPanel::paramsChanged, this, &MainWindow::onParamsChanged);
    connect(m_adjustPanel, &AdjustPanel::autoStretchRequested, this, &MainWindow::onAutoStretchRequested);

    m_statusDims = new QLabel(this);
    m_statusPixel = new QLabel(this);
    m_statusZoom = new QLabel(this);
    statusBar()->addPermanentWidget(m_statusDims);
    statusBar()->addPermanentWidget(m_statusPixel, 1);
    statusBar()->addPermanentWidget(m_statusZoom);
}

void MainWindow::buildMenusAndToolbar()
{
    auto *fileMenu = menuBar()->addMenu(tr("&File"));
    QAction *openAction = fileMenu->addAction(tr("&Open..."), this, &MainWindow::onOpenTriggered);
    openAction->setShortcut(QKeySequence::Open);
    fileMenu->addSeparator();
    QAction *quitAction = fileMenu->addAction(tr("&Quit"), qApp, &QApplication::quit);
    quitAction->setShortcut(QKeySequence::Quit);

    auto *viewMenu = menuBar()->addMenu(tr("&View"));
    QAction *zoomInAction = viewMenu->addAction(tr("Zoom In"), this, &MainWindow::onZoomIn);
    zoomInAction->setShortcut(QKeySequence::ZoomIn);
    QAction *zoomOutAction = viewMenu->addAction(tr("Zoom Out"), this, &MainWindow::onZoomOut);
    zoomOutAction->setShortcut(QKeySequence::ZoomOut);
    QAction *zoomFitAction = viewMenu->addAction(tr("Fit to Window"), this, &MainWindow::onZoomFit);
    zoomFitAction->setShortcut(QKeySequence(Qt::Key_F));
    QAction *zoomActualAction = viewMenu->addAction(tr("Actual Size (100%)"), this, &MainWindow::onZoomActual);
    zoomActualAction->setShortcut(QKeySequence(Qt::Key_1));
    viewMenu->addSeparator();
    viewMenu->addAction(m_headerDock->toggleViewAction());
    viewMenu->addAction(m_adjustDock->toggleViewAction());

    auto *toolbar = addToolBar(tr("Main"));
    toolbar->setObjectName("MainToolbar");
    toolbar->addAction(openAction);
    toolbar->addSeparator();
    toolbar->addAction(zoomInAction);
    toolbar->addAction(zoomOutAction);
    toolbar->addAction(zoomFitAction);
    toolbar->addAction(zoomActualAction);
}

void MainWindow::onOpenTriggered()
{
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Open Astronomical Image"), QString(),
        tr("Astronomical Images (*.fits *.fit *.fts *.xisf);;"
           "FITS Files (*.fits *.fit *.fts);;"
           "XISF Files (*.xisf);;"
           "All Files (*)"));
    if (!path.isEmpty())
        openFile(path);
}

void MainWindow::openFile(const QString &path)
{
    ImageData loaded;
    QString error;
    const QString suffix = QFileInfo(path).suffix().toLower();

    bool ok = false;
    if (suffix == QLatin1String("xisf")) {
        ok = XisfReader::load(path, loaded, error);
    } else {
        // Default to FITS for .fits/.fit/.fts and anything unrecognized.
        ok = FitsReader::load(path, loaded, error);
    }

    if (!ok) {
        QMessageBox::warning(this, tr("Failed to Open File"),
                              tr("Could not load \"%1\":\n%2").arg(QFileInfo(path).fileName(), error));
        return;
    }

    m_image = std::move(loaded);
    m_stats = ImageProcessor::computeStats(m_image);

    m_headerPanel->setImage(m_image);

    StretchParams autoParams = ImageProcessor::computeAutoStretch(m_image, m_stats);
    m_adjustPanel->applyAutoStretch(autoParams); // triggers paramsChanged -> render

    updateWindowTitleForImage();

    const QString channelsDesc = m_image.channels == 1 ? tr("Mono") : tr("RGB");
    m_statusDims->setText(tr("%1 x %2  %3  %4")
                               .arg(m_image.width)
                               .arg(m_image.height)
                               .arg(channelsDesc)
                               .arg(m_image.bitDepthDescription));

    statusBar()->showMessage(tr("Loaded %1").arg(QFileInfo(path).fileName()), 4000);
}

void MainWindow::updateWindowTitleForImage()
{
    setWindowTitle(tr("%1 — AstroImageViewer").arg(QFileInfo(m_image.sourcePath).fileName()));
}

void MainWindow::onParamsChanged(const StretchParams &)
{
    m_renderDebounce->start();
}

void MainWindow::onAutoStretchRequested()
{
    if (!m_image.isValid())
        return;
    StretchParams autoParams = ImageProcessor::computeAutoStretch(m_image, m_stats);
    m_adjustPanel->applyAutoStretch(autoParams);
}

void MainWindow::refreshRender()
{
    if (!m_image.isValid())
        return;
    const StretchParams params = m_adjustPanel->params();
    QImage img = ImageProcessor::renderToQImage(m_image, params);
    m_imageView->setImage(img);

    QVector<int> hist = ImageProcessor::computeHistogram(m_image, params);
    m_adjustPanel->updateHistogram(hist);
}

void MainWindow::onZoomIn() { m_imageView->zoomIn(); }
void MainWindow::onZoomOut() { m_imageView->zoomOut(); }
void MainWindow::onZoomFit() { m_imageView->zoomToFit(); }
void MainWindow::onZoomActual() { m_imageView->zoomActualSize(); }

void MainWindow::onZoomChanged(double zoom)
{
    m_statusZoom->setText(tr("Zoom: %1%").arg(QString::number(zoom * 100.0, 'f', 0)));
}

void MainWindow::onPixelHovered(int x, int y, bool valid)
{
    if (!valid || !m_image.isValid()) {
        m_statusPixel->setText(QString());
        return;
    }

    // Displayed image is vertically mirrored relative to the raw buffer
    // (FITS/XISF row 0 is the bottom of the image).
    const int rawY = m_image.height - 1 - y;
    if (x < 0 || x >= m_image.width || rawY < 0 || rawY >= m_image.height) {
        m_statusPixel->setText(QString());
        return;
    }

    if (m_image.channels == 1) {
        const float v = m_image.channelData(0)[rawY * m_image.width + x];
        m_statusPixel->setText(tr("x=%1  y=%2  value=%3").arg(x).arg(y).arg(v, 0, 'f', 3));
    } else {
        const float r = m_image.channelData(0)[rawY * m_image.width + x];
        const float g = m_image.channelData(std::min(1, m_image.channels - 1))[rawY * m_image.width + x];
        const float b = m_image.channelData(std::min(2, m_image.channels - 1))[rawY * m_image.width + x];
        m_statusPixel->setText(tr("x=%1  y=%2  R=%3 G=%4 B=%5")
                                    .arg(x).arg(y)
                                    .arg(r, 0, 'f', 3).arg(g, 0, 'f', 3).arg(b, 0, 'f', 3));
    }
}
