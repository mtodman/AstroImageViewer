#include "HistogramWidget.h"

#include <QPainter>
#include <cmath>
#include <algorithm>

HistogramWidget::HistogramWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(70);
}

void HistogramWidget::setHistogram(const QVector<int> &bins)
{
    m_bins = bins;
    update();
}

void HistogramWidget::setStretchMarkers(double blackFrac, double whiteFrac)
{
    m_black = blackFrac;
    m_white = whiteFrac;
    update();
}

void HistogramWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), QColor(20, 20, 20));

    if (m_bins.isEmpty()) {
        p.setPen(QColor(120, 120, 120));
        p.drawText(rect(), Qt::AlignCenter, tr("No histogram"));
        return;
    }

    int maxCount = *std::max_element(m_bins.begin(), m_bins.end());
    if (maxCount <= 0)
        maxCount = 1;
    const double logMax = std::log1p(static_cast<double>(maxCount));

    const int w = width();
    const int h = height();
    const double binWidth = static_cast<double>(w) / m_bins.size();

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(140, 180, 220));
    for (int i = 0; i < m_bins.size(); ++i) {
        double logCount = std::log1p(static_cast<double>(m_bins[i]));
        double barHeight = (logCount / logMax) * (h - 4);
        QRectF bar(i * binWidth, h - barHeight, std::max(1.0, binWidth), barHeight);
        p.drawRect(bar);
    }

    p.setPen(QPen(QColor(220, 80, 80), 1));
    p.drawLine(QPointF(m_black * w, 0), QPointF(m_black * w, h));
    p.setPen(QPen(QColor(80, 220, 120), 1));
    p.drawLine(QPointF(m_white * w, 0), QPointF(m_white * w, h));
}
