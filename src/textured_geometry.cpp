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
#include <glm/glm.hpp>
#include <map>
#include <png++/png.hpp>
#include <string>
#include <utility>  // for std::pair
#include <vector>

#include "cmdline.h"
#include "extractor.h"
#include "textured_geometry.h"
#include "textures.h"

using namespace std;
namespace fs = std::filesystem;


/*
 * Returns the 0-based index for this geometric vertex.
 * Creates the vertex if it does not exist yet.
 */
int Textured_geometry::get_or_create_id_for_vertex(const glm::tvec3<int16_t>& vertex) {
    auto it = find(geometry_vertices.begin(), geometry_vertices.end(), vertex);
    if (it == geometry_vertices.end()) { // doesn't exist -> add to list
        geometry_vertices.push_back(vertex);
        return geometry_vertices.size() - 1;
    }
    return std::distance(geometry_vertices.begin(), it);
}

/*
 * Returns the 0-based index for this texture vertex coordinate.
 * Creates the texture vertex if it does not exist yet.
 */
int Textured_geometry::get_or_create_id_for_texture_vertex(const glm::tvec2<float>& texture_vertex) {
    // I am aware that I'm comparing floats,
    // but if a float slightly misses the equality, it's ok to just have another texture coordinate for it
    auto it = find(texture_vertices.begin(), texture_vertices.end(), texture_vertex);
    if (it == texture_vertices.end()) { // doesn't exist -> add to list
        texture_vertices.push_back(texture_vertex);
        return texture_vertices.size() - 1;
    }
    return std::distance(texture_vertices.begin(), it);
}


//         map<map name, sidedef IDs>
const map<string, vector<int>> Textured_geometry::bugged_sidedefs{
    // DOOM 1
    {string("E1M3"), {1197}},
    {string("E3M2"), { 184}},
    {string("E3M8"), {  98}},
    {string("E4M1"), { 591,
                       604,
                       606}},
    {string("E4M3"), {1138,
                      1140}},
    {string("E4M8"), { 186}},

    // DOOM 2
    {string("MAP02"), { 443}},
    {string("MAP14"), {1468,
                       1476}},
    {string("MAP19"), { 615,
                        632,
                        906}},
    {string("MAP21"), { 222}},
    {string("MAP22"), { 772,
                        791,
                        867,
                        870}},
};

//         map<map_name, map<sidedef_id, vector<corrected_edge_vertex_positions>>>
const map<string, map<int, vector<pair<glm::tvec2<int16_t>, glm::tvec2<int16_t>>>>> Textured_geometry::corrected_edges{
    // DOOM 1
    {string("E1M3"), {{1197, {{{ -320, -1920}, { -120, -1920}}}}}},
    {string("E3M2"), {{ 184, {{{ 1680,  1856}, { 1664,  1920}},
                              {{ 1664,  1920}, { 1664,  1936}}}}}},
    {string("E3M8"), {{  98, {{{ -256,  -192}, { -512,  -448}},
                              {{ 1792,  1152}, { 1984,  2432}},
                              {{ 1856,  2304}, { 1664,  1280}}}}}},
    {string("E4M1"), {{ 591, {{{ -792,  -648}, { -784,  -648}},
                              {{ -776,  -704}, { -776,  -680}},
                              {{ -776,  -552}, { -776,  -528}}}},
                      { 604, {{{-1152,  -208}, {-1152,  -256}}}},
                      { 606, {{{-1152,     0}, {-1152,  -112}}}}}},
    {string("E4M3"), {{1138, {/* remove edge */}},
                      {1140, {/* remove edge */}}}},
    {string("E4M8"), {{ 186, {{{ -384,   120}, { -320,   120}},
                              {{ -320,   120}, { -320,   128}}}}}},

    // DOOM 2
    {string("MAP02"), {{ 443, {{{  736,  1208}, {  736,  1264}}}}}},
    {string("MAP14"), {{1468, {{{ 3184,  -192}, { 3184,  -160}},
                               {{ 3184,  -160}, { 3168,  -160}}}},
                       {1476, {{{ 2864,  -160}, { 2864,  -192}},
                               {{ 2880,  -160}, { 2864,  -160}}}}}},
    {string("MAP19"), {{ 615, {/* remove edge */}},
                       { 632, {{{  -72,  -912}, {  -72, -1008}},
                               {{  -64,  -912}, {  -72,  -912}}}},
                       { 906, {{{ 1536, -1024}, { 1480, -1024}}}}}},
    {string("MAP21"), {{ 222, {{{ 2368,  3200}, { 2304,  3200}},
                               {{ 2240,  3648}, { 2112,  3520}},
                               {{ 2304,  3200}, { 2240,  3520}}}}}},
    {string("MAP22"), {{ 772, {/* remove edge */}},
                       { 791, {/* remove edge */}},
                       { 867, {/* remove edge */}},
                       { 870, {/* remove edge */}}}},
};

/*
 * Returns whether the given sidedef of the current map is bugged in the WAD file.
 * If so, use get_corrected_edges_for_bugged_sidedef(...) with that sidedef to get the corrected version.
 */
bool Textured_geometry::is_sidedef_bugged(int sidedef_id) const {
    // TODO: flag to suppress bugged edges detection
    // if (flag) return false;

    const auto it = bugged_sidedefs.find(map_name);
    if (it != bugged_sidedefs.end()) {
        vector<int> temp = bugged_sidedefs.at(map_name);
        return find(temp.begin(), temp.end(), sidedef_id) != temp.end();
    }
    return false;
}

