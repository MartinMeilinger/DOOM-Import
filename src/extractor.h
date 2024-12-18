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
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using std::string, std::vector, std::ifstream;


enum class Wad_type {
    IWAD,   // internal wad, meaning main game wad
    PWAD,   // patch wad, meaning custom data that can override main game data
    INVALID // invalid wad type
};

/*
 * Stores the contents of the wad header.
 */
struct Wad_header {
    Wad_type wad_type = Wad_type::INVALID;
    uint32_t number_of_entries;
    uint32_t directory_location;
};

/*
 * Stores the contents of the header of a lump.
 */
struct Lump_header {
    uint32_t location;
    uint32_t size;
    string name;
};

Wad_header extract_header(ifstream &wad_file);

vector<Lump_header> extract_n_lump_headers(ifstream &wad_file, uint32_t directory_location, int n, int offset = 0);

uint32_t read_4_bytes_as_int(ifstream &wad_file);

string read_8_bytes_as_string_and_strip_NUL_bytes(ifstream &wad_file);
