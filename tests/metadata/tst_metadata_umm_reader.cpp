#include "pimio/metadata/umm_metadata_reader.h"

#include "pimio/core/error.h"

#include <QDir>
#include <QFile>
#include <QObject>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <future>
#include <vector>

#ifndef PIMIO_FIXTURES_DIR
#error "PIMIO_FIXTURES_DIR must be defined by the build system"
#endif

using namespace pimio;

namespace {

QString fixture(const QString &relativePath)
{
    return QDir(QStringLiteral(PIMIO_FIXTURES_DIR)).absoluteFilePath(relativePath);
}

std::optional<core::MetadataReadResult> readFixture(metadata::UmmMetadataReader &reader,
                                                    const QString &relativePath,
                                                    core::Error *error)
{
    return reader.read(fixture(relativePath), error);
}

} // namespace

class TestMetadataUmmReader : public QObject
{
    Q_OBJECT

private slots:
    void jpegExposesCanonicalAndTechnicalMetadata();
    void videoTechnicalValuesComeFromLibumm();
    void sidecarMergeUsesLibummResolution();
    void selectiveBatchReadsPreserveInputOrder();
    void selectiveBatchReadHonorsCancellation();
    void concurrentCallsShareTheLibummWorker();
    void unsupportedAndMissingFilesHaveStableErrors();
};

void TestMetadataUmmReader::jpegExposesCanonicalAndTechnicalMetadata()
{
    metadata::UmmMetadataReader reader;
    const QString path = fixture(QStringLiteral("images/jpeg-exif-offset.jpg"));
    QVERIFY(reader.supports(path));

    core::Error error;
    const auto result = reader.read(path, &error);
    QVERIFY2(result.has_value(), qPrintable(error.message()));
    QCOMPARE(static_cast<int>(result->metadata.domain),
             static_cast<int>(core::MetadataDomain::Photo));
    QVERIFY(result->metadata.dateCreated().isValid());
    QCOMPARE(result->metadata.dateCreated().utcOffsetSeconds().value(), 2 * 3600);
    QCOMPARE(result->metadata.technical.cameraMake, QStringLiteral("pimio"));
    QCOMPARE(result->metadata.technical.cameraModel, QStringLiteral("Fixture Camera"));
    QCOMPARE(result->metadata.technical.pixelWidth, 32);
    QCOMPARE(result->metadata.technical.pixelHeight, 24);
    QVERIFY(result->metadata.canonicalProperty(QStringLiteral("iptc.photo.dateCreated")));
    QVERIFY(!result->metadata.nonCanonicalEntries.isEmpty());
    const auto location = result->metadata.locationCreated();
    QVERIFY(location.has_value());
    QVERIFY(qAbs(location->latitude() - 48.8584) < 0.0005);
    QVERIFY(qAbs(location->longitude() - 2.2945) < 0.0005);
}

void TestMetadataUmmReader::videoTechnicalValuesComeFromLibumm()
{
    metadata::UmmMetadataReader reader;
    core::Error error;
    const auto result = readFixture(reader, QStringLiteral("video/audio-video.mp4"), &error);
    if (!result && error.code() == core::ErrorCode::UnsupportedMedia
        && (error.message().contains(QStringLiteral("backend"), Qt::CaseInsensitive)
            || error.message().contains(QStringLiteral("ExifTool"), Qt::CaseInsensitive))) {
        QSKIP(qPrintable(error.message()));
    }
    QVERIFY2(result.has_value(), qPrintable(error.message()));
    QCOMPARE(static_cast<int>(result->metadata.domain),
             static_cast<int>(core::MetadataDomain::Video));
    QCOMPARE(result->metadata.technical.durationMs, 5000);
    QCOMPARE(result->metadata.technical.pixelWidth, 1920);
    QCOMPARE(result->metadata.technical.pixelHeight, 1080);
}

