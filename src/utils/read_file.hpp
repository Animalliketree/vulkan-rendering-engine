/*
 * This file is part of the Vulkan Rendering Engine.
 *
 * Developed for Animalliketree's game engine.
 * 
 * This program uses the MIT license; see the LICENSE file at the root
 * directory of this repository for more details.
 */

#ifndef SRC_UTILS_READ_FILE_HPP_
#define SRC_UTILS_READ_FILE_HPP_

#include <cstdint>
#include <vector>

std::vector<uint8_t> read_file(const char* file_name);

#endif  // SRC_UTILS_READ_FILE_HPP_
