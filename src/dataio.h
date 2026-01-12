/*
 *  Copyright (C) 2026 Martin Meilinger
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


uint8_t read_1_byte_as_unsigned_number(ifstream& wad_file);

int16_t read_2_bytes_as_short(ifstream& wad_file);

uint32_t read_4_bytes_as_uint(ifstream& wad_file);

const string read_4_bytes_as_string(ifstream& wad_file);

const string read_8_bytes_as_string_and_strip_NUL_bytes(ifstream& wad_file);



const fs::path write_2D_map_to_file(const Map_geom_data& map_geom_data, const fs::path& out_folder);

const fs::path write_3D_map_to_file(const Map_geom_3D& map_geom_3D, const fs::path& out_folder);

// declared in textured_geometry.h
// const pair<fs::path, fs::path> Textured_geometry::write_textured_3D_map_to_file() const;
