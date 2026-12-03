#pragma once

#include <QString>

namespace pimio::metadata {

/// Version of the libumm build linked into pimio. libumm types stay inside
/// this module; callers only see this string.
QString linkedUmmVersion();

}  // namespace pimio::metadata
