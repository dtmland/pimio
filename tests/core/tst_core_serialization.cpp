#include "pimio/core/durable_store.h"
#include "pimio/core/edit_recipe.h"
#include "pimio/core/error.h"
#include "pimio/core/job.h"
#include "pimio/core/metadata.h"
#include "pimio/core/serialization.h"
#include "pimio/core/types.h"

#include "pimio/testing/qtest_printers.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QTest>

using namespace pimio::core;

namespace {

MediaMetadata sampleMetadata()
{
    MediaMetadata metadata;
    metadata.domain = MetadataDomain::Photo;
    metadata.fileName = QStringLiteral("DSC_0001.jpg");
    metadata.folderPath = QStringLiteral("/library/2019/05");
    metadata.setDateCreated(
            CaptureTime::fromOffset(QDateTime(QDate(2019, 5, 4), QTime(13, 45, 12, 250)),
                                    2 * 3600),
            MetadataOrigin::Embedded);
    metadata.technical.cameraMake = QStringLiteral("Nikon");
    metadata.technical.cameraModel = QStringLiteral("D750");
    metadata.technical.lensModel = QStringLiteral("50mm f/1.8");
    metadata.technical.pixelWidth = 6016;
    metadata.technical.pixelHeight = 4016;
    metadata.technical.rotationDegrees = 90;
    metadata.setRating(4);
    metadata.setDescription(QStringLiteral("Ünïcode caption 日本語"));
    metadata.setKeywords({QStringLiteral("holiday"), QStringLiteral("família")});
    metadata.setLocationCreated(GeoLocation::create(48.8584, 2.2945));
    metadata.setTitle(QStringLiteral("Spring trip"));
    metadata.setHeadline(QStringLiteral("A day in Paris"));
    metadata.setCreator(QStringLiteral("Ada"));
    metadata.setLocationShown(GeoLocation::create(48.8584, 2.2945));
    metadata.setCanonicalProperty(
            QStringLiteral("iptc.photo.title"),
            {QStringLiteral("Spring trip"), QStringLiteral("resolved"),
             {{MetadataOrigin::Embedded, QStringLiteral("Spring trip")}}});
    metadata.nonCanonicalEntries.append({QStringLiteral("Exif.Image"),
                                         QStringLiteral("Make"),
                                         QStringLiteral("Nikon")});

    MetadataConflict conflict;
    conflict.propertyId = QStringLiteral("iptc.photo.dateCreated");
    conflict.resolution = QStringLiteral("conflict");
    conflict.sources = {{MetadataOrigin::Embedded, QStringLiteral("2019-05-04T13:45:12")},
                        {MetadataOrigin::Sidecar, QStringLiteral("2019-05-04T11:45:12")}};
    metadata.conflicts = {conflict};

    return metadata;
}

EditRecipe sampleRecipe()
{
    EditRecipe recipe;
    recipe.setRevision(3);
    recipe.append(EditOperation(EditOperationKind::Crop,
                                QJsonObject{{QStringLiteral("x"), 10},
                                            {QStringLiteral("y"), 20},
                                            {QStringLiteral("width"), 800},
                                            {QStringLiteral("height"), 600}}));
    recipe.append(EditOperation(EditOperationKind::Rotate,
                                QJsonObject{{QStringLiteral("degrees"), 90}}));
    return recipe;
}

QJsonObject reparse(const QJsonObject &object)
{
    // Going through the text form proves the record survives real storage,
    // not just an in-process copy.
    const QByteArray encoded = QJsonDocument(object).toJson(QJsonDocument::Compact);
    return QJsonDocument::fromJson(encoded).object();
}

} // namespace

