#include "pimio/app/application.h"
#include "pimio/app/library_session.h"
#include "pimio/metadata/umm_runtime.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTextStream>
#include <QTimer>

namespace {
constexpr int kLibraryStartFallbackDelayMs = 1000;
} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication application(argc, argv);

    pimio::app::configureApplicationMetadata();

    // --version and --self-check exist so a packaged build can be validated
    // without a human at the display: reaching either point already proves the
    // Qt platform plugin loaded, and --self-check additionally proves the QML
    // modules were deployed. The release smoke test and pimio-doctor use them.
    QCommandLineParser parser;
    parser.setApplicationDescription(QGuiApplication::applicationName());
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption selfCheckOption(
        QStringLiteral("self-check"),
        QStringLiteral("Load the application shell, then exit without showing a window."));
    parser.addOption(selfCheckOption);
    const QCommandLineOption metadataStatusOption(
        QStringLiteral("metadata-status"),
        QStringLiteral("Print runtime metadata backend availability and exit."));
    parser.addOption(metadataStatusOption);
    const QCommandLineOption libraryOption(
        QStringLiteral("library"),
        QStringLiteral("Path to a library folder to scan, watch, and browse. May be given more "
                       "than once to index several folders together."),
        QStringLiteral("path"));
    parser.addOption(libraryOption);
    parser.process(application);

    if (parser.isSet(metadataStatusOption)) {
        const pimio::app::MetadataRuntimeStatus &runtime =
                pimio::app::applicationMetadataRuntime();
        QTextStream output(stdout);
        output << "libumm version: " << pimio::metadata::linkedUmmVersion() << '\n';
        output << "ExifTool available: " << (runtime.exifToolAvailable() ? "yes" : "no") << '\n';
        output << "ExifTool-dependent metadata: video read/write, HEIC/HEIF reads, "
                  "and additional format writes.\n";
        if (!runtime.exifToolVersion().isEmpty()) {
            output << "ExifTool version: " << runtime.exifToolVersion() << '\n';
        }
        if (!runtime.exifToolReason().isEmpty()) {
            output << "ExifTool status: " << runtime.exifToolReason() << '\n';
        }
        output.flush();
        return 0;
    }

    QQmlApplicationEngine engine;

    // Register the library session's context properties and image provider
    // before QML is loaded, but leave storage and recursive-watch setup until
    // the first frame has given the user visible startup feedback.
    pimio::app::LibrarySession librarySession;
    librarySession.prepare(parser.values(libraryOption), engine);

    if (!pimio::app::loadMainQml(engine)) {
        return 1;
    }

    if (parser.isSet(selfCheckOption)) {
        return 0;
    }

    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    if (window) {
        QObject::connect(window, &QQuickWindow::frameSwapped, &librarySession,
                         &pimio::app::LibrarySession::start,
                         Qt::SingleShotConnection);
    }
    // Some headless or unusual render loops may not report a swap. The
    // idempotent start() guard makes this a safe fallback without delaying a
    // normal first-frame start.
    QTimer::singleShot(kLibraryStartFallbackDelayMs, &librarySession,
                       &pimio::app::LibrarySession::start);

    return QGuiApplication::exec();
}
