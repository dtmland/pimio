#include "pimio/metadata/umm_metadata_reader.h"
#include "pimio/metadata/umm_metadata_writer.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QJsonArray>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <atomic>
#include <memory>
#include <optional>

using namespace pimio;

namespace {

QString fixture(const QString &name)
{
    return QDir(QStringLiteral(PIMIO_FIXTURES_DIR)).filePath(name);
}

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

bool backendUnavailable(const core::Error &error)
{
    return error.code() == core::ErrorCode::UnsupportedMedia
           && (error.message().contains(QStringLiteral("backend"), Qt::CaseInsensitive)
               || error.message().contains(QStringLiteral("ExifTool"), Qt::CaseInsensitive));
}

} // namespace

class TestMetadataWrite : public QObject
{
    Q_OBJECT

private slots:
    void writesAndRereadsMetadata_data();
    void writesAndRereadsMetadata();
    void conflictsAndCancellationPreserveBytes();
    void resolvesConflictAcrossCarriers_data();
    void resolvesConflictAcrossCarriers();
    void writesSidecarWhenLibummRequiresIt();
};

void TestMetadataWrite::writesAndRereadsMetadata_data()
{
    QTest::addColumn<QString>("format");
    QTest::newRow("JPEG") << QStringLiteral("jpg");
    QTest::newRow("PNG") << QStringLiteral("png");
    QTest::newRow("TIFF") << QStringLiteral("tiff");
    QTest::newRow("MP4") << QStringLiteral("mp4");
}

void TestMetadataWrite::writesAndRereadsMetadata()
{
    QFETCH(QString, format);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString target = directory.filePath(QStringLiteral("photo.%1").arg(format));
    if (format == QLatin1String("jpg")) {
        QVERIFY(QFile::copy(fixture(QStringLiteral("images/jpeg-exif-offset.jpg")), target));
    } else if (format == QLatin1String("png")) {
        QVERIFY(QFile::copy(fixture(QStringLiteral("images/png-solid.png")), target));
    } else if (format == QLatin1String("tiff")) {
        QImage image(2, 2, QImage::Format_RGB32);
        image.fill(Qt::red);
        QVERIFY2(image.save(target, "TIFF"), "The pinned Qt image formats must write TIFF.");
    } else {
        const QString source = fixture(QStringLiteral("video/audio-video.mp4"));
        QVERIFY(QFile::copy(source, target));
    }

    metadata::UmmMetadataReader reader;
    core::Error error;
    const auto before = reader.read(target, &error);
    if (!before && backendUnavailable(error)) {
        QSKIP(qPrintable(error.message()));
    }
    QVERIFY2(before.has_value(), qPrintable(error.message()));

    core::MediaMetadata edited = before->metadata;
    edited.setRating(4);
    edited.setDescription(QStringLiteral("A canonical edit"));
    const QStringList keywords{QStringLiteral("alpha"), QStringLiteral("beta")};
    edited.setKeywords(keywords);
    if (format != QLatin1String("heic")) {
        edited.setCreator(QStringLiteral("A canonical creator"));
    }

    metadata::UmmMetadataWriter writer;
    const bool written = writer.write(target, edited, fingerprint(target), &error);
    if (!written && backendUnavailable(error)) {
        QSKIP(qPrintable(error.message()));
    }
    QVERIFY2(written, qPrintable(error.message()));

    const auto after = reader.read(target, &error);
    QVERIFY2(after.has_value(), qPrintable(error.message()));
    QCOMPARE(after->metadata.rating(), 4);
    QCOMPARE(after->metadata.description(), QStringLiteral("A canonical edit"));
    QCOMPARE(after->metadata.keywords(), keywords);
    QCOMPARE(after->metadata.creator(), QStringLiteral("A canonical creator"));
    const auto restored = core::MediaMetadata::fromJson(after->metadata.toJson());
    QCOMPARE(restored.keywords(), keywords);
    QCOMPARE(restored.creator(), QStringLiteral("A canonical creator"));
    if (format == QLatin1String("mp4")) {
        const auto *keywordProperty =
                restored.canonicalProperty(QStringLiteral("iptc.video.keywords"));
        const auto *creatorProperty =
                restored.canonicalProperty(QStringLiteral("iptc.video.creator"));
        QVERIFY(keywordProperty);
        QVERIFY(creatorProperty);
        QVERIFY(keywordProperty->value.isObject());
        QVERIFY(creatorProperty->value.toArray().first().isObject());
    }
    QCOMPARE(after->metadata.technical, before->metadata.technical);
    for (const core::NonCanonicalMetadataEntry &entry
         : before->metadata.nonCanonicalEntries) {
        if (entry.key == QLatin1StringView("Exif.Image.ExifTag")
            || entry.key == QLatin1StringView("Exif.Image.GPSTag")
            || entry.key == QLatin1StringView("Exif.Image.StripOffsets")) {
            continue;
        }
        const auto preserved = std::find(after->metadata.nonCanonicalEntries.cbegin(),
                                         after->metadata.nonCanonicalEntries.cend(), entry);
        QVERIFY(preserved != after->metadata.nonCanonicalEntries.cend());
    }
    if (format == QLatin1String("jpg") || format == QLatin1String("png")
        || format == QLatin1String("tiff")) {
        QVERIFY(!QFileInfo::exists(target + QStringLiteral(".xmp")));
        QVERIFY(contents(target).contains("A canonical edit"));
    }
}

