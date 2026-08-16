#pragma once

#include <QWidget>
#include "ImageProcessor.h"

class QComboBox;
class QSlider;
class QLabel;
class QCheckBox;
class QPushButton;
class HistogramWidget;

// Dockable panel with all image-adjustment controls: stretch mode,
// black/white point, gamma, brightness, contrast, invert, plus a live
// histogram.
class AdjustPanel : public QWidget {
    Q_OBJECT

public:
    explicit AdjustPanel(QWidget *parent = nullptr);

    void clear();

    void updateHistogram(const QVector<int> &bins);

    const StretchParams &params() const { return m_params; }

signals:
    void paramsChanged(const StretchParams &params);
    void autoStretchRequested();

public slots:
    // Replaces the current params (e.g. a freshly computed auto-stretch)
    // and updates the controls to match, emitting paramsChanged().
    void applyAutoStretch(const StretchParams &autoParams);

private:
    void buildUi();
    void emitChanged();
    void syncSlidersFromParams();

    StretchParams m_params;
    bool m_updating = false;

    QComboBox *m_modeCombo;
    QSlider *m_blackSlider;
    QSlider *m_whiteSlider;
    QSlider *m_gammaSlider;
    QSlider *m_brightnessSlider;
    QSlider *m_contrastSlider;
    QCheckBox *m_invertCheck;
    QPushButton *m_autoButton;
    QPushButton *m_resetButton;
    QLabel *m_blackLabel;
    QLabel *m_whiteLabel;
    QLabel *m_gammaLabel;
    QLabel *m_brightnessLabel;
    QLabel *m_contrastLabel;
    HistogramWidget *m_histogram;
};
