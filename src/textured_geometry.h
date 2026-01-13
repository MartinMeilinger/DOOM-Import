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

#include <cstdint>
#include <filesystem>
#include <glm/glm.hpp>
#include <map>
#include <string>
#include <utility>  // for std::pair
#include <vector>

#include "extractor.h"
#include "textures.h"

using std::vector, std::pair, std::map;
namespace fs = std::filesystem;


/*
 * This class processes and holds the 3D geometry and its references to the textures, as well as their placement.
 *
 * For generating the textures, see Texture_generator.
 *
 * The function to write objects of this class to files is declared here,
 * but dataio.cpp contains its implementation (not textured_geometry.cpp).
 */
class Textured_geometry {
private:
    //         map<map name, sidedef IDs>
    const static map<string, vector<int>> bugged_sidedefs;
    //         map<map_name, map<sidedef_id, vector<corrected_edge_vertex_positions>>>
    const static map<string, map<int, vector<pair<glm::tvec2<int16_t>, glm::tvec2<int16_t>>>>> corrected_edges;

    bool is_sidedef_bugged(int sidedef_id) const;
    const vector<pair<glm::tvec2<int16_t>, glm::tvec2<int16_t>>> get_corrected_edges_for_bugged_sidedef(int sidedef_id) const;

    // how a texture is pegged
    enum class Peg_type {
        TOP_DOWN,   // pegged at the top and drawn downwards
        BOTTOM_UP   // pegged at the bottom and drawn upwards
    };

    // for referencing texture file locations
    const Texture_generator& texture_generator;
    // the name of the map this object represents
    const string map_name;
    // the 3D geometry vertices for the .obj file, not the originals from the .wad file
    vector<glm::tvec3<int16_t>> geometry_vertices;
    // geometry triangles referring to 3 geometry vertices each, 0-based indexing
    vector<glm::tvec3<int>> geometry_triangles;
    // all used texture vertices (NOT geometry vertices!);
    // example: (0, 0) is the lower left corner of a texture (e.g. the .png file)
    // and (1, 1) the upper right corner;
    // texture vertex coordinates are in range [0, 1];
    // do NOT confuse with pixels!
    vector<glm::tvec2<float>> texture_vertices;
    // IDs of the texture vertices for each triangle, together with the texture file path;
    // stored in the same order as the actual triangles in geometry_triangles;
    // 0-based indexing
    //     pair<texture vertex IDs, texture file path>
    vector<pair<glm::tvec3<int>,    fs::path>> texture_triangles;

    int get_or_create_id_for_vertex(const glm::tvec3<int16_t>& vertex);
    int get_or_create_id_for_texture_vertex(const glm::tvec2<float>& texture_vertex);

    int convert_light_level_to_colormap_index(int16_t light_level) const;

    void extract_to_3D(const Map_geom_data& data_from_wad);

    // TODO-ish: this parameter mess could probably be improved
    // implementation of adding walls
    void add_textured_wall(string texture_name_front, string texture_name_back,
                           const vector<glm::tvec3<int16_t>>& vertices,
                           const Peg_type& peg_type, int16_t pegged_at_height,
                           int16_t horizontal_offset_front, int16_t vertical_offset_front,
                           int16_t horizontal_offset_back, int16_t vertical_offset_back,
                           int16_t light_level_front, int16_t light_level_back);
    // overload for one-way walls (transparent from one side)
    void add_textured_one_way_wall(const string& texture_name_front,
                                   const vector<glm::tvec3<int16_t>>& vertices,
                                   const Peg_type& peg_type, int16_t pegged_at_height,
                                   int16_t horizontal_offset, int16_t vertical_offset,
                                   int16_t light_level);
    // overload for walls with the same texture on both sides
    void add_textured_wall(const string& texture_name_both_sides,
                           const vector<glm::tvec3<int16_t>>& vertices,
                           const Peg_type& peg_type, int16_t pegged_at_height,
                           int16_t horizontal_offset, int16_t vertical_offset,
                           int16_t light_level);

    void add_textured_floor_or_ceiling(const string& texture_name,
                                       /* triangles with each 3 vertices with each (x/y/z) coord */
                                       const vector<glm::tvec3<glm::tvec3<int16_t>>>& triangles,
                                       int16_t light_level);
public:
    Textured_geometry(const Texture_generator& texture_generator, const Map_geom_data& data_from_wad)
            : texture_generator(texture_generator), map_name(data_from_wad.map_name) {
        extract_to_3D(data_from_wad);
    }

    // defined in dataio.cpp
    const pair<fs::path, fs::path> write_textured_3D_map_to_file() const;

    void print_debug_info(const fs::path& filename_obj, const fs::path& filename_mtl) const;
};



































