# Runtime ExifTool 13.64 is newer than libumm's test-tool pin. Keep this
# packaging pin aligned across platforms; CI tests still use libumm's helper.
function(pimio_package_exiftool)
    set(_version "13.64")
    include(FetchContent)
    FetchContent_Declare(pimio_exiftool_source
        URL "https://github.com/exiftool/exiftool/archive/refs/tags/${_version}.tar.gz"
        URL_HASH "SHA256=6ed24bfbe1ce38d0e7800f8e4132f9bfce2a29f4256d924d0458f59fd64b513a"
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        SOURCE_SUBDIR pimio-no-cmake-project)
    FetchContent_MakeAvailable(pimio_exiftool_source)

    if(WIN32)
        FetchContent_Declare(pimio_exiftool_windows
            URL "https://github.com/dtmland/pimio-deps/releases/download/exiftool-13.64-windows-x64-47484841691-1/exiftool-13.64_64.zip"
            URL_HASH "SHA256=72c29c44d1e860eebcaefa71692d979af9858fe9a6d7d791a5e7f1dac77804af"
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