void TestMetadataWrite::conflictsAndCancellationPreserveBytes()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString target = directory.filePath(QStringLiteral("photo.jpg"));
    QVERIFY(QFile::copy(fixture(QStringLiteral("images/jpeg-exif-offset.jpg")), target));
    const QByteArray original = contents(target);

    metadata::UmmMetadataReader reader;
    core::Error error;
    const auto before = reader.read(target, &error);
    QVERIFY2(before.has_value(), qPrintable(error.message()));
    core::MediaMetadata edited = before->metadata;
    edited.setRating(5);

    metadata::UmmMetadataWriter writer;
    QVERIFY(!writer.write(target, edited,
                          core::ContentFingerprint(QStringLiteral("sha256"),
                                                   QStringLiteral("wrong")),
                          &error));
    QCOMPARE(static_cast<int>(error.code()), static_cast<int>(core::ErrorCode::Conflict));
    QCOMPARE(contents(target), original);

    const std::atomic<bool> cancelled{true};
    const core::MetadataWriteRequest request{target, edited, fingerprint(target),
                                             std::nullopt, &cancelled};
    QVERIFY(!writer.writeBatch({request}, &error));
    QCOMPARE(static_cast<int>(error.code()), static_cast<int>(core::ErrorCode::Cancelled));
    QCOMPARE(contents(target), original);

    const std::atomic<bool> notCancelled{false};
    const core::MetadataWriteRequest conflictRequest{
            target, edited, core::ContentFingerprint(QStringLiteral("sha256"),
                                                      QStringLiteral("wrong")),
            std::nullopt, &notCancelled};
    QVERIFY(!writer.writeBatch({conflictRequest}, &error));
    QCOMPARE(static_cast<int>(error.code()), static_cast<int>(core::ErrorCode::Conflict));
    QCOMPARE(contents(target), original);

    const core::MetadataWriteRequest validRequest{target, edited, fingerprint(target),
                                                  std::nullopt, &notCancelled};
    QVERIFY2(writer.writeBatch({validRequest}, &error), qPrintable(error.message()));
    const auto after = reader.read(target, &error);
    QVERIFY2(after.has_value(), qPrintable(error.message()));
    QCOMPARE(after->metadata.rating(), 5);
}

void TestMetadataWrite::resolvesConflictAcrossCarriers_data()
{
    QTest::addColumn<bool>("chooseEmbedded");
    QTest::addColumn<bool>("chooseCurrent");
    QTest::newRow("embedded-with-rating") << true << false;
    QTest::newRow("sidecar-with-rating") << false << false;
    QTest::newRow("current-without-other-edits") << false << true;
}

