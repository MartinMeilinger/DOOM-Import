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
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "cmdline.h"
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
Wad_header extract_header(ifstream& wad_file) {
    Wad_header wad_header;

    // make sure we're at the beginning of the file
    wad_file.seekg(0, wad_file.beg);

    // read the WAD type, which is 4 Bytes long
    vector<uint8_t> buffer(4);
    wad_file.read((char*) &buffer[0], 4);
    string temp (buffer.begin(), buffer.end());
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
 * - directory_location     The location of the directory in the given WAD file. See extract_header(ifstream).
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
 * Structures the WAD headers in a Wad_structured.
 *
 * The input is the vector of extracted WAD headers (obtained via extract_n_lump_headers).
 * This is expected to contain all headers in the directory.
 * For more information on the different parts, see Wad_structured.
 */
Wad_structured structure_file(vector<Lump_header>& all_lump_headers) {
    Wad_structured wad_structured;

    if (cmdline.debug_output >= 3) {
        cout << "DEBUG(3): Structuring WAD headers" << endl;
    }

    for (int i = 0; i < all_lump_headers.size(); i++) {
        // i will also be modified when reading in multiple entries in one iteration

        // this should generally follow the order of the lump headers
        string current_header = all_lump_headers[i].name;
        if      (current_header.compare("PLAYPAL") == 0)
            wad_structured.playpal = all_lump_headers[i];
        else if (current_header.compare("COLORMAP") == 0)
            wad_structured.colormap = all_lump_headers[i];
        else if (current_header.compare("ENDOOM") == 0)
            wad_structured.endoom = all_lump_headers[i];
        else if (current_header.compare(0, 4, "DEMO") == 0)
            wad_structured.demos.push_back(all_lump_headers[i]);
        else if (current_header.compare(0, 1, "E") == 0 && current_header.compare(2, 1, "M") == 0 // DOOM 1 map (e.g. E1M1)
                 || current_header.compare(0, 3, "MAP") == 0) { // or DOOM 2 map (e.g. MAP01)
            wad_structured.maps.push_back(structure_map_lumps(all_lump_headers, i));
            i += 10;  // the map uses the next 10 lumps, we don't need to look at them a second time
        }
        else if (current_header.compare("TEXTURE1") == 0)
            wad_structured.texture1 = all_lump_headers[i];
        else if (current_header.compare("TEXTURE2") == 0)
            wad_structured.texture2 = all_lump_headers[i];
        else if (current_header.compare("PNAMES") == 0)
            wad_structured.pnames = all_lump_headers[i];
        else if (current_header.compare("GENMIDI") == 0)
            wad_structured.genmidi = all_lump_headers[i];
        else if (current_header.compare("DMXGUS") == 0 || current_header.compare("DMXGUSC") == 0)
            wad_structured.dmxgus = all_lump_headers[i];
        else if (current_header.compare(0, 2, "DP") == 0)
            wad_structured.sound_effects_dp.push_back(all_lump_headers[i]);
        else if (current_header.compare(0, 2, "DS") == 0)
            wad_structured.sound_effects_ds.push_back(all_lump_headers[i]);
        else if (current_header.compare(0, 2, "D_") == 0)
            wad_structured.music.push_back(all_lump_headers[i]);
        else if (is_assumed_screen(current_header))
            wad_structured.screens.push_back(all_lump_headers[i]);
        else if (current_header.compare("S_START") == 0) {
            int headers_to_advance = structure_sprites(all_lump_headers, i, wad_structured.sprites);
            i += headers_to_advance;
        }
        else if (current_header.compare("P_START") == 0) {
            int headers_to_advance = structure_wall_textures(all_lump_headers, i, wad_structured.wall_textures);
            i += headers_to_advance;
        }
        else if (current_header.compare("F_START") == 0) {
            int headers_to_advance = structure_flat_textures(all_lump_headers, i, wad_structured.flat_textures);
            i += headers_to_advance;
        }
        else
            wad_structured.other_stuff.push_back(all_lump_headers[i]);
    }

    if (cmdline.debug_output >= 1) {
        cout << "DEBUG(1): WAD headers structured" << endl;
    }
    if (cmdline.debug_output >= 2) {
        cout << "DEBUG(2): After structuring the WAD headers, on top of single lump values, there were:" << endl;
        cout << "DEBUG(2): " << wad_structured.demos.size() << " demos," << endl;
        cout << "DEBUG(2): " << wad_structured.maps.size() << " maps," << endl;
        cout << "DEBUG(2): " << wad_structured.sound_effects_dp.size() << " PC Speaker format sound effects," << endl;
        cout << "DEBUG(2): " << wad_structured.sound_effects_ds.size() << " PCM Mono sound effects," << endl;
        cout << "DEBUG(2): " << wad_structured.music.size() << " music tracks," << endl;
        cout << "DEBUG(2): " << wad_structured.screens.size() << " screens," << endl;
        cout << "DEBUG(2): " << wad_structured.sprites.size() << " sprites," << endl;

        cout << "DEBUG(2): " << wad_structured.wall_textures.size() << " subsections of wall textures, containing ";
        if (wad_structured.wall_textures.size() > 1) {
            int total = 0;
            for (int i = 0; i < wad_structured.wall_textures.size() - 1; i++) {
                cout << wad_structured.wall_textures[i].size() << " + ";
                total += wad_structured.wall_textures[i].size();
            }
            cout << wad_structured.wall_textures[wad_structured.wall_textures.size() - 1].size();
            total += wad_structured.wall_textures[wad_structured.wall_textures.size() - 1].size();
            cout << " = " << total << " total";
        }
        else {
            cout << wad_structured.wall_textures[0].size();
        }
        cout << " textures," << endl;

        cout << "DEBUG(2): " << wad_structured.flat_textures.size() << " subsections of flat textures, containing ";
        if (wad_structured.flat_textures.size() > 1) {
            int total = 0;
            for (int i = 0; i < wad_structured.flat_textures.size() - 1; i++) {
                cout << wad_structured.flat_textures[i].size() << " + ";
                total += wad_structured.flat_textures[i].size();
            }
            cout << wad_structured.flat_textures[wad_structured.flat_textures.size() - 1].size();
            total += wad_structured.flat_textures[wad_structured.flat_textures.size() - 1].size();
            cout << " = " << total << " total";
        }
        else {
            cout << wad_structured.flat_textures[0].size();
        }
        cout << " textures," << endl;

        cout << "DEBUG(2): and " << wad_structured.other_stuff.size() << " uncategorized lump headers." << endl;
        cout << "DEBUG(2): (duplicate lumps in the WAD file have not been de-duplicated)" << endl;
    }

    return wad_structured;
}

/*
 * Reads the wall vertices for the given map from the WAD file.
 *
 * The walls in DOOM are never sloped.
 * Therefore, the vertices are saved in top-down view and only have two coordinates.
 * (Floor and ceiling heights are stored in the sectors themselves, not the vertices.)
 * These coordinates are signed shorts (2 Bytes each).
 */
vector<tuple<int16_t, int16_t>> get_vertices_for_map(ifstream& wad_file, Map_lumps& map_lumps) {
    vector<tuple<int16_t, int16_t>> vertices;

    // go to right location in file
    wad_file.seekg(map_lumps.vertexes.location, wad_file.beg);

    // each pair has two coordinates and the coordinates are 2 Byte signed shorts
    int number_of_coord_pairs = map_lumps.vertexes.size / (2*2);
    for (int i = 0; i < number_of_coord_pairs; i++) {
        int16_t x = read_2_bytes_as_short(wad_file);
        int16_t y = read_2_bytes_as_short(wad_file);
        vertices.push_back({x, y});
    }
    return vertices;
}


/*
 * Compares the name against the strings which I assume as screens.
 */
bool is_assumed_screen(string& current_header) {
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
 * Encapsulates the lump header at current_pos and the 10 following headers into a Map_lumps.
 */
Map_lumps structure_map_lumps(vector<Lump_header>& all_lump_headers, int current_pos) {
    Map_lumps map_lumps;
    map_lumps.map_name = all_lump_headers[current_pos].name;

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

    map_lumps.things    = all_lump_headers[current_pos + 1];
    map_lumps.linedefs  = all_lump_headers[current_pos + 2];
    map_lumps.sidedefs  = all_lump_headers[current_pos + 3];
    map_lumps.vertexes  = all_lump_headers[current_pos + 4];
    map_lumps.segs      = all_lump_headers[current_pos + 5];
    map_lumps.ssectors  = all_lump_headers[current_pos + 6];
    map_lumps.nodes     = all_lump_headers[current_pos + 7];
    map_lumps.sectors   = all_lump_headers[current_pos + 8];
    map_lumps.reject    = all_lump_headers[current_pos + 9];
    map_lumps.blockmap  = all_lump_headers[current_pos + 10];

    return map_lumps;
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
 * Just some debug stuff that I don't want to throw away just yet.
 *
 * Doesn't adhere to debug levels.
 * Comment and uncomment as needed (don't forget to do it in the header file, as well).
 * I might move this into an extra debug file or something at some point, idk.
 */
 /*
void some_debug_stuff(Wad_structured& wad_structured) {
    cout << "It is here?" << endl;

    // single values
    cout << "PLAYPAL: " << (wad_structured.playpal.name.compare("PLAYPAL") == 0 ? "yes"
                            : string("no, found ") + (wad_structured.playpal.name.compare("") == 0 ? "empty"
                                : string("'") + wad_structured.playpal.name + "'")) << endl;
    cout << "COLORMAP: " << (wad_structured.colormap.name.compare("COLORMAP") == 0 ? "yes"
                            : string("no, found ") + (wad_structured.colormap.name.compare("") == 0 ? "empty"
                                : string("'") + wad_structured.colormap.name + "'")) << endl;
    cout << "ENDOOM: " << (wad_structured.endoom.name.compare("ENDOOM") == 0 ? "yes"
                            : string("no, found ") + (wad_structured.endoom.name.compare("") == 0 ? "empty"
                                : string("'") + wad_structured.endoom.name + "'")) << endl;
    cout << "TEXTURE1: " << (wad_structured.texture1.name.compare("TEXTURE1") == 0 ? "yes"
                            : string("no, found ") + (wad_structured.texture1.name.compare("") == 0 ? "empty"
                                : string("'") + wad_structured.texture1.name + "'")) << endl;
    cout << "TEXTURE2: " << (wad_structured.texture2.name.compare("TEXTURE2") == 0 ? "yes"
                            : string("no, found ") + (wad_structured.texture2.name.compare("") == 0 ? "empty"
                                : string("'") + wad_structured.texture2.name + "'")) << endl;
    cout << "PNAMES: " << (wad_structured.pnames.name.compare("PNAMES") == 0 ? "yes"
                            : string("no, found ") + (wad_structured.pnames.name.compare("") == 0 ? "empty"
                                : string("'") + wad_structured.pnames.name + "'")) << endl;
    cout << "GENMIDI: " << (wad_structured.genmidi.name.compare("GENMIDI") == 0 ? "yes"
                            : string("no, found ") + (wad_structured.genmidi.name.compare("") == 0 ? "empty"
                                : string("'") + wad_structured.genmidi.name + "'")) << endl;
    cout << "DMXGUS: " << ((wad_structured.dmxgus.name.compare("DMXGUS") == 0 || wad_structured.dmxgus.name.compare("DMXGUSC") == 0) ? "yes"
                            : string("no, found ") + (wad_structured.dmxgus.name.compare("") == 0 ? "empty"
                                : string("'") + wad_structured.dmxgus.name + "'")) << endl;

    // vectors
    cout << "DEMOs: ";
    for (int i = 0; i < wad_structured.demos.size(); i++) {
        cout << wad_structured.demos[i].name << ", ";
    }
    cout << endl;

    cout << "MAPs: ";
    for (int i = 0; i < wad_structured.maps.size(); i++) {
        cout << wad_structured.maps[i].map_name << ", ";
    }
    cout << endl;

    // idgaf about sound effects and music right now

    cout << "(assumed) SCREENs: ";
    for (int i = 0; i < wad_structured.screens.size(); i++) {
        cout << wad_structured.screens[i].name << ", ";
    }
    cout << endl;

    // not gonna bother with sprites/textures either rn (at least not here)

    cout << "other stuff:" << endl;
    for (int i = 0; i < wad_structured.other_stuff.size(); i++) {
        cout << "name: " << std::left << setw(9) << (wad_structured.other_stuff[i].name + ",")
             << " lump location " << std::right << setw(8) << wad_structured.other_stuff[i].location << ","
             << " size " << std::right << setw(5) << wad_structured.other_stuff[i].size << endl;
    }
} /* this makes (un)commenting easier */


/*
 * Reads 2 Bytes from the file as a signed 16-bit short.
 *
 * This checks for system endianness and adapts, if needed.
 * The .WAD file is expected to use little endian.
 */
int16_t read_2_bytes_as_short(ifstream& wad_file) {
    int16_t result;
#if defined(__BYTE_ORDER__) && (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
    wad_file.read((char*) &result, 2);
#else // big endian or undetermined
    vector<uint8_t> buffer(2);
    wad_file.read((char*) &buffer[0], 2);
    result = buffer[0] | buffer[1]<<8;
#endif
    return result;
}

/*
 * Reads 4 Bytes from the file as an unsigned 32-bit integer.
 *
 * This checks for system endianness and adapts, if needed.
 * The .WAD file is expected to use little endian.
 */
uint32_t read_4_bytes_as_uint(ifstream& wad_file) {
    uint32_t result;
#if defined(__BYTE_ORDER__) && (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
    wad_file.read((char*) &result, 4);
#else // big endian or undetermined
    vector<uint8_t> buffer(4);
    wad_file.read((char*) &buffer[0], 4);
    result = buffer[0] | buffer[1]<<8 | buffer[2]<<16 | buffer[3]<<24;
#endif
    return result;
}

/*
 * Reads 8 Bytes from the file as string and strips extra padding NUL Bytes at the end.
 */
string read_8_bytes_as_string_and_strip_NUL_bytes(ifstream& wad_file) {
    vector<uint8_t> buffer(8);
    wad_file.read((char*) &buffer[0], 8);

    // find out how many NUL Bytes are at the end
    int length = 0;
    for (int i = 7; i >= 0; i--) {
        if (buffer[i] != '\0') {
            length = i+1;
            break;
        }
    }

    // create string without the extra NUL bytes
    string temp (buffer.begin(), buffer.begin() + length);
    return temp;
}




