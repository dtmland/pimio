# Reproducible acquisition of the pinned libumm release.
#
# libumm is the only metadata engine pimio uses (docs/decisions/
# 0008-libumm-metadata-engine.md). This module is the single place that records
# the libumm version, source archive URL, and SHA-256. Every build context
# (CI, Release, the local harnesses) builds libumm through this file; do not
# repeat the pin elsewhere. libumm records its own Exiv2/Expat/zlib/ExifTool
# pins; pimio must not duplicate them.
#
# v0.3.x is a pre-release with an unstable C++ ABI (SOVERSION 0.3), so each pin
# bump is a deliberate change that reruns the adapter tests.
#
# libumm is built statically with its private Exiv2. Binaries containing it are
# conveyed under GPL-3.0 (see docs/dependency-bom.md).

set(PIMIO_UMM_VERSION "0.3.2" CACHE STRING
    "Pinned libumm release consumed by pimio. Changing this requires a new checksum.")

set(PIMIO_UMM_SHA256 "f11c619c268402a6be0ab3cc53146076c90afb259a0a384a78cffaaba1c42a5f"
    CACHE STRING "SHA-256 of the libumm source archive (from the release SHA256SUMS).")

set(PIMIO_UMM_URL
    "https://github.com/dtmland/libumm/releases/download/v${PIMIO_UMM_VERSION}/libumm-${PIMIO_UMM_VERSION}-src.tar.gz"
    CACHE STRING "Source archive URL of the pinned libumm release.")

option(PIMIO_USE_SYSTEM_LIBUMM
    "Use an installed libumm (find_package(umm CONFIG)) instead of the pinned source" OFF)

# Makes the umm::umm target available. libumm is always required: pimio has no
# other metadata engine, so a failure here fails configuration.
function(pimio_acquire_umm)
    if(TARGET umm::umm)
        return()
    endif()

    if(PIMIO_USE_SYSTEM_LIBUMM)
        find_package(umm CONFIG REQUIRED)
        return()
    endif()

    include(FetchContent)

    # libumm's options are set here so they never leak into pimio's cache.
    set(_saved_shared "${BUILD_SHARED_LIBS}")
    set(BUILD_SHARED_LIBS OFF)
    set(UMM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(UMM_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
    # Exiv2 is required to build; ExifTool is located at run time, never at
    # configure time (decision 0008 section 7).
    set(UMM_REQUIRE_EXIV2 ON CACHE BOOL "" FORCE)
    set(UMM_REQUIRE_EXIFTOOL OFF CACHE BOOL "" FORCE)
    set(UMM_TIER_B OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(umm
        URL "${PIMIO_UMM_URL}"
        URL_HASH "SHA256=${PIMIO_UMM_SHA256}"
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        EXCLUDE_FROM_ALL
    )
    FetchContent_MakeAvailable(umm)

    # libumm does not package ExifTool; pimio supplies it as a runtime process.
    include(PimioExifTool)
    pimio_package_exiftool("${umm_SOURCE_DIR}")

    # Retain libumm's acquisition helpers for optional external installations.
    install(DIRECTORY "${umm_SOURCE_DIR}/tools/get-exiftool"
        DESTINATION tools
        USE_SOURCE_PERMISSIONS)
    install(FILES "${umm_SOURCE_DIR}/tools/build/backends.env"
        DESTINATION tools/build)
    install(FILES
        "${umm_SOURCE_DIR}/LICENSE"
        "${umm_SOURCE_DIR}/NOTICE.md"
        "${umm_SOURCE_DIR}/THIRD-PARTY-NOTICES.md"
        "${umm_SOURCE_DIR}/tools/build/corresponding-source.json"
        DESTINATION share/doc/libumm)
    install(DIRECTORY "${umm_SOURCE_DIR}/licenses/"
        DESTINATION share/doc/libumm/licenses
        FILES_MATCHING PATTERN "*.txt")

    set(BUILD_SHARED_LIBS "${_saved_shared}")
    message(STATUS "libumm ${PIMIO_UMM_VERSION}: pinned source build")
endfunction()
