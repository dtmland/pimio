#include "pimio/metadata/umm_runtime.h"

#include "umm_worker.h"

#include <umm/version.hpp>

namespace pimio::metadata {

QString linkedUmmVersion()
{
    return UmmWorker::instance().run([] {
        const auto version = umm::version();
        return QString::fromUtf8(version.data(), static_cast<qsizetype>(version.size()));
    });
}

}  // namespace pimio::metadata
