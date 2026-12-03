cmake_minimum_required(VERSION 3.24)
project(pimio_libumm_m0_spike LANGUAGES CXX)

include(FetchContent)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(UMM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(UMM_REQUIRE_EXIV2 ON CACHE BOOL "" FORCE)
set(UMM_REQUIRE_EXIFTOOL ON CACHE BOOL "" FORCE)
set(UMM_TIER_B OFF CACHE BOOL "" FORCE)
set(UMM_EXIV2_SHARED OFF CACHE BOOL "" FORCE)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

FetchContent_Declare(libumm
    URL
        https://github.com/dtmland/libumm/releases/download/v0.3.0/libumm-0.3.0-src.tar.gz
    URL_HASH
        SHA256=048b62d9540e08f02269af0346442a1c27bda6dab960991df993d5ac079b743c
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(libumm)
find_package(Perl REQUIRED)

add_executable(pimio_libumm_m0_spike main.cpp)
target_link_libraries(pimio_libumm_m0_spike PRIVATE umm::umm)
set_target_properties(pimio_libumm_m0_spike PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
target_compile_definitions(pimio_libumm_m0_spike PRIVATE
    "M0_FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/../tests/fixtures/data\""
    "M0_EXIFTOOL_SCRIPT=\"${libumm_SOURCE_DIR}/.cache/exiftool/src/exiftool\""
    "M0_PERL_EXECUTABLE=\"${PERL_EXECUTABLE}\""
)

enable_testing()
add_test(NAME m0_with_exiftool
    COMMAND pimio_libumm_m0_spike with-exiftool)
add_test(NAME m0_without_exiftool
    COMMAND pimio_libumm_m0_spike without-exiftool)
