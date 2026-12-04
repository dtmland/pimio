#pragma once

#include "pimio/core/error.h"
#include "pimio/core/metadata.h"

#include <QString>
#include <QStringList>

#include <atomic>
#include <memory>
#include <optional>

namespace pimio::core {

/// Result of reading metadata for one file.
struct MetadataReadResult
{
    MediaMetadata metadata;

    /// True when an adjacent XMP sidecar contributed to the result.
    bool usedSidecar = false;

    /// Non-fatal problems, such as an unreadable EXIF block in an otherwise
    /// usable file. The item is still indexed.
    QList<Error> warnings;
};

/// One per-file outcome from a batched metadata read.
struct MetadataReadOutcome
{
    QString absolutePath;
    std::optional<MetadataReadResult> result;
    Error error;
};

/// Metadata boundary.
///
/// Implementations wrap a concrete library. Keeping the boundary abstract lets
/// the adapter choice be deferred and lets contract tests run without any
/// third-party dependency.
class MetadataReader
{
public:
    virtual ~MetadataReader();

    /// True when this reader claims support for the file, based on content
    /// rather than extension alone where practical.
    virtual bool supports(const QString &absolutePath) const = 0;

    /// Reads metadata. Returns nothing and sets \a error when the file cannot
    /// be read at all. Unsupported media must produce ErrorCode::UnsupportedMedia
    /// rather than a crash, so the scan can record it and continue.
    virtual std::optional<MetadataReadResult> read(const QString &absolutePath,
                                                   Error *error) const = 0;

    /// Reads multiple files, preserving input order. Per-file failures are
    /// returned as outcomes; the returned Error represents a batch-level
    /// failure such as cancellation.
    virtual QList<MetadataReadOutcome> readMany(const QStringList &absolutePaths,
                                                const std::atomic<bool> &isCancelled,
                                                Error *error) const;
};

struct MetadataWriteSidecar
{
    QString absolutePath;
    MediaMetadata metadata;
};

struct MetadataWriteRequest
{
    QString absolutePath;
    MediaMetadata metadata;
    ContentFingerprint expectedFingerprint;
    std::optional<MediaMetadata> originalMetadata;
    const std::atomic<bool> *cancellation = nullptr;
    std::shared_ptr<std::optional<MetadataWriteSidecar>> sidecarOutput;
    std::shared_ptr<std::optional<MediaMetadata>> metadataOutput;
};

/// Portable metadata write boundary.
///
/// Writes must never destroy the previous valid file. Implementations are
/// expected to write atomically and to report a conflict rather than
/// overwriting a change made outside pimio.
class MetadataWriter
{
public:
    virtual ~MetadataWriter();

    bool write(const QString &absolutePath, const MediaMetadata &metadata,
               const ContentFingerprint &expectedFingerprint, Error *error);

    /// Applies all edits with one adapter process/session. Each expected
    /// fingerprint records the exact staged bytes pimio prepared.
    virtual bool writeBatch(const QList<MetadataWriteRequest> &requests,
                            Error *error) = 0;
};

} // namespace pimio::core
