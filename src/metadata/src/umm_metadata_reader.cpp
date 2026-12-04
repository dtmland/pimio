#include "pimio/metadata/umm_metadata_reader.h"

#include "umm_worker.h"

#include <umm/umm.hpp>

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QTime>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <type_traits>
#include <variant>

namespace pimio::metadata {
namespace {

std::filesystem::path filePath(const QString &path)
{
#ifdef Q_OS_WIN
    return std::filesystem::path(path.toStdWString());
#else
    const QByteArray utf8 = path.toUtf8();
    const auto *first = reinterpret_cast<const char8_t *>(utf8.constData());
    return std::filesystem::path(std::u8string(first, first + utf8.size()));
#endif
}

QString fromUtf8(const std::string &value)
{
    return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
}

core::MetadataOrigin originFor(const umm::SourceRef &source)
{
    if (source.container == "embedded") {
        return core::MetadataOrigin::Embedded;
    }
    if (source.container == "sidecar") {
        return core::MetadataOrigin::Sidecar;
    }
    if (source.container.starts_with("cast:")) {
        return core::MetadataOrigin::Inferred;
    }
    return core::MetadataOrigin::Unknown;
}

QString resolutionName(umm::Resolution resolution)
{
    switch (resolution) {
    case umm::Resolution::single:
        return QStringLiteral("single");
    case umm::Resolution::equivalent:
        return QStringLiteral("equivalent");
    case umm::Resolution::reconciled:
        return QStringLiteral("reconciled");
    case umm::Resolution::conflict:
        return QStringLiteral("conflict");
    }
    return {};
}

QJsonValue toJson(const umm::Value &value);

QJsonObject toJson(const umm::Structure &structure)
{
    QJsonObject object;
    for (const auto &[key, value] : structure) {
        object.insert(QString::fromUtf8(key.data(), static_cast<qsizetype>(key.size())),
                      toJson(value));
    }
    return object;
}

QJsonObject dateTimeJson(const umm::DateTime &dateTime)
{
    QJsonObject object;
    object.insert(QStringLiteral("year"), dateTime.year);
    if (dateTime.month) {
        object.insert(QStringLiteral("month"), *dateTime.month);
    }
    if (dateTime.day) {
        object.insert(QStringLiteral("day"), *dateTime.day);
    }
    if (dateTime.hour) {
        object.insert(QStringLiteral("hour"), *dateTime.hour);
    }
    if (dateTime.minute) {
        object.insert(QStringLiteral("minute"), *dateTime.minute);
    }
    if (dateTime.second) {
        object.insert(QStringLiteral("second"), *dateTime.second);
    }
    if (dateTime.subsecond_ns) {
        object.insert(QStringLiteral("subsecondNanoseconds"), *dateTime.subsecond_ns);
    }
    if (dateTime.utc_offset_minutes) {
        object.insert(QStringLiteral("utcOffsetMinutes"), *dateTime.utc_offset_minutes);
    }
    return object;
}

QJsonValue toJson(const umm::Value &value)
{
    return std::visit(
            [](const auto &item) -> QJsonValue {
                using T = std::decay_t<decltype(item)>;
                if constexpr (std::is_same_v<T, std::string>) {
                    return fromUtf8(item);
                } else if constexpr (std::is_same_v<T, umm::LangAlt>) {
                    QJsonObject object;
                    for (const auto &[language, text] : item) {
                        object.insert(QString::fromUtf8(language.data(),
                                                        static_cast<qsizetype>(language.size())),
                                      fromUtf8(text));
                    }
                    return object;
                } else if constexpr (std::is_same_v<T, std::vector<std::string>>) {
                    QJsonArray array;
                    for (const std::string &text : item) {
                        array.append(fromUtf8(text));
                    }
                    return array;
                } else if constexpr (std::is_same_v<T, std::int64_t>) {
                    return static_cast<double>(item);
                } else if constexpr (std::is_same_v<T, double>) {
                    return item;
                } else if constexpr (std::is_same_v<T, bool>) {
                    return item;
                } else if constexpr (std::is_same_v<T, umm::Rational>) {
                    return QJsonObject{{QStringLiteral("numerator"),
                                        static_cast<double>(item.numerator)},
                                       {QStringLiteral("denominator"),
                                        static_cast<double>(item.denominator)}};
                } else if constexpr (std::is_same_v<T, umm::DateTime>) {
                    return dateTimeJson(item);
                } else if constexpr (std::is_same_v<T, umm::GpsCoordinate>) {
                    QJsonObject object{{QStringLiteral("latitude"), item.latitude},
                                       {QStringLiteral("longitude"), item.longitude}};
                    if (item.altitude_meters) {
                        object.insert(QStringLiteral("altitudeMetres"), *item.altitude_meters);
                    }
                    if (item.gps_time) {
                        object.insert(QStringLiteral("gpsTime"), dateTimeJson(*item.gps_time));
                    }
                    return object;
                } else if constexpr (std::is_same_v<T, umm::Structure>) {
                    return toJson(item);
                } else {
                    QJsonArray array;
                    for (const umm::Structure &structure : item) {
                        array.append(toJson(structure));
                    }
                    return array;
                }
            },
            value.data);
}

QJsonValue coreDateTimeValue(const umm::Value &value)
{
    const auto *dateTime = std::get_if<umm::DateTime>(&value.data);
    if (dateTime == nullptr || !dateTime->month || !dateTime->day || !dateTime->hour
        || !dateTime->minute) {
        return toJson(value);
    }

    const QDate date(dateTime->year, *dateTime->month, *dateTime->day);
    const QTime time(*dateTime->hour, *dateTime->minute, dateTime->second.value_or(0),
                     dateTime->subsecond_ns.value_or(0) / 1'000'000);
    if (!date.isValid() || !time.isValid()) {
        return toJson(value);
    }

    const QDateTime wallClock(date, time, Qt::LocalTime);
    core::CaptureTime captureTime = dateTime->utc_offset_minutes
                                            ? core::CaptureTime::fromOffset(
                                                      wallClock,
                                                      *dateTime->utc_offset_minutes * 60)
                                            : core::CaptureTime::fromLocalWallClock(wallClock);
    return captureTime.toJson();
}

QJsonValue canonicalJson(const std::string &id, const umm::Value &value)
{
    if (id == "iptc.photo.dateCreated" || id == "iptc.video.dateCreated") {
        return coreDateTimeValue(value);
    }
    return toJson(value);
}

QJsonValue numberField(const QJsonObject &object, const QString &key)
{
    return object.value(key);
}

void setVideoTechnical(core::MediaMetadata *metadata, const umm::Metadata &source)
{
    if (const auto duration = source.get("iptc.video.fileDuration")) {
        const QJsonObject durationObject = toJson(duration->value).toObject();
        bool ok = false;
        const double seconds =
                numberField(durationObject, QStringLiteral("timeValue")).toString().toDouble(&ok);
        if (ok && std::isfinite(seconds) && seconds >= 0.0) {
            metadata->technical.durationMs = qRound64(seconds * 1000.0);
        }
    }

    if (const auto frameSize = source.get("iptc.video.frameSize")) {
        const QJsonObject frame = toJson(frameSize->value).toObject();
        metadata->technical.pixelWidth =
                qMax(0, qRound(numberField(frame, QStringLiteral("widthPixels")).toDouble()));
        metadata->technical.pixelHeight =
                qMax(0, qRound(numberField(frame, QStringLiteral("heightPixels")).toDouble()));
    }

    metadata->technical.hasAudio = source.get("iptc.video.audioChannels").has_value()
                                   || source.get("iptc.video.audioSampleRate").has_value();

    if (const auto orientation = source.get("iptc.video.orientation")) {
        int value = 0;
        if (const auto *integer = std::get_if<std::int64_t>(&orientation->value.data)) {
            value = static_cast<int>(*integer);
        } else if (const auto *real = std::get_if<double>(&orientation->value.data)) {
            value = qRound(*real);
        }
        switch (value) {
        case 3:
            metadata->technical.rotationDegrees = 180;
            break;
        case 6:
            metadata->technical.rotationDegrees = 90;
            break;
        case 8:
            metadata->technical.rotationDegrees = 270;
            break;
        default:
            break;
        }
    }
}

void setTechnical(core::MediaMetadata *metadata, const umm::Metadata &source)
{
    const umm::TechnicalInfo &technical = source.technical();
    if (technical.cameraMake) {
        metadata->technical.cameraMake = fromUtf8(technical.cameraMake->value);
    }
    if (technical.cameraModel) {
        metadata->technical.cameraModel = fromUtf8(technical.cameraModel->value);
    }
    if (technical.lensModel) {
        metadata->technical.lensModel = fromUtf8(technical.lensModel->value);
    }
    if (technical.pixelSize) {
        metadata->technical.pixelWidth = qMax(0, technical.pixelSize->value.width);
        metadata->technical.pixelHeight = qMax(0, technical.pixelSize->value.height);
    }
    if (technical.orientation) {
        const int orientation = technical.orientation->value.exif;
        switch (orientation) {
        case 3:
            metadata->technical.rotationDegrees = 180;
            break;
        case 6:
            metadata->technical.rotationDegrees = 90;
            break;
        case 8:
            metadata->technical.rotationDegrees = 270;
            break;
        default:
            metadata->technical.rotationDegrees = qRound(technical.orientation->value.degrees);
            break;
        }
    }
}

core::ErrorCode errorCodeFor(umm::ErrorCode code)
{
    switch (code) {
    case umm::ErrorCode::io_not_found:
        return core::ErrorCode::NotFound;
    case umm::ErrorCode::io_read_failed:
        return core::ErrorCode::PermissionDenied;
    case umm::ErrorCode::format_corrupt:
        return core::ErrorCode::CorruptData;
    case umm::ErrorCode::backend_timeout:
    case umm::ErrorCode::deadline_exceeded:
        return core::ErrorCode::Timeout;
    case umm::ErrorCode::cancelled:
        return core::ErrorCode::Cancelled;
    case umm::ErrorCode::conflict_unresolved:
        return core::ErrorCode::Conflict;
    case umm::ErrorCode::format_unrecognized:
    case umm::ErrorCode::backend_unavailable:
    case umm::ErrorCode::unsupported_type:
    case umm::ErrorCode::unsupported_capability:
        return core::ErrorCode::UnsupportedMedia;
    case umm::ErrorCode::io_write_failed:
    case umm::ErrorCode::backend_failed:
    case umm::ErrorCode::invalid_value:
    case umm::ErrorCode::unknown_property:
    case umm::ErrorCode::internal:
        return core::ErrorCode::Internal;
    }
    return core::ErrorCode::Internal;
}

core::Error makeError(const umm::Error &error, const QString &path)
{
    return core::Error(errorCodeFor(error.code), fromUtf8(error.message))
            .withContext(QJsonObject{{QStringLiteral("path"), path}});
}

std::optional<umm::Error> addConflicts(core::MediaMetadata *metadata,
                                       const umm::Metadata &source,
                                       const std::filesystem::path &path);

std::optional<core::MetadataReadResult> convertReadResult(const QString &absolutePath,
                                                          const umm::Metadata &source,
                                                          core::Error *error)
{
    core::MetadataReadResult readResult;
    core::MediaMetadata &metadata = readResult.metadata;
    switch (source.mediaDomain()) {
    case umm::MediaDomain::photo:
        metadata.domain = core::MetadataDomain::Photo;
        break;
    case umm::MediaDomain::video:
        metadata.domain = core::MetadataDomain::Video;
        break;
    case umm::MediaDomain::unknown:
        metadata.domain = core::MetadataDomain::Unknown;
        break;
    }
    const QFileInfo fileInfo(absolutePath);
    metadata.fileName = fileInfo.fileName();
    metadata.folderPath = fileInfo.path();

    for (const std::string &id : source.propertyIds()) {
        const auto property = source.get(id);
        if (!property) {
            continue;
        }
        const QJsonValue value = canonicalJson(id, property->value);
        core::CanonicalPropertyValue converted;
        converted.value = value;
        converted.resolution = resolutionName(property->resolution);
        const auto accessor = id == "iptc.photo.keywords" || id == "iptc.video.keywords"
                                      ? source.keywords()
                              : id == "iptc.photo.creator" || id == "iptc.video.creator"
                                      ? source.creator()
                                      : std::nullopt;
        if (accessor) {
            converted.accessorValue = toJson(accessor->value);
        }
        for (const umm::SourceRef &sourceRef : property->sources) {
            converted.sources.append({originFor(sourceRef), value});
            if (sourceRef.container == "sidecar") {
                readResult.usedSidecar = true;
            }
        }
        metadata.setCanonicalProperty(fromUtf8(id), std::move(converted));
    }

    for (const umm::BaseEntry &entry : source.dumpUnmapped()) {
        metadata.nonCanonicalEntries.append(
                {fromUtf8(entry.key.family), fromUtf8(entry.key.key), fromUtf8(entry.value)});
    }

    setTechnical(&metadata, source);
    if (metadata.domain == core::MetadataDomain::Video) {
        setVideoTechnical(&metadata, source);
    }
    if (const auto conflictError =
                addConflicts(&metadata, source, filePath(absolutePath))) {
        *error = makeError(*conflictError, absolutePath);
        return std::nullopt;
    }

    if (!metadata.canonicalProperty(QStringLiteral("iptc.photo.dateCreated"))
        && !metadata.canonicalProperty(QStringLiteral("iptc.video.dateCreated"))) {
        const QDateTime modified = fileInfo.lastModified();
        if (modified.isValid()) {
            metadata.setDateCreated(core::CaptureTime::fromLocalWallClock(modified),
                                    core::MetadataOrigin::FileSystem);
        }
    }
    metadata.normalize();
    *error = {};
    return readResult;
}

std::optional<umm::Error> addConflicts(core::MediaMetadata *metadata,
                                       const umm::Metadata &source,
                                       const std::filesystem::path &path)
{
    if (source.conflictedPropertyIds().empty()) {
        return std::nullopt;
    }
    const auto report = umm::detectConflict(path);
    if (!report) {
        return report.error();
    }
    for (const umm::ConflictEntry &entry : report.value().entries) {
        core::MetadataConflict conflict;
        conflict.propertyId = fromUtf8(entry.property_id);
        conflict.resolution = resolutionName(entry.resolution);
        for (const umm::ConflictCandidate &candidate : entry.candidates) {
            const QJsonValue value = canonicalJson(entry.property_id, candidate.value);
            for (const umm::SourceRef &source : candidate.sources) {
                conflict.sources.append({originFor(source), value});
            }
        }
        metadata->conflicts.append(std::move(conflict));
    }
    return std::nullopt;
}

bool hasReadableCategory(const umm::CategoryAccess &categories)
{
    return categories.exif != umm::Access::none || categories.iptc_iim != umm::Access::none
           || categories.xmp != umm::Access::none || categories.icc != umm::Access::none
           || categories.thumbnail != umm::Access::none;
}

void configureExifTool()
{
    static std::once_flag once;
    std::call_once(once, [] {
        umm::ExifToolConfig config;
        const QString configured = qEnvironmentVariable("PIMIO_EXIFTOOL_EXECUTABLE");
        if (!configured.isEmpty()) {
            config.exiftool_script = filePath(configured);
        } else {
            const QString appDirectory = QCoreApplication::applicationDirPath();
#ifdef Q_OS_MACOS
            const QString packaged =
                    QDir(appDirectory).filePath(QStringLiteral("../Resources/exiftool/exiftool"));
#else
            const QString packaged =
                    QDir(appDirectory).filePath(QStringLiteral("../share/pimio/exiftool/exiftool"));
#endif
            config.exiftool_script = filePath(
                    QFileInfo(packaged).isFile() ? packaged : QStringLiteral(PIMIO_EXIFTOOL_SCRIPT));
        }

        const QString configuredPerl = qEnvironmentVariable("PIMIO_PERL_EXECUTABLE");
        config.perl_interpreter = filePath(
                configuredPerl.isEmpty() ? QStringLiteral(PIMIO_EXIFTOOL_PERL) : configuredPerl);
        config.max_processes = 1;
        umm::BackendManager::instance().configureExifTool(std::move(config));
    });
}

} // namespace

UmmMetadataReader::UmmMetadataReader()
{
    UmmWorker::instance().run([] { configureExifTool(); });
}

UmmMetadataReader::~UmmMetadataReader() = default;

bool UmmMetadataReader::supports(const QString &absolutePath) const
{
    return UmmWorker::instance().run([&absolutePath] {
        const auto capabilities = umm::capabilities(filePath(absolutePath));
        if (!capabilities) {
            return false;
        }
        return std::any_of(capabilities.value().backends.cbegin(),
                           capabilities.value().backends.cend(),
                           [](const umm::BackendCapability &backend) {
                               return hasReadableCategory(backend.categories);
                           });
    });
}

std::optional<core::MetadataReadResult>
UmmMetadataReader::read(const QString &absolutePath, core::Error *error) const
{
    core::Error localError;
    if (error == nullptr) {
        error = &localError;
    }

    return UmmWorker::instance().run([&absolutePath, error] {
        umm::ReadOptions options;
        options.upcast = std::vector<std::string>{"videoTechnical"};
        auto result = umm::read(filePath(absolutePath), std::move(options));
        if (!result) {
            *error = makeError(result.error(), absolutePath);
            return std::optional<core::MetadataReadResult>();
        }

        return convertReadResult(absolutePath, result.value(), error);
    });
}

QList<core::MetadataReadOutcome>
UmmMetadataReader::readMany(const QStringList &absolutePaths,
                            const std::atomic<bool> &isCancelled, core::Error *error) const
{
    core::Error localError;
    if (error == nullptr) {
        error = &localError;
    }

    return UmmWorker::instance().run([&absolutePaths, &isCancelled, error] {
        *error = {};

        QList<core::MetadataReadOutcome> outcomes;
        outcomes.reserve(absolutePaths.size());
        if (absolutePaths.isEmpty()) {
            return outcomes;
        }

        umm::ReadOptions options;
        options.upcast = std::vector<std::string>{"videoTechnical"};
        options.properties.emplace();
        for (const umm::PropertyDef &property : umm::registry().all()) {
            options.properties->emplace_back(property.id);
        }
        for (const std::string_view property : umm::kTechnicalPropertyIds) {
            options.properties->emplace_back(property);
        }

        std::vector<std::filesystem::path> paths;
        paths.reserve(static_cast<std::size_t>(absolutePaths.size()));
        for (const QString &path : absolutePaths) {
            paths.push_back(filePath(path));
        }
        if (isCancelled.load()) {
            *error = core::Error::cancelled();
            return outcomes;
        }

        umm::CancelToken cancel = umm::CancelToken::create();
        options.cancel = cancel;
        std::atomic<bool> finished{false};
        std::thread cancellationMonitor([&isCancelled, &finished, &cancel] {
            while (!finished.load()) {
                if (isCancelled.load()) {
                    cancel.cancel();
                    return;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        });

        std::size_t nextOutcome = 0;
        const auto batchResult = umm::readMany(
                paths, std::move(options),
                [&outcomes, &absolutePaths, &nextOutcome](const std::filesystem::path &,
                                                           umm::Result<umm::Metadata> result) {
                    if (nextOutcome >= static_cast<std::size_t>(absolutePaths.size())) {
                        return;
                    }
                    const QString &absolutePath =
                            absolutePaths.at(static_cast<qsizetype>(nextOutcome++));
                    if (!result) {
                        outcomes.append({absolutePath, std::nullopt,
                                         makeError(result.error(), absolutePath)});
                        return;
                    }
                    core::Error conversionError;
                    auto converted =
                            convertReadResult(absolutePath, result.value(), &conversionError);
                    outcomes.append(
                            {absolutePath, std::move(converted), std::move(conversionError)});
                });
        finished.store(true);
        cancellationMonitor.join();

        if (!batchResult) {
            *error = makeError(batchResult.error(), absolutePaths.constFirst());
            return QList<core::MetadataReadOutcome>();
        }
        return outcomes;
    });
}

} // namespace pimio::metadata
