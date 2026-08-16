#include "FitsReader.h"
#include "ImageData.h"

#include <fitsio.h>

#include <QByteArray>
#include <QVector>

namespace {

QString statusMessage(int status)
{
    char buf[FLEN_STATUS] = {0};
    fits_get_errstatus(status, buf);
    return QString::fromLatin1(buf);
}

// Moves to the first HDU that actually contains image data with NAXIS > 0.
bool moveToImageHdu(fitsfile *fptr, QString &errorMessage)
{
    int status = 0;
    int hdunum = 0, hdutype = 0;
    fits_get_num_hdus(fptr, &hdunum, &status);

    for (int i = 1; i <= hdunum; ++i) {
        status = 0;
        if (fits_movabs_hdu(fptr, i, &hdutype, &status))
            continue;
        if (hdutype != IMAGE_HDU)
            continue;

        int naxis = 0;
        status = 0;
        fits_get_img_dim(fptr, &naxis, &status);
        if (status || naxis < 2)
            continue;

        return true;
    }

    errorMessage = QStringLiteral("No image data found in FITS file.");
    return false;
}

} // namespace

bool FitsReader::load(const QString &path, ImageData &out, QString &errorMessage)
{
    int status = 0;
    fitsfile *fptr = nullptr;

    QByteArray pathBytes = path.toLocal8Bit();
    if (fits_open_file(&fptr, pathBytes.constData(), READONLY, &status)) {
        errorMessage = statusMessage(status);
        return false;
    }

    if (!moveToImageHdu(fptr, errorMessage)) {
        fits_close_file(fptr, &status);
        return false;
    }

    status = 0;
    int bitpix = 0;
    int naxis = 0;
    long naxes[3] = {1, 1, 1};
    fits_get_img_param(fptr, 3, &bitpix, &naxis, naxes, &status);
    if (status) {
        errorMessage = statusMessage(status);
        fits_close_file(fptr, &status);
        return false;
    }

    if (naxis < 2 || naxes[0] <= 0 || naxes[1] <= 0) {
        errorMessage = QStringLiteral("Unsupported FITS image dimensions.");
        fits_close_file(fptr, &status);
        return false;
    }

    const int width = static_cast<int>(naxes[0]);
    const int height = static_cast<int>(naxes[1]);
    const int channels = (naxis >= 3 && naxes[2] > 1) ? static_cast<int>(naxes[2]) : 1;

    const long long totalPixels = static_cast<long long>(width) * height * channels;
    std::vector<float> buffer(static_cast<size_t>(totalPixels));

    long firstPixel[3] = {1, 1, 1};
    int anynul = 0;
    status = 0;
    fits_read_pix(fptr, TFLOAT, firstPixel, totalPixels, nullptr,
                   buffer.data(), &anynul, &status);
    if (status) {
        errorMessage = statusMessage(status);
        fits_close_file(fptr, &status);
        return false;
    }

    // Read header cards.
    QVector<HeaderEntry> headers;
    int nkeys = 0, morekeys = 0;
    status = 0;
    fits_get_hdrspace(fptr, &nkeys, &morekeys, &status);
    for (int i = 1; i <= nkeys && status == 0; ++i) {
        char keyname[FLEN_KEYWORD] = {0};
        char value[FLEN_VALUE] = {0};
        char comment[FLEN_COMMENT] = {0};
        int keystatus = 0;
        if (fits_read_keyn(fptr, i, keyname, value, comment, &keystatus))
            continue;
        HeaderEntry entry;
        entry.key = QString::fromLatin1(keyname).trimmed();
        entry.value = QString::fromLatin1(value).trimmed();
        entry.comment = QString::fromLatin1(comment).trimmed();
        if (!entry.key.isEmpty())
            headers.append(entry);
    }

    fits_close_file(fptr, &status);

    out.width = width;
    out.height = height;
    out.channels = channels;
    out.pixels = std::move(buffer);
    out.format = SourceFormat::Fits;
    out.sourcePath = path;
    out.headerEntries = headers;

    switch (bitpix) {
    case BYTE_IMG: out.bitDepthDescription = QStringLiteral("8-bit integer"); break;
    case SHORT_IMG: out.bitDepthDescription = QStringLiteral("16-bit integer"); break;
    case LONG_IMG: out.bitDepthDescription = QStringLiteral("32-bit integer"); break;
    case LONGLONG_IMG: out.bitDepthDescription = QStringLiteral("64-bit integer"); break;
    case FLOAT_IMG: out.bitDepthDescription = QStringLiteral("32-bit float"); break;
    case DOUBLE_IMG: out.bitDepthDescription = QStringLiteral("64-bit float"); break;
    default: out.bitDepthDescription = QStringLiteral("BITPIX %1").arg(bitpix); break;
    }

    out.computeMinMax();
    return true;
}
