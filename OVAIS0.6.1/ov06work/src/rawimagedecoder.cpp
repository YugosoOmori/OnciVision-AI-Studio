#include "rawimagedecoder.h"

#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QDebug>
#include <string>

#ifdef ONCIVISION_WITH_LIBRAW
#include <libraw/libraw.h>
#endif

QImage RawImageDecoder::load(const QString &filePath, const QSize &scaledSize)
{
    const QString suffix = QFileInfo(filePath).suffix().toLower();

#ifdef ONCIVISION_WITH_LIBRAW
    if (suffix == "arw") {
        LibRaw raw;
        raw.imgdata.params.output_bps = 8;

        auto logLibRawError = [&filePath](const char *stage, int code) {
            qWarning().noquote()
                << QStringLiteral("[LibRaw] %1 failed for '%2': %3 (code %4)")
                       .arg(QString::fromLatin1(stage),
                            filePath,
                            QString::fromLocal8Bit(libraw_strerror(code)))
                       .arg(code);
        };

#ifdef Q_OS_WIN
        const std::wstring widePath = filePath.toStdWString();
        int result = raw.open_file(widePath.c_str());
#else
        const QByteArray encodedPath = QFile::encodeName(filePath);
        int result = raw.open_file(encodedPath.constData());
#endif
        if (result != LIBRAW_SUCCESS) {
            logLibRawError("open_file", result);
            return {};
        }

        result = raw.unpack();
        if (result != LIBRAW_SUCCESS) {
            logLibRawError("unpack", result);
            return {};
        }

        result = raw.dcraw_process();
        if (result != LIBRAW_SUCCESS) {
            logLibRawError("dcraw_process", result);
            return {};
        }

        int imageError = LIBRAW_SUCCESS;
        libraw_processed_image_t *processed = raw.dcraw_make_mem_image(&imageError);
        if (!processed || imageError != LIBRAW_SUCCESS) {
            logLibRawError("dcraw_make_mem_image", imageError);
            if (processed)
                raw.dcraw_clear_mem(processed);
            return {};
        }

        QImage decoded;
        if (processed->type == LIBRAW_IMAGE_BITMAP &&
            processed->bits == 8 &&
            processed->width > 0 &&
            processed->height > 0 &&
            (processed->colors == 3 || processed->colors == 4)) {
            const QImage::Format format = processed->colors == 3
                ? QImage::Format_RGB888
                : QImage::Format_RGBA8888;
            const int stride = static_cast<int>(processed->width) * processed->colors;
            decoded = QImage(processed->data, processed->width, processed->height,
                             stride, format).copy();
        } else {
            qWarning().noquote()
                << QStringLiteral("[LibRaw] Unsupported processed image for '%1': type=%2, bits=%3, colors=%4, size=%5x%6")
                       .arg(filePath)
                       .arg(static_cast<int>(processed->type))
                       .arg(processed->bits)
                       .arg(processed->colors)
                       .arg(processed->width)
                       .arg(processed->height);
        }

        raw.dcraw_clear_mem(processed);
        if (decoded.isNull())
            return {};
        if (scaledSize.isValid())
            decoded = decoded.scaled(scaledSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        return decoded;
    }
#endif

    QImageReader reader(filePath);
    reader.setAutoTransform(true);
    reader.setDecideFormatFromContent(true);
    if (scaledSize.isValid())
        reader.setScaledSize(scaledSize);
    const QImage image = reader.read();
    if (image.isNull())
        qWarning().noquote() << "[ImageReader]" << filePath << reader.errorString();
    return image;
}
