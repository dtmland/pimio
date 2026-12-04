# ExifTool source version and checksum are owned by libumm's backends.env.
# The official Windows portable ZIP has a different checksum. This checksum is
# for 13.59 (ScoopInstaller/Main 64d0c995, exiftool.json) and must be
# reviewed when libumm updates its ExifTool pin.
function(pimio_package_exiftool umm_source)
    file(STRINGS "${umm_source}/tools/build/backends.env" _version_line
        REGEX "^UMM_EXIFTOOL_VERSION=")
    file(STRINGS "${umm_source}/tools/build/backends.env" _sha_line
        REGEX "^UMM_EXIFTOOL_SHA256=")
    string(REPLACE "UMM_EXIFTOOL_VERSION=" "" _version "${_version_line}")
    string(REPLACE "UMM_EXIFTOOL_SHA256=" "" _sha "${_sha_line}")
    string(LENGTH "${_sha}" _sha_length)
    if(NOT _version OR NOT _sha MATCHES "^[0-9a-f]+$" OR NOT _sha_length EQUAL 64)
        message(FATAL_ERROR "Invalid libumm ExifTool source pin")
    endif()
    if(WIN32 AND NOT _version STREQUAL "13.59")
        message(FATAL_ERROR "Update the Windows ExifTool archive checksum for ${_version}")
    endif()

    include(FetchContent)
    FetchContent_Declare(pimio_exiftool_source
        URL "https://github.com/exiftool/exiftool/archive/refs/tags/${_version}.tar.gz"
        URL_HASH "SHA256=${_sha}"
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        SOURCE_SUBDIR pimio-no-cmake-project)
    FetchContent_MakeAvailable(pimio_exiftool_source)

    if(WIN32)
        FetchContent_Declare(pimio_exiftool_windows
            URL "https://download.sourceforge.net/project/exiftool/files/exiftool-${_version}_64.zip"
            URL_HASH "SHA256=44b512b25af500724ba579d0a53c8fc5851628b692dd5e5d94ae4a15c2cba9ec"
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
            SOURCE_SUBDIR pimio-no-cmake-project)
        FetchContent_MakeAvailable(pimio_exiftool_windows)
        install(DIRECTORY "${pimio_exiftool_windows_SOURCE_DIR}/"
            DESTINATION share/pimio/exiftool
            PATTERN "exiftool(-k).exe" EXCLUDE)
        install(PROGRAMS "${pimio_exiftool_windows_SOURCE_DIR}/exiftool(-k).exe"
            DESTINATION share/pimio/exiftool RENAME exiftool.exe)
    else()
        if(APPLE)
            set(_destination "pimio.app/Contents/Resources/exiftool")
        else()
            set(_destination "share/pimio/exiftool")
        endif()
        install(PROGRAMS "${pimio_exiftool_source_SOURCE_DIR}/exiftool"
            DESTINATION "${_destination}")
        install(DIRECTORY "${pimio_exiftool_source_SOURCE_DIR}/lib/"
            DESTINATION "${_destination}/lib")
    endif()
    install(FILES "${pimio_exiftool_source_SOURCE_DIR}/LICENSE"
        DESTINATION licenses RENAME ExifTool-LICENSE.txt)
endfunction()
