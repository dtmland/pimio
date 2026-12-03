add_executable(tst_metadata_golden tst_metadata_golden.cpp)

target_link_libraries(tst_metadata_golden
    PRIVATE
        pimio::metadata
        pimio::scan
        pimio::core
        pimio::test_support
        Qt6::Test
)

target_compile_definitions(tst_metadata_golden PRIVATE
    PIMIO_FIXTURES_DIR="${CMAKE_SOURCE_DIR}/tests/fixtures/data"
)

add_test(NAME metadata.golden COMMAND tst_metadata_golden)

add_executable(tst_metadata_umm_reader tst_metadata_umm_reader.cpp)
target_link_libraries(tst_metadata_umm_reader PRIVATE
    pimio::metadata Qt6::Core Qt6::Test)
target_compile_definitions(tst_metadata_umm_reader PRIVATE
    PIMIO_FIXTURES_DIR="${CMAKE_SOURCE_DIR}/tests/fixtures/data")
add_test(NAME metadata.umm_reader COMMAND tst_metadata_umm_reader)

add_executable(tst_metadata_write tst_metadata_write.cpp)
target_link_libraries(tst_metadata_write PRIVATE
    pimio::metadata pimio::core Qt6::Gui Qt6::Test)
target_compile_definitions(tst_metadata_write PRIVATE
    PIMIO_FIXTURES_DIR="${CMAKE_SOURCE_DIR}/tests/fixtures/data"
    PIMIO_TEST_EXIFTOOL_SCRIPT="${PIMIO_EXIFTOOL_SCRIPT}"
    PIMIO_TEST_EXIFTOOL_PERL="${PIMIO_EXIFTOOL_PERL}")
add_test(NAME metadata.embedded_write COMMAND tst_metadata_write)

add_executable(tst_metadata_umm_link tst_metadata_umm_link.cpp)
target_link_libraries(tst_metadata_umm_link PRIVATE
    pimio::metadata Qt6::Core Qt6::Test)
target_compile_definitions(tst_metadata_umm_link PRIVATE
    PIMIO_EXPECTED_UMM_VERSION="${PIMIO_UMM_VERSION}")
add_test(NAME metadata.umm_link COMMAND tst_metadata_umm_link)
