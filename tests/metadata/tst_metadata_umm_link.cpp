#include "pimio/metadata/umm_runtime.h"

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
};

QTEST_APPLESS_MAIN(UmmLinkTest)
#include "tst_metadata_umm_link.moc"
