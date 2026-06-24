set(CMAKE_UNITY_BUILD ON)

find_package(volk REQUIRED)

add_library(Platform)
target_sources(Platform
    PRIVATE
        platform_vk_wrapper.cpp

    PUBLIC
        FILE_SET HEADERS
        FILES
            graphics_wrapper.hpp
)

target_link_libraries(Platform
    PUBLIC
        SDL3
        volk
)

target_compile_options(Platform
    PRIVATE
        -Wall -Wextra -Wfloat-equal -Wundef
        -Wshadow -Wpointer-arith -Wcast-align
        -Wstrict-overflow=5 -Wwrite-strings -Wcast-qual -Wswitch-default
        -Wconversion -Wunreachable-code
        -g -D_DEBUG

    PUBLIC
        -std=c++20
)
