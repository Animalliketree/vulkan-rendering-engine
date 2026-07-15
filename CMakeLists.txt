cmake_minimum_required(VERSION 3.13.0)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_UNITY_BUILD ON)

project(VoxelEngine VERSION 0.1.0 LANGUAGES C CXX)

find_package(Catch2 3 REQUIRED)
find_package(quill REQUIRED)
find_library(App src)

add_subdirectory(src)

add_executable(VoxelEngine)
target_sources(VoxelEngine
  PRIVATE
    main.cpp
)

target_link_libraries(VoxelEngine
    PRIVATE
        SDL3
        App
        DSA
)

target_compile_options(VoxelEngine
    PRIVATE
        -Wall -Wextra -Wfloat-equal -Wundef -Wshadow -Wpointer-arith
        -Wcast-align -Wstrict-overflow=5 -Wwrite-strings -Wcast-qual
        -Wswitch-default -Wconversion -Wunreachable-code)

include(CTest)
#include(Catch)
#catch_discover_tests(tests)
enable_testing()
