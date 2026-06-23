/*
 * This file is part of the Vulkan Rendering Engine.
 *
 * Developed for Animalliketree's game engine.
 * 
 * This program uses the MIT license; see the LICENSE file at the root
 * directory of this repository for more details.
 */

#ifndef READFILE_HPP_
#define READFILE_HPP_

#include <string>
#include <vector>

#include "types.hpp"

std::vector<U8> readFile(std::string file_name);

#endif  // READFILE_HPP_
