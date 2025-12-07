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


class Texture_references {
private:
    ifstream& wad_file;
    const Lump_headers_structured& lump_headers_structured;

    // remember the out folder
    const fs::path out_folder;
    // the folder where the wall patches are generated in
    const fs::path textures_folder_location_patches;
    // the folder where all flats textures are generated in
    const fs::path textures_folder_location_flats;
    // the folder where the assembled textures (made up of patches) are generated in
    const fs::path textures_folder_location_assembled_textures;
    // the transparent texture file
    const fs::path transparent_texture_location;

    const Playpal playpal;
    const Colormap colormap;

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

    void generate_textures();
    void read_texture_patch_from_file(const Lump_header& patch);
    void read_flat_from_file(const Lump_header& flat);
    void assemble_textures(uint32_t texture_1_or_texture_2_location);
    void assemble_one_texture(uint32_t absolute_offset);

    int get_or_create_id_for_texture_coordinate(const glm::tvec2<float>& texture_coordinate);
public:
    // how a texture is pegged
    enum class Peg_type {
        TOP_DOWN,   // pegged at the top and drawn downwards
        BOTTOM_UP   // pegged at the bottom and drawn upwards
    };

    Texture_references(ifstream& wad_file, const Lump_headers_structured& lump_headers_structured, const fs::path& out_folder, const string& map_name)
            : wad_file(wad_file),
              lump_headers_structured(lump_headers_structured),
              out_folder(out_folder),
              textures_folder_location_patches(out_folder / "textures" / "patches"),
              textures_folder_location_flats(out_folder / "textures" / "flats"),
              textures_folder_location_assembled_textures(out_folder / "textures" / "assembled_textures"),
              transparent_texture_location(textures_folder_location_assembled_textures / "transparent.png"),
              playpal(wad_file, lump_headers_structured),
              colormap(wad_file, lump_headers_structured) {
        fs::create_directories(textures_folder_location_patches);
        fs::create_directories(textures_folder_location_flats);
        fs::create_directories(textures_folder_location_assembled_textures);

        generate_textures();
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



























