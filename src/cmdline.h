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

#include <filesystem>

namespace fs = std::filesystem;


/*
 * Stores command line parameters.
 */
struct Cmdline {
    // whether to print the contents of the WAD directory to the console
    bool print_wad_directory_content = false;

    // debug output level,
    // always compare with '>=' (see main argument handling as to why)
    int debug_output = 0;

    // the color palette to use, see Playpal in extractor.h
    int palette = 0;

    // whether to use the light levels of the sectors or full brightness instead
    bool use_light_levels = false;

    // the path to the WAD file, if specified
    fs::path wad_file_path = "";

    // whether to suppress the replacement of buggy linedefs in the DOOM 1/2 WAD files;
    // WARNING: using this with regular DOOM 1/2 WAD files WILL FAIL!
    // exists for the theoretical case that someone could try to use a modified or non-DOOM WAD file;
    // however, I don't actively support using WADs other than the ones that come with this project:
    // if it works: cool; if it doesn't: your problem
    bool suppress_buggy_linedef_replacement = false;

    // whether to move the geometry to the coordinate origin or leave it where DOOM defines it
    bool move_geometry_to_coordinate_origin = true;

    // whether to generate Backfaces
    bool generate_backfaces = true;
};

extern Cmdline cmdline;







