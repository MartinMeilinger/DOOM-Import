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
#include <fstream>
#include <glm/glm.hpp>
#include <string>
#include <tuple>
#include <vector>

// I can't do #include "structuring.h" here, the circular dependency would f compilation,
// so forward declarations it is.
struct Map_lump_headers;
struct Lump_headers_structured;

using std::string, std::vector, std::ifstream, std::tuple;


enum class Wad_type {
    IWAD,   // Internal WAD, meaning main game WAD
    PWAD,   // Patch WAD, meaning custom data that can override main game data
    INVALID // Invalid WAD type
};

/*
 * The exact data layout and data types come from the DOOM Wiki:
 * https://doomwiki.org/wiki/
 */

/*
 * Stores the contents of the WAD header.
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


struct Linedef {
    int16_t vertex1;        // reference to start vertex (0-based index)
    int16_t vertex2;        // reference to end vertex (0-based index)
    int16_t flags;          // attribute bits
    int16_t special;        // used for actions or behaviors
    int16_t tag;            // tag to allow the line to be targeted by actions
    int16_t sidedef_front;  // reference to front sidedef (to the right)
    int16_t sidedef_back;   // reference to back sidedef (to the left), -1 if one-sided
};

struct Sidedef {
    int16_t horizontal_offset;  // horizontal offset for textures on this wall
    int16_t vertical_offset;    // vertical offset for textures on this wall
    string upper_texture;       // name of the texture used where neighboring sector has lower ceiling
    string lower_texture;       // name of the texture used where neighboring sector has higher floor
    string middle_texture;      // name of the texture displayed on this wall or "portal" (two-sided line)
    int16_t sector;             // reference to the sector this sidedef faces
};

struct Sector {
    int16_t floor_height;
    int16_t ceiling_height;
    string floor_texture;
    string ceiling_texture;
    int16_t light_level;        // light level in this sector
    int16_t special_type;       // special properties, like damaging floor
    int16_t tag;                // tag to allow the sector to be targeted by actions
};

struct Map_geom_data {
    string map_name;
    vector<glm::tvec2<int16_t>> vertices;
    vector<Linedef> linedefs;
    vector<Sidedef> sidedefs;
    vector<Sector> sectors;

    Map_geom_data move_geometry_to_coordinate_origin() const;
};


/*
 * One of the 14 available color palettes (0--13):
 * 0:       normal
 * 1:       unused due to a bug in the DOOM engine
 * 2--8:    pain, increasingly more red
 * 9:       unused due to a bug in the DOOM engine
 * 10--12:  on picking up items, increasingly more yellow
 * 13:      radiation suit, green tint
 */
class Playpal {
private:
    ifstream& wad_file;
    const Lump_headers_structured& lump_headers_structured;

    vector<tuple<uint8_t, uint8_t, uint8_t>> rgb_values;

    void read_palette();
public:
    Playpal(ifstream& wad_file, const Lump_headers_structured& lump_headers_structured)
        : wad_file(wad_file), lump_headers_structured(lump_headers_structured), rgb_values(256) {
        read_palette();
    }

    const tuple<uint8_t, uint8_t, uint8_t>& operator[](int index) const {
        return rgb_values[index];
    };
};

/*
 * The full COLORMAP,
 * mapping a color (index) to the light-adjusted color (index) that should be displayed.
 * The index refers to a color in the active Playpal.
 *
 * Colormaps 0--31 are used for light levels (brightest to darkest),
 * Colormap  32     is used by the invulnerability power-up (inverted grayscale),
 * Colormap  33     is unused and all black (and therefore will be ignored in texture generation)
 */
class Colormap {
private:
    ifstream& wad_file;
    const Lump_headers_structured& lump_headers_structured;

    vector<vector<int>> colormaps;

    void read_colormaps();
public:
    Colormap(ifstream& wad_file, const Lump_headers_structured& lump_headers_structured)
        : wad_file(wad_file), lump_headers_structured(lump_headers_structured), colormaps(34, vector<int>(256)) {
        read_colormaps();
    }

    const vector<int>& operator[](int index) const {
        return colormaps[index];
    };
};


const Wad_header extract_wad_header(ifstream& wad_file);

const vector<Lump_header> extract_n_lump_headers(ifstream& wad_file, uint32_t directory_location, int n, int offset = 0);

const Map_geom_data get_map_geom_data(ifstream& wad_file, const Map_lump_headers& map_lump_headers);













