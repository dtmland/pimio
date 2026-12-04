#include "pimio/metadata/umm_metadata_writer.h"

#include "pimio/metadata/umm_metadata_reader.h"

#include "umm_worker.h"

#include <umm/capabilities.hpp>
#include <umm/registry.hpp>
#include <umm/umm.hpp>

#include <QCryptographicHash>
#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QScopeGuard>
#include <QSet>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <limits>
#include <optional>
#include <string>
#include <thread>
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

QString fromFilePath(const std::filesystem::path &path)
{
#ifdef Q_OS_WIN
    return QString::fromStdWString(path.wstring());
#else
    const std::u8string utf8 = path.u8string();
    return QString::fromUtf8(reinterpret_cast<const char *>(utf8.data()),
                             static_cast<qsizetype>(utf8.size()));
#endif
}

QString fromUtf8(const std::string &value)
{
    return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
}

std::string toUtf8(const QString &value)
{
    const QByteArray utf8 = value.toUtf8();
    return {utf8.constData(), static_cast<std::size_t>(utf8.size())};
}

QString sha256(const QString &path)
{
    QFile file(path);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!file.open(QIODevice::ReadOnly) || !hash.addData(&file)) {
        return {};
    }
    return QString::fromLatin1(hash.result().toHex());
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
        return core::ErrorCode::StorageUnavailable;
    case umm::ErrorCode::backend_failed:
    case umm::ErrorCode::invalid_value:
    case umm::ErrorCode::unknown_property:
    case umm::ErrorCode::internal:
        return core::ErrorCode::Internal;
    }
    return core::ErrorCode::Internal;
}

void assignError(core::Error *error, core::ErrorCode code, const QString &message,
                 const QString &path)
{
    if (error) {
        *error = core::Error(code, message)
                         .withContext({{QStringLiteral("path"), path}});
    }
}

void assignError(core::Error *error, const umm::Error &source, const QString &path)
{
    assignError(error, errorCodeFor(source.code), fromUtf8(source.message), path);
}

std::optional<int> optionalInt(const QJsonObject &object, const QString &key)
{
    const QJsonValue value = object.value(key);
    return value.isDouble() ? std::optional<int>(value.toInt()) : std::nullopt;
}

std::optional<umm::DateTime> dateTimeFromJson(const QJsonObject &object)
{
    if (object.contains(QStringLiteral("wallClock"))) {
        const QDateTime wallClock = QDateTime::fromString(
                object.value(QStringLiteral("wallClock")).toString(), Qt::ISODateWithMs);
        if (!wallClock.isValid()) {
            return std::nullopt;
        }
        umm::DateTime result;
        result.year = wallClock.date().year();
        result.month = wallClock.date().month();
        result.day = wallClock.date().day();
        result.hour = wallClock.time().hour();
        result.minute = wallClock.time().minute();
        result.second = wallClock.time().second();
        result.subsecond_ns = wallClock.time().msec() * 1'000'000;
        if (object.contains(QStringLiteral("utcOffsetSeconds"))) {
            result.utc_offset_minutes =
                    object.value(QStringLiteral("utcOffsetSeconds")).toInt() / 60;
        }
        return result;
    }

    const auto year = optionalInt(object, QStringLiteral("year"));
    if (!year) {
        return std::nullopt;
    }
    umm::DateTime result;
    result.year = *year;
    result.month = optionalInt(object, QStringLiteral("month"));
    result.day = optionalInt(object, QStringLiteral("day"));
    result.hour = optionalInt(object, QStringLiteral("hour"));
    result.minute = optionalInt(object, QStringLiteral("minute"));
    result.second = optionalInt(object, QStringLiteral("second"));
    result.subsecond_ns = optionalInt(object, QStringLiteral("subsecondNanoseconds"));
    result.utc_offset_minutes = optionalInt(object, QStringLiteral("utcOffsetMinutes"));
    return result;
}

std::optional<umm::Value> nestedValue(const QJsonValue &json);

std::optional<umm::Structure> structureFromJson(const QJsonObject &object)
{
    umm::Structure result;
    for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
        const auto value = nestedValue(it.value());
        if (!value) {
            return std::nullopt;
        }
        result.emplace(toUtf8(it.key()), *value);
    }
    return result;
}

