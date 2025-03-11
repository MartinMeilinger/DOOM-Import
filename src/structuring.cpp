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
#include <iostream>
#include <string>
#include <vector>

#include "cmdline.h"
#include "extractor.h"
#include "structuring.h"

using namespace std;

// "private" functions
const bool is_screen(const string& current_header_name);
const Map_lump_headers structure_lump_headers_as_map(const vector<Lump_header>& all_lump_headers, int current_pos);
const int structure_sprites(const vector<Lump_header>& all_lump_headers, int current_pos, vector<Lump_header>& sprites);
const int structure_wall_textures(const vector<Lump_header>& all_lump_headers, int current_pos, vector<vector<Lump_header>>& wall_textures);
const int structure_flat_textures(const vector<Lump_header>& all_lump_headers, int current_pos, vector<vector<Lump_header>>& flat_textures);


/*
 * Structures the WAD headers in a Lump_headers_structured.
 *
 * The input is the vector of extracted WAD headers (obtained via extract_n_lump_headers in extractor).
 * This is expected to contain all headers in the directory.
 * For more information on the different parts, see Lump_headers_structured.
 */
const Lump_headers_structured structure_lump_headers(const vector<Lump_header>& all_lump_headers) {
    Lump_headers_structured lump_headers_structured;

    if (cmdline.debug_output >= 3) {
        cout << "DEBUG(3): Structuring WAD headers" << endl;
    }

    for (int i = 0; i < all_lump_headers.size(); i++) {
        // i will also be modified when reading in multiple entries in one iteration

        // this should generally follow the order of the lump headers
        const string current_header_name = all_lump_headers[i].name;
        if      (current_header_name.compare("PLAYPAL") == 0)
            lump_headers_structured.playpal = all_lump_headers[i];
        else if (current_header_name.compare("COLORMAP") == 0)
            lump_headers_structured.colormap = all_lump_headers[i];
        else if (current_header_name.compare("ENDOOM") == 0)
            lump_headers_structured.endoom = all_lump_headers[i];
        else if (current_header_name.compare(0, 4, "DEMO") == 0)
            lump_headers_structured.demos.push_back(all_lump_headers[i]);
        else if (current_header_name.compare(0, 1, "E") == 0 && current_header_name.compare(2, 1, "M") == 0 // DOOM 1 map (e.g. E1M1)
                 || current_header_name.compare(0, 3, "MAP") == 0) { // or DOOM 2 map (e.g. MAP01)
            lump_headers_structured.maps.push_back(structure_lump_headers_as_map(all_lump_headers, i));
            i += 10;  // the map uses the next 10 lumps, we don't need to look at them a second time
        }
        else if (current_header_name.compare("TEXTURE1") == 0)
            lump_headers_structured.texture1 = all_lump_headers[i];
        else if (current_header_name.compare("TEXTURE2") == 0)
            lump_headers_structured.texture2 = all_lump_headers[i];
        else if (current_header_name.compare("PNAMES") == 0)
            lump_headers_structured.pnames = all_lump_headers[i];
        else if (current_header_name.compare("GENMIDI") == 0)
            lump_headers_structured.genmidi = all_lump_headers[i];
        else if (current_header_name.compare("DMXGUS") == 0 || current_header_name.compare("DMXGUSC") == 0)
            lump_headers_structured.dmxgus = all_lump_headers[i];
        else if (current_header_name.compare(0, 2, "DP") == 0)
            lump_headers_structured.sound_effects_dp.push_back(all_lump_headers[i]);
        else if (current_header_name.compare(0, 2, "DS") == 0)
            lump_headers_structured.sound_effects_ds.push_back(all_lump_headers[i]);
        else if (current_header_name.compare(0, 2, "D_") == 0)
            lump_headers_structured.music.push_back(all_lump_headers[i]);
        else if (is_screen(current_header_name))
            lump_headers_structured.screens.push_back(all_lump_headers[i]);
        else if (current_header_name.compare("S_START") == 0) {
            int headers_to_advance = structure_sprites(all_lump_headers, i, lump_headers_structured.sprites);
            i += headers_to_advance;
        }
        else if (current_header_name.compare("P_START") == 0) {
            int headers_to_advance = structure_wall_textures(all_lump_headers, i, lump_headers_structured.wall_textures);
            i += headers_to_advance;
        }
        else if (current_header_name.compare("F_START") == 0) {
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
 * Compares the name against the strings which I assume as screens.
 */
const bool is_screen(const string& current_header_name) {
    return (current_header_name.compare(0, 4, "HELP") == 0
            || current_header_name.compare("CREDIT") == 0
            || current_header_name.compare("VICTORY2") == 0
            || current_header_name.compare("TITLEPIC") == 0
            || current_header_name.compare("ENDPIC") == 0
            || current_header_name.compare("BOSSBACK") == 0
            || current_header_name.compare("INTERPIC") == 0
            || current_header_name.compare(0, 5, "WIMAP") == 0);
}

/*
 * Encapsulates the lump header at current_pos and the 10 following headers into a Map_lump_headers.
 */
const Map_lump_headers structure_lump_headers_as_map(const vector<Lump_header>& all_lump_headers, int current_pos) {
    Map_lump_headers map_lump_headers;
    map_lump_headers.map_name = all_lump_headers[current_pos].name;

    if (cmdline.debug_output >= 3) {
        cout << "DEBUG(3): Structuring map " << all_lump_headers[current_pos].name << endl;
    }

    // asserts to make sure the order of the lumps is correct
    assert(all_lump_headers[current_pos + 1].name.compare("THINGS") == 0
           && "The lump that's 1 step after the map name should be THINGS!");
    assert(all_lump_headers[current_pos + 2].name.compare("LINEDEFS") == 0
           && "The lump that's 2 steps after the map name should be LINEDEFS!");
    assert(all_lump_headers[current_pos + 3].name.compare("SIDEDEFS") == 0
           && "The lump that's 3 steps after the map name should be SIDEDEFS!");
    assert(all_lump_headers[current_pos + 4].name.compare("VERTEXES") == 0
           && "The lump that's 4 steps after the map name should be VERTEXES!");
    assert(all_lump_headers[current_pos + 5].name.compare("SEGS") == 0
           && "The lump that's 5 steps after the map name should be SEGS!");
    assert(all_lump_headers[current_pos + 6].name.compare("SSECTORS") == 0
           && "The lump that's 6 steps after the map name should be SSECTORS!");
    assert(all_lump_headers[current_pos + 7].name.compare("NODES") == 0
           && "The lump that's 7 steps after the map name should be NODES!");
    assert(all_lump_headers[current_pos + 8].name.compare("SECTORS") == 0
           && "The lump that's 8 steps after the map name should be SECTORS!");
    assert(all_lump_headers[current_pos + 9].name.compare("REJECT") == 0
           && "The lump that's 9 steps after the map name should be REJECT!");
    assert(all_lump_headers[current_pos + 10].name.compare("BLOCKMAP") == 0
           && "The lump that's 10 steps after the map name should be BLOCKMAP!");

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
const int structure_sprites(const vector<Lump_header>& all_lump_headers, int current_pos, vector<Lump_header>& sprites) {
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
const int structure_wall_textures(const vector<Lump_header>& all_lump_headers, int current_pos, vector<vector<Lump_header>>& wall_textures) {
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
const int structure_flat_textures(const vector<Lump_header>& all_lump_headers, int current_pos, vector<vector<Lump_header>>& flat_textures) {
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






















