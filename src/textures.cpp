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

#include <filesystem>
#include <iostream>
#include <png++/png.hpp>
#include <string>
#include <vector>

#include "cmdline.h"
#include "extractor.h"
#include "structuring.h"
#include "textures.h"

using namespace std;
namespace fs = std::filesystem;


/*
 * Generates all textures used by walls, floors and ceilings into sub-folders of '<out folder>/textures'.
 * Assumes the folders to be created by the Texture_references constructor.
 */
void Texture_references::generate_textures() {
    if (cmdline.debug_output >= 1) {
        cout << "DEBUG(1): Generating all textures" << endl;
    }

    if (cmdline.debug_output >= 2) {
        cout << "DEBUG(2):\t Step 1 of 3: Generating all patches" << endl;
    }
    // a list of lists of patch lumps
    for (const vector<Lump_header>& patches : lump_headers_structured.wall_patches) {
        for (const Lump_header& patch : patches) {
            read_texture_patch_from_file(patch);
        }
    }

    if (cmdline.debug_output >= 2) {
        cout << "DEBUG(2):\t Step 2 of 3: Generating all flats" << endl;
    }
    // a list of lists of flats textures
    for (const vector<Lump_header>& flats : lump_headers_structured.flats_textures) {
        for (const Lump_header& flat : flats) {
            read_flat_from_file(flat);
        }
    }

    if (cmdline.debug_output >= 2) {
        cout << "DEBUG(2):\t Step 3 of 3: Assembling the textures" << endl;
    }
    assemble_textures();
}

/*
 * Reads the wall patch from the WAD file and saves it as a png.
 * Called by Texture_references::generate_textures().
 */
void Texture_references::read_texture_patch_from_file(const Lump_header& patch) {
    // TODO
}

/*
 * Reads the flat texture from the WAD file and saves it as a png.
 * Called by Texture_references::generate_textures().
 */
void Texture_references::read_flat_from_file(const Lump_header& flat) {
    // TODO
}

/*
 * Assembles the wall patches into the actual textures.
 * Called by Texture_references::generate_textures().
 */
void Texture_references::assemble_textures() {
    // TODO
}





















