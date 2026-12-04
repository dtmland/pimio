#pragma once

#include "pimio/core/metadata_reader.h"

#include <QVariantMap>

namespace pimio::metadata {

/// Writes canonical metadata through libumm and verifies it through the reader.
class UmmMetadataWriter final : public core::MetadataWriter
{
public:
    /// Returns per-canonical-property write access for both embedded and
    /// sidecar policies. libumm types remain inside this adapter.
    QVariantMap propertyAccess(const QString &absolutePath, core::Error *error) const;

    bool writeBatch(const QList<core::MetadataWriteRequest> &requests,
                    core::Error *error) override;
};

} // namespace pimio::metadata