std::optional<umm::Value> nestedValue(const QJsonValue &json)
{
    umm::Value result;
    if (json.isString()) {
        result.data = toUtf8(json.toString());
    } else if (json.isBool()) {
        result.data = json.toBool();
    } else if (json.isDouble()) {
        const double number = json.toDouble();
        if (std::trunc(number) == number
            && number >= static_cast<double>(std::numeric_limits<std::int64_t>::min())
            && number <= static_cast<double>(std::numeric_limits<std::int64_t>::max())) {
            result.data = static_cast<std::int64_t>(number);
        } else {
            result.data = number;
        }
    } else if (json.isObject()) {
        const QJsonObject object = json.toObject();
        if (object.contains(QStringLiteral("year"))
            || object.contains(QStringLiteral("wallClock"))) {
            const auto dateTime = dateTimeFromJson(object);
            if (!dateTime) {
                return std::nullopt;
            }
            result.data = *dateTime;
        } else if (object.contains(QStringLiteral("numerator"))
                   && object.contains(QStringLiteral("denominator"))) {
            result.data = umm::Rational{
                    static_cast<std::int64_t>(
                            object.value(QStringLiteral("numerator")).toDouble()),
                    static_cast<std::int64_t>(
                            object.value(QStringLiteral("denominator")).toDouble())};
        } else if (object.contains(QStringLiteral("x-default"))) {
            umm::LangAlt languages;
            for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
                if (!it.value().isString()) {
                    return std::nullopt;
                }
                languages.emplace(toUtf8(it.key()), toUtf8(it.value().toString()));
            }
            result.data = std::move(languages);
        } else {
            const auto structure = structureFromJson(object);
            if (!structure) {
                return std::nullopt;
            }
            result.data = *structure;
        }
    } else if (json.isArray()) {
        std::vector<std::string> strings;
        bool allStrings = true;
        for (const QJsonValue &item : json.toArray()) {
            if (!item.isString()) {
                allStrings = false;
                break;
            }
            strings.push_back(toUtf8(item.toString()));
        }
        if (allStrings) {
            result.data = std::move(strings);
        } else {
            std::vector<umm::Structure> structures;
            for (const QJsonValue &item : json.toArray()) {
                if (!item.isObject()) {
                    return std::nullopt;
                }
                const auto structure = structureFromJson(item.toObject());
                if (!structure) {
                    return std::nullopt;
                }
                structures.push_back(*structure);
            }
            result.data = std::move(structures);
        }
    } else {
        return std::nullopt;
    }
    return result;
}

