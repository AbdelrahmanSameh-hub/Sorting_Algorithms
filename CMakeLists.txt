cmake_minimum_required(VERSION 3.16)
project(sorting_in_practice VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

add_library(sorting_headers INTERFACE)
target_include_directories(sorting_headers INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_features(sorting_headers INTERFACE cxx_std_17)

if(MSVC)
    target_compile_options(sorting_headers INTERFACE /O2 /W4 /EHsc /DNDEBUG)
else()
    target_compile_options(sorting_headers INTERFACE -O3 -march=native -Wall -Wextra -Wpedantic -DNDEBUG)
endif()

add_executable(test_correctness src/test_correctness.cpp)
target_link_libraries(test_correctness PRIVATE sorting_headers)

add_executable(benchmark src/benchmark.cpp)
target_link_libraries(benchmark PRIVATE sorting_headers)

enable_testing()
add_test(NAME correctness_suite COMMAND test_correctness)
