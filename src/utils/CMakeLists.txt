add_subdirectory(dsa)

add_library(Utils)
target_sources(Utils
    PRIVATE
        string.cpp

    PUBLIC
        FILE_SET HEADERS
        FILES
            exit_codes.hpp
            fs.hpp
            string.hpp
            result.hpp
)

target_compile_options(Utils PRIVATE -Wall -Wextra -std=c++20 -fdiagnostics-all-candidates)
target_include_directories(Utils PUBLIC .)