std::optional<umm::Value> valueFromJson(const QJsonValue &json, umm::Datatype datatype,
                                        const std::string &propertyId)
{
    umm::Value result;
    switch (datatype) {
    case umm::Datatype::text:
        if (!json.isString()) {
            return std::nullopt;
        }
        result.data = toUtf8(json.toString());
        break;
    case umm::Datatype::lang_alt:
        if (json.isString()) {
            result.data = umm::LangAlt{{"x-default", toUtf8(json.toString())}};
        } else if (json.isObject()) {
            const auto value = nestedValue(json);
            if (!value || !std::holds_alternative<umm::LangAlt>(value->data)) {
                return std::nullopt;
            }
            result = *value;
        } else {
            return std::nullopt;
        }
        break;
    case umm::Datatype::text_list:
        if (!json.isArray()) {
            return std::nullopt;
        }
        {
            std::vector<std::string> values;
            for (const QJsonValue &item : json.toArray()) {
                if (!item.isString()) {
                    return std::nullopt;
                }
                values.push_back(toUtf8(item.toString()));
            }
            result.data = std::move(values);
        }
        break;
    case umm::Datatype::integer:
        if (!json.isDouble() || std::trunc(json.toDouble()) != json.toDouble()) {
            return std::nullopt;
        }
        result.data = static_cast<std::int64_t>(json.toDouble());
        break;
    case umm::Datatype::real:
        if (!json.isDouble()) {
            return std::nullopt;
        }
        result.data = json.toDouble();
        break;
    case umm::Datatype::boolean:
        if (!json.isBool()) {
            return std::nullopt;
        }
        result.data = json.toBool();
        break;
    case umm::Datatype::rational:
        if (!json.isObject()) {
            return std::nullopt;
        }
        {
            const QJsonObject object = json.toObject();
            if (!object.value(QStringLiteral("numerator")).isDouble()
                || !object.value(QStringLiteral("denominator")).isDouble()) {
                return std::nullopt;
            }
            result.data = umm::Rational{
                    static_cast<std::int64_t>(
                            object.value(QStringLiteral("numerator")).toDouble()),
                    static_cast<std::int64_t>(
                            object.value(QStringLiteral("denominator")).toDouble())};
        }
        break;
    case umm::Datatype::date_time:
        if (!json.isObject()) {
            return std::nullopt;
        }
        {
            const auto dateTime = dateTimeFromJson(json.toObject());
            if (!dateTime) {
                return std::nullopt;
            }
            result.data = *dateTime;
        }
        break;
    case umm::Datatype::structure:
        if (!json.isObject()) {
            return std::nullopt;
        }
        {
            const auto structure = structureFromJson(json.toObject());
            if (!structure) {
                return std::nullopt;
            }
            result.data = *structure;
        }
        break;
    case umm::Datatype::structure_list:
        if (json.isObject()
            && json.toObject().contains(QStringLiteral("latitude"))
            && json.toObject().contains(QStringLiteral("longitude"))
            && (propertyId == "iptc.photo.locationCreated"
                || propertyId == "iptc.video.locationShot"
                || propertyId == "iptc.photo.locationShown"
                || propertyId == "iptc.video.locationShown")) {
            const QJsonObject location = json.toObject();
            umm::Structure fields{
                    {"gpsLatitude", umm::Value{location.value(QStringLiteral("latitude")).toDouble()}},
                    {"gpsLongitude", umm::Value{location.value(QStringLiteral("longitude")).toDouble()}}};
            if (location.value(QStringLiteral("altitudeMetres")).isDouble()) {
                fields.emplace("gpsAltitude",
                               umm::Value{location.value(QStringLiteral("altitudeMetres"))
                                                  .toDouble()});
            }
            result.data = std::vector<umm::Structure>{std::move(fields)};
        } else if (json.isArray()) {
            std::vector<umm::Structure> structures;
            for (const QJsonValue &item : json.toArray()) {
                if (!item.isObject()) {
                    return std::nullopt;
                }
                const auto structure = structureFromJson(item.toObject());
                if (!structure) {
                    return std::nullopt;
                }
                structures.push_back(*structure);
            }
            result.data = std::move(structures);
        } else {
            return std::nullopt;
        }
        break;
    }
    return result;
}

std::optional<std::vector<std::string>> textListFromJson(const QJsonValue &json)
{
    if (json.isString()) {
        return std::vector<std::string>{toUtf8(json.toString())};
    }
    if (!json.isArray()) {
        return std::nullopt;
    }
    std::vector<std::string> values;
    for (const QJsonValue &item : json.toArray()) {
        if (!item.isString()) {
            return std::nullopt;
        }
        values.push_back(toUtf8(item.toString()));
    }
    return values;
}

bool sameValue(const core::CanonicalPropertyValue *left,
               const core::CanonicalPropertyValue *right)
{
    return (left == nullptr && right == nullptr)
           || (left != nullptr && right != nullptr && left->value == right->value);
}

const core::MetadataConflict *conflictFor(const core::MediaMetadata &metadata, const QString &id)
{
    const auto it = std::find_if(
            metadata.conflicts.cbegin(), metadata.conflicts.cend(),
            [&id](const core::MetadataConflict &conflict) { return conflict.propertyId == id; });
    return it == metadata.conflicts.cend() ? nullptr : &*it;
}

QList<QString> changedProperties(const core::MetadataWriteRequest &request,
                                 const core::MediaMetadata &current)
{
    QSet<QString> propertyIds;
    if (request.originalMetadata) {
        for (auto it = request.originalMetadata->canonicalProperties.cbegin();
             it != request.originalMetadata->canonicalProperties.cend(); ++it) {
            propertyIds.insert(it.key());
        }
        for (const core::MetadataConflict &conflict : request.originalMetadata->conflicts) {
            propertyIds.insert(conflict.propertyId);
        }
        for (auto it = request.metadata.canonicalProperties.cbegin();
             it != request.metadata.canonicalProperties.cend(); ++it) {
            propertyIds.insert(it.key());
        }
    } else {
        for (auto it = request.metadata.canonicalProperties.cbegin();
             it != request.metadata.canonicalProperties.cend(); ++it) {
            propertyIds.insert(it.key());
        }
    }

    QList<QString> changed;
    for (const QString &id : propertyIds) {
        const auto *oldValue = request.originalMetadata
                                       ? request.originalMetadata->canonicalProperty(id)
                                       : current.canonicalProperty(id);
        const auto *newValue = request.metadata.canonicalProperty(id);
        const bool conflictResolved =
                request.originalMetadata && conflictFor(*request.originalMetadata, id)
                && !conflictFor(request.metadata, id);
        if (!sameValue(oldValue, newValue) || conflictResolved) {
            changed.append(id);
        }
    }
    return changed;
}

