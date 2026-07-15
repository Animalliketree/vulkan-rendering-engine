set(CMAKE_UNITY_BUILD ON)

find_package(quill REQUIRED)
find_package(volk REQUIRED)

add_library(Graphics)
target_sources(Graphics
    PRIVATE
        vulkan_renderer_setup.cpp
        vulkan_renderer.cpp
        vk_fn.cpp
        vk_context.cpp
        vk_swapchain.cpp

    PUBLIC
        FILE_SET HEADERS
        FILES
            vulkan_renderer.hpp
)

target_link_libraries(Graphics
    PUBLIC
        DSA
        Utils
        SDL3
        quill::quill
        volk
)

target_compile_options(Graphics
    PRIVATE
        -Wall -Wextra -Wfloat-equal -Wundef
        -Wshadow -Wpointer-arith -Wcast-align
        -Wstrict-overflow=5 -Wwrite-strings -Wcast-qual -Wswitch-default
        -Wconversion -Wunreachable-code
        -g -D_DEBUG

    PUBLIC
        -std=c++20
)
