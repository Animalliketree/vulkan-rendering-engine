cmake_minimum_required(VERSION 3.13.0)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_UNITY_BUILD ON)

project(VoxelEngine VERSION 0.1.0 LANGUAGES C CXX)

add_subdirectory(graphics)
add_subdirectory(utils)

add_executable(VoxelEngine)
target_sources(VoxelEngine
  PRIVATE
    main.cpp
    app.cpp
    graphics/vk_context.cpp
    graphics/vk_fn.cpp
    graphics/vk_swapchain.cpp
    graphics/vulkan_renderer_setup.cpp
    graphics/vulkan_renderer.cpp
    utils/string.cpp
    utils/dsa/stack_allocator.cpp
)

target_link_libraries(VoxelEngine
    PRIVATE
        SDL3
        volk
)

target_compile_options(VoxelEngine
    PRIVATE
        -Wall -Wextra -Wfloat-equal -Wundef -Wshadow -Wpointer-arith
        -Wcast-align -Wstrict-overflow=5 -Wwrite-strings -Wcast-qual
        -Wswitch-default -Wconversion -Wunreachable-code
        -D_DEBUG
)

include(CTest)

add_executable(TestStaticQueue ../tests/test_static_queue.cpp)
target_compile_options(TestStaticQueue PRIVATE -std=c++20)

target_link_libraries(TestStaticQueue DSA)
add_test(
    NAME TestStaticQueue
    COMMAND TestStaticQueue
)

enable_testing()
