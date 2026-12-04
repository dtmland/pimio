#include "pimio/metadata/umm_runtime.h"

#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

class UmmLinkTest : public QObject
{
    Q_OBJECT

private slots:
    // Proves that every context links the libumm named by cmake/PimioUmm.cmake.
    void linkedVersionMatchesPin()
    {
        QCOMPARE(pimio::metadata::linkedUmmVersion(),
                 QStringLiteral(PIMIO_EXPECTED_UMM_VERSION));
    }

    void explicitInvalidPathDoesNotFallBackToDiscoveredExifTool()
    {
        if (qEnvironmentVariableIsEmpty("UMM_EXIFTOOL")) {
            QSKIP("Set UMM_EXIFTOOL to exercise runtime overrides.");
        }
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QByteArray previous = qgetenv("PIMIO_EXIFTOOL_EXECUTABLE");
        qunsetenv("PIMIO_EXIFTOOL_EXECUTABLE");

        pimio::metadata::configureExifTool({});
        QVERIFY(pimio::metadata::exifToolStatus().available);
        pimio::metadata::configureExifTool(
                QDir(temporary.path()).filePath(QStringLiteral("missing-exiftool")));
        const auto missing = pimio::metadata::exifToolStatus();
        QVERIFY(!missing.available);
        QVERIFY(!missing.reason.isEmpty());
        pimio::metadata::configureExifTool({});
        QVERIFY(pimio::metadata::exifToolStatus().available);
        if (!previous.isNull())
            qputenv("PIMIO_EXIFTOOL_EXECUTABLE", previous);
    }
};

QTEST_GUILESS_MAIN(UmmLinkTest)
#include "tst_metadata_umm_link.moc"
