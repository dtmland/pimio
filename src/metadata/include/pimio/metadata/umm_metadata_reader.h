#pragma once

#include "pimio/core/metadata_reader.h"

#include <QMutex>

namespace pimio::metadata {

/// MetadataReader backed by libumm. libumm types are kept inside this module.
class UmmMetadataReader final : public core::MetadataReader
{
public:
    UmmMetadataReader();
    ~UmmMetadataReader() override;

    UmmMetadataReader(const UmmMetadataReader &) = delete;
    UmmMetadataReader &operator=(const UmmMetadataReader &) = delete;

    bool supports(const QString &absolutePath) const override;
    std::optional<core::MetadataReadResult> read(const QString &absolutePath,
                                                 core::Error *error) const override;

private:
    mutable QMutex m_mutex;
};

} // namespace pimio::metadata
