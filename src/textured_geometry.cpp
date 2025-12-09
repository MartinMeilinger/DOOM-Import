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
#include <png++/png.hpp>
#include <string>
#include <vector>

#include "cmdline.h"
#include "geometry.h"
#include "textured_geometry.h"
#include "textures.h"

using namespace std;
namespace fs = std::filesystem;


/*
 * Returns the 0-based index for this texture coordinate.
 * Creates the texture coordinate if it does not exist yet.
 */
int Textured_geometry::get_or_create_id_for_texture_coordinate(const glm::tvec2<float>& texture_coordinate) {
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
        geom_vertex_ids.emplace_back(map_geom_3D.get_or_create_id_for_vertex(vertex));
    }
    // front triangles
    map_geom_3D.add_triangle({geom_vertex_ids[0], geom_vertex_ids[1], geom_vertex_ids[2]});
    map_geom_3D.add_triangle({geom_vertex_ids[2], geom_vertex_ids[3], geom_vertex_ids[0]});
    // back triangles
    map_geom_3D.add_triangle({geom_vertex_ids[0], geom_vertex_ids[3], geom_vertex_ids[2]});
    map_geom_3D.add_triangle({geom_vertex_ids[2], geom_vertex_ids[1], geom_vertex_ids[0]});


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
 * The input triangles are only for the front side of the geometry (a.k.a. Frontface),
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
        const int id0 = map_geom_3D.get_or_create_id_for_vertex(triangle.x);
        const int id1 = map_geom_3D.get_or_create_id_for_vertex(triangle.y);
        const int id2 = map_geom_3D.get_or_create_id_for_vertex(triangle.z);
        // front triangle
        map_geom_3D.add_triangle({id0, id1, id2});
        // back triangle
        map_geom_3D.add_triangle({id2, id1, id0});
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



