class TestCoreSerialization : public QObject
{
    Q_OBJECT

private slots:
    void metadataRoundTripPreservesValues();
    void metadataRoundTripPreservesUnknownFields();
    void metadataNormalizeClampsValues();
    void canonicalAccessorsSelectDomainPropertyIds();
    void captureTimeDistinguishesMissingOffset();
    void captureTimeOrderingIsDeterministic();
    void geoLocationRejectsOutOfRangeValues();
    void editRecipeRoundTripPreservesUnknownOperations();
    void jobRecordRoundTripPreservesUnknownFields();
    void jobOrderingIsDeterministic();
    void errorRoundTripPreservesCodeAndContext();
    void mediaRecordRoundTrip();
    void mediaRecordRoundTripPreservesDerivativeAndUnknownFields();
    void libraryAndCheckpointRoundTrip();
    void legacyCheckpointUsesCompatibleDefaults();
    void everyRecordWritesSchemaVersion();
};

void TestCoreSerialization::metadataRoundTripPreservesValues()
{
    const MediaMetadata original = sampleMetadata();
    const MediaMetadata restored = MediaMetadata::fromJson(reparse(original.toJson()));

    PIMIO_COMPARE_ENUM(restored.domain, original.domain);
    QCOMPARE(restored.fileName, original.fileName);
    QCOMPARE(restored.folderPath, original.folderPath);
    QCOMPARE(restored.dateCreated(), original.dateCreated());
    QCOMPARE(restored.technical, original.technical);
    QCOMPARE(restored.rating(), original.rating());
    QCOMPARE(restored.description(), original.description());
    QCOMPARE(restored.keywords(), original.keywords());
    QCOMPARE(restored.locationCreated(), original.locationCreated());
    QCOMPARE(restored.title(), original.title());
    QCOMPARE(restored.headline(), original.headline());
    QCOMPARE(restored.creator(), original.creator());
    QCOMPARE(restored.locationShown(), original.locationShown());
    QCOMPARE(restored.canonicalProperties, original.canonicalProperties);
    QCOMPARE(restored.nonCanonicalEntries, original.nonCanonicalEntries);
    QCOMPARE(restored.conflicts, original.conflicts);
    QCOMPARE(restored, original);
}

void TestCoreSerialization::metadataRoundTripPreservesUnknownFields()
{
    QJsonObject written = sampleMetadata().toJson();
    // Simulate a record produced by a newer pimio release.
    written.insert(QStringLiteral("schemaVersion"), kRecordSchemaVersion + 1);
    written.insert(QStringLiteral("faceRegions"),
                   QJsonArray{QJsonObject{{QStringLiteral("name"), QStringLiteral("Ada")}}});
    written.insert(QStringLiteral("futureScalar"), 42);

    const MediaMetadata restored = MediaMetadata::fromJson(reparse(written));
    QCOMPARE(restored.unrecognizedFields().size(), 2);
    QVERIFY(restored.unrecognizedFields().contains(QStringLiteral("faceRegions")));
    QVERIFY(restored.unrecognizedFields().contains(QStringLiteral("futureScalar")));

    const QJsonObject rewritten = restored.toJson();
    QCOMPARE(rewritten.value(QStringLiteral("futureScalar")).toInt(), 42);
    QCOMPARE(rewritten.value(QStringLiteral("faceRegions")),
             written.value(QStringLiteral("faceRegions")));

    // The writer records its own schema version rather than echoing a version
    // it cannot actually produce.
    QCOMPARE(rewritten.value(QStringLiteral("schemaVersion")).toInt(), kRecordSchemaVersion);
}

void TestCoreSerialization::metadataNormalizeClampsValues()
{
    MediaMetadata metadata;
    metadata.technical.rotationDegrees = -90;
    metadata.setRating(9);
    metadata.technical.pixelWidth = -5;
    metadata.technical.durationMs = -1;
    metadata.setLocationCreated(GeoLocation());
    metadata.normalize();

    QCOMPARE(metadata.technical.rotationDegrees, 270);
    QCOMPARE(metadata.rating(), 5);
    QCOMPARE(metadata.technical.pixelWidth, 0);
    QCOMPARE(metadata.technical.durationMs, 0);
    QVERIFY(!metadata.locationCreated().has_value());

    metadata.technical.rotationDegrees = 450;
    metadata.setRating(-3);
    metadata.normalize();
    QCOMPARE(metadata.technical.rotationDegrees, 90);
    QCOMPARE(metadata.rating(), 0);
}

