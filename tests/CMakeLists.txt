set(SAMPLE_DATA_DIR "${CMAKE_SOURCE_DIR}/sample_data")

add_executable(tst_geo tst_geo.cpp)
target_link_libraries(tst_geo PRIVATE gpx Qt6::Test)
add_test(NAME tst_geo COMMAND tst_geo)

add_executable(tst_gpxparser tst_gpxparser.cpp)
target_link_libraries(tst_gpxparser PRIVATE gpx Qt6::Test)
target_compile_definitions(tst_gpxparser PRIVATE TEST_SAMPLE_DATA_DIR="${SAMPLE_DATA_DIR}")
add_test(NAME tst_gpxparser COMMAND tst_gpxparser)
