#include "ImageProcessor.h"
#include "ImageData.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

// Midtones Transfer Function: maps x in [0,1] through a curve balanced at
// midpoint m (m=0.5 is a no-op / identity line). Standard non-linear
// display stretch used throughout astrophotography tools.
double mtf(double m, double x)
{
    if (x <= 0.0) return 0.0;
    if (x >= 1.0) return 1.0;
    if (m <= 0.0) return 1.0;
    if (m >= 1.0) return 0.0;
    if (std::abs(x - m) < 1e-12) return 0.5;
    return ((m - 1.0) * x) / (((2.0 * m - 1.0) * x) - m);
}

// Inverse of mtf(): finds m such that mtf(m, x0) == y0.
double solveMidtoneForTarget(double x0, double y0)
{
    x0 = std::clamp(x0, 1e-6, 1.0 - 1e-6);
    y0 = std::clamp(y0, 1e-6, 1.0 - 1e-6);
    const double denom = (2.0 * x0 * y0) - y0 - x0;
    if (std::abs(denom) < 1e-12)
        return 0.5;
    double m = (x0 * (y0 - 1.0)) / denom;
    return std::clamp(m, 0.02, 0.98);
}

double clamp01(double v)
{
    return std::clamp(v, 0.0, 1.0);
}

// Applies the full stretch pipeline to a single normalized-to-[0,1] sample.
double applyStretch(double norm, const StretchParams &p)
{
    double t = p.whitePoint > p.blackPoint
                   ? (norm - p.blackPoint) / (p.whitePoint - p.blackPoint)
                   : 0.0;
    t = clamp01(t);

    double s = t;
    switch (p.mode) {
    case StretchMode::Linear:
        s = t;
        break;
    case StretchMode::Auto:
        s = mtf(p.midtone, t);
        break;
    case StretchMode::Logarithmic: {
        constexpr double kA = 1000.0;
        s = std::log1p(t * kA) / std::log1p(kA);
        break;
    }
    case StretchMode::SquareRoot:
        s = std::sqrt(t);
        break;
    case StretchMode::AsinH: {
        constexpr double kA = 10.0;
        s = std::asinh(t * kA) / std::asinh(kA);
        break;
    }
    }

    if (p.gamma > 0.0 && std::abs(p.gamma - 1.0) > 1e-6)
        s = std::pow(clamp01(s), 1.0 / p.gamma);

    if (std::abs(p.contrast) > 1e-6) {
        const double factor = std::pow(4.0, p.contrast);
        s = (s - 0.5) * factor + 0.5;
    }

    if (std::abs(p.brightness) > 1e-6)
        s += p.brightness;

    s = clamp01(s);
    if (p.invert)
        s = 1.0 - s;

    return s;
}

} // namespace

ImageStats ImageProcessor::computeStats(const ImageData &image)
{
    ImageStats stats;
    if (!image.isValid())
        return stats;

    const size_t total = image.pixels.size();
    const size_t maxSamples = 400000;
    const size_t stride = std::max<size_t>(1, total / maxSamples);

    std::vector<float> samples;
    samples.reserve(total / stride + 1);
    for (size_t i = 0; i < total; i += stride) {
        float v = image.pixels[i];
        if (std::isfinite(v))
            samples.push_back(v);
    }
    if (samples.empty()) {
        stats.min = image.dataMin;
        stats.max = image.dataMax;
        return stats;
    }

    stats.min = image.dataMin;
    stats.max = image.dataMax;

    auto midIt = samples.begin() + samples.size() / 2;
    std::nth_element(samples.begin(), midIt, samples.end());
    stats.median = *midIt;

    std::vector<float> deviations;
    deviations.reserve(samples.size());
    for (float v : samples)
        deviations.push_back(std::abs(v - stats.median));
    auto devMidIt = deviations.begin() + deviations.size() / 2;
    std::nth_element(deviations.begin(), devMidIt, deviations.end());
    stats.mad = *devMidIt;

    return stats;
}

