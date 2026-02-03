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

#include <cstdint>
#include <fstream>
#include <glm/glm.hpp>
#include <iomanip>
#include <iostream>
#include <string>
#include <tuple>
#include <vector>

#include "cmdline.h"
#include "dataio.h"
#include "extractor.h"
#include "structuring.h"

using namespace std;

// "private" functions
const vector<glm::tvec2<int16_t>> get_vertices_for_map(ifstream& wad_file, const Map_lump_headers& map_lump_headers);
const vector<Linedef> get_linedefs_for_map(ifstream& wad_file, const Map_lump_headers& map_lump_headers);
const vector<Sidedef> get_sidedefs_for_map(ifstream& wad_file, const Map_lump_headers& map_lump_headers);
const vector<Sector> get_sectors_for_map(ifstream& wad_file, const Map_lump_headers& map_lump_headers);


/*
 * Extracts the header of the .WAD file.
 *
 * The header is comprised of three parts, each 4 Bytes long:
 * - The WAD type (internal or patch WAD, see Wad_type)
 * - The number of entries in the directory index
 * - The starting location of the directory index
 *
 * The WAD stores numbers in little endian format.
 */
const Wad_header extract_wad_header(ifstream& wad_file) {
    Wad_header wad_header;

    // make sure we're at the beginning of the file
    wad_file.seekg(0, wad_file.beg);

    // read the WAD type
    const string temp = read_4_bytes_as_string(wad_file);
    if (temp == "IWAD") {
        wad_header.wad_type = Wad_type::IWAD;
        if (cmdline.debug_output >= 1) {
            cout << "DEBUG(1): WAD type is IWAD: \"Internal\" WAD (main game WAD)" << endl;
        }
    }
    else if (temp == "PWAD") {
        wad_header.wad_type = Wad_type::PWAD;
        if (cmdline.debug_output >= 1) {
            cout << "DEBUG(1): WAD type is PWAD: \"Patch\" WAD (custom data)" << endl;
        }
    }
    else {
        cerr << "ERROR: Unrecognized WAD type: " << temp << endl;
        wad_header.wad_type = Wad_type::INVALID;
        return wad_header;
    }

    wad_header.number_of_entries = read_4_bytes_as_uint(wad_file);
    wad_header.directory_location = read_4_bytes_as_uint(wad_file);
    if (cmdline.debug_output >= 2) {
        cout << "DEBUG(2): Directory has " << wad_header.number_of_entries << " entries"
             << " and starts at location " << wad_header.directory_location << endl;
    }

    return wad_header;
}

/*
 * Extracts a number of lump headers from the file.
 *
 * Each lump header is comprised of three parts (16 Bytes in total):
 * - The location of the lump (4 Bytes)
 * - The size of the lump (4 Bytes)
 * - The name of the lump (8 Bytes)
 * The name of the lump is padded with NUL Bytes in the file.
 * This method strips those, so the returned names can be shorter than 8 Bytes.
 * It is possible that all 8 Bytes of the name are used for characters, and no NUL Bytes.
 * In that case, the extracted string has 9 Bytes in length, due to its termination Byte.
 *
 * Arguments:
 * - wad_file               The file to read from.
 * - directory_location     The location of the directory in the given WAD file. See extract_wad_header(ifstream).
 * - n                      The number of lump headers to read.
 * - offset                 The number of lump headers to skip from the beginning of the directory, before starting to read (default 0).
 */
const vector<Lump_header> extract_n_lump_headers(ifstream& wad_file, uint32_t directory_location, int n, int offset) {
    vector<Lump_header> lump_headers(n);

    // go to right location in file
    wad_file.seekg(directory_location + 16*offset, wad_file.beg);

    // read the requested amount of lump headers
    if (cmdline.debug_output >= 2) {
        cout << "DEBUG(2): Reading " << n << " lump headers: " << offset << " to " << offset + n - 1 << " (both inclusive)" << endl;
    }
    for (int i = 0; i < n; i++) {
        lump_headers[i].location = read_4_bytes_as_uint(wad_file);
        lump_headers[i].size = read_4_bytes_as_uint(wad_file);
        lump_headers[i].name = read_8_bytes_as_string_and_strip_NUL_bytes(wad_file);
        if (cmdline.print_wad_directory_content) {
            cout << "WAD DIRECTORY CONTENT: Lump header "
                 << std::right << setw(4) << i + offset << ":"
                 << " name " << std::left << setw(9) << (lump_headers[i].name + ",")
                 << " lump location " << std::right << setw(8) << lump_headers[i].location << ","
                 << " size " << std::right << setw(5) << lump_headers[i].size << endl;
        }
    }

    return lump_headers;
}

