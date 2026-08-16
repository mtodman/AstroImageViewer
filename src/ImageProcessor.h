#pragma once

#include <QImage>

class ImageData;

enum class StretchMode {
    Linear,
    Auto,       // midtones transfer function auto-stretch (typical astro "STF")
    Logarithmic,
    SquareRoot,
    AsinH
};

struct ImageStats {
    float min = 0.0f;
    float max = 1.0f;
    float median = 0.0f;
    float mad = 0.0f; // median absolute deviation
};

struct StretchParams {
    StretchMode mode = StretchMode::Auto;

    // Black/white point as a fraction [0,1] of the (min,max) data range.
    double blackPoint = 0.0;
    double whitePoint = 1.0;

    double gamma = 1.0;       // applied after the main stretch curve
    double brightness = 0.0;  // additive, in stretched [0,1] space, [-1,1]
    double contrast = 0.0;    // [-1,1], 0 = no change
    double midtone = 0.5;     // MTF midtone balance, used when mode == Auto
    bool invert = false;
};

class ImageProcessor {
public:
    // Computes robust statistics (min/max/median/MAD) for the given image.
    // Samples the data for performance on large images.
    static ImageStats computeStats(const ImageData &image);

    // Computes a good default auto-stretch based on image statistics,
    // using a midtones transfer function targeting a typical astro
    // background display level.
    static StretchParams computeAutoStretch(const ImageData &image, const ImageStats &stats);

    // Renders the image to an 8-bit QImage (Grayscale8 or RGB32) applying
    // the given stretch parameters.
    static QImage renderToQImage(const ImageData &image, const StretchParams &params);

    // Computes a 256-bin histogram of the (optionally stretched) luminance
    // for display purposes. If 'stretched' is false, bins are computed over
    // the raw normalized data range.
    static QVector<int> computeHistogram(const ImageData &image, const StretchParams &params);
};