void TestCoreSerialization::canonicalAccessorsSelectDomainPropertyIds()
{
    MediaMetadata photo;
    photo.domain = MetadataDomain::Photo;
    photo.setRating(4);
    photo.setLocationShown(GeoLocation::create(48.8584, 2.2945));
    QVERIFY(photo.canonicalProperty(QStringLiteral("iptc.photo.imageRating")) != nullptr);
    QVERIFY(photo.canonicalProperty(
                    QStringLiteral("iptc.photo.locationShownInTheImage"))
                    != nullptr);
    QCOMPARE(photo.rating(), 4);
    QVERIFY(photo.locationShown().has_value());

    MediaMetadata video;
    video.domain = MetadataDomain::Video;
    video.setTitle(QStringLiteral("Clip"));
    video.setRating(3);
    video.setLocationCreated(GeoLocation::create(40.7128, -74.0060));
    video.setLocationShown(GeoLocation::create(40.7128, -74.0060));
    QVERIFY(video.canonicalProperty(QStringLiteral("iptc.video.title")) != nullptr);
    QVERIFY(video.canonicalProperty(QStringLiteral("iptc.video.workflowRating")) != nullptr);
    QVERIFY(video.canonicalProperty(QStringLiteral("iptc.video.locationShot")) != nullptr);
    QVERIFY(video.canonicalProperty(QStringLiteral("iptc.video.locationShown")) != nullptr);
    QCOMPARE(video.title(), QStringLiteral("Clip"));
    QCOMPARE(video.rating(), 3);
    QVERIFY(video.locationCreated().has_value());
    QVERIFY(video.locationShown().has_value());
}

void TestCoreSerialization::captureTimeDistinguishesMissingOffset()
{
    const QDateTime wallClock(QDate(2019, 5, 4), QTime(13, 45, 12));

    const CaptureTime withoutOffset = CaptureTime::fromLocalWallClock(wallClock);
    QVERIFY(withoutOffset.isValid());
    QVERIFY(!withoutOffset.hasKnownOffset());
    QVERIFY(!withoutOffset.toUtc().has_value());

    const CaptureTime withOffset = CaptureTime::fromOffset(wallClock, -5 * 3600);
    QVERIFY(withOffset.hasKnownOffset());
    const auto asUtc = withOffset.toUtc();
    QVERIFY(asUtc.has_value());
    QCOMPARE(*asUtc, QDateTime(QDate(2019, 5, 4), QTime(18, 45, 12), Qt::UTC));

    // The distinction must survive storage; an absent offset never becomes
    // a zero offset.
    const CaptureTime restored = CaptureTime::fromJson(reparse(withoutOffset.toJson()));
    QVERIFY(!restored.hasKnownOffset());
    QCOMPARE(restored.wallClock(), withoutOffset.wallClock());
}

void TestCoreSerialization::captureTimeOrderingIsDeterministic()
{
    const CaptureTime invalid;
    const CaptureTime earlier =
            CaptureTime::fromLocalWallClock(QDateTime(QDate(2019, 5, 4), QTime(10, 0)));
    const CaptureTime later =
            CaptureTime::fromOffset(QDateTime(QDate(2019, 5, 4), QTime(11, 0)), 3600);

    QVERIFY(invalid.sortKeyMSecs() < earlier.sortKeyMSecs());
    QVERIFY(earlier.sortKeyMSecs() < later.sortKeyMSecs());

    // Equal wall clocks produce equal keys regardless of offset knowledge, so
    // callers must break ties themselves rather than relying on chance.
    const CaptureTime sameWallClockNoOffset =
            CaptureTime::fromLocalWallClock(QDateTime(QDate(2019, 5, 4), QTime(11, 0)));
    QCOMPARE(sameWallClockNoOffset.sortKeyMSecs(), later.sortKeyMSecs());
}

