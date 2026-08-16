#pragma once

#include <QString>

class ImageData;

// Loads FITS files into the common ImageData representation using cfitsio.
class FitsReader {
public:
    // Returns true on success and fills 'out'. On failure, 'errorMessage' is set.
    static bool load(const QString &path, ImageData &out, QString &errorMessage);
};
