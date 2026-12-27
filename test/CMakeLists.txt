cmake_minimum_required(VERSION 3.25)

set(BUFFER_READER_TEST_SRC buffer_reader_test.cpp)
add_executable(buffer_reader_test ${BUFFER_READER_TEST_SRC})
target_link_libraries(buffer_reader_test frankie_lib GTest::gtest_main)

add_executable(engine_test engine_test.cpp)
target_link_libraries(engine_test frankie_lib GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(buffer_reader_test)
gtest_discover_tests(engine_test)