void TestCoreSerialization::geoLocationRejectsOutOfRangeValues()
{
    QVERIFY(GeoLocation::create(0.0, 0.0).has_value());
    QVERIFY(GeoLocation::create(90.0, 180.0).has_value());
    QVERIFY(!GeoLocation::create(90.1, 0.0).has_value());
    QVERIFY(!GeoLocation::create(0.0, -180.1).has_value());
    QVERIFY(!GeoLocation::create(qQNaN(), 0.0).has_value());

    auto location = GeoLocation::create(51.5, -0.12);
    QVERIFY(location.has_value());
    location->setAltitudeMetres(35.5);

    const auto restored = GeoLocation::fromJson(reparse(location->toJson()));
    QVERIFY(restored.has_value());
    QCOMPARE(*restored, *location);
    QVERIFY(restored->altitudeMetres().has_value());
    QCOMPARE(*restored->altitudeMetres(), 35.5);

    QVERIFY(!GeoLocation::fromJson(QJsonObject{{QStringLiteral("latitude"), 999.0},
                                               {QStringLiteral("longitude"), 0.0}})
                     .has_value());
}

void TestCoreSerialization::editRecipeRoundTripPreservesUnknownOperations()
{
    EditRecipe recipe = sampleRecipe();
    QVERIFY(recipe.isFullyRecognized());

    QJsonObject written = recipe.toJson();
    QJsonArray operations = written.value(QStringLiteral("operations")).toArray();
    operations.append(QJsonObject{
            {QStringLiteral("kind"), QStringLiteral("perspectiveCorrection")},
            {QStringLiteral("parameters"), QJsonObject{{QStringLiteral("angle"), 2.5}}}});
    written.insert(QStringLiteral("operations"), operations);
    written.insert(QStringLiteral("futureRecipeField"), QStringLiteral("keep me"));

    const EditRecipe restored = EditRecipe::fromJson(reparse(written));
    QCOMPARE(restored.revision(), 3);
    QCOMPARE(restored.operations().size(), 3);
    QVERIFY(!restored.isFullyRecognized());
    QCOMPARE(restored.operations().at(2).rawKind(), QStringLiteral("perspectiveCorrection"));

    const QJsonObject rewritten = restored.toJson();
    QCOMPARE(rewritten.value(QStringLiteral("operations")).toArray().size(), 3);
    QCOMPARE(rewritten.value(QStringLiteral("operations")).toArray().at(2).toObject(),
             operations.at(2).toObject());
    QCOMPARE(rewritten.value(QStringLiteral("futureRecipeField")).toString(),
             QStringLiteral("keep me"));
}

void TestCoreSerialization::jobRecordRoundTripPreservesUnknownFields()
{
    JobRecord record;
    record.id = JobId(QStringLiteral("job-1"));
    record.kind = JobKind::GenerateThumbnail;
    record.priority = JobPriority::Interactive;
    record.state = JobState::Failed;
    record.coalescingKey = QStringLiteral("sha256-abc/thumbnail");
    record.payload = QJsonObject{{QStringLiteral("mediaId"), QStringLiteral("m-1")}};
    record.attempts = 1;
    record.maxAttempts = 3;
    record.createdAt = QDateTime(QDate(2024, 1, 2), QTime(3, 4, 5), Qt::UTC);
    record.lastError = Error(ErrorCode::Timeout, QStringLiteral("Timed out."));

    QJsonObject written = record.toJson();
    written.insert(QStringLiteral("futureJobField"), true);

    const JobRecord restored = JobRecord::fromJson(reparse(written));
    PIMIO_COMPARE_ID(restored.id, record.id);
    PIMIO_COMPARE_ENUM(restored.kind, record.kind);
    PIMIO_COMPARE_ENUM(restored.priority, record.priority);
    PIMIO_COMPARE_ENUM(restored.state, record.state);
    QCOMPARE(restored.coalescingKey, record.coalescingKey);
    QCOMPARE(restored.payload, record.payload);
    QCOMPARE(restored.attempts, record.attempts);
    QCOMPARE(restored.createdAt, record.createdAt);
    QCOMPARE(restored.lastError, record.lastError);
    QVERIFY(restored.canRetry());
    QCOMPARE(restored.toJson().value(QStringLiteral("futureJobField")).toBool(), true);

    // An unknown job kind must survive rather than being silently rewritten
    // into a different kind of work.
    JobRecord unknownKind = restored;
    unknownKind.kind = JobKind::Unknown;
    PIMIO_COMPARE_ENUM(JobRecord::fromJson(unknownKind.toJson()).kind, JobKind::Unknown);
}

