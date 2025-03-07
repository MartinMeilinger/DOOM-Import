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
#include <glm/glm.hpp>
#include <string>
#include <vector>

using std::string, std::vector, std::ifstream;


enum class Wad_type {
    IWAD,   // Internal WAD, meaning main game WAD
    PWAD,   // Patch WAD, meaning custom data that can override main game data
    INVALID // Invalid WAD type
};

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


/*
 * The explanations what the lumps contain come from:
 * "Game Engine Black Book - DOOM" (V1.1) by Fabien Sanglard,
 * ISBN 9781099819773
 */

struct Map_lump_headers {
    string map_name;
    Lump_header things;                 // all monsters, weapons, ammo and spites in the current map
    Lump_header linedefs;               // all lines referenced by sectors
    Lump_header sidedefs;               // all sides referenced by linedefs; a line can have 1 or 2 sides
    Lump_header vertexes;               // all vertices in the current map
    Lump_header segs;                   // the segments pointed to by the ssector lumps ("segs", lol)
    Lump_header ssectors;               // the sub-sectors, leaves of the binary tree in nodes
    Lump_header nodes;                  // a binary tree allowing efficient sorting of segments
    Lump_header sectors;                // referenced by ssectors, specifies ceiling/floor height, texture and lighting properties
    Lump_header reject;                 // line of sight acceleration data structure
    Lump_header blockmap;               // a collision detection acceleration structure
};
// I don't use all of these, but include them for sake of completeness.

struct Lump_headers_structured {
    Lump_header playpal;                // different color palettes used by DOOM at runtime
    Lump_header colormap;               // color table used in shading
    Lump_header endoom;                 // text-mode exit screen to entice players to buy the full version

    // recordings of game sessions, played on game startup as arcade style demo
    vector<Lump_header> demos = vector<Lump_header>{};

    // the different maps and their data, see Map_lump_headers
    vector<Map_lump_headers> maps = vector<Map_lump_headers>{};

    Lump_header texture1;               // a dictionary of all wall texture lumps referenced by sidedefs
    Lump_header texture2;               // this one only appears in the full version of DOOM 1 and is not listed in the book
                                        // I'm assuming it's the dictionary for wall texture lumps of maps that are only in the full version.

    Lump_header pnames;                 // list of all lump names used as wall patches

    Lump_header genmidi;                // bank of instrument data to play MIDI music with an OPL audio chip
    Lump_header dmxgus;                 // translation table to match a MIDI instrument with a Gravis Ultra Sound sample file (dmxgusc in DOOM 2?)

    // sound effect lumps in PC Speaker format
    vector<Lump_header> sound_effects_dp = vector<Lump_header>{};
    // sound effect lumps in PCM Mono
    vector<Lump_header> sound_effects_ds = vector<Lump_header>{};
    // music in MUS format (a slightly altered MIDI format)
    vector<Lump_header> music = vector<Lump_header>{};
    // note for the sound effect and music lumps:
    // As far as I can see, the sound effects and music for the shareware version of DOOM 1
    // are contained twice in the WAD file for the full version of DOOM 1 and are then
    // followed by the sound effects and music that is only part of the full version.

    // a list of what I assume are screens (like help or victory screens)
    vector<Lump_header> screens = vector<Lump_header>{};
    // the lumps in the item and monster sprites section
    vector<Lump_header> sprites = vector<Lump_header>{};
    // the wall textures are split into multiple groups, idk if that's important
    vector<vector<Lump_header>> wall_textures = vector<vector<Lump_header>>{};
    // the flat textures are also split into multiple groups
    vector<vector<Lump_header>> flat_textures = vector<vector<Lump_header>>{};

    // lumps that I have no idea what they are (the book doesn't explain them in the overview list)
    vector<Lump_header> other_stuff = vector<Lump_header>{};
};
// Again, I don't use all of these.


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
};


Wad_header extract_wad_header(ifstream& wad_file);

vector<Lump_header> extract_n_lump_headers(ifstream& wad_file, uint32_t directory_location, int n, int offset = 0);

Lump_headers_structured structure_lump_headers(vector<Lump_header>& all_lump_headers);

Map_geom_data get_map_geom_data(ifstream& wad_file, Map_lump_headers& map_lump_headers);



bool is_screen(string& current_header);

Map_lump_headers structure_lump_headers_as_map(vector<Lump_header>& all_lump_headers, int current_pos);

int structure_sprites(vector<Lump_header>& all_lump_headers, int current_pos, vector<Lump_header>& sprites);

int structure_wall_textures(vector<Lump_header>& all_lump_headers, int current_pos, vector<vector<Lump_header>>& wall_textures);

int structure_flat_textures(vector<Lump_header>& all_lump_headers, int current_pos, vector<vector<Lump_header>>& flat_textures);



vector<glm::tvec2<int16_t>> get_vertices_for_map(ifstream& wad_file, Map_lump_headers& map_lump_headers);

vector<Linedef> get_linedefs_for_map(ifstream& wad_file, Map_lump_headers& map_lump_headers);

vector<Sidedef> get_sidedefs_for_map(ifstream& wad_file, Map_lump_headers& map_lump_headers);

vector<Sector> get_sectors_for_map(ifstream& wad_file, Map_lump_headers& map_lump_headers);












