#pragma once

#include "pimio/core/types.h"

namespace pimio::tests::browser_support {

inline core::MediaRecord makeRecord(const QString &id, qint64 captureMSecs,
                                    const QString &digest = QString())
{
    core::MediaRecord record;
    record.id = core::MediaId(id);
    record.fingerprint = core::ContentFingerprint(QStringLiteral("sha256"),
                                                   digest.isEmpty() ? id : digest);
    record.identity.absolutePath = QStringLiteral("/library/%1.jpg").arg(id);
    record.identity.volumeId = QStringLiteral("vol-1");
    record.identity.fileId = id;
    record.identity.sizeBytes = 4096;
    record.identity.lastModified = QDateTime::fromMSecsSinceEpoch(captureMSecs, Qt::UTC);

    record.metadata.domain = core::MetadataDomain::Photo;
    record.metadata.fileName = id + QStringLiteral(".jpg");
    record.metadata.folderPath = QStringLiteral("/library");
    record.metadata.setDateCreated(
            core::CaptureTime::fromOffset(QDateTime::fromMSecsSinceEpoch(captureMSecs, Qt::UTC),
                                          0),
            core::MetadataOrigin::Embedded);
    record.metadata.technical.cameraMake = QStringLiteral("TestCam");
    record.metadata.technical.cameraModel = QStringLiteral("Model X");
    record.metadata.technical.lensModel = QStringLiteral("Lens 1");
    record.metadata.technical.pixelWidth = 1920;
    record.metadata.technical.pixelHeight = 1080;
    record.metadata.setRating(0);
    record.metadata.setDescription(QString());
    return record;
}

} // namespace pimio::tests::browser_support
