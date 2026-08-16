#include "XisfReader.h"
#include "ImageData.h"

#include <QFile>
#include <QXmlStreamReader>
#include <QByteArray>
#include <QStringList>
#include <cstring>
#include <cstdint>

#ifdef HAVE_ZLIB
#include <zlib.h>
#endif

namespace {

struct ImageInfo {
    int width = 0;
    int height = 0;
    int channels = 1;
    QString sampleFormat;
    QString locationType;   // "attachment", "inline", "embedded"
    quint64 attachPosition = 0;
    quint64 attachSize = 0;
    QString compressionCodec;   // "" if uncompressed, else e.g. "zlib", "zlib+sh"
    quint64 uncompressedSize = 0;
    int shuffleItemSize = 0;
    QString inlineBase64;
    bool found = false;
};

int bytesPerSample(const QString &fmt)
{
    if (fmt == QLatin1String("UInt8")) return 1;
    if (fmt == QLatin1String("UInt16")) return 2;
    if (fmt == QLatin1String("UInt32")) return 4;
    if (fmt == QLatin1String("UInt64")) return 8;
    if (fmt == QLatin1String("Float32")) return 4;
    if (fmt == QLatin1String("Float64")) return 8;
    return 0;
}

void convertSamplesToFloat(const uchar *raw, qint64 sampleCount, const QString &fmt, float *out)
{
    if (fmt == QLatin1String("UInt8")) {
        for (qint64 i = 0; i < sampleCount; ++i)
            out[i] = static_cast<float>(raw[i]);
    } else if (fmt == QLatin1String("UInt16")) {
        const uint16_t *p = reinterpret_cast<const uint16_t *>(raw);
        for (qint64 i = 0; i < sampleCount; ++i)
            out[i] = static_cast<float>(p[i]);
    } else if (fmt == QLatin1String("UInt32")) {
        const uint32_t *p = reinterpret_cast<const uint32_t *>(raw);
        for (qint64 i = 0; i < sampleCount; ++i)
            out[i] = static_cast<float>(p[i]);
    } else if (fmt == QLatin1String("UInt64")) {
        const uint64_t *p = reinterpret_cast<const uint64_t *>(raw);
        for (qint64 i = 0; i < sampleCount; ++i)
            out[i] = static_cast<float>(p[i]);
    } else if (fmt == QLatin1String("Float32")) {
        const float *p = reinterpret_cast<const float *>(raw);
        for (qint64 i = 0; i < sampleCount; ++i)
            out[i] = p[i];
    } else if (fmt == QLatin1String("Float64")) {
        const double *p = reinterpret_cast<const double *>(raw);
        for (qint64 i = 0; i < sampleCount; ++i)
            out[i] = static_cast<float>(p[i]);
    }
}

// Parses "attachment:position:size" or "inline:base64" etc.
void parseLocation(const QString &location, ImageInfo &info)
{
    const QStringList parts = location.split(QLatin1Char(':'));
    if (parts.isEmpty())
        return;
    info.locationType = parts[0];
    if (info.locationType == QLatin1String("attachment") && parts.size() >= 3) {
        info.attachPosition = parts[1].toULongLong();
        info.attachSize = parts[2].toULongLong();
    }
}

// Parses "zlib:12345" or "zlib+sh:12345:4"
void parseCompression(const QString &compression, ImageInfo &info)
{
    if (compression.isEmpty())
        return;
    const QStringList parts = compression.split(QLatin1Char(':'));
    if (parts.isEmpty())
        return;
    info.compressionCodec = parts[0];
    if (parts.size() >= 2)
        info.uncompressedSize = parts[1].toULongLong();
    if (parts.size() >= 3)
        info.shuffleItemSize = parts[2].toInt();
}

bool unshuffle(const QByteArray &in, int itemSize, QByteArray &out)
{
    if (itemSize <= 1) {
        out = in;
        return true;
    }
    const qint64 n = in.size();
    if (n % itemSize != 0)
        return false;
    const qint64 numItems = n / itemSize;
    out.resize(static_cast<int>(n));
    const char *src = in.constData();
    char *dst = out.data();
    for (qint64 j = 0; j < itemSize; ++j) {
        for (qint64 i = 0; i < numItems; ++i) {
            dst[i * itemSize + j] = src[j * numItems + i];
        }
    }
    return true;
}

bool inflateZlib(const QByteArray &in, quint64 expectedSize, QByteArray &out, QString &errorMessage)
{
#ifdef HAVE_ZLIB
    out.resize(static_cast<int>(expectedSize));
    uLongf destLen = static_cast<uLongf>(expectedSize);
    int rc = uncompress(reinterpret_cast<Bytef *>(out.data()), &destLen,
                         reinterpret_cast<const Bytef *>(in.constData()),
                         static_cast<uLong>(in.size()));
    if (rc != Z_OK) {
        errorMessage = QStringLiteral("zlib decompression failed (code %1).").arg(rc);
        return false;
    }
    out.resize(static_cast<int>(destLen));
    return true;
#else
    Q_UNUSED(in);
    Q_UNUSED(expectedSize);
    Q_UNUSED(out);
    errorMessage = QStringLiteral(
        "This XISF image uses zlib compression, but AstroImageViewer was built "
        "without zlib support. Install zlib1g-dev and rebuild to enable it.");
    return false;
#endif
}

} // namespace