void TestCoreSerialization::jobOrderingIsDeterministic()
{
    const QDateTime base(QDate(2024, 1, 1), QTime(0, 0), Qt::UTC);

    JobRecord interactive;
    interactive.id = JobId(QStringLiteral("b"));
    interactive.priority = JobPriority::Interactive;
    interactive.createdAt = base.addSecs(60);

    JobRecord background;
    background.id = JobId(QStringLiteral("a"));
    background.priority = JobPriority::Background;
    background.createdAt = base;

    QVERIFY(interactive.runsBefore(background));
    QVERIFY(!background.runsBefore(interactive));

    JobRecord sameEverything = interactive;
    sameEverything.id = JobId(QStringLiteral("a"));
    QVERIFY(sameEverything.runsBefore(interactive));
    QVERIFY(!interactive.runsBefore(sameEverything));

    JobRecord noCreationTime = interactive;
    noCreationTime.createdAt = QDateTime();
    QVERIFY(interactive.runsBefore(noCreationTime));
    QVERIFY(!noCreationTime.runsBefore(interactive));
}

void TestCoreSerialization::errorRoundTripPreservesCodeAndContext()
{
    Error error(ErrorCode::OutOfSpace, QStringLiteral("No space left."));
    error.setContext(QJsonObject{{QStringLiteral("path"), QStringLiteral("/library/a.jpg")}});

    const Error restored = Error::fromJson(reparse(error.toJson()));
    QCOMPARE(restored, error);
    QVERIFY(restored.isError());
    QVERIFY(!restored.isRetryable());

    QVERIFY(Error(ErrorCode::Timeout, QString()).isRetryable());
    QVERIFY(Error(ErrorCode::StorageUnavailable, QString()).isRetryable());
    QVERIFY(!Error().isError());

    // An unrecognized code must not be mistaken for success.
    const Error unknown = Error::fromJson(
            QJsonObject{{QStringLiteral("code"), QStringLiteral("somethingNewer")}});
    PIMIO_COMPARE_ENUM(unknown.code(), ErrorCode::Internal);
    QVERIFY(unknown.isError());
}

void TestCoreSerialization::mediaRecordRoundTrip()
{
    MediaRecord record;
    record.id = MediaId(QStringLiteral("media-1"));
    record.fingerprint = ContentFingerprint(QStringLiteral("sha256"), QStringLiteral("abcdef"));
    record.identity.absolutePath = QStringLiteral("/library/2019/05/DSC_0001.jpg");
    record.identity.volumeId = QStringLiteral("vol-1");
    record.identity.fileId = QStringLiteral("42");
    record.identity.sizeBytes = 1234567;
    record.identity.lastModified = QDateTime(QDate(2019, 5, 4), QTime(13, 45, 12), Qt::UTC);
    record.originalStorage = MediaRecord::OriginalStorage::Managed;
    record.managedOriginalPath = QStringLiteral("originals/me/media-1.jpg");
    record.metadata = sampleMetadata();
    record.recipe = sampleRecipe();

    const MediaRecord restored = MediaRecord::fromJson(reparse(record.toJson()));
    PIMIO_COMPARE_ID(restored.id, record.id);
    QCOMPARE(restored.fingerprint.cacheKey(), QStringLiteral("sha256-abcdef"));
    QCOMPARE(restored.identity.absolutePath, record.identity.absolutePath);
    QCOMPARE(restored.identity.sizeBytes, record.identity.sizeBytes);
    QCOMPARE(restored.identity.lastModified, record.identity.lastModified);
    QCOMPARE(restored.originalStorage, MediaRecord::OriginalStorage::Managed);
    QCOMPARE(restored.managedOriginalPath, record.managedOriginalPath);
    QCOMPARE(restored.metadata, record.metadata);
    QCOMPARE(restored.recipe, record.recipe);

    QJsonObject legacy = record.toJson();
    legacy.remove(QStringLiteral("originalStorage"));
    legacy.remove(QStringLiteral("managedOriginalPath"));
    const MediaRecord referenced = MediaRecord::fromJson(legacy);
    QCOMPARE(referenced.originalStorage, MediaRecord::OriginalStorage::Referenced);
    QVERIFY(referenced.managedOriginalPath.isEmpty());
}

