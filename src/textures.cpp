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

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <png++/png.hpp>
#include <string>
#include <vector>

#include "cmdline.h"
#include "dataio.h"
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
    // light levels or full brightness choice
    fs::path current_file;
    vector<fs::path> light_level_files;
    const int num_colormaps = 33;  // 33 colormaps (0--32), see Colormap
    if (cmdline.use_light_levels) {
        light_level_files.reserve(num_colormaps);
        for (int i = 0; i < num_colormaps; i++) {
            light_level_files.emplace_back(textures_folder_location_patches / (patch.name + "_colormap-" + to_string(i) + ".png"));
        }
    }
    else {  // full brightness only
        current_file = textures_folder_location_patches / (patch.name + ".png");
    }

    // go to right location in file
    wad_file.seekg(patch.location, wad_file.beg);

    // read width, height and offsets
    // yes, technically the function returns signed ints, but the conversion works as you'd need it anyway
    const uint16_t width = read_2_bytes_as_short(wad_file);
    const uint16_t height = read_2_bytes_as_short(wad_file);
    // the offsets are signed, but they only matter when actually drawing the texture, not for extracting it as a png (as far as I'm aware)
    const int16_t offset_left = read_2_bytes_as_short(wad_file);
    const int16_t offset_top = read_2_bytes_as_short(wad_file);

    // read where to look for the posts for each column (offsets to the beginning of the patch)
    vector<uint32_t> column_offsets;
    column_offsets.reserve(width);
    for (int i = 0; i < width; i++){
        column_offsets.emplace_back(read_4_bytes_as_uint(wad_file));
    }

    // pixel (0, 0) is the upper left corner,
    // pixel (w-1, h-1) is the lower right corner;
    // initialize image(s)
    png::image<png::rgba_pixel> img;
    vector<png::image<png::rgba_pixel>> light_level_images;
    if (cmdline.use_light_levels) {
        // generate a png for every colormap
        light_level_images.reserve(num_colormaps);
        for (int i = 0; i < num_colormaps; i++) {
            light_level_images.emplace_back(width, height);
        }
    }
    else {  // full brightness only
        img = png::image<png::rgba_pixel>(width, height);
    }

    for (int i = 0; i < width; i++) {
        // follow the column "pointer"
        wad_file.seekg(patch.location + column_offsets[i], wad_file.beg);

        // read topdelta, a.k.a. if this is a valid post
        uint8_t topdelta = read_1_byte_as_unsigned_number(wad_file);
        uint8_t previous_topdelta = 255;  // tall patch support
        while (topdelta != 255) {  // while valid post
            // for tall patches, the topdelta is less or equal to the previous topdelta;
            // in that case, we have to add both topdeltas together to get the correct pixel offset;
            // this is to circumvent the 1 Byte limit of 254 pixels offset (255 is invalid post)
            const int start = (previous_topdelta != 255 && topdelta <= previous_topdelta)
                        ? topdelta + previous_topdelta
                        : topdelta;

            const uint8_t data_length = read_1_byte_as_unsigned_number(wad_file);
            const uint8_t dummy_value_1 = read_1_byte_as_unsigned_number(wad_file);  // padding byte
            for (int j = 0; j < data_length; j++) {
                // read pixel data: indices into the palette (see Playpal and Colormap in extractor.h)
                const uint8_t color_ref = read_1_byte_as_unsigned_number(wad_file);
                if (cmdline.use_light_levels) {
                    for (int k = 0; k < num_colormaps; k++) {
                        auto [r, g, b] = playpal[colormap[k][color_ref]];
                        light_level_images[k].set_pixel(i, start + j, {r, g, b});
                    }
                }
                else {  // full brightness only
                    auto [r, g, b] = playpal[colormap[0][color_ref]];
                    img.set_pixel(i, start + j, {r, g, b});
                }
            }
            const uint8_t dummy_value_2 = read_1_byte_as_unsigned_number(wad_file);  // another padding byte
            previous_topdelta = topdelta;
            topdelta = read_1_byte_as_unsigned_number(wad_file);
        }
    }

    if (cmdline.use_light_levels) {
        for (int i = 0; i < num_colormaps; i++) {
            light_level_images[i].write(light_level_files[i]);
        }
    }
    else {
        img.write(current_file);
    }
}

/*
 * Reads the flat texture from the WAD file and saves it as a png.
 * Called by Texture_references::generate_textures().
 */
void Texture_references::read_flat_from_file(const Lump_header& flat) {
    // light levels or full brightness choice
    fs::path current_file;
    vector<fs::path> light_level_files;
    const int num_colormaps = 33;  // 33 colormaps (0--32), see Colormap
    if (cmdline.use_light_levels) {
        light_level_files.reserve(num_colormaps);
        for (int i = 0; i < num_colormaps; i++) {
            light_level_files.emplace_back(textures_folder_location_flats / (flat.name + "_colormap-" + to_string(i) + ".png"));
        }
    }
    else {  // full brightness only
        current_file = textures_folder_location_flats / (flat.name + ".png");
    }

    // go to right location in file
    wad_file.seekg(flat.location, wad_file.beg);

    // flats are always 64 x 64 pixels
    const int width = 64;
    const int height = 64;

    // pixel (0, 0) is the upper left corner,
    // pixel (w-1, h-1) is the lower right corner;
    // initialize image(s)
    png::image<png::rgba_pixel> img;
    vector<png::image<png::rgba_pixel>> light_level_images;
    if (cmdline.use_light_levels) {
        // generate a png for every colormap
        light_level_images.reserve(num_colormaps);
        for (int i = 0; i < num_colormaps; i++) {
            light_level_images.emplace_back(width, height);
        }
    }
    else {  // full brightness only
        img = png::image<png::rgba_pixel>(width, height);
    }

    for (int h = 0; h < height; h++) {
        for (int w = 0; w < width; w++) {
            // read pixel data: indices into the palette (see Playpal and Colormap in extractor.h)
            const uint8_t color_ref = read_1_byte_as_unsigned_number(wad_file);
            if (cmdline.use_light_levels) {
                for (int i = 0; i < num_colormaps; i++) {
                    auto [r, g, b] = playpal[colormap[i][color_ref]];
                    light_level_images[i].set_pixel(w, h, {r, g, b});
                }
            }
            else {  // full brightness only
                auto [r, g, b] = playpal[colormap[0][color_ref]];
                img.set_pixel(w, h, {r, g, b});
            }
        }
    }

    if (cmdline.use_light_levels) {
        for (int i = 0; i < num_colormaps; i++) {
            light_level_images[i].write(light_level_files[i]);
        }
    }
    else {
        img.write(current_file);
    }
}

/*
 * Assembles the wall patches into the actual textures.
 * Called by Texture_references::generate_textures().
 */
void Texture_references::assemble_textures() {
    // TODO
}





