bool XisfReader::load(const QString &path, ImageData &out, QString &errorMessage)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        errorMessage = QStringLiteral("Could not open file: %1").arg(file.errorString());
        return false;
    }

    QByteArray sig = file.read(8);
    if (sig != QByteArray("XISF0100")) {
        errorMessage = QStringLiteral("Not a valid XISF file (bad signature).");
        return false;
    }

    QByteArray lenBytes = file.read(4);
    if (lenBytes.size() != 4) {
        errorMessage = QStringLiteral("Truncated XISF header.");
        return false;
    }
    quint32 headerLength = 0;
    std::memcpy(&headerLength, lenBytes.constData(), 4); // file is little-endian, host x86/arm64 is too

    file.read(4); // reserved

    QByteArray xmlData = file.read(headerLength);
    if (xmlData.size() != static_cast<int>(headerLength)) {
        errorMessage = QStringLiteral("Truncated XISF XML header.");
        return false;
    }

    ImageInfo info;
    QVector<HeaderEntry> headers;

    QXmlStreamReader xml(xmlData);
    int depth = 0;
    int imageDepth = -1;
    bool insideImage = false;
    bool insideMetadata = false;
    int metadataDepth = -1;

    while (!xml.atEnd()) {
        QXmlStreamReader::TokenType tok = xml.readNext();
        if (tok == QXmlStreamReader::StartElement) {
            ++depth;
            const QString name = xml.name().toString();

            if (!info.found && depth == 2 && name == QLatin1String("Image")) {
                info.found = true;
                insideImage = true;
                imageDepth = depth;

                const auto attrs = xml.attributes();
                const QStringList geom = attrs.value("geometry").toString().split(QLatin1Char(':'));
                if (geom.size() >= 2) {
                    info.width = geom[0].toInt();
                    info.height = geom[1].toInt();
                    info.channels = geom.size() >= 3 ? geom[2].toInt() : 1;
                }
                info.sampleFormat = attrs.value("sampleFormat").toString();
                parseLocation(attrs.value("location").toString(), info);
                parseCompression(attrs.value("compression").toString(), info);
            } else if (insideImage && name == QLatin1String("FITSKeyword")) {
                const auto attrs = xml.attributes();
                HeaderEntry e;
                e.key = attrs.value("name").toString();
                e.value = attrs.value("value").toString();
                e.comment = attrs.value("comment").toString();
                if (!e.key.isEmpty())
                    headers.append(e);
            } else if (depth == 2 && name == QLatin1String("Metadata")) {
                insideMetadata = true;
                metadataDepth = depth;
            } else if (insideMetadata && name == QLatin1String("Property")) {
                const auto attrs = xml.attributes();
                HeaderEntry e;
                e.key = attrs.value("id").toString();
                e.value = attrs.value("value").toString();
                e.comment = attrs.value("type").toString();
                if (!e.key.isEmpty())
                    headers.append(e);
            }
        } else if (tok == QXmlStreamReader::Characters) {
            if (insideImage && info.locationType == QLatin1String("inline") && !xml.isWhitespace()) {
                info.inlineBase64 += xml.text();
            }
        } else if (tok == QXmlStreamReader::EndElement) {
            if (insideImage && depth == imageDepth)
                insideImage = false;
            if (insideMetadata && depth == metadataDepth)
                insideMetadata = false;
            --depth;
        }
    }

    if (xml.hasError()) {
        errorMessage = QStringLiteral("XML parse error: %1").arg(xml.errorString());
        return false;
    }

    if (!info.found || info.width <= 0 || info.height <= 0) {
        errorMessage = QStringLiteral("No image element found in XISF file.");
        return false;
    }

    const int bps = bytesPerSample(info.sampleFormat);
    if (bps == 0) {
        errorMessage = QStringLiteral("Unsupported XISF sample format: %1").arg(info.sampleFormat);
        return false;
    }

    const qint64 sampleCount = static_cast<qint64>(info.width) * info.height * info.channels;
    const qint64 rawByteCount = sampleCount * bps;

    QByteArray rawData;
    if (info.locationType == QLatin1String("attachment")) {
        if (!file.seek(static_cast<qint64>(info.attachPosition))) {
            errorMessage = QStringLiteral("Failed to seek to pixel data in XISF file.");
            return false;
        }
        const qint64 readSize = info.compressionCodec.isEmpty()
                                     ? rawByteCount
                                     : static_cast<qint64>(info.attachSize);
        rawData = file.read(readSize);
        if (rawData.size() != readSize) {
            errorMessage = QStringLiteral("Truncated pixel data in XISF file.");
            return false;
        }
    } else if (info.locationType == QLatin1String("inline")) {
        rawData = QByteArray::fromBase64(info.inlineBase64.toLatin1());
    } else {
        errorMessage = QStringLiteral("Unsupported XISF pixel data location: %1").arg(info.locationType);
        return false;
    }

    if (!info.compressionCodec.isEmpty()) {
        const QString codec = info.compressionCodec;
        const bool shuffled = codec.endsWith(QLatin1String("+sh"));
        const QString baseCodec = shuffled ? codec.left(codec.size() - 3) : codec;

        if (baseCodec != QLatin1String("zlib")) {
            errorMessage = QStringLiteral(
                "Unsupported XISF compression codec: %1 (only zlib is supported).").arg(baseCodec);
            return false;
        }

        QByteArray inflated;
        if (!inflateZlib(rawData, info.uncompressedSize, inflated, errorMessage))
            return false;

        if (shuffled) {
            QByteArray unshuffled;
            const int itemSize = info.shuffleItemSize > 0 ? info.shuffleItemSize : bps;
            if (!unshuffle(inflated, itemSize, unshuffled)) {
                errorMessage = QStringLiteral("Failed to un-shuffle decompressed XISF data.");
                return false;
            }
            rawData = unshuffled;
        } else {
            rawData = inflated;
        }
    }

    if (rawData.size() < rawByteCount) {
        errorMessage = QStringLiteral("Pixel data smaller than expected (got %1 bytes, need %2).")
                            .arg(rawData.size()).arg(rawByteCount);
        return false;
    }

    std::vector<float> pixels(static_cast<size_t>(sampleCount));
    convertSamplesToFloat(reinterpret_cast<const uchar *>(rawData.constData()), sampleCount,
                          info.sampleFormat, pixels.data());

    out.width = info.width;
    out.height = info.height;
    out.channels = info.channels;
    out.pixels = std::move(pixels);
    out.format = SourceFormat::Xisf;
    out.sourcePath = path;
    out.headerEntries = headers;
    out.bitDepthDescription = info.sampleFormat;
    out.computeMinMax();

    return true;
}