/*
 * Reads the geometric data for the given map from the WAD file.
 *
 * This includes the vertices, linedefs, sidedefs and sectors.
 * For more info, see the respective sub-functions and struct definitions.
 */
const Map_geom_data get_map_geom_data(ifstream& wad_file, const Map_lump_headers& map_lump_headers) {
    Map_geom_data map_geom_data;

    map_geom_data.map_name = map_lump_headers.map_name;
    map_geom_data.vertices = get_vertices_for_map(wad_file, map_lump_headers);
    map_geom_data.linedefs = get_linedefs_for_map(wad_file, map_lump_headers);
    map_geom_data.sidedefs = get_sidedefs_for_map(wad_file, map_lump_headers);
    map_geom_data.sectors  = get_sectors_for_map(wad_file, map_lump_headers);

    return map_geom_data;
}

/*
 * Returns a copy of the data where the geometry is moved to the coordinate origin.
 * This is done by calculating the AABB and shifting the vertices
 * so that the center of the AABB is next to the origin.
 *
 * This uses integer division, so the actual center might be off by up to one unit per axis.
 */
Map_geom_data Map_geom_data::move_geometry_to_coordinate_origin() const {
    glm::tvec2<int16_t> lowest  = {  0x7FFF,  0x7FFF };
    glm::tvec2<int16_t> highest = { -0x8000, -0x8000 };

    for (const glm::tvec2<int16_t>& vertex : vertices) {
        if (vertex.x < lowest.x) {
            lowest.x = vertex.x;
        }
        if (vertex.x > highest.x) {
            highest.x = vertex.x;
        }
        if (vertex.y < lowest.y) {
            lowest.y = vertex.y;
        }
        if (vertex.y > highest.y) {
            highest.y = vertex.y;
        }
    }

    const glm::tvec2<int16_t> AABB_center = (lowest + highest) / glm::tvec2<int16_t>{2, 2};

    vector<glm::tvec2<int16_t>> shifted_vertices;
    shifted_vertices.reserve(vertices.size());
    for (const glm::tvec2<int16_t>& vertex : vertices) {
        shifted_vertices.emplace_back(vertex - AABB_center);
    }

    return {map_name, shifted_vertices, linedefs, sidedefs, sectors};
}



/*
 * Reads the wall vertices for the given map from the WAD file.
 *
 * The walls in DOOM are never sloped.
 * Therefore, the vertices are saved in top-down view and only have two coordinates.
 * (Floor and ceiling heights are stored in the sectors themselves, not the vertices.)
 * These coordinates are signed shorts (2 Bytes each).
 */
const vector<glm::tvec2<int16_t>> get_vertices_for_map(ifstream& wad_file, const Map_lump_headers& map_lump_headers) {
    // go to right location in file
    wad_file.seekg(map_lump_headers.vertexes.location, wad_file.beg);

    // each pair has two coordinates and the coordinates are 2 Byte signed shorts
    const int number_of_coord_pairs = map_lump_headers.vertexes.size / (2*2);
    vector<glm::tvec2<int16_t>> vertices;
    vertices.reserve(number_of_coord_pairs);

    for (int i = 0; i < number_of_coord_pairs; i++) {
        const int16_t x = read_2_bytes_as_short(wad_file);
        const int16_t y = read_2_bytes_as_short(wad_file);
        vertices.emplace_back(x, y);
    }
    return vertices;
}

/*
 * Reads the linedefs of the walls for the given map from the WAD file.
 *
 * A Linedef references its start and end vertices, as well as one or two sidedefs.
 * For more details, see the struct definition(s).
 */
