#pragma once

#include <QImage>
#include <QString>
#include <QSize>

class RawImageDecoder
{
public:
    // Uses LibRaw for Sony ARW files when the feature is enabled.
    // Other formats continue to use Qt image plugins.
    static QImage load(const QString &filePath, const QSize &scaledSize = {});
};
