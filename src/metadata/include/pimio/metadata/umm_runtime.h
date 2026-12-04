#pragma once

#include <QString>

namespace pimio::metadata {

struct ExifToolStatus
{
    bool available = false;
    QString version;
    QString reason;
};

/// Version of the libumm build linked into pimio. libumm types stay inside
/// this module; callers only see this string.
QString linkedUmmVersion();

/// Configures libumm's ExifTool backend and reports the result of its probe.
/// An empty path uses environment overrides, the packaged copy, then PATH.
void configureExifTool(const QString &executablePath);
ExifToolStatus exifToolStatus();

}  // namespace pimio::metadata
