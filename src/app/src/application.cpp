#include "pimio/app/application.h"

#include "pimio/core/version.h"
#include "pimio/metadata/umm_runtime.h"
#include "pimio/settings/settings.h"

#include <QCoreApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

namespace pimio::app {

MetadataRuntimeStatus::MetadataRuntimeStatus(settings::Settings &settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
    connect(&m_settings, &settings::Settings::exifToolPathChanged, this,
            &MetadataRuntimeStatus::refresh);
    refresh();
}

bool MetadataRuntimeStatus::exifToolAvailable() const
{
    return m_exifToolAvailable;
}

QString MetadataRuntimeStatus::exifToolVersion() const
{
    return m_exifToolVersion;
}

QString MetadataRuntimeStatus::exifToolReason() const
{
    return m_exifToolReason;
}

void MetadataRuntimeStatus::refresh()
{
    metadata::configureExifTool(m_settings.exifToolPath());
    const metadata::ExifToolStatus status = metadata::exifToolStatus();
    if (status.available == m_exifToolAvailable && status.version == m_exifToolVersion
        && status.reason == m_exifToolReason) {
        return;
    }

    m_exifToolAvailable = status.available;
    m_exifToolVersion = status.version;
    m_exifToolReason = status.reason;
    emit changed();
}

void configureApplicationMetadata()
{
    QCoreApplication::setOrganizationName(QStringLiteral("pimio"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("pimio.local"));
    QCoreApplication::setApplicationName(QStringLiteral("pimio"));
    QCoreApplication::setApplicationVersion(core::versionString());
}

settings::Settings &applicationSettings()
{
    // Function-local so the configuration file path is resolved after
    // configureApplicationMetadata() has run, not at static-initialisation
    // time when the organisation and application names are still unset.
    static settings::Settings instance;
    return instance;
}

MetadataRuntimeStatus &applicationMetadataRuntime()
{
    static MetadataRuntimeStatus instance(applicationSettings());
    return instance;
}

QString mainQmlUrl()
{
    return QStringLiteral("qrc:/qt/qml/Pimio/qml/Main.qml");
}

bool loadMainQml(QQmlApplicationEngine &engine)
{
    if (!engine.rootContext()->contextProperty(QStringLiteral("appSettings")).isValid()) {
        engine.rootContext()->setContextProperty(QStringLiteral("appSettings"),
                                                 &applicationSettings());
    }
    if (!engine.rootContext()->contextProperty(QStringLiteral("metadataRuntime")).isValid()) {
        engine.rootContext()->setContextProperty(QStringLiteral("metadataRuntime"),
                                                 &applicationMetadataRuntime());
    }
    engine.load(QUrl(mainQmlUrl()));
    return !engine.rootObjects().isEmpty();
}

} // namespace pimio::app