bool writeCanonicalMetadata(const QString &path, const umm::Metadata &metadata,
                            umm::StoragePolicy policy, const umm::CancelToken &cancel,
                            core::Error *error)
{
    umm::WriteOptions options;
    options.policy = policy;
    options.durable = true;
    options.cancel = cancel;
    const auto written = umm::write(filePath(path), metadata, options);
    if (!written) {
        assignError(error, written.error(), path);
        return false;
    }
    if (written.value().written.empty()) {
        assignError(error, core::ErrorCode::UnsupportedMedia,
                    QStringLiteral("libumm reported success without writing metadata."), path);
        return false;
    }
    const auto expectedMethod = policy == umm::StoragePolicy::sidecar_only
                                        ? umm::StorageDecision::Method::sidecar
                                        : umm::StorageDecision::Method::embedded;
    if (written.value().decision.method != expectedMethod) {
        assignError(error, core::ErrorCode::Internal,
                    QStringLiteral("libumm used an unexpected metadata storage method."), path);
        return false;
    }
    return true;
}

bool resolveChoices(const QString &path, const QMap<QString, umm::Value> &choices,
                    const umm::CancelToken &cancel, bool *sidecarChanged, core::Error *error)
{
    umm::ResolveOptions options;
    options.durable = true;
    options.cancel = cancel;
    for (auto it = choices.cbegin(); it != choices.cend(); ++it) {
        const auto resolved = umm::resolveConflict(
                filePath(path), it.key().toStdString(), it.value(), options);
        if (!resolved) {
            assignError(error, resolved.error(), path);
            return false;
        }
        for (const auto &carrier : resolved.value().carriers) {
            *sidecarChanged = *sidecarChanged || carrier.container == "sidecar";
        }
    }
    return true;
}

