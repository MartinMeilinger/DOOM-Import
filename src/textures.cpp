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

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <glm/glm.hpp>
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


// this is set to true after the textures have been generated;
// it prevents redundant re-generation of textures for the same run of the program
bool texture_references_has_already_generated_the_textures = false;

/*
 * Generates all textures used by walls, floors and ceilings into sub-folders of '<out folder>/textures'.
 * Assumes the folders to be created by the Texture_references constructor.
 * If the textures have already been generated, this does nothing.
 * (See also: texture_references_has_already_generated_the_textures)
 */
void Texture_references::generate_textures() {
    if (texture_references_has_already_generated_the_textures) {
        if (cmdline.debug_output >= 2) {
            cout << "DEBUG(2): Textures have already been generated this run, skipping re-generation" << endl;
        }
        return;
    }
    else {
        texture_references_has_already_generated_the_textures = true;
    }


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
    // transparent 2x2 texture for the backside of one-way walls
    if (cmdline.debug_output >= 3) {
        cout << "DEBUG(3):\t Adding transparent texture" << endl;
    }
    png::image<png::rgba_pixel> img(2, 2);
    img.write(transparent_texture_location);
    // TEXTURE1
    if (cmdline.debug_output >= 3) {
        cout << "DEBUG(3):\t Assembling textures from TEXTURE1" << endl;
    }
    assemble_textures(lump_headers_structured.texture1.location);
    // TEXTURE2 (if present)
    if (lump_headers_structured.texture2.name.compare("") == 0) {
        if (cmdline.debug_output >= 3) {
            cout << "DEBUG(3):\t No TEXTURE2 found" << endl;
        }
        return;
    }
    if (cmdline.debug_output >= 3) {
        cout << "DEBUG(3):\t Assembling textures from TEXTURE2" << endl;
    }
    assemble_textures(lump_headers_structured.texture2.location);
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
    const uint16_t width = (uint16_t)read_2_bytes_as_short(wad_file);
    const uint16_t height = (uint16_t)read_2_bytes_as_short(wad_file);
    // the offsets are signed, but they only matter when actually drawing the texture, not for extracting it as a png (as far as I'm aware)
    // actually, I have literally no idea where these specific offsets are used
    /* const int16_t offset_left = */ read_2_bytes_as_short(wad_file);
    /* const int16_t offset_top =  */ read_2_bytes_as_short(wad_file);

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
            /* const uint8_t dummy_value_1 = */ read_1_byte_as_unsigned_number(wad_file);  // padding byte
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
            /* const uint8_t dummy_value_2 = */ read_1_byte_as_unsigned_number(wad_file);  // another padding byte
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
void Texture_references::assemble_textures(uint32_t texture_1_or_texture_2_location) {
    // go to right location in file
    wad_file.seekg(texture_1_or_texture_2_location, wad_file.beg);

    // again, technically unsigned to signed assignment, but should be fine
    const int32_t num_textures = (int32_t)read_4_bytes_as_uint(wad_file);
    vector<int32_t> relative_offsets;
    relative_offsets.reserve(num_textures);
    for (int i = 0; i < num_textures; i++) {
        relative_offsets.emplace_back((int32_t)read_4_bytes_as_uint(wad_file));
    }
    for (int32_t relative_offset : relative_offsets) {
        assemble_one_texture(texture_1_or_texture_2_location + relative_offset);
    }
}

/*
 * Assembles one actual texture from wall patches.
 */
void Texture_references::assemble_one_texture(uint32_t absolute_offset) {
    // go to right location in file
    wad_file.seekg(absolute_offset, wad_file.beg);

    const string texture_name = read_8_bytes_as_string_and_strip_NUL_bytes(wad_file);
    /* const uint32_t masked = */ read_4_bytes_as_uint(wad_file);  // idk what this does
    const int16_t width = read_2_bytes_as_short(wad_file);
    const int16_t height = read_2_bytes_as_short(wad_file);
    /* const uint32_t column_directory = */ read_4_bytes_as_uint(wad_file);  // obsolete
    const int16_t patch_count = read_2_bytes_as_short(wad_file);

    // light levels or full brightness choice
    fs::path current_file;
    vector<fs::path> light_level_files;
    const int num_colormaps = 33;  // 33 colormaps (0--32), see Colormap
    if (cmdline.use_light_levels) {
        light_level_files.reserve(num_colormaps);
        for (int i = 0; i < num_colormaps; i++) {
            light_level_files.emplace_back(textures_folder_location_assembled_textures / (texture_name + "_colormap-" + to_string(i) + ".png"));
        }
    }
    else {  // full brightness only
        current_file = textures_folder_location_assembled_textures / (texture_name + ".png");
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

    // read what patch to put where
    for (int i = 0; i < patch_count; i++) {
        const int16_t origin_x = read_2_bytes_as_short(wad_file);  // horizontal offset relative to top left
        const int16_t origin_y = read_2_bytes_as_short(wad_file);  // vertical offset relative to top left
        const int16_t patch_ID = read_2_bytes_as_short(wad_file);  // the id of the patch as defined by PNAMES
        /* const int16_t unused_1 = */ read_2_bytes_as_short(wad_file);
        /* const int16_t unused_2 = */ read_2_bytes_as_short(wad_file);

        // look up the patch name for the ID
        wad_file.seekg(lump_headers_structured.pnames.location + 4 + patch_ID * 8, wad_file.beg);
        string patch_name = read_8_bytes_as_string_and_strip_NUL_bytes(wad_file);
        for (auto& c : patch_name) {
            // apparently there is (at least) one instance where
            // they accidentally wrote the patch name in lower case here
            // (but not in the patch definition)
            c = toupper(c);
        }
        // go back to where we were
        wad_file.seekg(absolute_offset + 22 + (i+1) * 10, wad_file.beg);

        // write patch into texture with offset
        if (cmdline.use_light_levels) {
            for (int j = 0; j < num_colormaps; j++) {
                const png::image<png::rgba_pixel> patch_file(textures_folder_location_patches / (patch_name + "_colormap-" + to_string(j) + ".png"));
                for (int w = 0, patch_file_width = patch_file.get_width(); w < patch_file_width; w++) {
                    if (w + origin_x >= width) {
                        // don't draw columns after the picture ends...
                        break;
                    }
                    if (w + origin_x < 0) {
                        // ...or before the picture starts
                        continue;
                    }
                    for (int h = 0, patch_file_height = patch_file.get_height(); h < patch_file_height; h++) {
                        if (h + origin_y >= height) {
                            // don't draw rows after the picture ends...
                            break;
                        }
                        if (h + origin_y < 0) {
                            // ...or before the picture starts
                            continue;
                        }
                        if (patch_file.get_pixel(w, h).alpha != 0) {
                            // only draw non-transparent pixels
                            light_level_images[j].set_pixel(w + origin_x, h + origin_y, patch_file.get_pixel(w, h));
                        }
                    }
                }
            }
        }
        else {  // full brightness only
            const png::image<png::rgba_pixel> patch_file(textures_folder_location_patches / (patch_name + ".png"));
            for (int w = 0, patch_file_width = patch_file.get_width(); w < patch_file_width; w++) {
                if (w + origin_x >= width) {
                    // don't draw columns after the picture ends...
                    break;
                }
                if (w + origin_x < 0) {
                    // ...or before the picture starts
                    continue;
                }
                for (int h = 0, patch_file_height = patch_file.get_height(); h < patch_file_height; h++) {
                    if (h + origin_y >= height) {
                        // don't draw rows after the picture ends...
                        break;
                    }
                    if (h + origin_y < 0) {
                        // ...or before the picture starts
                        continue;
                    }
                    if (patch_file.get_pixel(w, h).alpha != 0) {
                        // only draw non-transparent pixels
                        img.set_pixel(w + origin_x, h + origin_y, patch_file.get_pixel(w, h));
                    }
                }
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
 * Returns the 0-based index for this texture coordinate.
 * Creates the texture coordinate if it does not exist yet.
 */
int Texture_references::get_or_create_id_for_texture_coordinate(const glm::tvec2<float>& texture_coordinate) {
    // I am aware that I'm comparing floats,
    // but if a float slightly misses the equality, it's ok to just have another texture coordinate for it
    auto it = find(texture_coordinate_points.begin(), texture_coordinate_points.end(), texture_coordinate);
    if (it == texture_coordinate_points.end()) { // doesn't exist -> add to list
        texture_coordinate_points.push_back(texture_coordinate);
        return texture_coordinate_points.size() - 1;
    }
    return std::distance(texture_coordinate_points.begin(), it);
}


/*
 * Adds a rectangular (outer) wall section together with its texture and texture placement.
 *
 * The texture name is DOOM's name for that texture and up to 8 characters long.
 * It MUST NOT be empty or the "no texture" name (which is "-").
 * The vertices are already in 3D. Exactly 4 VERTICES have to be supplied in COUNTER-CLOCKWISE order
 * with the FIRST VERTEX in the UPPER LEFT corner when looking at the wall.
 * (Therefore the order is: upper left -> lower left -> lower right -> upper right.)
 * The pegging height is the height that the texture is pegged at (before offsets).
 * The pegging type defines whether the texture is pegged at the top and goes downwards
 * or pegged at the bottom and goes upwards.
 * The offsets are the horizontal and vertical offset of the texture (in Pixels), relative to its pegging position.
 * The light level is the light level of the sector the wall is in.
 * It is only used if cmdline.use_light_levels is true.
 *
 * This function is only for walls that are either full-height walls that the player can't walk through (one-sided linedefs)
 * or for the walls that are above and below portals (two-sided linedefs) and connect ceilings or floors of different heights,
 * but explicitly NOT for the portals themselves.
 * For the middle part of the portals, use the appropriate overload of add_textured_portal(...).
 * For floors and ceilings, use add_textured_floor_or_ceiling(...).
 */
void Texture_references::add_textured_wall(const string& texture_name, const vector<glm::tvec3<int16_t>>& vertices,
                                           int16_t pegged_at_height, const Peg_type& peg_type,
                                           int16_t horizontal_offset, int16_t vertical_offset,
                                           int16_t light_level) {
    // asserts:
    // - texture name not empty and not "-"
    assert(texture_name.compare("") != 0 && texture_name.compare("-") != 0 && "The texture name for a textured wall can't be empty and can't be the empty texture!");
    // - exactly 4 vertices
    assert(vertices.size() == 4 && "A wall should be rectangular and have 4 vertices!");
    // - vertices seem to be in the right order
    assert(vertices[0].z == vertices[3].z && "The top vertices have to be on the same height! Check vertex order!");
    assert(vertices[1].z == vertices[2].z && "The bottom vertices have to be on the same height! Check vertex order!");
    assert(vertices[0].z  > vertices[1].z && "The top vertices have to be higher than the bottom vertices! Check vertex order!");
    assert(vertices[0].x == vertices[1].x && vertices[0].y == vertices[1].y && "The left-side vertices have to be above each other! Check vertex order!");
    assert(vertices[2].x == vertices[3].x && vertices[2].y == vertices[3].y && "The right-side vertices have to be above each other! Check vertex order!");


    // geometry
    vector<int> geom_vertex_ids;
    geom_vertex_ids.reserve(4);
    for (const glm::tvec3<int16_t>& vertex : vertices) {
        geom_vertex_ids.emplace_back(map_geom_3D.get_or_create_id_for_vertex(vertex));
    }
    // front triangles
    map_geom_3D.add_triangle({geom_vertex_ids[0], geom_vertex_ids[1], geom_vertex_ids[2]});
    map_geom_3D.add_triangle({geom_vertex_ids[2], geom_vertex_ids[3], geom_vertex_ids[0]});
    // back triangles
    map_geom_3D.add_triangle({geom_vertex_ids[0], geom_vertex_ids[3], geom_vertex_ids[2]});
    map_geom_3D.add_triangle({geom_vertex_ids[2], geom_vertex_ids[1], geom_vertex_ids[0]});


    // textures
    const fs::path filepath = textures_folder_location_assembled_textures /
            (texture_name
             + (cmdline.use_light_levels
                    ? "_colormap-" + to_string(light_level)
                    : "")
             + ".png");
    const png::image<png::rgba_pixel> texture(filepath);
    const int texture_width_in_pixels = texture.get_width();
    const int texture_height_in_pixels = texture.get_height();
    const float wall_width_in_pixels = sqrt(pow(vertices[0].x - vertices[3].x, 2) + pow(vertices[0].y - vertices[3].y, 2));  // Pythagorean Theorem
    const int wall_height_in_pixels = vertices[0].z - vertices[1].z;
    const int relative_peg_height_above_bottom_of_wall = pegged_at_height - vertices[1].z;  // is 0 if pegged at bottom

    const float relative_texture_coord_left = (1.0f * (horizontal_offset)) / texture_width_in_pixels;
    const float relative_texture_coord_right = (1.0f * (wall_width_in_pixels + horizontal_offset)) / texture_width_in_pixels;
    const float relative_texture_coord_top =
                    (1.0f * ((peg_type == Peg_type::TOP_DOWN ? texture_height_in_pixels : 0)
                             - relative_peg_height_above_bottom_of_wall
                             - vertical_offset
                             + wall_height_in_pixels))
                    / texture_height_in_pixels;
    const float relative_texture_coord_bottom =
                    (1.0f * ((peg_type == Peg_type::TOP_DOWN ? texture_height_in_pixels : 0)
                             - relative_peg_height_above_bottom_of_wall
                             - vertical_offset))
                    / texture_height_in_pixels;

    vector<int> texture_vertex_ids;
    texture_vertex_ids.reserve(4);
    texture_vertex_ids.emplace_back(get_or_create_id_for_texture_coordinate({relative_texture_coord_left,
                                                                             relative_texture_coord_top}));
    texture_vertex_ids.emplace_back(get_or_create_id_for_texture_coordinate({relative_texture_coord_left,
                                                                             relative_texture_coord_bottom}));
    texture_vertex_ids.emplace_back(get_or_create_id_for_texture_coordinate({relative_texture_coord_right,
                                                                             relative_texture_coord_bottom}));
    texture_vertex_ids.emplace_back(get_or_create_id_for_texture_coordinate({relative_texture_coord_right,
                                                                             relative_texture_coord_top}));

    // front triangles
    textures_for_triangles.emplace_back(glm::tvec3<int> {texture_vertex_ids[0],
                                                         texture_vertex_ids[1],
                                                         texture_vertex_ids[2]},
                                        filepath);
    textures_for_triangles.emplace_back(glm::tvec3<int> {texture_vertex_ids[2],
                                                         texture_vertex_ids[3],
                                                         texture_vertex_ids[0]},
                                        filepath);
    // back triangles
    textures_for_triangles.emplace_back(glm::tvec3<int> {texture_vertex_ids[0],
                                                         texture_vertex_ids[3],
                                                         texture_vertex_ids[2]},
                                        filepath);
    textures_for_triangles.emplace_back(glm::tvec3<int> {texture_vertex_ids[2],
                                                         texture_vertex_ids[1],
                                                         texture_vertex_ids[0]},
                                        filepath);
}

/*
 * Adds a floor or ceiling together with its texture and texture placement.
 *
 * The texture name is DOOM's name for that texture and up to 8 characters long.
 * It MUST NOT be empty or the "no texture" name (which is "-").
 * The vertices of the triangles are already in 3D
 * (3 coordinates per vertex, 3 vertices per triangle).
 * The light level is the light level of the sector the floor/ceiling is in.
 * It is only used if cmdline.use_light_levels is true.
 */
void Texture_references::add_textured_floor_or_ceiling(const string& texture_name,
                                                       /* triangles with each 3 vertices with each (x/y/z) coord */
                                                       const vector<glm::tvec3<glm::tvec3<int16_t>>>& triangles,
                                                       int16_t light_level) {
    // assert that the texture name is not empty and not "-"
    assert(texture_name.compare("") != 0 && texture_name.compare("-") != 0 && "The texture name for a textured floor or ceiling can't be empty and can't be the empty texture!");


    // geometry
    for (const glm::tvec3<glm::tvec3<int16_t>>& triangle : triangles) {
        // vertex IDs
        const int id0 = map_geom_3D.get_or_create_id_for_vertex(triangle.x);
        const int id1 = map_geom_3D.get_or_create_id_for_vertex(triangle.y);
        const int id2 = map_geom_3D.get_or_create_id_for_vertex(triangle.z);
        // front triangle
        map_geom_3D.add_triangle({id0, id1, id2});
        // back triangle
        map_geom_3D.add_triangle({id2, id1, id0});
    }


    // textures
    const fs::path filepath = textures_folder_location_flats /
            (texture_name
             + (cmdline.use_light_levels
                    ? "_colormap-" + to_string(light_level)
                    : "")
             + ".png");
    // floor/ceiling textures are always 64x64 pixels and aligned on a 64x64 grid
    const int texture_grid_alignment = 64;

    for (const glm::tvec3<glm::tvec3<int16_t>>& triangle : triangles) {
        // texture vertices
        const glm::tvec2<float> texture_vertex_0 = {(1.0f * triangle.x.x) / texture_grid_alignment,
                                                    (1.0f * triangle.x.y) / texture_grid_alignment};
        const glm::tvec2<float> texture_vertex_1 = {(1.0f * triangle.y.x) / texture_grid_alignment,
                                                    (1.0f * triangle.y.y) / texture_grid_alignment};
        const glm::tvec2<float> texture_vertex_2 = {(1.0f * triangle.z.x) / texture_grid_alignment,
                                                    (1.0f * triangle.z.y) / texture_grid_alignment};
        // texture vertex IDs
        const int texture_vertex_ID_0 = get_or_create_id_for_texture_coordinate(texture_vertex_0);
        const int texture_vertex_ID_1 = get_or_create_id_for_texture_coordinate(texture_vertex_1);
        const int texture_vertex_ID_2 = get_or_create_id_for_texture_coordinate(texture_vertex_2);
        // front triangle
        textures_for_triangles.emplace_back(glm::tvec3<int> {texture_vertex_ID_0,
                                                             texture_vertex_ID_1,
                                                             texture_vertex_ID_2},
                                            filepath);
        // back triangle
        textures_for_triangles.emplace_back(glm::tvec3<int> {texture_vertex_ID_2,
                                                             texture_vertex_ID_1,
                                                             texture_vertex_ID_0},
                                            filepath);
    }
}































