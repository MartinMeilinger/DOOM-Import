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

#include <cassert>
#include <cstdint>
#include <fstream>
#include <glm/glm.hpp>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "cmdline.h"
#include "dataio.h"
#include "extractor.h"

using namespace std;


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
Wad_header extract_wad_header(ifstream& wad_file) {
    Wad_header wad_header;

    // make sure we're at the beginning of the file
    wad_file.seekg(0, wad_file.beg);

    // read the WAD type
    string temp = read_4_bytes_as_string(wad_file);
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
    if (cmdline.debug_output >= 1) {
        cout << "DEBUG(1): Directory has " << wad_header.number_of_entries << " entries" << endl;
    }

    wad_header.directory_location = read_4_bytes_as_uint(wad_file);
    if (cmdline.debug_output >= 1) {
        cout << "DEBUG(1): Directory starts at location " << wad_header.directory_location << endl;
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
vector<Lump_header> extract_n_lump_headers(ifstream& wad_file, uint32_t directory_location, int n, int offset) {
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
        if (cmdline.debug_output >= 3) {
            cout << "DEBUG(3): Read lump header "
                << std::right << setw(4) << i + offset << ":"
                << " name " << std::left << setw(9) << (lump_headers[i].name + ",")
                << " lump location " << std::right << setw(8) << lump_headers[i].location << ","
                << " size " << std::right << setw(5) << lump_headers[i].size << endl;
        }
    }
    if (cmdline.debug_output >= 1) {
        cout << "DEBUG(1): Read " << n << " lump headers" << endl;
    }

    return lump_headers;
}


/*
 * Structures the WAD headers in a Lump_headers_structured.
 *
 * The input is the vector of extracted WAD headers (obtained via extract_n_lump_headers).
 * This is expected to contain all headers in the directory.
 * For more information on the different parts, see Lump_headers_structured.
 */
Lump_headers_structured structure_lump_headers(vector<Lump_header>& all_lump_headers) {
    Lump_headers_structured lump_headers_structured;

    if (cmdline.debug_output >= 3) {
        cout << "DEBUG(3): Structuring WAD headers" << endl;
    }

    for (int i = 0; i < all_lump_headers.size(); i++) {
        // i will also be modified when reading in multiple entries in one iteration

        // this should generally follow the order of the lump headers
        string current_header = all_lump_headers[i].name;
        if      (current_header.compare("PLAYPAL") == 0)
            lump_headers_structured.playpal = all_lump_headers[i];
        else if (current_header.compare("COLORMAP") == 0)
            lump_headers_structured.colormap = all_lump_headers[i];
        else if (current_header.compare("ENDOOM") == 0)
            lump_headers_structured.endoom = all_lump_headers[i];
        else if (current_header.compare(0, 4, "DEMO") == 0)
            lump_headers_structured.demos.push_back(all_lump_headers[i]);
        else if (current_header.compare(0, 1, "E") == 0 && current_header.compare(2, 1, "M") == 0 // DOOM 1 map (e.g. E1M1)
                 || current_header.compare(0, 3, "MAP") == 0) { // or DOOM 2 map (e.g. MAP01)
            lump_headers_structured.maps.push_back(structure_lump_headers_as_map(all_lump_headers, i));
            i += 10;  // the map uses the next 10 lumps, we don't need to look at them a second time
        }
        else if (current_header.compare("TEXTURE1") == 0)
            lump_headers_structured.texture1 = all_lump_headers[i];
        else if (current_header.compare("TEXTURE2") == 0)
            lump_headers_structured.texture2 = all_lump_headers[i];
        else if (current_header.compare("PNAMES") == 0)
            lump_headers_structured.pnames = all_lump_headers[i];
        else if (current_header.compare("GENMIDI") == 0)
            lump_headers_structured.genmidi = all_lump_headers[i];
        else if (current_header.compare("DMXGUS") == 0 || current_header.compare("DMXGUSC") == 0)
            lump_headers_structured.dmxgus = all_lump_headers[i];
        else if (current_header.compare(0, 2, "DP") == 0)
            lump_headers_structured.sound_effects_dp.push_back(all_lump_headers[i]);
        else if (current_header.compare(0, 2, "DS") == 0)
            lump_headers_structured.sound_effects_ds.push_back(all_lump_headers[i]);
        else if (current_header.compare(0, 2, "D_") == 0)
            lump_headers_structured.music.push_back(all_lump_headers[i]);
        else if (is_screen(current_header))
            lump_headers_structured.screens.push_back(all_lump_headers[i]);
        else if (current_header.compare("S_START") == 0) {
            int headers_to_advance = structure_sprites(all_lump_headers, i, lump_headers_structured.sprites);
            i += headers_to_advance;
        }
        else if (current_header.compare("P_START") == 0) {
            int headers_to_advance = structure_wall_textures(all_lump_headers, i, lump_headers_structured.wall_textures);
            i += headers_to_advance;
        }
        else if (current_header.compare("F_START") == 0) {
            int headers_to_advance = structure_flat_textures(all_lump_headers, i, lump_headers_structured.flat_textures);
            i += headers_to_advance;
        }
        else
            lump_headers_structured.other_stuff.push_back(all_lump_headers[i]);
    }

    if (cmdline.debug_output >= 1) {
        cout << "DEBUG(1): WAD headers structured" << endl;
    }
    if (cmdline.debug_output >= 2) {
        cout << "DEBUG(2): After structuring the WAD headers, on top of single lump values, there were:" << endl;
        cout << "DEBUG(2): " << lump_headers_structured.demos.size() << " demos," << endl;
        cout << "DEBUG(2): " << lump_headers_structured.maps.size() << " maps," << endl;
        cout << "DEBUG(2): " << lump_headers_structured.sound_effects_dp.size() << " PC Speaker format sound effects," << endl;
        cout << "DEBUG(2): " << lump_headers_structured.sound_effects_ds.size() << " PCM Mono sound effects," << endl;
        cout << "DEBUG(2): " << lump_headers_structured.music.size() << " music tracks," << endl;
        cout << "DEBUG(2): " << lump_headers_structured.screens.size() << " screens," << endl;
        cout << "DEBUG(2): " << lump_headers_structured.sprites.size() << " sprites," << endl;

        cout << "DEBUG(2): " << lump_headers_structured.wall_textures.size() << " subsections of wall textures, containing ";
        if (lump_headers_structured.wall_textures.size() > 1) {
            int total = 0;
            for (int i = 0; i < lump_headers_structured.wall_textures.size() - 1; i++) {
                cout << lump_headers_structured.wall_textures[i].size() << " + ";
                total += lump_headers_structured.wall_textures[i].size();
            }
            cout << lump_headers_structured.wall_textures[lump_headers_structured.wall_textures.size() - 1].size();
            total += lump_headers_structured.wall_textures[lump_headers_structured.wall_textures.size() - 1].size();
            cout << " = " << total << " total";
        }
        else {
            cout << lump_headers_structured.wall_textures[0].size();
        }
        cout << " textures," << endl;

        cout << "DEBUG(2): " << lump_headers_structured.flat_textures.size() << " subsections of flat textures, containing ";
        if (lump_headers_structured.flat_textures.size() > 1) {
            int total = 0;
            for (int i = 0; i < lump_headers_structured.flat_textures.size() - 1; i++) {
                cout << lump_headers_structured.flat_textures[i].size() << " + ";
                total += lump_headers_structured.flat_textures[i].size();
            }
            cout << lump_headers_structured.flat_textures[lump_headers_structured.flat_textures.size() - 1].size();
            total += lump_headers_structured.flat_textures[lump_headers_structured.flat_textures.size() - 1].size();
            cout << " = " << total << " total";
        }
        else {
            cout << lump_headers_structured.flat_textures[0].size();
        }
        cout << " textures," << endl;

        cout << "DEBUG(2): and " << lump_headers_structured.other_stuff.size() << " uncategorized lump headers." << endl;
        cout << "DEBUG(2): (duplicate lumps in the WAD file have not been de-duplicated)" << endl;
    }

    return lump_headers_structured;
}

/*
 * Reads the geometric data for the given map from the WAD file.
 *
 * This includes the vertices, linedefs, sidedefs and sectors.
 * For more info, see the respective sub-functions and struct definitions.
 */
Map_geom_data get_map_geom_data(ifstream& wad_file, Map_lump_headers& map_lump_headers) {
    Map_geom_data map_geom_data;

    map_geom_data.map_name = map_lump_headers.map_name;
    map_geom_data.vertices = get_vertices_for_map(wad_file, map_lump_headers);
    map_geom_data.linedefs = get_linedefs_for_map(wad_file, map_lump_headers);
    map_geom_data.sidedefs = get_sidedefs_for_map(wad_file, map_lump_headers);
    map_geom_data.sectors  = get_sectors_for_map(wad_file, map_lump_headers);

    return map_geom_data;
}


/*
 * Compares the name against the strings which I assume as screens.
 */
bool is_screen(string& current_header) {
    return (current_header.compare(0, 4, "HELP") == 0
            || current_header.compare("CREDIT") == 0
            || current_header.compare("VICTORY2") == 0
            || current_header.compare("TITLEPIC") == 0
            || current_header.compare("ENDPIC") == 0
            || current_header.compare("BOSSBACK") == 0
            || current_header.compare("INTERPIC") == 0
            || current_header.compare(0, 5, "WIMAP") == 0);
}

/*
 * Encapsulates the lump header at current_pos and the 10 following headers into a Map_lump_headers.
 */
Map_lump_headers structure_lump_headers_as_map(vector<Lump_header>& all_lump_headers, int current_pos) {
    Map_lump_headers map_lump_headers;
    map_lump_headers.map_name = all_lump_headers[current_pos].name;

    if (cmdline.debug_output >= 3) {
        cout << "DEBUG(3): Structuring map " << all_lump_headers[current_pos].name << endl;
    }

    // asserts to make sure the order of the lumps is correct
    assert(all_lump_headers[current_pos + 1].name.compare("THINGS") == 0
           && "lump 1 step after map name should be THINGS");
    assert(all_lump_headers[current_pos + 2].name.compare("LINEDEFS") == 0
           && "lump 2 steps after map name should be LINEDEFS");
    assert(all_lump_headers[current_pos + 3].name.compare("SIDEDEFS") == 0
           && "lump 3 steps after map name should be SIDEDEFS");
    assert(all_lump_headers[current_pos + 4].name.compare("VERTEXES") == 0
           && "lump 4 steps after map name should be VERTEXES");
    assert(all_lump_headers[current_pos + 5].name.compare("SEGS") == 0
           && "lump 5 steps after map name should be SEGS");
    assert(all_lump_headers[current_pos + 6].name.compare("SSECTORS") == 0
           && "lump 6 steps after map name should be SSECTORS");
    assert(all_lump_headers[current_pos + 7].name.compare("NODES") == 0
           && "lump 7 steps after map name should be NODES");
    assert(all_lump_headers[current_pos + 8].name.compare("SECTORS") == 0
           && "lump 8 steps after map name should be SECTORS");
    assert(all_lump_headers[current_pos + 9].name.compare("REJECT") == 0
           && "lump 9 steps after map name should be REJECT");
    assert(all_lump_headers[current_pos + 10].name.compare("BLOCKMAP") == 0
           && "lump 10 steps after map name should be BLOCKMAP");

    map_lump_headers.things    = all_lump_headers[current_pos + 1];
    map_lump_headers.linedefs  = all_lump_headers[current_pos + 2];
    map_lump_headers.sidedefs  = all_lump_headers[current_pos + 3];
    map_lump_headers.vertexes  = all_lump_headers[current_pos + 4];
    map_lump_headers.segs      = all_lump_headers[current_pos + 5];
    map_lump_headers.ssectors  = all_lump_headers[current_pos + 6];
    map_lump_headers.nodes     = all_lump_headers[current_pos + 7];
    map_lump_headers.sectors   = all_lump_headers[current_pos + 8];
    map_lump_headers.reject    = all_lump_headers[current_pos + 9];
    map_lump_headers.blockmap  = all_lump_headers[current_pos + 10];

    return map_lump_headers;
}

/*
 * Puts all lump headers until the end of the sprite sections into the given vector.
 *
 * Returns how many further lump headers have been looked at and can now be skipped.
 */
int structure_sprites(vector<Lump_header>& all_lump_headers, int current_pos, vector<Lump_header>& sprites) {
    int i = 1;

    while (all_lump_headers[current_pos + i].name.compare("S_END") != 0) {
        sprites.push_back(all_lump_headers[current_pos + i]);
        i++;
    }

    return i;
}

/*
 * Groups all wall texture lump headers in a vector for each subsection and then puts those into the given vector.
 *
 * Returns how many further lump headers have been looked at and can now be skipped.
 */
int structure_wall_textures(vector<Lump_header>& all_lump_headers, int current_pos, vector<vector<Lump_header>>& wall_textures) {
    int i = 1;

    vector<Lump_header> subsection;
    while (all_lump_headers[current_pos + i].name.compare("P_END") != 0) {

        if (all_lump_headers[current_pos + i].name.compare(0, 1, "P") == 0
            && all_lump_headers[current_pos + i].name.compare(2, 6, "_START") == 0) { // e.g. P1_START, the start of a new subsection
            subsection = vector<Lump_header>{};
        }
        else if (all_lump_headers[current_pos + i].name.compare(0, 1, "P") == 0
                 && all_lump_headers[current_pos + i].name.compare(2, 4, "_END") == 0) { // e.g. P1_END, the end of a subsection
            wall_textures.push_back(subsection);
        }
        else {
            subsection.push_back(all_lump_headers[current_pos + i]);
        }
        i++;
    }

    return i;
}

/*
 * Groups all flat texture lump headers in a vector for each subsection and then puts those into the given vector.
 *
 * Returns how many further lump headers have been looked at and can now be skipped.
 */
int structure_flat_textures(vector<Lump_header>& all_lump_headers, int current_pos, vector<vector<Lump_header>>& flat_textures) {
    int i = 1;

    vector<Lump_header> subsection;
    while (all_lump_headers[current_pos + i].name.compare("F_END") != 0) {

        if (all_lump_headers[current_pos + i].name.compare(0, 1, "F") == 0
            && all_lump_headers[current_pos + i].name.compare(2, 6, "_START") == 0) { // e.g. F1_START, the start of a new subsection
            subsection = vector<Lump_header>{};
        }
        else if (all_lump_headers[current_pos + i].name.compare(0, 1, "F") == 0
                 && all_lump_headers[current_pos + i].name.compare(2, 4, "_END") == 0) { // e.g. F1_END, the end of a subsection
            flat_textures.push_back(subsection);
        }
        else {
            subsection.push_back(all_lump_headers[current_pos + i]);
        }
        i++;
    }

    return i;
}


/*
 * Reads the wall vertices for the given map from the WAD file.
 *
 * The walls in DOOM are never sloped.
 * Therefore, the vertices are saved in top-down view and only have two coordinates.
 * (Floor and ceiling heights are stored in the sectors themselves, not the vertices.)
 * These coordinates are signed shorts (2 Bytes each).
 */
vector<glm::tvec2<int16_t>> get_vertices_for_map(ifstream& wad_file, Map_lump_headers& map_lump_headers) {
    // go to right location in file
    wad_file.seekg(map_lump_headers.vertexes.location, wad_file.beg);

    // each pair has two coordinates and the coordinates are 2 Byte signed shorts
    int number_of_coord_pairs = map_lump_headers.vertexes.size / (2*2);
    vector<glm::tvec2<int16_t>> vertices(number_of_coord_pairs);

    for (int i = 0; i < number_of_coord_pairs; i++) {
        int16_t x = read_2_bytes_as_short(wad_file);
        int16_t y = read_2_bytes_as_short(wad_file);
        vertices[i] = glm::tvec2<int16_t>(x, y);
    }
    return vertices;
}

/*
 * Reads the linedefs of the walls for the given map from the WAD file.
 *
 * A Linedef references its start and end vertices, as well as one or two sidedefs.
 * For more details, see the struct definition(s).
 */
vector<Linedef> get_linedefs_for_map(ifstream& wad_file, Map_lump_headers& map_lump_headers) {
    // go to right location in file
    wad_file.seekg(map_lump_headers.linedefs.location, wad_file.beg);

    int size_of_linedef = 7*2;
    int number_of_linedefs = map_lump_headers.linedefs.size / size_of_linedef;
    vector<Linedef> linedefs(number_of_linedefs);

    for (int i = 0; i < number_of_linedefs; i++) {
        Linedef linedef;
        linedef.vertex1         = read_2_bytes_as_short(wad_file);
        linedef.vertex2         = read_2_bytes_as_short(wad_file);
        linedef.flags           = read_2_bytes_as_short(wad_file);
        linedef.special         = read_2_bytes_as_short(wad_file);
        linedef.tag             = read_2_bytes_as_short(wad_file);
        linedef.sidedef_front   = read_2_bytes_as_short(wad_file);
        linedef.sidedef_back    = read_2_bytes_as_short(wad_file);
        linedefs[i] = linedef;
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
vector<Sidedef> get_sidedefs_for_map(ifstream& wad_file, Map_lump_headers& map_lump_headers) {
    // go to right location in file
    wad_file.seekg(map_lump_headers.sidedefs.location, wad_file.beg);

    int size_of_sidedef = 2*2 + 3*8 + 2;
    int number_of_sidedefs = map_lump_headers.sidedefs.size / size_of_sidedef;
    vector<Sidedef> sidedefs(number_of_sidedefs);

    for (int i = 0; i < number_of_sidedefs; i++) {
        Sidedef sidedef;
        sidedef.horizontal_offset   = read_2_bytes_as_short(wad_file);
        sidedef.vertical_offset     = read_2_bytes_as_short(wad_file);
        sidedef.upper_texture       = read_8_bytes_as_string_and_strip_NUL_bytes(wad_file);
        sidedef.lower_texture       = read_8_bytes_as_string_and_strip_NUL_bytes(wad_file);
        sidedef.middle_texture      = read_8_bytes_as_string_and_strip_NUL_bytes(wad_file);
        sidedef.sector              = read_2_bytes_as_short(wad_file);
        sidedefs[i] = sidedef;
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
vector<Sector> get_sectors_for_map(ifstream& wad_file, Map_lump_headers& map_lump_headers) {
    // go to right location in file
    wad_file.seekg(map_lump_headers.sectors.location, wad_file.beg);

    int size_of_sector = 2*2 + 2*8 + 3*2;
    int number_of_sectors = map_lump_headers.sectors.size / size_of_sector;
    vector<Sector> sectors(number_of_sectors);

    for (int i = 0; i < number_of_sectors; i++) {
        Sector sector;
        sector.floor_height     = read_2_bytes_as_short(wad_file);
        sector.ceiling_height   = read_2_bytes_as_short(wad_file);
        sector.floor_texture    = read_8_bytes_as_string_and_strip_NUL_bytes(wad_file);
        sector.ceiling_texture  = read_8_bytes_as_string_and_strip_NUL_bytes(wad_file);
        sector.light_level      = read_2_bytes_as_short(wad_file);
        sector.special_type     = read_2_bytes_as_short(wad_file);
        sector.tag              = read_2_bytes_as_short(wad_file);
        sectors[i] = sector;
    }

    return sectors;
}





