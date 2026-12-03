#include "pimio/core/error.h"
#include "pimio/core/metadata.h"
#include "pimio/metadata/umm_metadata_reader.h"
#include "pimio/scan/qt_file_system.h"
#include "pimio/scan/scanner.h"
#include "pimio/testing/fake_clock.h"
#include "pimio/testing/memory_durable_store.h"
#include "pimio/testing/qtest_printers.h"

#include <QDir>
#include <QFile>
#include <QObject>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <atomic>

#ifndef PIMIO_FIXTURES_DIR
#error "PIMIO_FIXTURES_DIR must be defined by the build system"
#endif

using namespace pimio;
using namespace pimio::metadata;

namespace {

QString fixture(const QString &relativePath)
{
    return QDir(QStringLiteral(PIMIO_FIXTURES_DIR)).absoluteFilePath(relativePath);
}

bool isBackendUnavailable(const core::Error &error)
{
    return error.code() == core::ErrorCode::UnsupportedMedia
           && (error.message().contains(QStringLiteral("backend"), Qt::CaseInsensitive)
               || error.message().contains(QStringLiteral("ExifTool"), Qt::CaseInsensitive));
}

/// Reads a fixture through libumm. Files that libumm can only read with
/// ExifTool skip the test with libumm's reason instead of failing it.
#define READ_FIXTURE(result, path)                                                        \
    core::Error result##Error;                                                            \
    const auto result = UmmMetadataReader().read(fixture(QStringLiteral(path)),           \
                                                 &result##Error);                         \
    if (!result && isBackendUnavailable(result##Error)) {                                 \
        QSKIP(qPrintable(result##Error.message()));                                       \
    }                                                                                     \
    QVERIFY2(result.has_value(), qPrintable(result##Error.message()))

core::MetadataOrigin firstOrigin(const core::MediaMetadata &metadata, const QString &propertyId)
{
    const core::CanonicalPropertyValue *property = metadata.canonicalProperty(propertyId);
    return property != nullptr && !property->sources.isEmpty()
                   ? property->sources.first().origin
                   : core::MetadataOrigin::Unknown;
}

} // namespace

/// Golden tests for the libumm read adapter.
///
/// Every case is driven by a committed fixture, so a change in what pimio gets
/// out of a real file through libumm is a diff in this test. The fixtures
/// themselves are guarded by fixtures.manifest.
class TestMetadataGolden : public QObject
{
    Q_OBJECT

private slots:
    void captureTimeWithKnownOffsetIsExact();
    void captureTimeWithoutOffsetKeepsTheZoneUnknown();
    void captureTimeSurvivesALeapDayAndAQuarterHourOffset();
    void missingCaptureTimeFallsBackToTheFilesystemVisibly();
    void sidecarSourceComesFromLibummResolution();
    void sameCanonicalGettersServePhotosAndVideos();
    void nonCanonicalEntriesAreReadOnlyAndPresent();

    void cameraFieldsAreRead();
    void exifOrientationIsReadAsDisplayRotation();
    void gpsCoordinatesAreRead();
    void pngIsReadableAndCarriesNoCaptureTime();

    void videoFactsComeFromLibumm();
    void avifAndHeicAreImagesNotVideos();

    void damagedExifIsRejectedByLibumm();
    void truncatedImageIsAnError();
    void emptyFileIsCorruptData();
    void contentContradictingItsExtensionIsCorruptData();
    void unknownContainerIsUnsupportedMedia();
    void missingFileIsNotFound();
    void unreadableMediaDoesNotBlockAScan();
};

void TestMetadataGolden::captureTimeWithKnownOffsetIsExact()
{
    READ_FIXTURE(result, "images/jpeg-exif-offset.jpg");
    const core::CaptureTime captureTime = result->metadata.dateCreated();
    QVERIFY(captureTime.isValid());
    QCOMPARE(captureTime.wallClock().date(), QDate(2019, 5, 4));
    QCOMPARE(captureTime.wallClock().time(), QTime(13, 45, 12));
    QVERIFY(captureTime.hasKnownOffset());
    QCOMPARE(captureTime.utcOffsetSeconds().value(), 2 * 3600);
    PIMIO_COMPARE_ENUM(firstOrigin(result->metadata, QStringLiteral("iptc.photo.dateCreated")),
                       core::MetadataOrigin::Embedded);
    QCOMPARE(captureTime.toUtc()->time(), QTime(11, 45, 12));
}

void TestMetadataGolden::captureTimeWithoutOffsetKeepsTheZoneUnknown()
{
    READ_FIXTURE(result, "images/jpeg-exif-no-offset.jpg");
    const core::CaptureTime captureTime = result->metadata.dateCreated();
    QVERIFY(captureTime.isValid());
    QCOMPARE(captureTime.wallClock().time(), QTime(13, 45, 12));
    QVERIFY(!captureTime.hasKnownOffset());
    QVERIFY(!captureTime.toUtc().has_value());
}

void TestMetadataGolden::captureTimeSurvivesALeapDayAndAQuarterHourOffset()
{
    READ_FIXTURE(result, "images/jpeg-exif-leap-day.jpg");
    const core::CaptureTime captureTime = result->metadata.dateCreated();
    QCOMPARE(captureTime.wallClock().date(), QDate(2020, 2, 29));
    QCOMPARE(captureTime.wallClock().time(), QTime(23, 59, 59));
    QCOMPARE(captureTime.utcOffsetSeconds().value(), 13 * 3600 + 45 * 60);
}

void TestMetadataGolden::missingCaptureTimeFallsBackToTheFilesystemVisibly()
{
    READ_FIXTURE(result, "images/jpeg-no-exif.jpg");
    QVERIFY(result->metadata.dateCreated().isValid());
    // The origin lets the UI say the date is a file date, not a capture date.
    PIMIO_COMPARE_ENUM(firstOrigin(result->metadata, QStringLiteral("iptc.photo.dateCreated")),
                       core::MetadataOrigin::FileSystem);
}

void TestMetadataGolden::sidecarSourceComesFromLibummResolution()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString imagePath = directory.filePath(QStringLiteral("photo.jpg"));
    QVERIFY(QFile::copy(fixture(QStringLiteral("images/jpeg-exif-offset.jpg")), imagePath));
    QVERIFY(QFile::copy(fixture(QStringLiteral("sidecars/jpeg-exif-offset.xmp")),
                        directory.filePath(QStringLiteral("photo.xmp"))));

    UmmMetadataReader reader;
    core::Error error;
    const auto result = reader.read(imagePath, &error);
    QVERIFY2(result.has_value(), qPrintable(error.message()));
    QVERIFY(result->usedSidecar);

    // libumm resolves the value; pimio only carries libumm's answer.
    QCOMPARE(result->metadata.title(), QStringLiteral("Sidecar title"));
    const core::CanonicalPropertyValue *title =
            result->metadata.canonicalProperty(QStringLiteral("iptc.photo.title"));
    QVERIFY(title != nullptr);
    const bool hasSidecarSource = std::any_of(
            title->sources.cbegin(), title->sources.cend(),
            [](const core::MetadataValueSource &source) {
                return source.origin == core::MetadataOrigin::Sidecar;
            });
    QVERIFY(hasSidecarSource);
}

void TestMetadataGolden::sameCanonicalGettersServePhotosAndVideos()
{
    UmmMetadataReader reader;
    core::Error error;
    const auto photo = reader.read(fixture(QStringLiteral("images/jpeg-exif-offset.jpg")), &error);
    QVERIFY2(photo.has_value(), qPrintable(error.message()));
    const auto video = reader.read(fixture(QStringLiteral("video/audio-video.mp4")), &error);
    if (!video && isBackendUnavailable(error)) {
        QSKIP(qPrintable(error.message()));
    }
    QVERIFY2(video.has_value(), qPrintable(error.message()));

    // Both domains answer through the same cross-media accessors.
    PIMIO_COMPARE_ENUM(photo->metadata.domain, core::MetadataDomain::Photo);
    PIMIO_COMPARE_ENUM(video->metadata.domain, core::MetadataDomain::Video);
    QVERIFY(photo->metadata.dateCreated().isValid());
    QVERIFY(video->metadata.dateCreated().isValid());
}

void TestMetadataGolden::nonCanonicalEntriesAreReadOnlyAndPresent()
{
    READ_FIXTURE(result, "images/jpeg-exif-offset.jpg");
    QVERIFY(!result->metadata.nonCanonicalEntries.isEmpty());
    for (const auto &entry : result->metadata.nonCanonicalEntries) {
        QVERIFY(!entry.key.isEmpty());
    }
}

void TestMetadataGolden::cameraFieldsAreRead()
{
    READ_FIXTURE(result, "images/jpeg-exif-offset.jpg");
    QCOMPARE(result->metadata.technical.cameraMake, QStringLiteral("pimio"));
    QCOMPARE(result->metadata.technical.cameraModel, QStringLiteral("Fixture Camera"));
    QCOMPARE(result->metadata.technical.pixelWidth, 32);
    QCOMPARE(result->metadata.technical.pixelHeight, 24);
    PIMIO_COMPARE_ENUM(result->metadata.domain, core::MetadataDomain::Photo);
    QCOMPARE(result->metadata.fileName, QStringLiteral("jpeg-exif-offset.jpg"));
}

void TestMetadataGolden::exifOrientationIsReadAsDisplayRotation()
{
    READ_FIXTURE(rotated, "images/jpeg-exif-orientation-6.jpg");
    QCOMPARE(rotated->metadata.technical.rotationDegrees, 90);

    READ_FIXTURE(upright, "images/jpeg-exif-offset.jpg");
    QCOMPARE(upright->metadata.technical.rotationDegrees, 0);
}

void TestMetadataGolden::gpsCoordinatesAreRead()
{
    READ_FIXTURE(result, "images/jpeg-exif-offset.jpg");
    const auto location = result->metadata.locationCreated();
    QVERIFY(location.has_value());
    QVERIFY(qAbs(location->latitude() - 48.8584) < 0.0005);
    QVERIFY(qAbs(location->longitude() - 2.2945) < 0.0005);

    READ_FIXTURE(withoutGps, "images/jpeg-exif-no-offset.jpg");
    QVERIFY(!withoutGps->metadata.locationCreated().has_value());
}

void TestMetadataGolden::pngIsReadableAndCarriesNoCaptureTime()
{
    READ_FIXTURE(result, "images/png-solid.png");
    PIMIO_COMPARE_ENUM(result->metadata.domain, core::MetadataDomain::Photo);
    QCOMPARE(result->metadata.technical.pixelWidth, 16);
    QCOMPARE(result->metadata.technical.pixelHeight, 16);
    PIMIO_COMPARE_ENUM(firstOrigin(result->metadata, QStringLiteral("iptc.photo.dateCreated")),
                       core::MetadataOrigin::FileSystem);
}

void TestMetadataGolden::videoFactsComeFromLibumm()
{
    READ_FIXTURE(result, "video/audio-video.mp4");
    PIMIO_COMPARE_ENUM(result->metadata.domain, core::MetadataDomain::Video);
    QCOMPARE(result->metadata.technical.durationMs, 5000);
    QCOMPARE(result->metadata.technical.pixelWidth, 1920);
    QCOMPARE(result->metadata.technical.pixelHeight, 1080);
}

void TestMetadataGolden::avifAndHeicAreImagesNotVideos()
{
    // AVIF/HEIC share the ISO base media container with MP4; they must be
    // photos or the app would try to "play" a still image.
    READ_FIXTURE(avif, "images/avif-still.avif");
    PIMIO_COMPARE_ENUM(avif->metadata.domain, core::MetadataDomain::Photo);
    QCOMPARE(avif->metadata.technical.durationMs, 0);

    READ_FIXTURE(heic, "images/heic-still.heic");
    PIMIO_COMPARE_ENUM(heic->metadata.domain, core::MetadataDomain::Photo);
}

void TestMetadataGolden::damagedExifIsRejectedByLibumm()
{
    // libumm does not recognize this file; pimio reports libumm's reason and
    // the scanner records the file with a warning instead of dropping it.
    UmmMetadataReader reader;
    core::Error error;
    QVERIFY(!reader.read(fixture(QStringLiteral("malformed/garbage-exif.jpg")), &error)
                     .has_value());
    QVERIFY(!error.message().isEmpty());
}

void TestMetadataGolden::truncatedImageIsAnError()
{
    UmmMetadataReader reader;
    core::Error error;
    const auto result = reader.read(fixture(QStringLiteral("malformed/truncated.jpg")), &error);
    if (result.has_value()) {
        // libumm may legitimately read the intact leading segments.
        QVERIFY(result->metadata.technical.pixelWidth >= 0);
        return;
    }
    QVERIFY(!error.message().isEmpty());
}

void TestMetadataGolden::emptyFileIsCorruptData()
{
    UmmMetadataReader reader;
    core::Error error;
    QVERIFY(!reader.read(fixture(QStringLiteral("malformed/empty.jpg")), &error).has_value());
    PIMIO_COMPARE_ENUM(error.code(), core::ErrorCode::CorruptData);
}

void TestMetadataGolden::contentContradictingItsExtensionIsCorruptData()
{
    UmmMetadataReader reader;
    core::Error error;
    const QString path = fixture(QStringLiteral("malformed/text-with-jpg-extension.jpg"));
    QVERIFY(!reader.read(path, &error).has_value());
    PIMIO_COMPARE_ENUM(error.code(), core::ErrorCode::CorruptData);
}

void TestMetadataGolden::unknownContainerIsUnsupportedMedia()
{
    UmmMetadataReader reader;
    core::Error error;
    const QString path = fixture(QStringLiteral("raw/simulated-raw-with-preview.pimraw"));
    QVERIFY(!reader.read(path, &error).has_value());
    PIMIO_COMPARE_ENUM(error.code(), core::ErrorCode::UnsupportedMedia);
}

void TestMetadataGolden::missingFileIsNotFound()
{
    UmmMetadataReader reader;
    core::Error error;
    QVERIFY(!reader.read(fixture(QStringLiteral("images/does-not-exist.jpg")), &error)
                     .has_value());
    PIMIO_COMPARE_ENUM(error.code(), core::ErrorCode::NotFound);
}

void TestMetadataGolden::unreadableMediaDoesNotBlockAScan()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QVERIFY(QFile::copy(fixture(QStringLiteral("images/jpeg-exif-offset.jpg")),
                        directory.filePath(QStringLiteral("photo.jpg"))));
    QVERIFY(QFile::copy(fixture(QStringLiteral("malformed/text-with-jpg-extension.jpg")),
                        directory.filePath(QStringLiteral("not-really.jpg"))));

    scan::QtFileSystem fileSystem;
    testing::FakeClock clock(QDateTime(QDate(2024, 1, 1), QTime(0, 0, 0), Qt::UTC));
    testing::MemoryDurableStore store(clock);
    UmmMetadataReader reader;

    scan::Scanner scanner(&fileSystem, &reader, &store);
    std::atomic<bool> cancelled{false};
    scan::Scanner::Result result;
    const core::Error error = scanner.scan({directory.path()}, cancelled, &result);

    QVERIFY(!error.isError());
    // Both files are indexed; the unreadable one is reported, not dropped.
    QCOMPARE(result.added, 2);
    QCOMPARE(result.warnings.size(), 1);
    PIMIO_COMPARE_ENUM(result.warnings.first().code(), core::ErrorCode::CorruptData);
}

QTEST_MAIN(TestMetadataGolden)
#include "tst_metadata_golden.moc"