StretchParams ImageProcessor::computeAutoStretch(const ImageData &image, const ImageStats &stats)
{
    Q_UNUSED(image);
    StretchParams params;
    params.mode = StretchMode::Auto;

    const double range = static_cast<double>(stats.max) - static_cast<double>(stats.min);
    if (range <= 0.0) {
        params.blackPoint = 0.0;
        params.whitePoint = 1.0;
        params.midtone = 0.5;
        return params;
    }

    const double medianNorm = (static_cast<double>(stats.median) - stats.min) / range;
    const double madNorm = static_cast<double>(stats.mad) / range;
    const double sigma = 1.4826 * madNorm;

    constexpr double kShadowsClip = 2.8;
    double blackNorm = clamp01(medianNorm - kShadowsClip * sigma);
    double whiteNorm = 1.0;

    if (whiteNorm <= blackNorm)
        blackNorm = std::max(0.0, whiteNorm - 0.01);

    const double x0 = clamp01((medianNorm - blackNorm) / std::max(1e-9, whiteNorm - blackNorm));
    constexpr double kTargetBackground = 0.25;
    const double m = solveMidtoneForTarget(x0, kTargetBackground);

    params.blackPoint = blackNorm;
    params.whitePoint = whiteNorm;
    params.midtone = m;
    return params;
}

QImage ImageProcessor::renderToQImage(const ImageData &image, const StretchParams &params)
{
    if (!image.isValid())
        return QImage();

    const int w = image.width;
    const int h = image.height;
    const double range = static_cast<double>(image.dataMax) - static_cast<double>(image.dataMin);
    const double invRange = range > 0.0 ? 1.0 / range : 0.0;

    if (image.channels == 1) {
        QImage img(w, h, QImage::Format_Grayscale8);
        const float *plane = image.channelData(0);
        for (int y = 0; y < h; ++y) {
            uchar *row = img.scanLine(y);
            const float *srcRow = plane + static_cast<size_t>(y) * w;
            for (int x = 0; x < w; ++x) {
                double norm = clamp01((srcRow[x] - image.dataMin) * invRange);
                double s = applyStretch(norm, params);
                row[x] = static_cast<uchar>(std::lround(s * 255.0));
            }
        }
        // FITS/XISF row 1 is the bottom of the image; flip for screen display.
        return img.mirrored(false, true);
    }

    // Color (use first three channels as R,G,B).
    QImage img(w, h, QImage::Format_RGB888);
    const float *rPlane = image.channelData(0);
    const float *gPlane = image.channelData(std::min(1, image.channels - 1));
    const float *bPlane = image.channelData(std::min(2, image.channels - 1));

    for (int y = 0; y < h; ++y) {
        uchar *row = img.scanLine(y);
        const size_t rowOffset = static_cast<size_t>(y) * w;
        for (int x = 0; x < w; ++x) {
            double rn = clamp01((rPlane[rowOffset + x] - image.dataMin) * invRange);
            double gn = clamp01((gPlane[rowOffset + x] - image.dataMin) * invRange);
            double bn = clamp01((bPlane[rowOffset + x] - image.dataMin) * invRange);
            row[x * 3 + 0] = static_cast<uchar>(std::lround(applyStretch(rn, params) * 255.0));
            row[x * 3 + 1] = static_cast<uchar>(std::lround(applyStretch(gn, params) * 255.0));
            row[x * 3 + 2] = static_cast<uchar>(std::lround(applyStretch(bn, params) * 255.0));
        }
    }
    return img.mirrored(false, true);
}

QVector<int> ImageProcessor::computeHistogram(const ImageData &image, const StretchParams &params)
{
    QVector<int> bins(256, 0);
    if (!image.isValid())
        return bins;

    const double range = static_cast<double>(image.dataMax) - static_cast<double>(image.dataMin);
    const double invRange = range > 0.0 ? 1.0 / range : 0.0;

    for (float v : image.pixels) {
        if (!std::isfinite(v))
            continue;
        double norm = clamp01((v - image.dataMin) * invRange);
        double s = applyStretch(norm, params);
        int bin = std::clamp(static_cast<int>(s * 255.0), 0, 255);
        bins[bin]++;
    }
    return bins;
}
