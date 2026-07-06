add_subdirectory(dsa)

add_library(Utils)
target_sources(Utils
    PRIVATE
        read_file.cpp
        string.cpp

    PUBLIC
        FILE_SET HEADERS
        FILES
            read_file.hpp
            string.hpp
)

target_compile_options(Utils PRIVATE -Wall -Wextra -std=c++20)
target_include_directories(Utils PUBLIC .)