/*
 * Use is_sidedef_bugged(...) to check whether a sidedef is bugged.
 * If it is bugged, use this function to get the corrected edge(s).
 * (This will fail if called with a non-bugged sidedef.)
 */
const vector<pair<glm::tvec2<int16_t>, glm::tvec2<int16_t>>> Textured_geometry::get_corrected_edges_for_bugged_sidedef(int sidedef_id) const {
    // TODO: flag to suppress bugged edges detection
    // if (flag) throw illegalState or something

    return corrected_edges.at(map_name).at(sidedef_id);
}


/*
 * TODO
 */
void Textured_geometry::extract_to_3D(const Map_geom_data& data_from_wad) {
    // TODO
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
void Textured_geometry::add_textured_wall(const string& texture_name, const vector<glm::tvec3<int16_t>>& vertices,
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
        geom_vertex_ids.emplace_back(get_or_create_id_for_vertex(vertex));
    }
    // front triangles
    geometry_triangles.emplace_back(geom_vertex_ids[0], geom_vertex_ids[1], geom_vertex_ids[2]);
    geometry_triangles.emplace_back(geom_vertex_ids[2], geom_vertex_ids[3], geom_vertex_ids[0]);
    // back triangles
    geometry_triangles.emplace_back(geom_vertex_ids[0], geom_vertex_ids[3], geom_vertex_ids[2]);
    geometry_triangles.emplace_back(geom_vertex_ids[2], geom_vertex_ids[1], geom_vertex_ids[0]);


    // textures
    const fs::path filepath = texture_generator.location_assembled_textures /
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
    texture_vertex_ids.emplace_back(get_or_create_id_for_texture_vertex({relative_texture_coord_left,
                                                                         relative_texture_coord_top}));
    texture_vertex_ids.emplace_back(get_or_create_id_for_texture_vertex({relative_texture_coord_left,
                                                                         relative_texture_coord_bottom}));
    texture_vertex_ids.emplace_back(get_or_create_id_for_texture_vertex({relative_texture_coord_right,
                                                                         relative_texture_coord_bottom}));
    texture_vertex_ids.emplace_back(get_or_create_id_for_texture_vertex({relative_texture_coord_right,
                                                                         relative_texture_coord_top}));

    // front triangles
    texture_triangles.emplace_back(glm::tvec3<int> {texture_vertex_ids[0],
                                                    texture_vertex_ids[1],
                                                    texture_vertex_ids[2]},
                                   filepath);
    texture_triangles.emplace_back(glm::tvec3<int> {texture_vertex_ids[2],
                                                    texture_vertex_ids[3],
                                                    texture_vertex_ids[0]},
                                   filepath);
    // back triangles
    texture_triangles.emplace_back(glm::tvec3<int> {texture_vertex_ids[0],
                                                    texture_vertex_ids[3],
                                                    texture_vertex_ids[2]},
                                   filepath);
    texture_triangles.emplace_back(glm::tvec3<int> {texture_vertex_ids[2],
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
 * The INPUT triangles are ONLY for the FRONT side of the geometry (a.k.a. Frontface),
 * the back side (a.k.a. Backface) will be generated in this function.
 * The light level is the light level of the sector the floor/ceiling is in.
 * It is only used if cmdline.use_light_levels is true.
 */
void Textured_geometry::add_textured_floor_or_ceiling(const string& texture_name,
                                                       /* triangles with each 3 vertices with each (x/y/z) coord */
                                                       const vector<glm::tvec3<glm::tvec3<int16_t>>>& triangles,
                                                       int16_t light_level) {
    // assert that the texture name is not empty and not "-"
    assert(texture_name.compare("") != 0 && texture_name.compare("-") != 0 && "The texture name for a textured floor or ceiling can't be empty and can't be the empty texture!");


    // geometry
    for (const glm::tvec3<glm::tvec3<int16_t>>& triangle : triangles) {
        // vertex IDs
        const int id0 = get_or_create_id_for_vertex(triangle.x);
        const int id1 = get_or_create_id_for_vertex(triangle.y);
        const int id2 = get_or_create_id_for_vertex(triangle.z);
        // front triangle
        geometry_triangles.emplace_back(id0, id1, id2);
        // back triangle
        geometry_triangles.emplace_back(id2, id1, id0);
    }


    // textures
    const fs::path filepath = texture_generator.location_flats /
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
        const int texture_vertex_ID_0 = get_or_create_id_for_texture_vertex(texture_vertex_0);
        const int texture_vertex_ID_1 = get_or_create_id_for_texture_vertex(texture_vertex_1);
        const int texture_vertex_ID_2 = get_or_create_id_for_texture_vertex(texture_vertex_2);
        // front triangle
        texture_triangles.emplace_back(glm::tvec3<int> {texture_vertex_ID_0,
                                                        texture_vertex_ID_1,
                                                        texture_vertex_ID_2},
                                       filepath);
        // back triangle
        texture_triangles.emplace_back(glm::tvec3<int> {texture_vertex_ID_2,
                                                        texture_vertex_ID_1,
                                                        texture_vertex_ID_0},
                                       filepath);
    }
}



















