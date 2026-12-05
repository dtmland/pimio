#include "pimio/metadata/umm_runtime.h"

#include "umm_worker.h"

#include <umm/backend.hpp>
#include <umm/version.hpp>

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

#include <filesystem>
#include <utility>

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

} // namespace

QString linkedUmmVersion()
{
    return UmmWorker::instance().run([] {
        const auto version = umm::version();
        return QString::fromUtf8(version.data(), static_cast<qsizetype>(version.size()));
    });
}

void configureExifTool(const QString &executablePath)
{
    UmmWorker::instance().run([executablePath] {
        umm::ExifToolConfig config;
        if (!executablePath.trimmed().isEmpty()) {
            config.exiftool_script = filePath(executablePath.trimmed());
        } else {
            const QString environmentPath = qEnvironmentVariable("PIMIO_EXIFTOOL_EXECUTABLE");
            if (!environmentPath.isEmpty()) {
                config.exiftool_script = filePath(environmentPath);
            } else if (qEnvironmentVariableIsEmpty("UMM_EXIFTOOL")) {
                const QDir appDirectory(QCoreApplication::applicationDirPath());
#ifdef Q_OS_MACOS
                const QString bundled = appDirectory.filePath(
                        QStringLiteral("../Resources/exiftool/exiftool"));
#elif defined(Q_OS_WIN)
                const QString bundled = appDirectory.filePath(
                        QStringLiteral("../share/pimio/exiftool/exiftool.exe"));
#else
                const QString bundled = appDirectory.filePath(
                        QStringLiteral("../share/pimio/exiftool/exiftool"));
#endif
                if (QFileInfo::exists(bundled)) {
                    config.exiftool_script = filePath(bundled);
                }
            }
        }

        const QString perlPath = qEnvironmentVariable("PIMIO_PERL_EXECUTABLE");
        if (!perlPath.isEmpty()) {
            config.perl_interpreter = filePath(perlPath);
        }
        config.max_processes = 1;
        umm::BackendManager::instance().configureExifTool(std::move(config));
    });
}

ExifToolStatus exifToolStatus()
{
    return UmmWorker::instance().run([] {
        ExifToolStatus status;
        const umm::Backend *backend = umm::BackendManager::instance().get("exiftool");
        if (backend == nullptr) {
            status.reason = QStringLiteral("libumm did not register the ExifTool backend.");
            return status;
        }

        const umm::BackendAvailability availability = backend->availability();
        status.available = availability.available;
        status.version = fromUtf8(availability.version);
        status.reason = fromUtf8(availability.reason);
        return status;
    });
}

}  // namespace pimio::metadata
