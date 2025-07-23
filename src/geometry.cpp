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
#include <cstdint>
#include <glm/glm.hpp>
#include <string>
#include <vector>

#include "extractor.h"
#include "geometry.h"
#include "polygon_triangulation.h"

using namespace std;
namespace PT = Polygon_Triangulation;

// "private" function
void rectangle_to_triangles(const vector<int>& rectangle_vertex_ids, glm::tvec3<int>& triangle1, glm::tvec3<int>& triangle2);


/*
 * Returns the 0-based index for this vertex.
 * Creates the vertex if it does not exist yet.
 */
const int Map_geom_3D::get_or_create_id_for_vertex(const glm::tvec3<int16_t>& vertex) {
    auto it = find(vertices.begin(), vertices.end(), vertex);
    if (it == vertices.end()) { // doesn't exist -> add to list
        vertices.push_back(vertex);
        return vertices.size() - 1;
    }
    return std::distance(vertices.begin(), it);
}

/*
 * Adds a triangle to this object.
 * Expects the indices to refer to existing vertices of this object (0-based).
 * Use Map_geom_3D::get_or_create_id_for_vertex(...) to create the vertices.
 * Does not check for index correctness.
 */
void Map_geom_3D::add_triangle(const glm::tvec3<int>& vertex_ids) {
    triangles.push_back(vertex_ids);
}

/*
 * Returns all 3D vertices.
 */
const vector<glm::tvec3<int16_t>>& Map_geom_3D::get_all_vertices() const {
    return vertices;
}

/*
 * Returns all triangles (0-based indexing on the vertices of this object).
 */
const vector<glm::tvec3<int>>& Map_geom_3D::get_all_triangles() const {
    return triangles;
}


/*
 * Creates a 3-D model of the walls, floors and ceilings as triangles.
 */
