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
#include <png++/png.hpp>
#include <string>

#include "cmdline.h"
#include "textures.h"

using namespace std;


/*
 * Generates all textures used by walls, floors and ceilings into sub-folders of 'out/textures/<timestamp>_playpal-<paletteID>'.
 */
void Texture_references::generate_textures() {
    const time_t now = time({});
    char formatted[size("yyyy-mm-dd-hh-mm-ss")];
    strftime(formatted, size(formatted), "%Y-%m-%d-%H-%M-%S", localtime(&now));
    const fs::path textures_super_folder = fs::path(string("out/textures/") + formatted + "_playpal-" + to_string(cmdline.palette));

    textures_folder_location_patches            = textures_super_folder / "patches";
    textures_folder_location_flats              = textures_super_folder / "flats";
    textures_folder_location_assembled_textures = textures_super_folder / "assembled_textures";
    fs::create_directories(textures_folder_location_patches);
    fs::create_directories(textures_folder_location_flats);
    fs::create_directories(textures_folder_location_assembled_textures);

    fs::path current_patch_file(textures_folder_location_patches / "test.png");
    // pixel (0, 0) is the upper left corner,
    // pixel (w-1, h-1) is the lower right corner
    png::image<png::rgb_pixel> img(2, 2);
    img.set_pixel(0, 0, {255, 255, 255});
    img.set_pixel(0, 1, {  0,   0,   0});
    img.set_pixel(1, 0, {127, 127, 127});
    img.set_pixel(1, 1, { 50, 130, 200});
    img.write(current_patch_file);
}
























