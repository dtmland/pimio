#include "pimio/core/file_system.h"
#include "pimio/core/metadata_reader.h"

#include <utility>

namespace pimio::core {

FileSystem::~FileSystem() = default;

MetadataReader::~MetadataReader() = default;

QList<MetadataReadOutcome> MetadataReader::readMany(const QStringList &absolutePaths,
                                                    const std::atomic<bool> &isCancelled,
                                                    Error *error) const
{
    QList<MetadataReadOutcome> outcomes;
    outcomes.reserve(absolutePaths.size());
    if (error != nullptr) {
        *error = {};
    }

    for (const QString &path : absolutePaths) {
        if (isCancelled.load()) {
            if (error != nullptr) {
                *error = Error::cancelled();
            }
            return outcomes;
        }
        Error fileError;
        auto result = read(path, &fileError);
        outcomes.append({path, std::move(result), std::move(fileError)});
    }
    return outcomes;
}

MetadataWriter::~MetadataWriter() = default;

bool MetadataWriter::write(const QString &absolutePath, const MediaMetadata &metadata,
                           const ContentFingerprint &expectedFingerprint, Error *error)
{
    return writeBatch(
            {MetadataWriteRequest{absolutePath, metadata, expectedFingerprint, std::nullopt,
                                  nullptr, {}}},
            error);
}

} // namespace pimio::core
