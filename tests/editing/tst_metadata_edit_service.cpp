#include "pimio/editing/metadata_edit_service.h"

#include "pimio/metadata/umm_metadata_reader.h"
#include "pimio/metadata/umm_metadata_writer.h"
#include "pimio/testing/fake_clock.h"
#include "pimio/testing/memory_durable_store.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>

using namespace pimio;

namespace {

QByteArray contents(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

core::ContentFingerprint fingerprint(const QString &path)
{
    return core::ContentFingerprint(
            QStringLiteral("sha256"),
            QString::fromLatin1(QCryptographicHash::hash(contents(path),
                                                         QCryptographicHash::Sha256)
                                        .toHex()));
}

class FakeWriter final : public core::MetadataWriter
{
public:
    enum class Failure {
        None,
        BeforeWrite,
        AfterWrite,
    };

    bool writeBatch(const QList<core::MetadataWriteRequest> &requests,
                    core::Error *error) override
    {
        ++calls;
        if (failure == Failure::BeforeWrite) {
            if (error) {
                *error = core::Error(failureCode,
                                     QStringLiteral("Injected write failure."));
            }
            return false;
        }
        batchSizes.append(requests.size());
        for (const core::MetadataWriteRequest &request : requests) {
            if (fingerprint(request.absolutePath) != request.expectedFingerprint) {
                if (error) {
                    *error = core::Error(core::ErrorCode::Conflict,
                                         QStringLiteral("Unexpected working copy."));
                }
                return false;
            }
            QFile file(request.absolutePath);
            if (!file.open(QIODevice::Append)) {
                return false;
            }
            file.write(QByteArrayLiteral("\nmetadata=")
                       + QByteArray::number(request.metadata.rating()));
        }
        if (failure == Failure::AfterWrite) {
            if (error) {
                *error = core::Error(core::ErrorCode::Internal,
                                     QStringLiteral("The metadata process was interrupted."));
            }
            return false;
        }
        return true;
    }

    Failure failure = Failure::None;
    core::ErrorCode failureCode = core::ErrorCode::OutOfSpace;
    int calls = 0;
    QList<int> batchSizes;
};

core::MediaRecord managedRecord(const QString &path)
{
    core::MediaRecord record;
    record.id = core::MediaId(QStringLiteral("media-1"));
    record.originalStorage = core::MediaRecord::OriginalStorage::Managed;
    record.managedOriginalPath = QStringLiteral("originals/media-1.jpg");
    record.fingerprint = fingerprint(path);
    record.metadata.domain = core::MetadataDomain::Photo;
    record.recipe.setRevision(2);
    return record;
}

} // namespace

class TestMetadataEditService : public QObject
{
    Q_OBJECT

private slots:
    void stageCancelAndSave();
    void batchSaveUsesOneWriterCall();
    void conflictsPreserveOriginal();
    void permissionLossAndInterruptedWriteRemainRecoverable();
    void concurrentSidecarConflictRestoresOriginal();
    void sidecarAndOriginalCommitTogether();
    void conflictResolutionCommitsAndRestoresBothCarriers();
};

void TestMetadataEditService::batchSaveUsesOneWriterCall()
{
    QTemporaryDir directory;
    testing::FakeClock clock(QDateTime::fromString(QStringLiteral("2026-09-11T00:00:00Z"),
                                                   Qt::ISODate));
    testing::MemoryDurableStore store(clock);
    core::Error error;
    QList<core::MediaRecord> records;
    for (int index = 0; index < 2; ++index) {
        const QString path = directory.filePath(QStringLiteral("original-%1.jpg").arg(index));
        QFile source(QDir(QStringLiteral(PIMIO_FIXTURES_DIR))
                             .filePath(QStringLiteral("images/jpeg-no-exif.jpg")));
        QVERIFY(source.copy(path));
        core::MediaRecord record = managedRecord(path);
        record.id = core::MediaId(QStringLiteral("media-%1").arg(index));
        record.managedOriginalPath =
                QStringLiteral("originals/media-%1.jpg").arg(index);
        QVERIFY(store.stage(record, &error));
        store.setOriginalPath(record.id, path);
        records.append(record);
    }
    QVERIFY(store.commit(QStringLiteral("Import"), &error).has_value());

    FakeWriter writer;
    editing::MetadataEditService edits(store, writer);
    for (core::MediaRecord record : records) {
        record.metadata.setRating(3);
        QVERIFY(edits.stage(record.id, record.metadata, record.recipe, &error));
    }
    QVERIFY2(edits.save(QStringLiteral("Batch edit"), &error).has_value(),
             qPrintable(error.message()));
    QCOMPARE(writer.calls, 1);
    QCOMPARE(writer.batchSizes, QList<int>({2}));
}

void TestMetadataEditService::stageCancelAndSave()
{
    QTemporaryDir directory;
    const QString path = directory.filePath(QStringLiteral("original.jpg"));
    QFile source(QDir(QStringLiteral(PIMIO_FIXTURES_DIR))
                         .filePath(QStringLiteral("images/jpeg-no-exif.jpg")));
    QVERIFY(source.copy(path));
    const QByteArray before = contents(path);

    testing::FakeClock clock(QDateTime::fromString(QStringLiteral("2026-09-11T00:00:00Z"),
                                                   Qt::ISODate));
    testing::MemoryDurableStore store(clock);
    core::Error error;
    QVERIFY(store.stage(managedRecord(path), &error));
    QVERIFY(store.commit(QStringLiteral("Import"), &error).has_value());
    store.setOriginalPath(core::MediaId(QStringLiteral("media-1")), path);
    FakeWriter writer;
    editing::MetadataEditService edits(store, writer);

    core::MediaRecord original = *store.load(core::MediaId(QStringLiteral("media-1")), &error);
    core::MediaMetadata metadata = original.metadata;
    metadata.setRating(4);
    core::EditRecipe recipe = original.recipe;
    recipe.append(core::EditOperation(core::EditOperationKind::Rotate, {{"degrees", 90}}));
    QVERIFY(edits.stage(original.id, metadata, recipe, &error));
    QCOMPARE(edits.staged(original.id)->recipe.revision(), 3);
    QCOMPARE(contents(path), before);
    QVERIFY(edits.cancel(&error));
    QCOMPARE(contents(path), before);

    QVERIFY(edits.stage(original.id, metadata, recipe, &error));
    const auto checkpoint = edits.save(QStringLiteral("Rate and rotate"), &error);
    QVERIFY2(checkpoint.has_value(), qPrintable(error.message()));
    QCOMPARE(checkpoint->message, QStringLiteral("Rate and rotate"));
    QVERIFY(!checkpoint->authorId.isEmpty());
    QVERIFY(!checkpoint->applicationVersion.isEmpty());
    QVERIFY(!checkpoint->parentId.isEmpty());
    const auto saved = store.load(original.id, &error);
    QCOMPARE(saved->metadata.rating(), 4);
    QCOMPARE(saved->recipe.revision(), 3);
    QVERIFY(saved->fingerprint != original.fingerprint);
    QVERIFY(contents(path) != before);
}

void TestMetadataEditService::conflictsPreserveOriginal()
{
    QTemporaryDir directory;
    const QString path = directory.filePath(QStringLiteral("original.jpg"));
    QFile source(QDir(QStringLiteral(PIMIO_FIXTURES_DIR))
                         .filePath(QStringLiteral("images/jpeg-no-exif.jpg")));
    QVERIFY(source.copy(path));

    testing::FakeClock clock(QDateTime::fromString(QStringLiteral("2026-09-11T00:00:00Z"),
                                                   Qt::ISODate));
    testing::MemoryDurableStore store(clock);
    core::Error error;
    const core::MediaRecord record = managedRecord(path);
    QVERIFY(store.stage(record, &error));
    QVERIFY(store.commit(QStringLiteral("Import"), &error).has_value());
    store.setOriginalPath(record.id, path);
    FakeWriter writer;
    editing::MetadataEditService edits(store, writer);
    core::MediaMetadata metadata = record.metadata;
    metadata.setDescription(QStringLiteral("edited"));
    QVERIFY(edits.stage(record.id, metadata, record.recipe, &error));

    QFile external(path);
    QVERIFY(external.open(QIODevice::Append));
    external.write("external");
    external.close();
    const QByteArray changed = contents(path);
    QVERIFY(!edits.save(QStringLiteral("Save"), &error));
    QCOMPARE(static_cast<int>(error.code()), static_cast<int>(core::ErrorCode::Conflict));
    QCOMPARE(contents(path), changed);
    QCOMPARE(writer.calls, 0);
}

void TestMetadataEditService::permissionLossAndInterruptedWriteRemainRecoverable()
{
    QTemporaryDir directory;
    const QString path = directory.filePath(QStringLiteral("original.jpg"));
    QFile source(QDir(QStringLiteral(PIMIO_FIXTURES_DIR))
                         .filePath(QStringLiteral("images/jpeg-no-exif.jpg")));
    QVERIFY(source.copy(path));
    const QByteArray before = contents(path);

    testing::FakeClock clock(QDateTime::fromString(QStringLiteral("2026-09-11T00:00:00Z"),
                                                   Qt::ISODate));
    testing::MemoryDurableStore store(clock);
    core::Error error;
    const core::MediaRecord record = managedRecord(path);
    QVERIFY(store.stage(record, &error));
    QVERIFY(store.commit(QStringLiteral("Import"), &error).has_value());
    store.setOriginalPath(record.id, path);
    FakeWriter writer;
    editing::MetadataEditService edits(store, writer);
    core::MediaMetadata metadata = record.metadata;
    metadata.setRating(2);
    QVERIFY(edits.stage(record.id, metadata, record.recipe, &error));

    writer.failure = FakeWriter::Failure::BeforeWrite;
    writer.failureCode = core::ErrorCode::PermissionDenied;
    QVERIFY(!edits.save(QStringLiteral("Save"), &error));
    QCOMPARE(static_cast<int>(error.code()),
             static_cast<int>(core::ErrorCode::PermissionDenied));
    QCOMPARE(contents(path), before);
    QVERIFY(edits.hasStagedEdits());
    QVERIFY(!store.hasStagedChanges());

    writer.failure = FakeWriter::Failure::AfterWrite;
    QVERIFY(!edits.save(QStringLiteral("Save"), &error));
    QCOMPARE(static_cast<int>(error.code()), static_cast<int>(core::ErrorCode::Internal));
    QCOMPARE(contents(path), before);
    QVERIFY(edits.hasStagedEdits());
    QVERIFY(!store.hasStagedChanges());

    writer.failure = FakeWriter::Failure::None;
    store.failNextCommit(core::ErrorCode::OutOfSpace);
    QVERIFY(!edits.save(QStringLiteral("Save"), &error));
    QVERIFY(!store.hasStagedChanges());
    QCOMPARE(contents(path), before);
    QVERIFY(edits.save(QStringLiteral("Save"), &error).has_value());
    QVERIFY(!edits.hasStagedEdits());
    QVERIFY(contents(path) != before);
}

void TestMetadataEditService::concurrentSidecarConflictRestoresOriginal()
{
    QTemporaryDir directory;
    const QString path = directory.filePath(QStringLiteral("original.jpg"));
    QFile source(QDir(QStringLiteral(PIMIO_FIXTURES_DIR))
                         .filePath(QStringLiteral("images/jpeg-no-exif.jpg")));
    QVERIFY(source.copy(path));
    const QByteArray before = contents(path);

    testing::FakeClock clock(QDateTime::fromString(QStringLiteral("2026-09-11T00:00:00Z"),
                                                   Qt::ISODate));
    testing::MemoryDurableStore store(clock);
    core::Error error;
    const core::MediaRecord record = managedRecord(path);
    QVERIFY(store.stage(record, &error));
    QVERIFY(store.commit(QStringLiteral("Import"), &error).has_value());
    store.setOriginalPath(record.id, path);
    metadata::UmmMetadataWriter writer;
    editing::MetadataEditService edits(store, writer);
    core::MediaMetadata edited = record.metadata;
    edited.setDescription(QStringLiteral("embedded edit"));
    QVERIFY(edits.stage(record.id, edited, record.recipe, &error));

    QFile sidecar(directory.filePath(QStringLiteral("original.xmp")));
    QVERIFY(sidecar.open(QIODevice::WriteOnly));
    const QByteArray sidecarContents = R"(<?xml version="1.0"?>
<x:xmpmeta xmlns:x="adobe:ns:meta/">
 <rdf:RDF xmlns:rdf="http://www.w3.org/1999/02/22-rdf-syntax-ns#"
          xmlns:dc="http://purl.org/dc/elements/1.1/">
  <rdf:Description><dc:description><rdf:Alt>
   <rdf:li xml:lang="x-default">racing sidecar</rdf:li>
  </rdf:Alt></dc:description></rdf:Description>
 </rdf:RDF>
</x:xmpmeta>)";
    QVERIFY(sidecar.write(sidecarContents) > 0);
    sidecar.close();

