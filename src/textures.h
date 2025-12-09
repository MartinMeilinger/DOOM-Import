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
#include <filesystem>
#include <fstream>
#include <glm/glm.hpp>
#include <utility>  // for std::pair
#include <vector>

#include "extractor.h"
#include "geometry.h"
#include "structuring.h"

using std::vector, std::pair;
namespace fs = std::filesystem;


// forward declaration
class Texture_references;
/*
 * Class that generates the textures.
 *
 * All textures contained in the selected WAD file will be generated
 * upon instantiation of this class.
 * Multiple instantiations of this class will NOT result
 * in repeated (and redundant) texture generation.
 */
class Texture_generator {
private:
    ifstream& wad_file;
    const Lump_headers_structured& lump_headers_structured;

    const Playpal playpal;
    const Colormap colormap;

    void generate_textures();
    void read_texture_patch_from_file(const Lump_header& patch);
    void read_flat_from_file(const Lump_header& flat);
    void assemble_textures(uint32_t texture_1_or_texture_2_location);
    void assemble_one_texture(uint32_t absolute_offset);
public:
    // remember the out folder
    const fs::path& out_folder;
    // the folder where the wall patches are generated in
    const fs::path location_patches;
    // the folder where all flats textures are generated in
    const fs::path location_flats;
    // the folder where the assembled textures (made up of patches) are generated in
    const fs::path location_assembled_textures;
    // the transparent texture file
    const fs::path location_transparent_texture_file;

    Texture_generator(ifstream& wad_file, const Lump_headers_structured& lump_headers_structured, const fs::path& out_folder)
            : wad_file(wad_file),
              lump_headers_structured(lump_headers_structured),
              playpal(wad_file, lump_headers_structured),
              colormap(wad_file, lump_headers_structured),
              out_folder(out_folder),
              location_patches(out_folder / "textures" / "patches"),
              location_flats(out_folder / "textures" / "flats"),
              location_assembled_textures(out_folder / "textures" / "assembled_textures"),
              location_transparent_texture_file(location_assembled_textures / "transparent.png") {
        fs::create_directories(location_patches);
        fs::create_directories(location_flats);
        fs::create_directories(location_assembled_textures);

        generate_textures();
    }
};


class Texture_references {
private:
    // for referencing texture locations
    const Texture_generator& texture_generator;
    // the geometry without the textures
    Map_geom_3D map_geom_3D;
    // all used texture coordinates (NOT vertex coordinates!);
    // example: (0, 0) is the lower left corner of a texture (e.g. the .png file)
    // and (1, 1) the upper right corner;
    // texture coordinates are in range [0, 1];
    // do NOT confuse with pixels!
    vector<glm::tvec2<float>> texture_coordinate_points;
    // IDs of the texture coordinates for each triangle, together with the texture file path;
    // stored in the same order as the actual triangles in the Map_geom_3D object;
    // 0-based indexing
    //     pair<texture coord IDs,  texture file path>
    vector<pair<glm::tvec3<int>,    fs::path>> textures_for_triangles;

    int get_or_create_id_for_texture_coordinate(const glm::tvec2<float>& texture_coordinate);
public:
    // how a texture is pegged
    enum class Peg_type {
        TOP_DOWN,   // pegged at the top and drawn downwards
        BOTTOM_UP   // pegged at the bottom and drawn upwards
    };

    Texture_references(const Texture_generator& texture_generator, const string& map_name)
            : texture_generator(texture_generator) {
        map_geom_3D.map_name = map_name;
    }

    void add_textured_wall(const string& texture_name, const vector<glm::tvec3<int16_t>>& vertices,
                           int16_t pegged_at_height, const Peg_type& peg_type,
                           int16_t horizontal_offset, int16_t vertical_offset,
                           int16_t light_level);
    void add_textured_floor_or_ceiling(const string& texture_name,
                                       /* triangles with each 3 vertices with each (x/y/z) coord */
                                       const vector<glm::tvec3<glm::tvec3<int16_t>>>& triangles,
                                       int16_t light_level);
    // add_textured_portal (for one-way walls)
    // add_textured_portal (overload for both sides textured)
    // + extend test object

    // defined in dataio.cpp
    const pair<fs::path, fs::path> write_textured_3D_map_to_file() const;
};



