void TestMetadataUmmReader::sidecarMergeUsesLibummResolution()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString mediaPath = directory.filePath(QStringLiteral("photo.jpg"));
    QVERIFY(QFile::copy(fixture(QStringLiteral("images/jpeg-exif-offset.jpg")), mediaPath));
    QVERIFY(QFile::copy(fixture(QStringLiteral("sidecars/jpeg-exif-offset.xmp")),
                        directory.filePath(QStringLiteral("photo.xmp"))));

    metadata::UmmMetadataReader reader;
    core::Error error;
    const auto result = reader.read(mediaPath, &error);
    QVERIFY2(result.has_value(), qPrintable(error.message()));
    QVERIFY(result->usedSidecar);
    const auto *dateCreated =
            result->metadata.canonicalProperty(QStringLiteral("iptc.photo.dateCreated"));
    QVERIFY(dateCreated);
    QCOMPARE(result->metadata.title(), QStringLiteral("Sidecar title"));
    const auto *title = result->metadata.canonicalProperty(QStringLiteral("iptc.photo.title"));
    QVERIFY(title);
    QVERIFY(std::any_of(title->sources.cbegin(), title->sources.cend(),
                        [](const core::MetadataValueSource &source) {
                            return source.origin == core::MetadataOrigin::Sidecar;
                        }));
}

void TestMetadataUmmReader::selectiveBatchReadsPreserveInputOrder()
{
    metadata::UmmMetadataReader reader;
    const QString path = fixture(QStringLiteral("images/jpeg-exif-offset.jpg"));
    const QStringList paths{path, path};
    std::atomic<bool> cancelled{false};
    core::Error error;

    const QList<core::MetadataReadOutcome> outcomes =
            reader.readMany(paths, cancelled, &error);

    QVERIFY2(!error.isError(), qPrintable(error.message()));
    QCOMPARE(outcomes.size(), paths.size());
    for (qsizetype i = 0; i < outcomes.size(); ++i) {
        QCOMPARE(outcomes.at(i).absolutePath, paths.at(i));
        QVERIFY2(outcomes.at(i).result.has_value(),
                 qPrintable(outcomes.at(i).error.message()));
        QVERIFY(outcomes.at(i).result->metadata
                        .canonicalProperty(QStringLiteral("iptc.photo.dateCreated")));
        QCOMPARE(outcomes.at(i).result->metadata.technical.cameraMake, QStringLiteral("pimio"));
        QVERIFY(outcomes.at(i).result->metadata.nonCanonicalEntries.isEmpty());
    }
}

void TestMetadataUmmReader::selectiveBatchReadHonorsCancellation()
{
    metadata::UmmMetadataReader reader;
    const QString path = fixture(QStringLiteral("images/jpeg-exif-offset.jpg"));
    std::atomic<bool> cancelled{true};
    core::Error error;

    const QList<core::MetadataReadOutcome> outcomes =
            reader.readMany({path}, cancelled, &error);

    QVERIFY(outcomes.isEmpty());
    QCOMPARE(static_cast<int>(error.code()), static_cast<int>(core::ErrorCode::Cancelled));
}

void TestMetadataUmmReader::concurrentCallsShareTheLibummWorker()
{
    metadata::UmmMetadataReader reader;
    const QString path = fixture(QStringLiteral("images/jpeg-exif-offset.jpg"));
    std::vector<std::future<bool>> calls;
    calls.reserve(8);
    for (int i = 0; i < 8; ++i) {
        calls.push_back(std::async(std::launch::async, [&reader, &path, i] {
            if (i % 2 == 0) {
                return reader.supports(path);
            }
            core::Error error;
            return reader.read(path, &error).has_value() && !error.isError();
        }));
    }

    for (auto &call : calls) {
        QVERIFY(call.get());
    }
}

void TestMetadataUmmReader::unsupportedAndMissingFilesHaveStableErrors()
{
    metadata::UmmMetadataReader reader;
    const QString unsupported = fixture(QStringLiteral("raw/simulated-raw-with-preview.pimraw"));
    QVERIFY(!reader.supports(unsupported));
    core::Error unsupportedError;
    QVERIFY(!reader.read(unsupported, &unsupportedError));
    QCOMPARE(static_cast<int>(unsupportedError.code()),
             static_cast<int>(core::ErrorCode::UnsupportedMedia));

    core::Error missingError;
    QVERIFY(!reader.read(fixture(QStringLiteral("images/missing.jpg")), &missingError));
    QCOMPARE(static_cast<int>(missingError.code()), static_cast<int>(core::ErrorCode::NotFound));
}

QTEST_MAIN(TestMetadataUmmReader)
#include "tst_metadata_umm_reader.moc"