    QVERIFY(!edits.save(QStringLiteral("Save"), &error));
    QCOMPARE(static_cast<int>(error.code()), static_cast<int>(core::ErrorCode::Conflict));
    QCOMPARE(contents(path), before);
    QVERIFY(edits.hasStagedEdits());
    QVERIFY(QFile::remove(sidecar.fileName()));

    QVERIFY2(edits.save(QStringLiteral("Retry without conflict"), &error).has_value(),
             qPrintable(error.message()));
    QVERIFY(contents(path) != before);
}

void TestMetadataEditService::sidecarAndOriginalCommitTogether()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("original.bmp"));
    QImage image(2, 2, QImage::Format_RGB32);
    image.fill(Qt::blue);
    QVERIFY(image.save(path, "BMP"));

    metadata::UmmMetadataReader reader;
    core::Error error;
    const auto read = reader.read(path, &error);
    QVERIFY2(read.has_value(), qPrintable(error.message()));

    testing::FakeClock clock(QDateTime::fromString(QStringLiteral("2026-09-11T00:00:00Z"),
                                                   Qt::ISODate));
    testing::MemoryDurableStore store(clock);
    core::MediaRecord record = managedRecord(path);
    record.managedOriginalPath = QStringLiteral("originals/original.bmp");
    record.metadata = read->metadata;
    QVERIFY(store.stage(record, &error));
    QVERIFY(store.commit(QStringLiteral("Import"), &error).has_value());
    store.setOriginalPath(record.id, path);

    metadata::UmmMetadataWriter writer;
    editing::MetadataEditService edits(store, writer);
    core::MediaMetadata edited = record.metadata;
    edited.setRating(3);
    QVERIFY(edits.stage(record.id, edited, record.recipe, &error));

    const auto checkpoint = edits.save(QStringLiteral("Save sidecar edit"), &error);
    QVERIFY2(checkpoint.has_value(), qPrintable(error.message()));
    QCOMPARE(store.history(10, &error).size(), 2);

    const auto savedOriginal = store.load(record.id, &error);
    QVERIFY(savedOriginal.has_value());
    QCOMPARE(savedOriginal->metadata.rating(), 3);

    const QList<core::MediaId> ids = store.listIds(&error);
    QCOMPARE(ids.size(), 2);
    const auto sidecarId = std::find_if(ids.cbegin(), ids.cend(),
                                        [&record](const core::MediaId &id) {
                                            return id != record.id;
                                        });
    QVERIFY(sidecarId != ids.cend());
    const auto savedSidecar = store.load(*sidecarId, &error);
    QVERIFY(savedSidecar.has_value());
    QCOMPARE(savedSidecar->managedOriginalPath, QStringLiteral("originals/original.xmp"));
    QCOMPARE(savedSidecar->metadata.rating(), 3);
}