bool writeOne(const core::MetadataWriteRequest &request, const umm::CancelToken &cancel,
              core::Error *error)
{
    if (request.sidecarOutput) {
        *request.sidecarOutput = std::nullopt;
    }
    if (request.metadataOutput) {
        *request.metadataOutput = std::nullopt;
    }
    if (cancel.cancelled()) {
        assignError(error, core::ErrorCode::Cancelled,
                    QStringLiteral("Metadata write was cancelled."), request.absolutePath);
        return false;
    }
    const QString digest = sha256(request.absolutePath);
    if (digest.isEmpty()) {
        assignError(error, core::ErrorCode::PermissionDenied,
                    QStringLiteral("Could not fingerprint the managed original."),
                    request.absolutePath);
        return false;
    }
    if (digest != request.expectedFingerprint.digest()) {
        assignError(error, core::ErrorCode::Conflict,
                    QStringLiteral("The file changed after editing began."),
                    request.absolutePath);
        return false;
    }

    UmmMetadataReader reader;
    core::Error readError;
    const auto before = reader.read(request.absolutePath, &readError);
    if (!before) {
        if (error) {
            *error = readError;
        }
        return false;
    }
    const QList<QString> changed = changedProperties(request, before->metadata);
    if (changed.isEmpty()) {
        if (request.metadataOutput) {
            *request.metadataOutput = before->metadata;
        }
        return true;
    }

    umm::Metadata metadataResult;
    umm::ReadOptions readOptions;
    readOptions.cancel = cancel;
    const auto read = umm::read(filePath(request.absolutePath), readOptions);
    if (!read) {
        assignError(error, read.error(), request.absolutePath);
        return false;
    }
    metadataResult = read.value();
    QMap<QString, std::optional<umm::Value>> expected;
    QMap<QString, umm::Value> resolutions;
    std::optional<umm::StoragePolicy> writePolicy;

    for (const QString &id : changed) {
        const QByteArray propertyId = id.toUtf8();
        const auto *desired = request.metadata.canonicalProperty(id);
        const auto definition = umm::registry().find(
                std::string_view(propertyId.constData(),
                                 static_cast<std::size_t>(propertyId.size())));
        if (!definition) {
            assignError(error, core::ErrorCode::UnsupportedMedia,
                        QStringLiteral("Unknown canonical property: %1").arg(id),
                        request.absolutePath);
            return false;
        }

        const auto *originalConflict = conflictFor(
                request.originalMetadata ? *request.originalMetadata : before->metadata, id);
        if (originalConflict && !conflictFor(request.metadata, id)) {
            const auto *currentConflict = conflictFor(before->metadata, id);
            if (request.originalMetadata
                && (!currentConflict || *currentConflict != *originalConflict)) {
                assignError(error, core::ErrorCode::Conflict,
                            QStringLiteral("The metadata conflict changed after editing began."),
                            request.absolutePath);
                return false;
            }
            const auto value = desired
                                       ? valueFromJson(desired->value, definition->datatype,
                                                       propertyId.toStdString())
                                       : std::nullopt;
            if (!value) {
                assignError(error, core::ErrorCode::Internal,
                            QStringLiteral("Could not convert conflict choice %1 to libumm.")
                                    .arg(id),
                            request.absolutePath);
                return false;
            }
            resolutions.insert(id, *value);
            expected.insert(id, *value);
            continue;
        }

        const auto embeddedAccess = umm::propertyAccess(
                filePath(request.absolutePath),
                std::string_view(propertyId.constData(),
                                 static_cast<std::size_t>(propertyId.size())),
                umm::StoragePolicy::embedded_only);
        if (!embeddedAccess) {
            assignError(error, embeddedAccess.error(), request.absolutePath);
            return false;
        }
        umm::StoragePolicy propertyPolicy = umm::StoragePolicy::embedded_only;
        const auto writable = [](const umm::PropertyAccess &access) {
            return access.access == umm::Access::read_write
                   || access.access == umm::Access::create;
        };
        if (!writable(embeddedAccess.value())) {
            const auto sidecarAccess = umm::propertyAccess(
                    filePath(request.absolutePath),
                    std::string_view(propertyId.constData(),
                                     static_cast<std::size_t>(propertyId.size())),
                    umm::StoragePolicy::sidecar_only);
            if (!sidecarAccess) {
                assignError(error, sidecarAccess.error(), request.absolutePath);
                return false;
            }
            if (!writable(sidecarAccess.value())) {
                const QString reason = sidecarAccess.value().message.empty()
                                               ? fromUtf8(std::string(umm::to_string(
                                                         sidecarAccess.value().reason)))
                                               : fromUtf8(sidecarAccess.value().message);
                assignError(error, core::ErrorCode::UnsupportedMedia, reason,
                            request.absolutePath);
                return false;
            }
            propertyPolicy = umm::StoragePolicy::sidecar_only;
        }
        if (writePolicy && *writePolicy != propertyPolicy) {
            assignError(error, core::ErrorCode::UnsupportedMedia,
                        QStringLiteral("The changed properties require different storage policies."),
                        request.absolutePath);
            return false;
        }
        writePolicy = propertyPolicy;

        const bool remove = desired == nullptr || desired->value.isNull();
        if (remove) {
            const auto removed = metadataResult.remove(
                    std::string_view(propertyId.constData(),
                                     static_cast<std::size_t>(propertyId.size())));
            if (!removed) {
                assignError(error, removed.error(), request.absolutePath);
                return false;
            }
            expected.insert(id, std::nullopt);
            continue;
        }

        if (id == QLatin1String("iptc.photo.creator")
            || id == QLatin1String("iptc.video.creator")) {
            const auto names = textListFromJson(desired->value);
            if (!names) {
                assignError(error, core::ErrorCode::Internal,
                            QStringLiteral("Could not convert canonical creator to libumm."),
                            request.absolutePath);
                return false;
            }
            const auto updated = metadataResult.setCreator(*names);
            if (!updated) {
                assignError(error, updated.error(), request.absolutePath);
                return false;
            }
            const auto stored = metadataResult.get(
                    std::string_view(propertyId.constData(),
                                     static_cast<std::size_t>(propertyId.size())));
            if (!stored) {
                assignError(error, core::ErrorCode::Internal,
                            QStringLiteral("libumm did not set the canonical creator."),
                            request.absolutePath);
                return false;
            }
            expected.insert(id, stored->value);
            continue;
        }

        if (id == QLatin1String("iptc.photo.keywords")
            || id == QLatin1String("iptc.video.keywords")) {
            const auto keywords = textListFromJson(desired->value);
            if (!keywords) {
                assignError(error, core::ErrorCode::Internal,
                            QStringLiteral("Could not convert canonical keywords to libumm."),
                            request.absolutePath);
                return false;
            }
            const auto updated = metadataResult.setKeywords(*keywords);
            if (!updated) {
                assignError(error, updated.error(), request.absolutePath);
                return false;
            }
            const auto stored = metadataResult.get(
                    std::string_view(propertyId.constData(),
                                     static_cast<std::size_t>(propertyId.size())));
            if (!stored) {
                assignError(error, core::ErrorCode::Internal,
                            QStringLiteral("libumm did not set the canonical keywords."),
                            request.absolutePath);
                return false;
            }
            expected.insert(id, stored->value);
            continue;
        }

        const auto value = valueFromJson(desired->value, definition->datatype,
                                         std::string(propertyId.constData(),
                                                     static_cast<std::size_t>(
                                                             propertyId.size())));
        if (!value) {
            assignError(error, core::ErrorCode::Internal,
                        QStringLiteral("Could not convert canonical property %1 to libumm.")
                                .arg(id),
                        request.absolutePath);
            return false;
        }

        const auto existing = metadataResult.get(
                std::string_view(propertyId.constData(),
                                 static_cast<std::size_t>(propertyId.size())));
        if (existing) {
            const auto updated = umm::merge(
                    metadataResult,
                    std::string_view(propertyId.constData(),
                                     static_cast<std::size_t>(propertyId.size())),
                    *value);
            if (!updated) {
                assignError(error, updated.error(), request.absolutePath);
                return false;
            }
            metadataResult = updated.value();
        } else {
            const auto set = metadataResult.set(
                    std::string_view(propertyId.constData(),
                                     static_cast<std::size_t>(propertyId.size())),
                    *value);
            if (!set) {
                assignError(error, set.error(), request.absolutePath);
                return false;
            }
        }
        expected.insert(id, *value);
    }

    if (writePolicy && !writeCanonicalMetadata(
                               request.absolutePath, metadataResult, *writePolicy, cancel, error)) {
        return false;
    }

    bool sidecarChanged = writePolicy == umm::StoragePolicy::sidecar_only;
    if (!resolveChoices(request.absolutePath, resolutions, cancel, &sidecarChanged, error)) {
        return false;
    }
    core::Error verificationError;
    const auto after = reader.read(request.absolutePath, &verificationError);
    if (!after) {
        assignError(error, core::ErrorCode::CorruptData,
                    QStringLiteral("The written file could not be reread: %1")
                            .arg(verificationError.message()),
                    request.absolutePath);
        return false;
    }
    for (auto it = expected.cbegin(); it != expected.cend(); ++it) {
        const auto *actual = after->metadata.canonicalProperty(it.key());
        if (!it.value()) {
            if (actual != nullptr) {
                assignError(error, core::ErrorCode::CorruptData,
                            QStringLiteral("The removed metadata property is still present."),
                            request.absolutePath);
                return false;
            }
        } else {
            const QByteArray id = it.key().toUtf8();
            const auto definition = umm::registry().find(
                    std::string_view(id.constData(), static_cast<std::size_t>(id.size())));
            const auto actualValue = actual && definition
                                             ? valueFromJson(actual->value,
                                                             definition->datatype,
                                                             std::string(id.constData(),
                                                                         static_cast<std::size_t>(
                                                                                 id.size())))
                                             : std::nullopt;
            if (!actualValue || *actualValue != *it.value()) {
                assignError(error, core::ErrorCode::CorruptData,
                            QStringLiteral("The written canonical property failed verification: %1")
                                    .arg(it.key()),
                            request.absolutePath);
                return false;
            }
        }
        if (std::any_of(after->metadata.conflicts.cbegin(), after->metadata.conflicts.cend(),
                        [&it](const core::MetadataConflict &conflict) {
                            return conflict.propertyId == it.key();
                        })) {
            assignError(error, core::ErrorCode::Conflict,
                        QStringLiteral("The written property remains in conflict."),
                        request.absolutePath);
            return false;
        }
    }
    if (sidecarChanged && request.sidecarOutput) {
        const auto path = umm::findSidecar(filePath(request.absolutePath));
        if (!path) {
            assignError(error, core::ErrorCode::CorruptData,
                        QStringLiteral("libumm did not create its paired XMP sidecar."),
                        request.absolutePath);
            return false;
        }
        const QString sidecarPath = fromFilePath(*path);
        core::Error sidecarReadError;
        const auto sidecar = reader.read(sidecarPath, &sidecarReadError);
        if (!sidecar) {
            assignError(error, core::ErrorCode::CorruptData,
                        QStringLiteral("The written XMP sidecar could not be reread: %1")
                                .arg(sidecarReadError.message()),
                        sidecarPath);
            return false;
        }
        *request.sidecarOutput = core::MetadataWriteSidecar{sidecarPath, sidecar->metadata};
    }
    if (request.metadataOutput) {
        *request.metadataOutput = after->metadata;
    }
    return true;
}

} // namespace

