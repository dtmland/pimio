#pragma once

#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace pimio::core {

/// Schema version written into every serialized core record.
///
/// The metadata format is intentionally not backward compatible while pimio is
/// in alpha; older record data may need to be recreated after a format change.
inline constexpr int kRecordSchemaVersion = 3;

/// Key used for the schema version in every serialized record.
inline constexpr QLatin1StringView kSchemaVersionKey{"schemaVersion"};

/// Collects the members of \a object whose keys are not in \a knownKeys.
///
/// Types call this while parsing so that fields written by a newer version of
/// pimio survive a read/modify/write cycle instead of being dropped.
QJsonObject unknownFields(const QJsonObject &object, const QStringList &knownKeys);

/// Copies every member of \a unknown into \a target without overwriting keys
/// that \a target already defines.
void mergeUnknownFields(QJsonObject &target, const QJsonObject &unknown);

} // namespace pimio::core
