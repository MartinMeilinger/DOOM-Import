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

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <glm/glm.hpp>
#include <map>
#include <string>
#include <utility>  // for std::pair
#include <vector>

#include "extractor.h"
#include "geometry.h"
#include "polygon_triangulation.h"

using namespace std;
namespace PT = Polygon_Triangulation;

// "private" functions
bool is_sidedef_bugged(const string& map_name, int sidedef_id);
const vector<pair<glm::tvec2<int16_t>, glm::tvec2<int16_t>>> get_corrected_edges_for_bugged_sidedef(const string& map_name, int sidedef_id);
void rectangle_to_triangles(const vector<int>& rectangle_vertex_ids, glm::tvec3<int>& triangle1, glm::tvec3<int>& triangle2);


/*
 * Returns the 0-based index for this vertex.
 * Creates the vertex if it does not exist yet.
 */
int Map_geom_3D::get_or_create_id_for_vertex(const glm::tvec3<int16_t>& vertex) {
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
 * Creates a 3D model of the walls, floors and ceilings as triangles.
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
    for (int sector_id = 0, len = data_from_wad.sectors.size(); sector_id < len; sector_id++) {
        PT::Doubly_connected_edge_list_creation_helper edge_list_creation_helper;
        const bool is_sky = data_from_wad.sectors[sector_id].ceiling_texture.compare(0, 5, "F_SKY") == 0;
        int number_of_edges_in_sector = 0;
        for (int linedef_id = 0, len = data_from_wad.linedefs.size(); linedef_id < len; linedef_id++) {
            const Linedef& linedef = data_from_wad.linedefs[linedef_id];
            // check whether the same sector is on both sides of this linedef;
            // if yes, skip it, as it is redundant and breaks my code
            if (   linedef.sidedef_back != -1
                && data_from_wad.sidedefs[linedef.sidedef_front].sector == data_from_wad.sidedefs[linedef.sidedef_back].sector) {
                continue;
            }

            // in the wad data, the front edge is to the right (and the back one to the left),
            // whereas in the edge list, all edges have the face they belong to on their left;
            // therefore, the order of the vertices has to be switched for the front, but not the back sidedef;
            // there are some bugged linedefs/sidedefs in the WAD data, they need to be replaced/added/removed
            if (data_from_wad.sidedefs[linedef.sidedef_front].sector == sector_id) {
                // front edge
                if (is_sidedef_bugged(data_from_wad.map_name, linedef.sidedef_front)) {
                    // bugged, use corrected version
                    const vector<pair<glm::tvec2<int16_t>, glm::tvec2<int16_t>>> corrected_edges =
                            get_corrected_edges_for_bugged_sidedef(data_from_wad.map_name, linedef.sidedef_front);
                    for (const auto& edge : corrected_edges) {
                        edge_list_creation_helper.add_edge(edge.first, edge.second);
                        number_of_edges_in_sector++;
                    }
                }
                else {
                    // not bugged, use regular
                    edge_list_creation_helper.add_edge(data_from_wad.vertices[linedef.vertex2],
                                                       data_from_wad.vertices[linedef.vertex1]);
                    number_of_edges_in_sector++;
                }
            }
            if (   linedef.sidedef_back != -1
                && data_from_wad.sidedefs[linedef.sidedef_back].sector == sector_id) {
                // back edge
                if (is_sidedef_bugged(data_from_wad.map_name, linedef.sidedef_back)) {
                    // bugged, use corrected version
                    const vector<pair<glm::tvec2<int16_t>, glm::tvec2<int16_t>>> corrected_edges =
                            get_corrected_edges_for_bugged_sidedef(data_from_wad.map_name, linedef.sidedef_back);
                    for (const auto& edge : corrected_edges) {
                        edge_list_creation_helper.add_edge(edge.first, edge.second);
                        number_of_edges_in_sector++;
                    }
                }
                else {
                    // not bugged, use regular
                    edge_list_creation_helper.add_edge(data_from_wad.vertices[linedef.vertex1],
                                                       data_from_wad.vertices[linedef.vertex2]);
                    number_of_edges_in_sector++;
                }
            }
        }
        if (number_of_edges_in_sector > 2) {
            // there are sectors (for example E3M2, sector 21) that contain only one or two lines;
            // in the cases that I'm aware of, it is a bug where accidentally a new sector was used
            // and these lines should be in the previous or following sector (handled via the bugged sidedefs)
            PT::Doubly_connected_edge_list edge_list(edge_list_creation_helper);
            const Sector& sector = data_from_wad.sectors[sector_id];
            const auto [floor_triangles, ceiling_triangles] =
                    edge_list.triangulate(sector.floor_height, sector.ceiling_height);
            for (const glm::tvec3<glm::tvec3<int16_t>>& triangle : floor_triangles) {
                const glm::tvec3<int> triangle_as_IDs =
                        {map_geom_3D.get_or_create_id_for_vertex(triangle.x),
                         map_geom_3D.get_or_create_id_for_vertex(triangle.y),
                         map_geom_3D.get_or_create_id_for_vertex(triangle.z)};
                map_geom_3D.add_triangle(triangle_as_IDs);
            }
            if (!is_sky) {
                for (const glm::tvec3<glm::tvec3<int16_t>>& triangle : ceiling_triangles) {
                    const glm::tvec3<int> triangle_as_IDs =
                            {map_geom_3D.get_or_create_id_for_vertex(triangle.x),
                             map_geom_3D.get_or_create_id_for_vertex(triangle.y),
                             map_geom_3D.get_or_create_id_for_vertex(triangle.z)};
                    map_geom_3D.add_triangle(triangle_as_IDs);
                }
            }
        }
    }

    return map_geom_3D;
}

namespace Global_variables_bugged_sidedefs {
    const map<string, vector<int>> bugged_sidedefs{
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

    // map<map_name, map<sidedef_id, vector<corrected_edge_vertex_positions>>>
    const map<string, map<int, vector<pair<glm::tvec2<int16_t>, glm::tvec2<int16_t>>>>> corrected_edges{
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
}

/*
 * Returns whether the given sidedef of the given map is bugged in the WAD file.
 * If so, use get_corrected_edges_for_bugged_sidedef(...) with that sidedef to get the corrected version.
 */
bool is_sidedef_bugged(const string& map_name, int sidedef_id) {
    const map<string, vector<int>>& bugged_sidedefs = Global_variables_bugged_sidedefs::bugged_sidedefs;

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
const vector<pair<glm::tvec2<int16_t>, glm::tvec2<int16_t>>> get_corrected_edges_for_bugged_sidedef(const string& map_name, int sidedef_id) {
    // map<map_name, map<sidedef_id, vector<corrected_edge_vertex_positions>>>
    const map<string, map<int, vector<pair<glm::tvec2<int16_t>, glm::tvec2<int16_t>>>>>& corrected_edges
        = Global_variables_bugged_sidedefs::corrected_edges;

    return corrected_edges.at(map_name).at(sidedef_id);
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













