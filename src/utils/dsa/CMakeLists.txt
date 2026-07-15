add_library(DSA)
target_sources(DSA
    PRIVATE
        stack_allocator.cpp

    PUBLIC
        FILE_SET HEADERS
        FILES
            stack_allocator.hpp
            double_stack_allocator.hpp
            hash_table.hpp
            queue.hpp
)

target_compile_options(DSA
    PRIVATE
        -Wall -Wextra -Wfloat-equal -Wundef
        -Wshadow -Wpointer-arith -Wcast-align
        -Wstrict-overflow=5 -Wwrite-strings -Wcast-qual -Wswitch-default
        -Wconversion -Wunreachable-code
        -g -D_DEBUG

    PUBLIC
        -std=c++20
)
target_include_directories(DSA PUBLIC .)