void TestMetadataEditService::conflictResolutionCommitsAndRestoresBothCarriers()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("original.jpg"));
    const QDir fixtures(QStringLiteral(PIMIO_FIXTURES_DIR));
    QVERIFY(QFile::copy(fixtures.filePath(QStringLiteral("images/jpeg-no-exif.jpg")), path));
    core::Error error;
    metadata::UmmMetadataReader reader;
    metadata::UmmMetadataWriter writer;
    auto read = reader.read(path, &error);
    QVERIFY2(read.has_value(), qPrintable(error.message()));
    auto metadata = read->metadata;
    metadata.setTitle(QStringLiteral("Embedded title"));
    QVERIFY2(writer.write(path, metadata, fingerprint(path), &error),
             qPrintable(error.message()));
    const QString sidecarPath = directory.filePath(QStringLiteral("original.xmp"));
    QVERIFY(QFile::copy(fixtures.filePath(QStringLiteral("sidecars/jpeg-exif-offset.xmp")),
                        sidecarPath));
    read = reader.read(path, &error);
    QVERIFY2(read.has_value(), qPrintable(error.message()));
    const auto sidecarRead = reader.read(sidecarPath, &error);
    QVERIFY2(sidecarRead.has_value(), qPrintable(error.message()));
    const QByteArray originalBytes = contents(path);
    const QByteArray sidecarBytes = contents(sidecarPath);

    testing::FakeClock clock(QDateTime::fromString(QStringLiteral("2026-09-11T00:00:00Z"),
                                                   Qt::ISODate));
    testing::MemoryDurableStore store(clock);
    auto record = managedRecord(path);
    record.managedOriginalPath = QStringLiteral("originals/original.jpg");
    record.metadata = read->metadata;
    auto sidecar = managedRecord(sidecarPath);
    sidecar.id = core::MediaId(QStringLiteral("sidecar-1"));
    sidecar.managedOriginalPath = QStringLiteral("originals/original.xmp");
    sidecar.metadata = sidecarRead->metadata;
    QVERIFY(store.stage(record, &error));
    QVERIFY(store.stage(sidecar, &error));
    store.setOriginalPath(record.id, path);
    store.setOriginalPath(sidecar.id, sidecarPath);
    QVERIFY(store.commit(QStringLiteral("Import"), &error).has_value());
    const QString id = QStringLiteral("iptc.photo.title");
    metadata = record.metadata;
    const auto conflict = std::find_if(
            metadata.conflicts.cbegin(), metadata.conflicts.cend(),
            [&id](const core::MetadataConflict &item) { return item.propertyId == id; });
    QVERIFY(conflict != metadata.conflicts.cend());
    const auto chosen = std::find_if(
            conflict->sources.cbegin(), conflict->sources.cend(),
            [](const core::MetadataValueSource &source) {
                return source.origin == core::MetadataOrigin::Sidecar;
            });
    QVERIFY(chosen != conflict->sources.cend());
    metadata.setCanonicalProperty(id, {chosen->value, QStringLiteral("resolved"), {*chosen}});
    metadata.conflicts.erase(conflict);

    editing::MetadataEditService edits(store, writer);
    QVERIFY(edits.stage(record.id, metadata, record.recipe, &error));
    store.failNextCommit(core::ErrorCode::OutOfSpace);
    QVERIFY(!edits.save(QStringLiteral("Resolve conflict"), &error));
    QCOMPARE(contents(path), originalBytes);
    QCOMPARE(contents(sidecarPath), sidecarBytes);
    QVERIFY(edits.hasStagedEdits());
    QVERIFY2(edits.save(QStringLiteral("Resolve conflict"), &error).has_value(),
             qPrintable(error.message()));
    QCOMPARE(store.history(10, &error).size(), 2);
    QCOMPARE(store.listIds(&error).size(), 2);
    QCOMPARE(store.load(record.id, &error)->metadata.title(), QStringLiteral("Sidecar title"));
    QCOMPARE(store.load(sidecar.id, &error)->metadata.title(), QStringLiteral("Sidecar title"));
    QCOMPARE(store.load(sidecar.id, &error)->fingerprint, fingerprint(sidecarPath));
    QCOMPARE(store.load(record.id, &error)->metadata, reader.read(path, &error)->metadata);
}

QTEST_GUILESS_MAIN(TestMetadataEditService)

#include "tst_metadata_edit_service.moc"
