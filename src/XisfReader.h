#pragma once

#include <QString>

class ImageData;

// Loads Extensible Image Serialization Format (.xisf) files into the
// common ImageData representation. This is a focused, from-scratch parser
// (XISF has no widely-available system package on Linux distros) that
// supports:
//   - Monochrome and RGB images
//   - UInt8 / UInt16 / UInt32 / Float32 / Float64 sample formats
//   - "attachment" and "inline" (base64) pixel data locations
//   - "zlib" / "zlib+sh" compressed attachments (only if built with zlib)
//   - FITSKeyword and top-level Property metadata, for header display
//
// Not supported: lz4/lz4hc/zstd compression, embedded thumbnails, checksum
// verification. Files using those will report a clear error.
class XisfReader {
public:
    static bool load(const QString &path, ImageData &out, QString &errorMessage);
};
