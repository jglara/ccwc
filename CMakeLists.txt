cmake_minimum_required(VERSION 3.20)
project(ccwc LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Export compile commands for clangd/Eglot
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Optional: clang-tidy if available
find_program(CLANG_TIDY_EXE NAMES clang-tidy)
if(CLANG_TIDY_EXE)
  set(CMAKE_CXX_CLANG_TIDY "${CLANG_TIDY_EXE}")
endif()

# Optional: ccache if available
find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
  set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
endif()



add_executable(ccwc src/main.cc src/ccwc.cc src/ccwc.h)
target_link_libraries(ccwc PRIVATE cxxopts::cxxopts)

# Dependencies via FetchContent
include(FetchContent)

# cxxopts for command line parsing
FetchContent_Declare(
  cxxopts
  GIT_REPOSITORY https://github.com/jarro2783/cxxopts.git
  GIT_TAG v3.1.1
)
FetchContent_MakeAvailable(cxxopts)

# GoogleTest
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
FetchContent_MakeAvailable(googletest)

FetchContent_Declare(
  benchmark
  GIT_REPOSITORY https://github.com/google/benchmark.git
  GIT_TAG v1.8.3
)
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(benchmark)

enable_testing()
add_executable(ccwc_tests test/ccwc_tests.cc src/ccwc.cc)
target_include_directories(ccwc_tests PRIVATE src)
target_link_libraries(ccwc_tests PRIVATE GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(ccwc_tests)

add_executable(ccwc_bench bench/ccwc_bench.cc src/ccwc.cc)
target_include_directories(ccwc_bench PRIVATE src)
target_link_libraries(ccwc_bench PRIVATE benchmark::benchmark benchmark::benchmark_main)

find_program(EXPECT_EXECUTABLE expect)
find_program(WC_EXECUTABLE wc)

if(EXPECT_EXECUTABLE AND WC_EXECUTABLE)
  add_test(
    NAME ccwc_cli_parity
    COMMAND ${EXPECT_EXECUTABLE}
            ${CMAKE_SOURCE_DIR}/test/ccwc_expect.exp
            $<TARGET_FILE:ccwc>
            ${WC_EXECUTABLE}
            ${CMAKE_SOURCE_DIR}/test/fixtures/test.txt)
  set_tests_properties(ccwc_cli_parity PROPERTIES
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
else()
  message(WARNING "expect or wc not found; skipping CLI parity test")
endif()