void TestMetadataWrite::resolvesConflictAcrossCarriers()
{
    QFETCH(bool, chooseEmbedded);
    QFETCH(bool, chooseCurrent);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("photo.jpg"));
    QVERIFY(QFile::copy(fixture(QStringLiteral("images/jpeg-exif-offset.jpg")), path));
    metadata::UmmMetadataReader reader;
    metadata::UmmMetadataWriter writer;
    core::Error error;
    auto read = reader.read(path, &error);
    QVERIFY2(read.has_value(), qPrintable(error.message()));
    auto metadata = read->metadata;
    metadata.setTitle(QStringLiteral("Embedded title"));
    QVERIFY2(writer.write(path, metadata, fingerprint(path), &error),
             qPrintable(error.message()));
    const QString sidecarPath = directory.filePath(QStringLiteral("photo.xmp"));
    QVERIFY(QFile::copy(fixture(QStringLiteral("sidecars/jpeg-exif-offset.xmp")), sidecarPath));
    read = reader.read(path, &error);
    QVERIFY2(read.has_value(), qPrintable(error.message()));
    const QString id = QStringLiteral("iptc.photo.title");
    const auto conflict = std::find_if(
            read->metadata.conflicts.cbegin(), read->metadata.conflicts.cend(),
            [&id](const core::MetadataConflict &item) { return item.propertyId == id; });
    QVERIFY(conflict != read->metadata.conflicts.cend());
    QVERIFY(read->metadata.canonicalProperty(id));
    const auto candidate = std::find_if(
            conflict->sources.cbegin(), conflict->sources.cend(),
            [chooseEmbedded, chooseCurrent, &read, &id](const core::MetadataValueSource &source) {
                return chooseCurrent
                               ? source.value == read->metadata.canonicalProperty(id)->value
                               : source.origin == (chooseEmbedded ? core::MetadataOrigin::Embedded
                                                                  : core::MetadataOrigin::Sidecar);
            });
    QVERIFY(candidate != conflict->sources.cend());
    metadata = read->metadata;
    metadata.setCanonicalProperty(id, {candidate->value, QStringLiteral("resolved"), {*candidate}});
    if (!chooseCurrent) {
        metadata.setRating(4);
    }
    metadata.conflicts.erase(std::remove_if(
            metadata.conflicts.begin(), metadata.conflicts.end(),
            [&id](const core::MetadataConflict &item) { return item.propertyId == id; }),
            metadata.conflicts.end());
    auto sidecarOutput = std::make_shared<std::optional<core::MetadataWriteSidecar>>();
    auto metadataOutput = std::make_shared<std::optional<core::MediaMetadata>>();
    const core::MetadataWriteRequest request{path, metadata, fingerprint(path),
                                             read->metadata, nullptr, sidecarOutput,
                                             metadataOutput};
    const QByteArray originalBytes = contents(path);
    const QByteArray sidecarBytes = contents(sidecarPath);
    auto cancelledRequest = request;
    const std::atomic<bool> cancelled{true};
    cancelledRequest.cancellation = &cancelled;
    QVERIFY(!writer.writeBatch({cancelledRequest}, &error));
    QCOMPARE(static_cast<int>(error.code()), static_cast<int>(core::ErrorCode::Cancelled));
    QCOMPARE(contents(path), originalBytes);
    QCOMPARE(contents(sidecarPath), sidecarBytes);
    QVERIFY2(writer.writeBatch({request}, &error), qPrintable(error.message()));
    QVERIFY(sidecarOutput->has_value());
    QVERIFY(metadataOutput->has_value());
    const QString title = chooseCurrent ? read->metadata.title()
                                       : chooseEmbedded ? QStringLiteral("Embedded title")
                                                        : QStringLiteral("Sidecar title");
    QCOMPARE((*sidecarOutput)->metadata.title(), title);
    QCOMPARE((*metadataOutput)->title(), title);
    const auto after = reader.read(path, &error);
    QVERIFY2(after.has_value(), qPrintable(error.message()));
    QCOMPARE(after->metadata.title(), title);
    QCOMPARE(after->metadata.rating(), chooseCurrent ? read->metadata.rating() : 4);
    QVERIFY(std::none_of(after->metadata.conflicts.cbegin(), after->metadata.conflicts.cend(),
                         [&id](const core::MetadataConflict &item) {
                             return item.propertyId == id;
                         }));
}

void TestMetadataWrite::writesSidecarWhenLibummRequiresIt()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString target = directory.filePath(QStringLiteral("image.bmp"));
    QImage image(2, 2, QImage::Format_RGB32);
    image.fill(Qt::blue);
    QVERIFY(image.save(target, "BMP"));
    const QByteArray original = contents(target);

    metadata::UmmMetadataReader reader;
    core::Error error;
    const auto before = reader.read(target, &error);
    QVERIFY2(before.has_value(), qPrintable(error.message()));
    core::MediaMetadata edited = before->metadata;
    edited.setRating(3);

    metadata::UmmMetadataWriter writer;
    auto sidecarOutput =
            std::make_shared<std::optional<core::MetadataWriteSidecar>>();
    const core::MetadataWriteRequest request{target, edited, fingerprint(target),
                                             before->metadata, nullptr, sidecarOutput};
    QVERIFY2(writer.writeBatch({request}, &error), qPrintable(error.message()));
    QVERIFY(sidecarOutput->has_value());
    QCOMPARE(QFileInfo((*sidecarOutput)->absolutePath).fileName(),
             QStringLiteral("image.xmp"));
    QVERIFY(QFileInfo::exists((*sidecarOutput)->absolutePath));
    QCOMPARE((*sidecarOutput)->metadata.rating(), 3);
    QCOMPARE(contents(target), original);
}

QTEST_GUILESS_MAIN(TestMetadataWrite)

#include "tst_metadata_write.moc"
