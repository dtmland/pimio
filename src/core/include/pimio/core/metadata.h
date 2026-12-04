#pragma once

#include "pimio/core/geolocation.h"
#include "pimio/core/types.h"

#include <QDateTime>
#include <QJsonValue>
#include <QMap>
#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <optional>

namespace pimio::core {

/// Where a metadata value came from. Precedence is resolved by callers, not by
/// the value itself, so a conflict can always be shown to the user.
enum class MetadataOrigin {
    Unknown,
    FileSystem,   ///< Derived from the file itself, e.g. modification time.
    Embedded,     ///< EXIF/IPTC/XMP stored inside the media file.
    Sidecar,      ///< Adjacent XMP sidecar.
    UserEdit,     ///< Explicitly set by the user.
    Inferred,     ///< Suggested by pimio and not yet confirmed.
};

QString toString(MetadataOrigin origin);
MetadataOrigin metadataOriginFromString(const QString &value);

enum class MetadataDomain {
    Unknown,
    Photo,
    Video,
};

QString toString(MetadataDomain domain);
MetadataDomain metadataDomainFromString(const QString &value);

struct MetadataValueSource
{
    MetadataOrigin origin = MetadataOrigin::Unknown;
    QJsonValue value;

    bool operator==(const MetadataValueSource &other) const = default;

    QJsonObject toJson() const;
    static MetadataValueSource fromJson(const QJsonObject &object);
};

struct CanonicalPropertyValue
{
    QJsonValue value;
    QString resolution;
    QList<MetadataValueSource> sources;
    /// Optional libumm cross-media accessor value; value retains the registered type.
    QJsonValue accessorValue = QJsonValue::Undefined;

    bool operator==(const CanonicalPropertyValue &other) const = default;

    QJsonObject toJson() const;
    static CanonicalPropertyValue fromJson(const QJsonObject &object);
};

struct NonCanonicalMetadataEntry
{
    QString family;
    QString key;
    QJsonValue value;

    bool operator==(const NonCanonicalMetadataEntry &other) const = default;

    QJsonObject toJson() const;
    static NonCanonicalMetadataEntry fromJson(const QJsonObject &object);
};

/// Typed technical values that libumm exposes separately from canonical
/// properties. This type stays independent of libumm.
struct MetadataTechnical
{
    QString cameraMake;
    QString cameraModel;
    QString lensModel;
    int pixelWidth = 0;
    int pixelHeight = 0;
    int rotationDegrees = 0;
    qint64 durationMs = 0;
    bool hasAudio = false;

    bool operator==(const MetadataTechnical &other) const = default;

    QJsonObject toJson() const;
    static MetadataTechnical fromJson(const QJsonObject &object);
};

/// A capture time together with what is actually known about its time zone.
///
/// Many libraries contain timestamps with no zone information at all. Modelling
/// that explicitly prevents pimio from inventing an offset and then presenting
/// it as fact.
class CaptureTime
{
public:
    CaptureTime() = default;

    /// A local wall-clock time with no known UTC offset.
    static CaptureTime fromLocalWallClock(const QDateTime &wallClock);

    /// A time with a known UTC offset in seconds.
    static CaptureTime fromOffset(const QDateTime &wallClock, int utcOffsetSeconds);

    bool isValid() const;

    /// The wall-clock time as recorded, without any zone conversion applied.
    const QDateTime &wallClock() const;

    /// The known UTC offset in seconds, if any.
    std::optional<int> utcOffsetSeconds() const;

    bool hasKnownOffset() const;

    /// The instant in UTC. Only available when the offset is known; otherwise a
    /// caller must decide how to interpret the wall clock.
    std::optional<QDateTime> toUtc() const;

    /// Deterministic sort key. Items without a known offset sort by wall clock,
    /// which keeps ordering stable even in mixed libraries.
    qint64 sortKeyMSecs() const;

    bool operator==(const CaptureTime &other) const = default;

    QJsonObject toJson() const;
    static CaptureTime fromJson(const QJsonObject &object);

private:
    QDateTime m_wallClock;
    std::optional<int> m_utcOffsetSeconds;
};

/// A metadata value that two sources disagree about.
struct MetadataConflict
{
    QString propertyId;
    QString resolution;
    QList<MetadataValueSource> sources;

    bool operator==(const MetadataConflict &other) const = default;

    QJsonObject toJson() const;
    static MetadataConflict fromJson(const QJsonObject &object);
};

/// UI-independent metadata for a single image or video.
///
/// Unrecognized fields read from storage are preserved so that a record written
/// by a newer pimio survives a read/modify/write cycle by an older one.
class MediaMetadata
{
public:
    MetadataDomain domain = MetadataDomain::Unknown;
    QString fileName;
    QString folderPath;

    QMap<QString, CanonicalPropertyValue> canonicalProperties;
    QList<NonCanonicalMetadataEntry> nonCanonicalEntries;
    MetadataTechnical technical;
    QList<MetadataConflict> conflicts;

    CaptureTime dateCreated() const;
    QString title() const;
    QString description() const;
    QString headline() const;
    QStringList keywords() const;
    int rating() const;
    QString creator() const;
    std::optional<GeoLocation> locationCreated() const;
    std::optional<GeoLocation> locationShown() const;

    void setDateCreated(const CaptureTime &value, MetadataOrigin origin = MetadataOrigin::Unknown);
    void setTitle(QString value);
    void setDescription(QString value);
    void setHeadline(QString value);
    void setKeywords(QStringList value);
    void setRating(int value);
    void setCreator(QString value);
    void setLocationCreated(std::optional<GeoLocation> value);
    void setLocationShown(std::optional<GeoLocation> value);

    const CanonicalPropertyValue *canonicalProperty(const QString &propertyId) const;
    void setCanonicalProperty(QString propertyId, CanonicalPropertyValue value);

    /// Normalizes technical rotation, dimensions, duration, and canonical rating.
    void normalize();

    bool operator==(const MediaMetadata &other) const = default;

    QJsonObject toJson() const;
    static MediaMetadata fromJson(const QJsonObject &object);

    /// Fields written by a newer schema version that this build did not
    /// recognize. They are re-emitted verbatim by toJson().
    const QJsonObject &unrecognizedFields() const;
    void setUnrecognizedFields(QJsonObject fields);

    static QStringList knownKeys();

private:
    QJsonObject m_unrecognizedFields;
};

} // namespace pimio::core
