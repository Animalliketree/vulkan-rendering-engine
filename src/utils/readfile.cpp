/*
 * This file is part of the Vulkan Rendering Engine.
 *
 * Developed for Animalliketree's game engine.
 * 
 * This program uses the MIT license; see the LICENSE file at the root
 * directory of this repository for more details.
 */

#include "readfile.hpp"

#include <fstream>
#include <string>
#include <vector>

std::vector<char> readFile(std::string file_name) {
    std::ifstream ifs;
    ifs.open(file_name, std::ios::ate | std::ios::binary);
    if (!ifs.is_open()) throw std::runtime_error("Failed to open file!");

    std::vector<char> buffer(static_cast<size_t>(ifs.tellg()));

    ifs.seekg(0, std::ios::beg);
    ifs.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    ifs.close();

    return buffer;
}
