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

#include <string>
#include <vector>

#include "extractor.h"

using std::string, std::vector;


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
    vector<Lump_header> demos;          // recordings of game sessions, played on game startup as arcade style demo

    vector<Map_lump_headers> maps;      // the different maps and their data, see Map_lump_headers

    Lump_header texture1;               // a dictionary of all wall texture lumps referenced by sidedefs
    Lump_header texture2;               // this one only appears in the full version of DOOM 1 and is not listed in the book
                                        // I'm assuming it's the dictionary for wall texture lumps of maps that are only in the full version.

    Lump_header pnames;                 // list of all lump names used as wall patches

    Lump_header genmidi;                // bank of instrument data to play MIDI music with an OPL audio chip
    Lump_header dmxgus;                 // translation table to match a MIDI instrument with a Gravis Ultra Sound sample file (dmxgusc in DOOM 2?)

    vector<Lump_header> sound_effects_dp;   // sound effect lumps in PC Speaker format
    vector<Lump_header> sound_effects_ds;   // sound effect lumps in PCM Mono
    vector<Lump_header> music;              // music in MUS format (a slightly altered MIDI format)
    // note for the sound effect and music lumps:
    // As far as I can see, the sound effects and music for the shareware version of DOOM 1
    // are contained twice in the WAD file for the full version of DOOM 1 and are then
    // followed by the sound effects and music that is only part of the full version.

    vector<Lump_header> screens;        // a list of what I assume are screens (like help or victory screens)
    vector<Lump_header> sprites;        // the lumps in the item and monster sprites section
    vector<vector<Lump_header>> wall_textures;  // the wall textures are split into multiple groups, idk if that's important
    vector<vector<Lump_header>> flat_textures;  // the flat textures are also split into multiple groups

    vector<Lump_header> other_stuff;    // lumps that I don't know what they are (the book doesn't explain them in the overview list)
};
// Again, I don't use all of these.


const Lump_headers_structured structure_lump_headers(const vector<Lump_header>& all_lump_headers);


const bool is_screen(const string& current_header_name);

const Map_lump_headers structure_lump_headers_as_map(const vector<Lump_header>& all_lump_headers, int current_pos);

const int structure_sprites(const vector<Lump_header>& all_lump_headers, int current_pos, vector<Lump_header>& sprites);

const int structure_wall_textures(const vector<Lump_header>& all_lump_headers, int current_pos, vector<vector<Lump_header>>& wall_textures);

const int structure_flat_textures(const vector<Lump_header>& all_lump_headers, int current_pos, vector<vector<Lump_header>>& flat_textures);

