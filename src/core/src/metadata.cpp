#include "pimio/core/metadata.h"

#include "pimio/core/serialization.h"

#include <QJsonArray>
#include <QTimeZone>

#include <algorithm>
#include <limits>

namespace pimio::core {
namespace {

constexpr QLatin1StringView kWallClockKey{"wallClock"};
constexpr QLatin1StringView kUtcOffsetKey{"utcOffsetSeconds"};

constexpr QLatin1StringView kOriginKey{"origin"};
constexpr QLatin1StringView kValueKey{"value"};
constexpr QLatin1StringView kResolutionKey{"resolution"};
constexpr QLatin1StringView kSourcesKey{"sources"};
constexpr QLatin1StringView kPropertyIdKey{"propertyId"};
constexpr QLatin1StringView kFamilyKey{"family"};
constexpr QLatin1StringView kEntryKey{"key"};
constexpr QLatin1StringView kTechnicalKey{"technical"};
constexpr QLatin1StringView kCanonicalPropertiesKey{"canonicalProperties"};
constexpr QLatin1StringView kNonCanonicalEntriesKey{"nonCanonicalEntries"};

constexpr QLatin1StringView kDomainKey{"domain"};
constexpr QLatin1StringView kFileNameKey{"fileName"};
constexpr QLatin1StringView kFolderPathKey{"folderPath"};
constexpr QLatin1StringView kCameraMakeKey{"cameraMake"};
constexpr QLatin1StringView kCameraModelKey{"cameraModel"};
constexpr QLatin1StringView kLensModelKey{"lensModel"};
constexpr QLatin1StringView kPixelWidthKey{"pixelWidth"};
constexpr QLatin1StringView kPixelHeightKey{"pixelHeight"};
constexpr QLatin1StringView kRotationKey{"rotationDegrees"};
constexpr QLatin1StringView kDurationKey{"durationMs"};
constexpr QLatin1StringView kHasAudioKey{"hasAudio"};
constexpr QLatin1StringView kConflictsKey{"conflicts"};

QString propertyId(const MetadataDomain domain, const QString &photoId, const QString &videoId)
{
    switch (domain) {
    case MetadataDomain::Photo:
        return photoId;
    case MetadataDomain::Video:
        return videoId;
    case MetadataDomain::Unknown:
        return photoId;
    }
    return photoId;
}

QJsonValue canonicalValue(const MediaMetadata &metadata, const QString &photoId,
                          const QString &videoId)
{
    const QString id = propertyId(metadata.domain, photoId, videoId);
    if (const auto *property = metadata.canonicalProperty(id)) {
        return property->accessorValue.isUndefined() ? property->value
                                                     : property->accessorValue;
    }
    const QString alternateId = id == photoId ? videoId : photoId;
    if (const auto *property = metadata.canonicalProperty(alternateId)) {
        return property->accessorValue.isUndefined() ? property->value
                                                     : property->accessorValue;
    }
    return {};
}

QString stringProperty(const MediaMetadata &metadata, const QString &photoId,
                       const QString &videoId)
{
    const QJsonValue value = canonicalValue(metadata, photoId, videoId);
    if (value.isString()) {
        return value.toString();
    }
    if (value.isObject()) {
        const QJsonObject object = value.toObject();
        const QJsonValue defaultText = object.value(QStringLiteral("x-default"));
        if (defaultText.isString()) {
            return defaultText.toString();
        }
        for (const QJsonValue &item : object) {
            if (item.isString()) {
                return item.toString();
            }
        }
    }
    if (value.isArray()) {
        const QJsonArray array = value.toArray();
        if (!array.isEmpty() && array.first().isString()) {
            return array.first().toString();
        }
    }
    return {};
}

std::optional<GeoLocation> locationProperty(const QJsonValue &value)
{
    QJsonObject object;
    if (value.isObject()) {
        object = value.toObject();
    } else if (value.isArray() && !value.toArray().isEmpty()) {
        object = value.toArray().first().toObject();
    } else {
        return std::nullopt;
    }

    QJsonValue latitude = object.value(QStringLiteral("latitude"));
    QJsonValue longitude = object.value(QStringLiteral("longitude"));
    if (!latitude.isDouble()) {
        latitude = object.value(QStringLiteral("gpsLatitude"));
    }
    if (!longitude.isDouble()) {
        longitude = object.value(QStringLiteral("gpsLongitude"));
    }
    if (!latitude.isDouble() || !longitude.isDouble()) {
        return std::nullopt;
    }

    auto location = GeoLocation::create(latitude.toDouble(), longitude.toDouble());
    if (!location) {
        return std::nullopt;
    }
    QJsonValue altitude = object.value(QStringLiteral("altitudeMetres"));
    if (!altitude.isDouble()) {
        altitude = object.value(QStringLiteral("gpsAltitude"));
    }
    if (altitude.isDouble()) {
        location->setAltitudeMetres(altitude.toDouble());
    }
    return location;
}

void setValue(MediaMetadata &metadata, const QString &photoId, const QString &videoId,
              QJsonValue value, QString resolution = {},
              QList<MetadataValueSource> sources = {})
{
    const QString id = propertyId(metadata.domain, photoId, videoId);
    metadata.setCanonicalProperty(
            id, CanonicalPropertyValue{std::move(value), std::move(resolution),
                                       std::move(sources)});
}

} // namespace

QString toString(MetadataOrigin origin)
{
    switch (origin) {
    case MetadataOrigin::FileSystem:
        return QStringLiteral("fileSystem");
    case MetadataOrigin::Embedded:
        return QStringLiteral("embedded");
    case MetadataOrigin::Sidecar:
        return QStringLiteral("sidecar");
    case MetadataOrigin::UserEdit:
        return QStringLiteral("userEdit");
    case MetadataOrigin::Inferred:
        return QStringLiteral("inferred");
    case MetadataOrigin::Unknown:
        break;
    }
    return QStringLiteral("unknown");
}

MetadataOrigin metadataOriginFromString(const QString &value)
{
    if (value == QLatin1StringView("fileSystem")) {
        return MetadataOrigin::FileSystem;
    }
    if (value == QLatin1StringView("embedded")) {
        return MetadataOrigin::Embedded;
    }
    if (value == QLatin1StringView("sidecar")) {
        return MetadataOrigin::Sidecar;
    }
    if (value == QLatin1StringView("userEdit")) {
        return MetadataOrigin::UserEdit;
    }
    if (value == QLatin1StringView("inferred")) {
        return MetadataOrigin::Inferred;
    }
    return MetadataOrigin::Unknown;
}

QString toString(MetadataDomain domain)
{
    switch (domain) {
    case MetadataDomain::Photo:
        return QStringLiteral("photo");
    case MetadataDomain::Video:
        return QStringLiteral("video");
    case MetadataDomain::Unknown:
        break;
    }
    return QStringLiteral("unknown");
}

MetadataDomain metadataDomainFromString(const QString &value)
{
    if (value == QLatin1StringView("photo")) {
        return MetadataDomain::Photo;
    }
    if (value == QLatin1StringView("video")) {
        return MetadataDomain::Video;
    }
    return MetadataDomain::Unknown;
}

QJsonObject MetadataValueSource::toJson() const
{
    return {{kOriginKey, toString(origin)}, {kValueKey, value}};
}

MetadataValueSource MetadataValueSource::fromJson(const QJsonObject &object)
{
    return {metadataOriginFromString(object.value(kOriginKey).toString()),
            object.value(kValueKey)};
}

QJsonObject CanonicalPropertyValue::toJson() const
{
    QJsonArray sourceArray;
    for (const MetadataValueSource &source : sources) {
        sourceArray.append(source.toJson());
    }
    QJsonObject object{{kValueKey, value}, {kResolutionKey, resolution},
                       {kSourcesKey, sourceArray}};
    if (!accessorValue.isUndefined()) {
        object.insert(QStringLiteral("accessorValue"), accessorValue);
    }
    return object;
}

CanonicalPropertyValue CanonicalPropertyValue::fromJson(const QJsonObject &object)
{
    CanonicalPropertyValue property;
    property.value = object.value(kValueKey);
    property.resolution = object.value(kResolutionKey).toString();
    property.accessorValue = object.value(QStringLiteral("accessorValue"));
    const QJsonArray sourceArray = object.value(kSourcesKey).toArray();
    for (const QJsonValue &source : sourceArray) {
        property.sources.append(MetadataValueSource::fromJson(source.toObject()));
    }
    return property;
}

QJsonObject NonCanonicalMetadataEntry::toJson() const
{
    return {{kFamilyKey, family}, {kEntryKey, key}, {kValueKey, value}};
}

NonCanonicalMetadataEntry NonCanonicalMetadataEntry::fromJson(const QJsonObject &object)
{
    return {object.value(kFamilyKey).toString(), object.value(kEntryKey).toString(),
            object.value(kValueKey)};
}

QJsonObject MetadataTechnical::toJson() const
{
    return {{kCameraMakeKey, cameraMake},
            {kCameraModelKey, cameraModel},
            {kLensModelKey, lensModel},
            {kPixelWidthKey, pixelWidth},
            {kPixelHeightKey, pixelHeight},
            {kRotationKey, rotationDegrees},
            {kDurationKey, static_cast<double>(durationMs)},
            {kHasAudioKey, hasAudio}};
}

MetadataTechnical MetadataTechnical::fromJson(const QJsonObject &object)
{
    MetadataTechnical technical;
    technical.cameraMake = object.value(kCameraMakeKey).toString();
    technical.cameraModel = object.value(kCameraModelKey).toString();
    technical.lensModel = object.value(kLensModelKey).toString();
    technical.pixelWidth = object.value(kPixelWidthKey).toInt();
    technical.pixelHeight = object.value(kPixelHeightKey).toInt();
    technical.rotationDegrees = object.value(kRotationKey).toInt();
    technical.durationMs = static_cast<qint64>(object.value(kDurationKey).toDouble());
    technical.hasAudio = object.value(kHasAudioKey).toBool();
    return technical;
}

CaptureTime CaptureTime::fromLocalWallClock(const QDateTime &wallClock)
{
    CaptureTime time;
    time.m_wallClock = wallClock;
    time.m_wallClock.setTimeSpec(Qt::LocalTime);
    return time;
}

CaptureTime CaptureTime::fromOffset(const QDateTime &wallClock, int utcOffsetSeconds)
{
    CaptureTime time;
    time.m_wallClock = wallClock;
    time.m_wallClock.setTimeSpec(Qt::LocalTime);
    time.m_utcOffsetSeconds = utcOffsetSeconds;
    return time;
}

bool CaptureTime::isValid() const
{
    return m_wallClock.isValid();
}

const QDateTime &CaptureTime::wallClock() const
{
    return m_wallClock;
}

std::optional<int> CaptureTime::utcOffsetSeconds() const
{
    return m_utcOffsetSeconds;
}

bool CaptureTime::hasKnownOffset() const
{
    return m_utcOffsetSeconds.has_value();
}

std::optional<QDateTime> CaptureTime::toUtc() const
{
    if (!isValid() || !m_utcOffsetSeconds) {
        return std::nullopt;
    }
    QDateTime resolved = m_wallClock;
    resolved.setTimeZone(QTimeZone(*m_utcOffsetSeconds));
    return resolved.toUTC();
}

qint64 CaptureTime::sortKeyMSecs() const
{
    if (!isValid()) {
        return std::numeric_limits<qint64>::min();
    }
    QDateTime asUtc = m_wallClock;
    asUtc.setTimeSpec(Qt::UTC);
    return asUtc.toMSecsSinceEpoch();
}

QJsonObject CaptureTime::toJson() const
{
    QJsonObject object;
    object.insert(kWallClockKey,
                  m_wallClock.isValid() ? m_wallClock.toString(Qt::ISODateWithMs) : QString());
    if (m_utcOffsetSeconds) {
        object.insert(kUtcOffsetKey, *m_utcOffsetSeconds);
    }
    return object;
}

CaptureTime CaptureTime::fromJson(const QJsonObject &object)
{
    CaptureTime time;
    const QString wallClock = object.value(kWallClockKey).toString();
    if (!wallClock.isEmpty()) {
        time.m_wallClock = QDateTime::fromString(wallClock, Qt::ISODateWithMs);
        time.m_wallClock.setTimeSpec(Qt::LocalTime);
    }
    if (object.contains(kUtcOffsetKey)) {
        time.m_utcOffsetSeconds = object.value(kUtcOffsetKey).toInt();
    }
    return time;
}

QJsonObject MetadataConflict::toJson() const
{
    QJsonArray sourceArray;
    for (const MetadataValueSource &source : sources) {
        sourceArray.append(source.toJson());
    }
    return {{kPropertyIdKey, propertyId},
            {kResolutionKey, resolution},
            {kSourcesKey, sourceArray}};
}

MetadataConflict MetadataConflict::fromJson(const QJsonObject &object)
{
    MetadataConflict conflict;
    conflict.propertyId = object.value(kPropertyIdKey).toString();
    conflict.resolution = object.value(kResolutionKey).toString();
    const QJsonArray sourceArray = object.value(kSourcesKey).toArray();
    for (const QJsonValue &source : sourceArray) {
        conflict.sources.append(MetadataValueSource::fromJson(source.toObject()));
    }
    return conflict;
}

CaptureTime MediaMetadata::dateCreated() const
{
    return CaptureTime::fromJson(
            canonicalValue(*this, QStringLiteral("iptc.photo.dateCreated"),
                           QStringLiteral("iptc.video.dateCreated"))
                    .toObject());
}

QString MediaMetadata::title() const
{
    return stringProperty(*this, QStringLiteral("iptc.photo.title"),
                          QStringLiteral("iptc.video.title"));
}

QString MediaMetadata::description() const
{
    return stringProperty(*this, QStringLiteral("iptc.photo.description"),
                          QStringLiteral("iptc.video.description"));
}

QString MediaMetadata::headline() const
{
    return stringProperty(*this, QStringLiteral("iptc.photo.headline"),
                          QStringLiteral("iptc.video.headline"));
}

QStringList MediaMetadata::keywords() const
{
    const QJsonValue value = canonicalValue(*this, QStringLiteral("iptc.photo.keywords"),
                                            QStringLiteral("iptc.video.keywords"));
    QJsonArray values = value.toArray();
    if (value.isObject()) {
        const QJsonValue defaultText = value.toObject().value(QStringLiteral("x-default"));
        if (defaultText.isString()) {
            values.append(defaultText);
        }
    }
    QStringList result;
    result.reserve(values.size());
    for (const QJsonValue &value : values) {
        result.append(value.toString());
    }
    return result;
}

int MediaMetadata::rating() const
{
    return canonicalValue(*this, QStringLiteral("iptc.photo.imageRating"),
                          QStringLiteral("iptc.video.workflowRating"))
            .toInt();
}

QString MediaMetadata::creator() const
{
    return stringProperty(*this, QStringLiteral("iptc.photo.creator"),
                          QStringLiteral("iptc.video.creator"));
}

std::optional<GeoLocation> MediaMetadata::locationCreated() const
{
    const QJsonValue value =
            canonicalValue(*this, QStringLiteral("iptc.photo.locationCreated"),
                           QStringLiteral("iptc.video.locationShot"));
    return locationProperty(value);
}

std::optional<GeoLocation> MediaMetadata::locationShown() const
{
    const QJsonValue value =
            canonicalValue(*this, QStringLiteral("iptc.photo.locationShownInTheImage"),
                           QStringLiteral("iptc.video.locationShown"));
    return locationProperty(value);
}

void MediaMetadata::setDateCreated(const CaptureTime &value, MetadataOrigin origin)
{
    QList<MetadataValueSource> sources;
    if (origin != MetadataOrigin::Unknown) {
        sources.append({origin, value.toJson()});
    }
    setValue(*this, QStringLiteral("iptc.photo.dateCreated"),
             QStringLiteral("iptc.video.dateCreated"), value.toJson(),
             QStringLiteral("resolved"), std::move(sources));
}

void MediaMetadata::setTitle(QString value)
{
    setValue(*this, QStringLiteral("iptc.photo.title"), QStringLiteral("iptc.video.title"),
             std::move(value));
}

void MediaMetadata::setDescription(QString value)
{
    setValue(*this, QStringLiteral("iptc.photo.description"),
             QStringLiteral("iptc.video.description"), std::move(value));
}

void MediaMetadata::setHeadline(QString value)
{
    setValue(*this, QStringLiteral("iptc.photo.headline"),
             QStringLiteral("iptc.video.headline"), std::move(value));
}

void MediaMetadata::setKeywords(QStringList value)
{
    setValue(*this, QStringLiteral("iptc.photo.keywords"),
             QStringLiteral("iptc.video.keywords"), QJsonArray::fromStringList(value));
}

void MediaMetadata::setRating(int value)
{
    setValue(*this, QStringLiteral("iptc.photo.imageRating"),
             QStringLiteral("iptc.video.workflowRating"), value);
}

void MediaMetadata::setCreator(QString value)
{
    setValue(*this, QStringLiteral("iptc.photo.creator"), QStringLiteral("iptc.video.creator"),
             std::move(value));
}

void MediaMetadata::setLocationCreated(std::optional<GeoLocation> value)
{
    if (value && !value->isValid()) {
        value.reset();
    }
    setValue(*this, QStringLiteral("iptc.photo.locationCreated"),
             QStringLiteral("iptc.video.locationShot"),
             value ? QJsonValue(value->toJson()) : QJsonValue(QJsonValue::Null));
}

void MediaMetadata::setLocationShown(std::optional<GeoLocation> value)
{
    if (value && !value->isValid()) {
        value.reset();
    }
    setValue(*this, QStringLiteral("iptc.photo.locationShownInTheImage"),
             QStringLiteral("iptc.video.locationShown"),
             value ? QJsonValue(value->toJson()) : QJsonValue(QJsonValue::Null));
}

const CanonicalPropertyValue *MediaMetadata::canonicalProperty(const QString &id) const
{
    const auto it = canonicalProperties.constFind(id);
    return it == canonicalProperties.constEnd() ? nullptr : &it.value();
}

void MediaMetadata::setCanonicalProperty(QString id, CanonicalPropertyValue value)
{
    canonicalProperties.insert(std::move(id), std::move(value));
}

void MediaMetadata::normalize()
{
    int rotation = technical.rotationDegrees % 360;
    if (rotation < 0) {
        rotation += 360;
    }
    rotation = ((rotation + 45) / 90 % 4) * 90;
    technical.rotationDegrees = rotation;

    const QString ratingId = propertyId(domain, QStringLiteral("iptc.photo.imageRating"),
                                         QStringLiteral("iptc.video.workflowRating"));
    CanonicalPropertyValue ratingProperty;
    if (const auto *existing = canonicalProperty(ratingId)) {
        ratingProperty = *existing;
    }
    ratingProperty.value = std::clamp(rating(), 0, 5);
    setCanonicalProperty(ratingId, std::move(ratingProperty));

    technical.pixelWidth = std::max(technical.pixelWidth, 0);
    technical.pixelHeight = std::max(technical.pixelHeight, 0);
    technical.durationMs = std::max<qint64>(technical.durationMs, 0);
}

QStringList MediaMetadata::knownKeys()
{
    return {
        kDomainKey, kFileNameKey, kFolderPathKey, kTechnicalKey, kCanonicalPropertiesKey,
        kNonCanonicalEntriesKey, kConflictsKey,
    };
}

const QJsonObject &MediaMetadata::unrecognizedFields() const
{
    return m_unrecognizedFields;
}

void MediaMetadata::setUnrecognizedFields(QJsonObject fields)
{
    m_unrecognizedFields = std::move(fields);
}

QJsonObject MediaMetadata::toJson() const
{
    QJsonObject object;
    object.insert(kSchemaVersionKey, kRecordSchemaVersion);
    object.insert(kDomainKey, toString(domain));
    object.insert(kFileNameKey, fileName);
    object.insert(kFolderPathKey, folderPath);
    object.insert(kTechnicalKey, technical.toJson());

    QJsonObject properties;
    for (auto it = canonicalProperties.constBegin(); it != canonicalProperties.constEnd(); ++it) {
        properties.insert(it.key(), it.value().toJson());
    }
    object.insert(kCanonicalPropertiesKey, properties);

    QJsonArray entries;
    for (const NonCanonicalMetadataEntry &entry : nonCanonicalEntries) {
        entries.append(entry.toJson());
    }
    object.insert(kNonCanonicalEntriesKey, entries);

    QJsonArray conflictArray;
    for (const MetadataConflict &conflict : conflicts) {
        conflictArray.append(conflict.toJson());
    }
    object.insert(kConflictsKey, conflictArray);

    mergeUnknownFields(object, m_unrecognizedFields);
    return object;
}

MediaMetadata MediaMetadata::fromJson(const QJsonObject &object)
{
    MediaMetadata metadata;
    metadata.domain = metadataDomainFromString(object.value(kDomainKey).toString());
    metadata.fileName = object.value(kFileNameKey).toString();
    metadata.folderPath = object.value(kFolderPathKey).toString();
    metadata.technical = MetadataTechnical::fromJson(object.value(kTechnicalKey).toObject());

    const QJsonObject properties = object.value(kCanonicalPropertiesKey).toObject();
    for (auto it = properties.constBegin(); it != properties.constEnd(); ++it) {
        metadata.canonicalProperties.insert(
                it.key(), CanonicalPropertyValue::fromJson(it.value().toObject()));
    }

    const QJsonArray entries = object.value(kNonCanonicalEntriesKey).toArray();
    for (const QJsonValue &entry : entries) {
        metadata.nonCanonicalEntries.append(NonCanonicalMetadataEntry::fromJson(entry.toObject()));
    }

    const QJsonArray conflictArray = object.value(kConflictsKey).toArray();
    for (const QJsonValue &conflict : conflictArray) {
        metadata.conflicts.append(MetadataConflict::fromJson(conflict.toObject()));
    }

    metadata.setUnrecognizedFields(unknownFields(object, knownKeys()));
    return metadata;
}

} // namespace pimio::core
