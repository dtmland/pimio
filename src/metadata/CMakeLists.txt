add_library(pimio_metadata STATIC
    include/pimio/metadata/exiftool_metadata_writer.h
    include/pimio/metadata/umm_runtime.h
    include/pimio/metadata/umm_metadata_reader.h
    src/exiftool_metadata_writer.cpp
    src/umm_runtime.cpp
    src/umm_metadata_reader.cpp
    src/umm_worker.cpp
    src/umm_worker.h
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