void TestCoreSerialization::mediaRecordRoundTripPreservesDerivativeAndUnknownFields()
{
    MediaRecord record;
    record.id = MediaId(QStringLiteral("derivative"));
    record.derivative = DerivativeRelationship{MediaId(QStringLiteral("source")), 7,
                                                QStringLiteral("export")};
    QJsonObject serialized = record.toJson();
    serialized.insert(QStringLiteral("futureRecordField"), true);
    const MediaRecord restored = MediaRecord::fromJson(reparse(serialized));
    QVERIFY(restored.derivative == record.derivative);
    QCOMPARE(restored.toJson().value(QStringLiteral("futureRecordField")).toBool(), true);
}

void TestCoreSerialization::libraryAndCheckpointRoundTrip()
{
    const QDateTime created(QDate(2026, 9, 1), QTime(10, 0), Qt::UTC);
    LibraryDescriptor library = createLibraryDescriptor(QStringLiteral("Family archive"), created);
    library.unrecognizedFields.insert(QStringLiteral("futureLibraryField"), 42);

    const LibraryDescriptor restoredLibrary =
            LibraryDescriptor::fromJson(reparse(library.toJson()));
    QCOMPARE(restoredLibrary, library);
    QVERIFY(restoredLibrary.isValid());

    Checkpoint checkpoint;
    checkpoint.id = QStringLiteral("revision-2");
    checkpoint.message = QStringLiteral("Save captions");
    checkpoint.createdAtUtc = created.addSecs(60);
    checkpoint.authorId = library.localUser.id;
    checkpoint.applicationVersion = QStringLiteral("1.0.0");
    checkpoint.parentId = QStringLiteral("revision-1");
    checkpoint.unrecognizedFields.insert(QStringLiteral("futureCheckpointField"), true);

    QCOMPARE(Checkpoint::fromJson(reparse(checkpoint.toJson())), checkpoint);
}

void TestCoreSerialization::legacyCheckpointUsesCompatibleDefaults()
{
    const Checkpoint checkpoint = Checkpoint::fromJson(
            QJsonObject{{QStringLiteral("id"), QStringLiteral("old-revision")},
                        {QStringLiteral("message"), QStringLiteral("Old save")},
                        {QStringLiteral("createdAtUtc"), QStringLiteral("2024-01-01T00:00:00Z")}});

    QCOMPARE(checkpoint.authorId, QString(kUnknownAuthorId));
    QVERIFY(checkpoint.applicationVersion.isEmpty());
    QVERIFY(checkpoint.parentId.isEmpty());
}

void TestCoreSerialization::everyRecordWritesSchemaVersion()
{
    const LibraryDescriptor library = createLibraryDescriptor(
            QStringLiteral("Library"), QDateTime(QDate(2026, 9, 1), QTime(10, 0), Qt::UTC));
    const QList<QJsonObject> records = {
        sampleMetadata().toJson(),
        sampleRecipe().toJson(),
        JobRecord().toJson(),
        MediaRecord().toJson(),
        library.toJson(),
        Checkpoint().toJson(),
    };

    for (const QJsonObject &record : records) {
        QVERIFY(record.contains(QStringLiteral("schemaVersion")));
        QCOMPARE(record.value(QStringLiteral("schemaVersion")).toInt(), kRecordSchemaVersion);
    }
}

QTEST_APPLESS_MAIN(TestCoreSerialization)

#include "tst_core_serialization.moc"
