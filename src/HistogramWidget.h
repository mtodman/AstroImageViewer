#pragma once

#include <QWidget>
#include <QVector>

// Simple read-only histogram display (log-scaled bar chart) with markers
// for the current black/white stretch points.
class HistogramWidget : public QWidget {
    Q_OBJECT

public:
    explicit HistogramWidget(QWidget *parent = nullptr);

    void setHistogram(const QVector<int> &bins);
    void setStretchMarkers(double blackFrac, double whiteFrac);

    QSize sizeHint() const override { return QSize(200, 90); }
    QSize minimumSizeHint() const override { return QSize(120, 60); }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVector<int> m_bins;
    double m_black = 0.0;
    double m_white = 1.0;
};