QVariantMap UmmMetadataWriter::propertyAccess(const QString &absolutePath,
                                              core::Error *error) const
{
    core::Error localError;
    if (error == nullptr) {
        error = &localError;
    }

    return UmmWorker::instance().run([&absolutePath, error] {
        const auto embedded = umm::propertyAccessAll(
                filePath(absolutePath), umm::StoragePolicy::embedded_only);
        if (!embedded) {
            assignError(error, embedded.error(), absolutePath);
            return QVariantMap{};
        }
        const auto sidecar = umm::propertyAccessAll(
                filePath(absolutePath), umm::StoragePolicy::sidecar_only);
        if (!sidecar) {
            assignError(error, sidecar.error(), absolutePath);
            return QVariantMap{};
        }

        const auto writable = [](const umm::PropertyAccess &access) {
            return access.access == umm::Access::read_write
                   || access.access == umm::Access::create;
        };
        const auto reasonText = [](const umm::PropertyAccess &access) {
            if (!access.message.empty()) {
                return fromUtf8(access.message);
            }
            return fromUtf8(std::string(umm::to_string(access.reason)));
        };

        QVariantMap result;
        for (const umm::PropertyAccess &access : embedded.value()) {
            QVariantMap value;
            value.insert(QStringLiteral("embeddedWritable"), writable(access));
            value.insert(QStringLiteral("embeddedReason"), reasonText(access));
            result.insert(fromUtf8(access.id), std::move(value));
        }
        for (const umm::PropertyAccess &access : sidecar.value()) {
            QVariantMap value = result.value(fromUtf8(access.id)).toMap();
            value.insert(QStringLiteral("sidecarWritable"), writable(access));
            value.insert(QStringLiteral("sidecarReason"), reasonText(access));
            result.insert(fromUtf8(access.id), std::move(value));
        }
        *error = {};
        return result;
    });
}