const vector<Linedef> get_linedefs_for_map(ifstream& wad_file, const Map_lump_headers& map_lump_headers) {
    // go to right location in file
    wad_file.seekg(map_lump_headers.linedefs.location, wad_file.beg);

    const int size_of_linedef = 7*2;
    const int number_of_linedefs = map_lump_headers.linedefs.size / size_of_linedef;
    vector<Linedef> linedefs;
    linedefs.reserve(number_of_linedefs);

    for (int i = 0; i < number_of_linedefs; i++) {
        Linedef& linedef = linedefs.emplace_back();

        linedef.vertex1         = read_2_bytes_as_short(wad_file);
        linedef.vertex2         = read_2_bytes_as_short(wad_file);
        linedef.flags           = read_2_bytes_as_short(wad_file);
        linedef.special         = read_2_bytes_as_short(wad_file);
        linedef.tag             = read_2_bytes_as_short(wad_file);
        linedef.sidedef_front   = read_2_bytes_as_short(wad_file);
        linedef.sidedef_back    = read_2_bytes_as_short(wad_file);
    }

    return linedefs;
}

/*
 * Reads the sidedefs of the walls for the given map from the WAD file.
 *
 * A Sidedef references its sector and contains the names of the texture(s)
 * for this wall and their offsets.
 * For more details, see the struct definition(s).
 */
const vector<Sidedef> get_sidedefs_for_map(ifstream& wad_file, const Map_lump_headers& map_lump_headers) {
    // go to right location in file
    wad_file.seekg(map_lump_headers.sidedefs.location, wad_file.beg);

    const int size_of_sidedef = 2*2 + 3*8 + 2;
    const int number_of_sidedefs = map_lump_headers.sidedefs.size / size_of_sidedef;
    vector<Sidedef> sidedefs;
    sidedefs.reserve(number_of_sidedefs);

    for (int i = 0; i < number_of_sidedefs; i++) {
        Sidedef& sidedef = sidedefs.emplace_back();

        sidedef.horizontal_offset   = read_2_bytes_as_short(wad_file);
        sidedef.vertical_offset     = read_2_bytes_as_short(wad_file);
        sidedef.upper_texture       = read_8_bytes_as_string_and_strip_NUL_bytes(wad_file);
        sidedef.lower_texture       = read_8_bytes_as_string_and_strip_NUL_bytes(wad_file);
        sidedef.middle_texture      = read_8_bytes_as_string_and_strip_NUL_bytes(wad_file);
        sidedef.sector              = read_2_bytes_as_short(wad_file);
    }

    return sidedefs;
}

/*
 * Reads the sectors for the given map from the WAD file.
 *
 * A Sector stores its floor/ceiling height and texture,
 * as well as its light level and any special attributes.
 * For more details, see the struct definition.
 */
const vector<Sector> get_sectors_for_map(ifstream& wad_file, const Map_lump_headers& map_lump_headers) {
    // go to right location in file
    wad_file.seekg(map_lump_headers.sectors.location, wad_file.beg);

    const int size_of_sector = 2*2 + 2*8 + 3*2;
    const int number_of_sectors = map_lump_headers.sectors.size / size_of_sector;
    vector<Sector> sectors;
    sectors.reserve(number_of_sectors);

    for (int i = 0; i < number_of_sectors; i++) {
        Sector& sector = sectors.emplace_back();

        sector.floor_height     = read_2_bytes_as_short(wad_file);
        sector.ceiling_height   = read_2_bytes_as_short(wad_file);
        sector.floor_texture    = read_8_bytes_as_string_and_strip_NUL_bytes(wad_file);
        sector.ceiling_texture  = read_8_bytes_as_string_and_strip_NUL_bytes(wad_file);
        sector.light_level      = read_2_bytes_as_short(wad_file);
        sector.special_type     = read_2_bytes_as_short(wad_file);
        sector.tag              = read_2_bytes_as_short(wad_file);
    }

    return sectors;
}


/*
 * Reads the selected color palette from the WAD file.
 */
void Playpal::read_palette() {
    // each palette is 256 colors with r, g and b one Byte each
    const int offset = cmdline.palette * 256 * 3;
    // go to right location in file
    wad_file.seekg(lump_headers_structured.playpal.location + offset,
                   wad_file.beg);

    for (int i = 0; i < 256; i++) {
        rgb_values[i] = {
            read_1_byte_as_unsigned_number(wad_file),
            read_1_byte_as_unsigned_number(wad_file),
            read_1_byte_as_unsigned_number(wad_file)
        };
    }
}

/*
 * Reads all Colormaps from the WAD file.
 */
void Colormap::read_colormaps() {
    // go to right location in file
    wad_file.seekg(lump_headers_structured.colormap.location, wad_file.beg);

    for (int i = 0; i < 34; i++) {
        for (int j = 0; j < 256; j++) {
            colormaps[i][j] = read_1_byte_as_unsigned_number(wad_file);
        }
    }
}

















