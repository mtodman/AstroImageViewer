#pragma once

#include <QString>
#include <QVector>
#include <vector>

// A single header/metadata entry (FITS card or XISF property).
struct HeaderEntry {
    QString key;
    QString value;
    QString comment;
};

enum class SourceFormat {
    Unknown,
    Fits,
    Xisf
};

// Format-agnostic in-memory representation of an astronomical image.
// Pixel data is stored as 32-bit floats in planar (channel-major) layout:
// channel c, row y, column x -> pixels[c * width * height + y * width + x]
class ImageData {
public:
    int width = 0;
    int height = 0;
    int channels = 0; // 1 = mono, 3 = RGB

    std::vector<float> pixels; // planar layout, raw values (not normalized)

    float dataMin = 0.0f;
    float dataMax = 1.0f;

    SourceFormat format = SourceFormat::Unknown;
    QString sourcePath;
    QString bitDepthDescription;

    QVector<HeaderEntry> headerEntries;

    bool isValid() const { return width > 0 && height > 0 && channels > 0 && !pixels.empty(); }

    // Pointer to the start of channel c's plane.
    const float *channelData(int c) const { return pixels.data() + static_cast<size_t>(c) * width * height; }

    // Recomputes dataMin/dataMax from the pixel buffer.
    void computeMinMax();
};
