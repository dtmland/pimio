#pragma once

#include "pimio/core/metadata_reader.h"

namespace pimio::metadata {

/// Writes canonical metadata through libumm and verifies it through the reader.
class UmmMetadataWriter final : public core::MetadataWriter
{
public:
    bool writeBatch(const QList<core::MetadataWriteRequest> &requests,
                    core::Error *error) override;
};

} // namespace pimio::metadata