const Map_geom_3D make_3D(const Map_geom_data& data_from_wad) {
    Map_geom_3D map_geom_3D;
    map_geom_3D.map_name = data_from_wad.map_name;

    for (const Linedef linedef : data_from_wad.linedefs) {
        if (linedef.sidedef_back == -1) {  // one-sided
            const int16_t sector_id = data_from_wad.sidedefs[linedef.sidedef_front].sector;
            const int16_t floor_height = data_from_wad.sectors[sector_id].floor_height;
            const int16_t ceiling_height = data_from_wad.sectors[sector_id].ceiling_height;
            const glm::tvec2<int16_t> vertex1 = data_from_wad.vertices[linedef.vertex1];
            const glm::tvec2<int16_t> vertex2 = data_from_wad.vertices[linedef.vertex2];

            vector<int> rectangle_vertex_ids(4);
            rectangle_vertex_ids[0] =
                map_geom_3D.get_or_create_id_for_vertex(glm::tvec3<int16_t> {vertex1.x, vertex1.y, ceiling_height});
            rectangle_vertex_ids[1] =
                map_geom_3D.get_or_create_id_for_vertex(glm::tvec3<int16_t> {vertex1.x, vertex1.y, floor_height});
            rectangle_vertex_ids[2] =
                map_geom_3D.get_or_create_id_for_vertex(glm::tvec3<int16_t> {vertex2.x, vertex2.y, floor_height});
            rectangle_vertex_ids[3] =
                map_geom_3D.get_or_create_id_for_vertex(glm::tvec3<int16_t> {vertex2.x, vertex2.y, ceiling_height});

            glm::tvec3<int> triangle1, triangle2;
            rectangle_to_triangles(rectangle_vertex_ids, triangle1, triangle2);
            map_geom_3D.add_triangle(triangle1);
            map_geom_3D.add_triangle(triangle2);
        }
        else {  // two-sided
            const int16_t sector_id_right = data_from_wad.sidedefs[linedef.sidedef_front].sector;
            const int16_t sector_id_left = data_from_wad.sidedefs[linedef.sidedef_back].sector;

            const int16_t floor_height_right = data_from_wad.sectors[sector_id_right].floor_height;
            const int16_t ceiling_height_right = data_from_wad.sectors[sector_id_right].ceiling_height;
            const int16_t floor_height_left = data_from_wad.sectors[sector_id_left].floor_height;
            const int16_t ceiling_height_left = data_from_wad.sectors[sector_id_left].ceiling_height;

            const glm::tvec2<int16_t> vertex1 = data_from_wad.vertices[linedef.vertex1];
            const glm::tvec2<int16_t> vertex2 = data_from_wad.vertices[linedef.vertex2];

            if (floor_height_right != floor_height_left) {  // floors are different height
                int16_t lower_floor_height = min(floor_height_right, floor_height_left);
                int16_t higher_floor_height = max(floor_height_right, floor_height_left);
                vector<int> rectangle_vertex_ids(4);
                glm::tvec3<int> triangle1, triangle2;

                // important to have the triangles face the right way
                const glm::tvec2<int16_t>& first_vertex = (floor_height_right < floor_height_left ? vertex1 : vertex2);
                const glm::tvec2<int16_t>& second_vertex = (floor_height_right < floor_height_left ? vertex2 : vertex1);

                rectangle_vertex_ids[0] =
                    map_geom_3D.get_or_create_id_for_vertex(glm::tvec3<int16_t> {first_vertex.x, first_vertex.y, higher_floor_height});
                rectangle_vertex_ids[1] =
                    map_geom_3D.get_or_create_id_for_vertex(glm::tvec3<int16_t> {first_vertex.x, first_vertex.y, lower_floor_height});
                rectangle_vertex_ids[2] =
                    map_geom_3D.get_or_create_id_for_vertex(glm::tvec3<int16_t> {second_vertex.x, second_vertex.y, lower_floor_height});
                rectangle_vertex_ids[3] =
                    map_geom_3D.get_or_create_id_for_vertex(glm::tvec3<int16_t> {second_vertex.x, second_vertex.y, higher_floor_height});

                rectangle_to_triangles(rectangle_vertex_ids, triangle1, triangle2);
                map_geom_3D.add_triangle(triangle1);
                map_geom_3D.add_triangle(triangle2);
            }

            const bool sky_on_both_sides =
                   data_from_wad.sectors[sector_id_right].ceiling_texture.compare(0, 5, "F_SKY") == 0
                && data_from_wad.sectors[sector_id_left].ceiling_texture.compare(0, 5, "F_SKY") == 0;

            if (!sky_on_both_sides && ceiling_height_right != ceiling_height_left) {  // ceilings are different height and not sky
                int16_t lower_ceiling_height = min(ceiling_height_right, ceiling_height_left);
                int16_t higher_ceiling_height = max(ceiling_height_right, ceiling_height_left);
                vector<int> rectangle_vertex_ids(4);
                glm::tvec3<int> triangle1, triangle2;

                // important to have the triangles face the right way, n.b. the '<' switched for '>' (no typo)
                const glm::tvec2<int16_t>& first_vertex = (ceiling_height_right > ceiling_height_left ? vertex1 : vertex2);
                const glm::tvec2<int16_t>& second_vertex = (ceiling_height_right > ceiling_height_left ? vertex2 : vertex1);

                rectangle_vertex_ids[0] =
                    map_geom_3D.get_or_create_id_for_vertex(glm::tvec3<int16_t> {first_vertex.x, first_vertex.y, higher_ceiling_height});
                rectangle_vertex_ids[1] =
                    map_geom_3D.get_or_create_id_for_vertex(glm::tvec3<int16_t> {first_vertex.x, first_vertex.y, lower_ceiling_height});
                rectangle_vertex_ids[2] =
                    map_geom_3D.get_or_create_id_for_vertex(glm::tvec3<int16_t> {second_vertex.x, second_vertex.y, lower_ceiling_height});
                rectangle_vertex_ids[3] =
                    map_geom_3D.get_or_create_id_for_vertex(glm::tvec3<int16_t> {second_vertex.x, second_vertex.y, higher_ceiling_height});

                rectangle_to_triangles(rectangle_vertex_ids, triangle1, triangle2);
                map_geom_3D.add_triangle(triangle1);
                map_geom_3D.add_triangle(triangle2);
            }
        }
    }

    // sector ceilings and floors
    for (int sector_id = 0; sector_id < data_from_wad.sectors.size(); sector_id++) {
        PT::Doubly_connected_edge_list_creation_helper edge_list_creation_helper;
        const bool is_sky = data_from_wad.sectors[sector_id].ceiling_texture.compare(0, 5, "F_SKY") == 0;
        for (int linedef_id = 0; linedef_id < data_from_wad.linedefs.size(); linedef_id++) {
            const Linedef& linedef = data_from_wad.linedefs[linedef_id];
            // check whether the same sector is on both sides of this linedef;
            // if yes, skip it, as it is redundant and breaks my code
            if (   linedef.sidedef_back != -1
                && data_from_wad.sidedefs[linedef.sidedef_front].sector == data_from_wad.sidedefs[linedef.sidedef_back].sector) {
                continue;
            }

            // in the wad data, the front edge is to the right (and the back one to the left),
            // whereas in the edge list, all edges have the face they belong to on their left;
            // therefore, the order of the vertices has to switched for the front, but not the back sidedef
            if (data_from_wad.sidedefs[linedef.sidedef_front].sector == sector_id) {
                // front edge
                edge_list_creation_helper.add_edge(data_from_wad.vertices[linedef.vertex2],
                                                   data_from_wad.vertices[linedef.vertex1]);
            }
            if (   linedef.sidedef_back != -1
                && data_from_wad.sidedefs[linedef.sidedef_back].sector == sector_id) {
                // back edge
                edge_list_creation_helper.add_edge(data_from_wad.vertices[linedef.vertex1],
                                                   data_from_wad.vertices[linedef.vertex2]);
            }
        }
        PT::Doubly_connected_edge_list edge_list(edge_list_creation_helper);
        const Sector& sector = data_from_wad.sectors[sector_id];
        edge_list.triangulate_and_add_to_geometry(map_geom_3D, sector.floor_height, sector.ceiling_height, is_sky);
    }

    return map_geom_3D;
}


/*
 * Splits the rectangle into two triangles.
 * Expects the rectangle to be planar and have 4 vertices in anti-clockwise ordering.
 */
void rectangle_to_triangles(const vector<int>& rectangle_vertex_ids, glm::tvec3<int>& triangle1, glm::tvec3<int>& triangle2) {
    assert(rectangle_vertex_ids.size() == 4 && "A rectangle should have 4 vertices!");

    triangle1.x = rectangle_vertex_ids[0];
    triangle1.y = rectangle_vertex_ids[1];
    triangle1.z = rectangle_vertex_ids[2];

    triangle2.x = rectangle_vertex_ids[2];
    triangle2.y = rectangle_vertex_ids[3];
    triangle2.z = rectangle_vertex_ids[0];
}