bool UmmMetadataWriter::writeBatch(
        const QList<core::MetadataWriteRequest> &requests, core::Error *error)
{
    if (requests.isEmpty()) {
        return true;
    }
    if (error) {
        *error = {};
    }

    const std::atomic<bool> *cancellation = nullptr;
    for (const core::MetadataWriteRequest &request : requests) {
        if (request.cancellation) {
            cancellation = request.cancellation;
            break;
        }
    }

    return UmmWorker::instance().run([&requests, cancellation, error] {
        umm::CancelToken cancel = cancellation ? umm::CancelToken::create()
                                               : umm::CancelToken{};
        std::atomic<bool> finished{false};
        std::thread watcher;
        const auto stopWatcher = qScopeGuard([&] {
            finished.store(true);
            if (watcher.joinable()) {
                watcher.join();
            }
        });
        if (cancellation) {
            if (cancellation->load()) {
                cancel.cancel();
            }
            watcher = std::thread([cancellation, &cancel, &finished] {
                while (!finished.load()) {
                    if (cancellation->load()) {
                        cancel.cancel();
                        return;
                    }
                    std::this_thread::sleep_for(std::chrono::milliseconds(2));
                }
            });
        }

        for (const core::MetadataWriteRequest &request : requests) {
            if (!writeOne(request, cancel, error)) {
                return false;
            }
        }
        return true;
    });
}

} // namespace pimio::metadata
