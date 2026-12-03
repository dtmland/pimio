add_library(pimio_metadata STATIC
    include/pimio/metadata/builtin_metadata_reader.h
    include/pimio/metadata/exiftool_metadata_writer.h
    include/pimio/metadata/umm_runtime.h
    include/pimio/metadata/umm_metadata_reader.h
    src/builtin_metadata_reader.cpp
    src/exiftool_metadata_writer.cpp
    src/field_set.h
    src/image_reader.cpp
    src/image_reader.h
    src/tiff_reader.cpp
    src/tiff_reader_private.h
    src/umm_runtime.cpp
    src/umm_metadata_reader.cpp
    src/iso_bmff_reader.cpp
    src/iso_bmff_reader.h
    src/media_signature.cpp
    src/media_signature.h
    src/xmp_reader.cpp
    src/xmp_reader.h
)

add_library(pimio::metadata ALIAS pimio_metadata)

target_include_directories(pimio_metadata PUBLIC include)

target_link_libraries(pimio_metadata
    PUBLIC
        pimio::core
    PRIVATE
        Qt6::Core
        umm::umm
)

target_compile_definitions(pimio_metadata PRIVATE
    PIMIO_EXIFTOOL_SCRIPT="${PIMIO_EXIFTOOL_SCRIPT}"
    PIMIO_EXIFTOOL_PERL="${PIMIO_EXIFTOOL_PERL}"
)
