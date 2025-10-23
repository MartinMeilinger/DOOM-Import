/*
 *  Copyright (C) 2025 Martin Meilinger
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program. If not, see <https://www.gnu.org/licenses/>.
 */
#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <glm/glm.hpp>
#include <string>
#include <vector>

#include "extractor.h"
#include "geometry.h"

using std::string, std::vector, std::ifstream;
namespace fs = std::filesystem;

const uint8_t read_1_byte_as_unsigned_number(ifstream& wad_file);

const int16_t read_2_bytes_as_short(ifstream& wad_file);

const uint32_t read_4_bytes_as_uint(ifstream& wad_file);

const string read_4_bytes_as_string(ifstream& wad_file);

const string read_8_bytes_as_string_and_strip_NUL_bytes(ifstream& wad_file);



const fs::path write_vertices_to_file_2d(const vector<glm::tvec2<int16_t>>& vertices, const string& map_name);

void write_linedefs_to_file_2d(const vector<Linedef>& linedefs, const fs::path& filename);


const fs::path write_3D_to_file(const Map_geom_3D& map_geom_3D);
