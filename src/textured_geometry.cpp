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
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <glm/glm.hpp>
#include <iomanip>
#include <iostream>
#include <map>
#include <png++/png.hpp>
#include <stdexcept>
#include <string>
#include <utility>  // for std::pair
#include <vector>

#include "cmdline.h"
#include "extractor.h"
#include "polygon_triangulation.h"
#include "textured_geometry.h"
#include "textures.h"

using namespace std;
namespace PT = Polygon_Triangulation;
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
 * Returns the 0-based index for this duplicated geometric vertex.
 * Duplicates the vertex if it wasn't duplicated yet.
 *
 * This assumes that the vertex had been created normally using
 * get_or_create_id_for_vertex(...) before.
 *
 * Blender on Windows seems to have problems if the same three vertices form two triangles,
 * one Frontface and one Backface. (For some reason this problem didn't occur to me on Linux.)
 * The problem is that Blender only displays one of the two triangles,
 * which leads to a mess of geometry that becomes see-trough basically every other triangle.
 * Therefore, I add duplicated vertices that are identical to the actual vertices, but have a different ID,
 * and use those for the Backfaces (unless Backface generation is disabled, obviously).
 * Yes, this adds a lot of extra vertices, but I have no better idea.
 */
int Textured_geometry::get_or_create_duplicate_id_for_vertex(const glm::tvec3<int16_t>& vertex) {
    for (const auto& [duplicate_vertex, duplicate_ID] : duplicated_geom_vertices_cache) {
        if (duplicate_vertex == tuple<int16_t, int16_t, int16_t>(vertex.x, vertex.y, vertex.z)) {
            return duplicate_ID;
        }
    }

    // not duplicated yet -> duplicate and remember ID
    const int new_duplicated_ID = geometry_vertices.size();
    geometry_vertices.push_back(vertex);
    duplicated_geom_vertices_cache.insert({tuple<int16_t, int16_t, int16_t>(vertex.x, vertex.y, vertex.z), new_duplicated_ID});
    return new_duplicated_ID;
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

/*
 * Returns the 0-based index for this surface normal.
 * Creates the surface normal if it does not exist yet.
 */
int Textured_geometry::get_or_create_id_for_surface_normal(const glm::tvec3<int>& surface_normal) {
    auto it = find(surface_normals.begin(), surface_normals.end(), surface_normal);
    if (it == surface_normals.end()) { // doesn't exist -> add to list
        surface_normals.push_back(surface_normal);
        return surface_normals.size() - 1;
    }
    return std::distance(surface_normals.begin(), it);
}


/*
 * Converts the light level of a sector (0--255, darkest to brightest)
 * to the index on the COLORMAP (0--31, brightest to darkest [sic!]).
 *
 * Technically, DOOM's sector light levels use 2 Bytes,
 * but DOOM stays inside the range of 0--255.
 *
 * When calculating what color to show,
 * the light level is divided by 16 (integer division),
 * resulting in a range of 0--15.
 * Certain lighting modifications are then added,
 * like active gunfire (not part of this project),
 * but the range is clamped back to 0--15 afterwards.
 * As I understand it, this is then inverted
 * and darkened based on the distance to the player,
 * so that in the end, the range is 0--31,
 * brightest to darkest.
 * This is then used as an index for the COLORMAP.
 * Since this project does not have a "player",
 * there is no darkening based on player distance and
 * the range of indices returned by this function is 0--15.
 *
 * Note: I chose not to implement DOOM's "fake contrast".
 * In DOOM, walls that are parallel to the y axis are darkened by one index
 * (a.k.a by a light level of 16), whereas walls that are parallel
 * to the x axis are brightened by one index.
 * All other walls are unmodified by this.
 * The purpose of this "fake contrast" is to make the geometry
 * look less flat, despite only using ambient lighting.
 */
int Textured_geometry::convert_light_level_to_colormap_index(int16_t light_level) const{
    int colormap_index = light_level / 16;
    if (colormap_index < 0) {
        // this case shouldn't actually happen
        colormap_index = 0;
    }
    else if (colormap_index >= 16) {
        colormap_index = 15;
    }

    // invert, see explanation above
    return (15 - colormap_index);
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
 *
 * If replacing the buggy linedefs is suppressed
 * (cmdline.suppress_buggy_linedef_replacement is set to true),
 * this always returns false.
 */
bool Textured_geometry::is_sidedef_bugged(int sidedef_id) const {
    if (cmdline.suppress_buggy_linedef_replacement) {
        return false;
    }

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
 *
 * If replacing the buggy linedefs is suppressed
 * (cmdline.suppress_buggy_linedef_replacement is set to true),
 * this always throws a std::logic_error.
 */
const vector<pair<glm::tvec2<int16_t>, glm::tvec2<int16_t>>> Textured_geometry::get_corrected_edges_for_bugged_sidedef(int sidedef_id) const {
    if (cmdline.suppress_buggy_linedef_replacement) {
        throw std::logic_error("The replacement of buggy linedefs is suppressed!");
    }

    return corrected_edges.at(map_name).at(sidedef_id);
}


/*
 * Builds a 3D model of the walls, floors and ceilings as triangles, together with their textures.
 */
void Textured_geometry::extract_to_3D(const Map_geom_data& data_from_wad) {
    const int16_t bitmask_upper_unpegged = 0x0008;
    const int16_t bitmask_lower_unpegged = 0x0010;

    for (const Linedef linedef : data_from_wad.linedefs) {
        if (linedef.sidedef_back == -1) {  // one-sided
            const int16_t sector_id = data_from_wad.sidedefs[linedef.sidedef_front].sector;
            const int16_t floor_height = data_from_wad.sectors[sector_id].floor_height;
            const int16_t ceiling_height = data_from_wad.sectors[sector_id].ceiling_height;
            const string& texture_name = data_from_wad.sidedefs[linedef.sidedef_front].middle_texture;

            if (floor_height == ceiling_height) {
                // floor and ceiling at the same height -> no wall to draw
                continue;
            }

            if (texture_name.compare("") == 0 || texture_name.compare("-") == 0) {
                // empty texture on wall;
                // shouldn't happen, but just in case
                continue;
            }

            const Peg_type peg_type = (bitmask_lower_unpegged & linedef.flags) // if lower unpegged is set
                            ? Peg_type::BOTTOM_UP
                            : Peg_type::TOP_DOWN;
            const int16_t pegged_at_height = (peg_type == Peg_type::BOTTOM_UP)
                            ? floor_height
                            : ceiling_height;
            const int16_t horizontal_offset = data_from_wad.sidedefs[linedef.sidedef_front].horizontal_offset;
            const int16_t vertical_offset = data_from_wad.sidedefs[linedef.sidedef_front].vertical_offset;
            const int16_t light_level = data_from_wad.sectors[sector_id].light_level;
            const bool generate_backface = true;

            const glm::tvec2<int16_t>& vertex_left = data_from_wad.vertices[linedef.vertex1];
            const glm::tvec2<int16_t>& vertex_right = data_from_wad.vertices[linedef.vertex2];

            add_textured_wall(texture_name,
                              {glm::tvec3<int16_t> {vertex_left.x, vertex_left.y, ceiling_height},
                               glm::tvec3<int16_t> {vertex_left.x, vertex_left.y, floor_height},
                               glm::tvec3<int16_t> {vertex_right.x, vertex_right.y, floor_height},
                               glm::tvec3<int16_t> {vertex_right.x, vertex_right.y, ceiling_height}},
                              peg_type, pegged_at_height,
                              horizontal_offset, vertical_offset,
                              light_level, generate_backface);
        }
        else {  // two-sided
            const int16_t sector_id_right = data_from_wad.sidedefs[linedef.sidedef_front].sector;
            const int16_t sector_id_left = data_from_wad.sidedefs[linedef.sidedef_back].sector;

            const int16_t floor_height_right = data_from_wad.sectors[sector_id_right].floor_height;
            const int16_t ceiling_height_right = data_from_wad.sectors[sector_id_right].ceiling_height;
            const int16_t floor_height_left = data_from_wad.sectors[sector_id_left].floor_height;
            const int16_t ceiling_height_left = data_from_wad.sectors[sector_id_left].ceiling_height;

            const glm::tvec2<int16_t>& vertex1 = data_from_wad.vertices[linedef.vertex1];
            const glm::tvec2<int16_t>& vertex2 = data_from_wad.vertices[linedef.vertex2];

            int16_t lower_floor_height = min(floor_height_right, floor_height_left);
            int16_t higher_floor_height = max(floor_height_right, floor_height_left);
            int16_t lower_ceiling_height = min(ceiling_height_right, ceiling_height_left);
            int16_t higher_ceiling_height = max(ceiling_height_right, ceiling_height_left);

            if (floor_height_right != floor_height_left) {  // floors are different height
                // for facing the correct way and to avoid repeated checks
                const bool using_front_sidedef = floor_height_right < floor_height_left;
                const int16_t current_sidedef = using_front_sidedef ? linedef.sidedef_front : linedef.sidedef_back;

                const glm::tvec2<int16_t>& vertex_left = using_front_sidedef ? vertex1 : vertex2;
                const glm::tvec2<int16_t>& vertex_right = using_front_sidedef ? vertex2 : vertex1;
                const string& texture_name = data_from_wad.sidedefs[current_sidedef].lower_texture;

                if (texture_name.compare("") == 0 || texture_name.compare("-") == 0) {
                    // empty texture on connection between floors of different height;
                    // doesn't make sense, since you could see below the higher floor and into the nothingness below;
                    // control flow should never enter here, but just in case
                    /*no-op*/
                }
                else {
                    // for the floor connection, the peg type is always top down;
                    // the lower unpegged flag determines whether it is pegged
                    // at the higher floor or the ceiling of the side the texture is on
                    const Peg_type peg_type = Peg_type::TOP_DOWN;
                    const int16_t pegged_at_height = (bitmask_lower_unpegged & linedef.flags) // if lower unpegged is set
                                    ? (using_front_sidedef ? ceiling_height_right : ceiling_height_left)
                                    : higher_floor_height;
                    const int16_t horizontal_offset = data_from_wad.sidedefs[current_sidedef].horizontal_offset;
                    const int16_t vertical_offset = data_from_wad.sidedefs[current_sidedef].vertical_offset;
                    const int16_t light_level = using_front_sidedef
                                    ? data_from_wad.sectors[sector_id_right].light_level
                                    : data_from_wad.sectors[sector_id_left].light_level;
                    const bool generate_backface = true;

                    add_textured_wall(texture_name,
                                      {glm::tvec3<int16_t> {vertex_left.x, vertex_left.y, higher_floor_height},
                                       glm::tvec3<int16_t> {vertex_left.x, vertex_left.y, lower_floor_height},
                                       glm::tvec3<int16_t> {vertex_right.x, vertex_right.y, lower_floor_height},
                                       glm::tvec3<int16_t> {vertex_right.x, vertex_right.y, higher_floor_height}},
                                      peg_type, pegged_at_height,
                                      horizontal_offset, vertical_offset,
                                      light_level, generate_backface);
                }
            }

            const bool sky_on_both_sides =
                   data_from_wad.sectors[sector_id_right].ceiling_texture.compare(0, 5, "F_SKY") == 0
                && data_from_wad.sectors[sector_id_left].ceiling_texture.compare(0, 5, "F_SKY") == 0;

            if (!sky_on_both_sides && ceiling_height_right != ceiling_height_left) {  // ceilings are different height and not sky
                // for facing the correct way and to avoid repeated checks, n.b. the '<' switched for '>' (no typo)
                const bool using_front_sidedef = ceiling_height_right > ceiling_height_left;
                const int16_t current_sidedef = using_front_sidedef ? linedef.sidedef_front : linedef.sidedef_back;

                const glm::tvec2<int16_t>& vertex_left = using_front_sidedef ? vertex1 : vertex2;
                const glm::tvec2<int16_t>& vertex_right = using_front_sidedef ? vertex2 : vertex1;
                const string& texture_name = data_from_wad.sidedefs[current_sidedef].upper_texture;

                if (texture_name.compare("") == 0 || texture_name.compare("-") == 0) {
                    // empty texture on connection between ceilings of different height;
                    // only makes sense when both sides are sky,
                    // but then this block isn't called anyway;
                    // control flow should never enter here, but just in case
                    /*no-op*/
                }
                else {
                    const Peg_type peg_type = (bitmask_upper_unpegged & linedef.flags) // if upper unpegged is set
                                    ? Peg_type::TOP_DOWN
                                    : Peg_type::BOTTOM_UP;
                    const int16_t pegged_at_height = (peg_type == Peg_type::TOP_DOWN)
                                    ? higher_ceiling_height
                                    : lower_ceiling_height;
                    const int16_t horizontal_offset = data_from_wad.sidedefs[current_sidedef].horizontal_offset;
                    const int16_t vertical_offset = data_from_wad.sidedefs[current_sidedef].vertical_offset;
                    const int16_t light_level = using_front_sidedef
                                    ? data_from_wad.sectors[sector_id_right].light_level
                                    : data_from_wad.sectors[sector_id_left].light_level;
                    const bool generate_backface = true;

                    add_textured_wall(texture_name,
                                      {glm::tvec3<int16_t> {vertex_left.x, vertex_left.y, higher_ceiling_height},
                                       glm::tvec3<int16_t> {vertex_left.x, vertex_left.y, lower_ceiling_height},
                                       glm::tvec3<int16_t> {vertex_right.x, vertex_right.y, lower_ceiling_height},
                                       glm::tvec3<int16_t> {vertex_right.x, vertex_right.y, higher_ceiling_height}},
                                      peg_type, pegged_at_height,
                                      horizontal_offset, vertical_offset,
                                      light_level, generate_backface);
                }
            }

            // check if either of the middle parts has a texture,
            // e.g. because of being a one-way wall
            const string& texture_name_right = data_from_wad.sidedefs[linedef.sidedef_front].middle_texture;
            const string& texture_name_left = data_from_wad.sidedefs[linedef.sidedef_back].middle_texture;

            if (texture_name_right.compare("") != 0 && texture_name_right.compare("-") != 0) {
                const Peg_type peg_type = (bitmask_lower_unpegged & linedef.flags) // if lower unpegged is set
                                ? Peg_type::BOTTOM_UP
                                : Peg_type::TOP_DOWN;
                const int16_t pegged_at_height = (peg_type == Peg_type::BOTTOM_UP)
                                ? higher_floor_height
                                : lower_ceiling_height;
                const int16_t horizontal_offset = data_from_wad.sidedefs[linedef.sidedef_front].horizontal_offset;
                const int16_t vertical_offset = data_from_wad.sidedefs[linedef.sidedef_front].vertical_offset;
                const int16_t light_level = data_from_wad.sectors[sector_id_right].light_level;
                const bool generate_backface = false;

                add_textured_wall(texture_name_right,
                                  {glm::tvec3<int16_t> {vertex1.x, vertex1.y, lower_ceiling_height},
                                   glm::tvec3<int16_t> {vertex1.x, vertex1.y, higher_floor_height},
                                   glm::tvec3<int16_t> {vertex2.x, vertex2.y, higher_floor_height},
                                   glm::tvec3<int16_t> {vertex2.x, vertex2.y, lower_ceiling_height}},
                                  peg_type, pegged_at_height,
                                  horizontal_offset, vertical_offset,
                                  light_level, generate_backface);
            }

            if (texture_name_left.compare("") != 0 && texture_name_left.compare("-") != 0) {
                const Peg_type peg_type = (bitmask_lower_unpegged & linedef.flags) // if lower unpegged is set
                                ? Peg_type::BOTTOM_UP
                                : Peg_type::TOP_DOWN;
                const int16_t pegged_at_height = (peg_type == Peg_type::BOTTOM_UP)
                                ? higher_floor_height
                                : lower_ceiling_height;
                const int16_t horizontal_offset = data_from_wad.sidedefs[linedef.sidedef_back].horizontal_offset;
                const int16_t vertical_offset = data_from_wad.sidedefs[linedef.sidedef_back].vertical_offset;
                const int16_t light_level = data_from_wad.sectors[sector_id_left].light_level;
                const bool generate_backface = false;

                add_textured_wall(texture_name_left,
                                  {glm::tvec3<int16_t> {vertex2.x, vertex2.y, lower_ceiling_height},
                                   glm::tvec3<int16_t> {vertex2.x, vertex2.y, higher_floor_height},
                                   glm::tvec3<int16_t> {vertex1.x, vertex1.y, higher_floor_height},
                                   glm::tvec3<int16_t> {vertex1.x, vertex1.y, lower_ceiling_height}},
                                  peg_type, pegged_at_height,
                                  horizontal_offset, vertical_offset,
                                  light_level, generate_backface);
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
                if (is_sidedef_bugged(linedef.sidedef_front)) {
                    // bugged, use corrected version
                    const vector<pair<glm::tvec2<int16_t>, glm::tvec2<int16_t>>> corrected_edges =
                            get_corrected_edges_for_bugged_sidedef(linedef.sidedef_front);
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
                if (is_sidedef_bugged(linedef.sidedef_back)) {
                    // bugged, use corrected version
                    const vector<pair<glm::tvec2<int16_t>, glm::tvec2<int16_t>>> corrected_edges =
                            get_corrected_edges_for_bugged_sidedef(linedef.sidedef_back);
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
            add_textured_floor_or_ceiling(sector.floor_texture, floor_triangles, sector.light_level);
            if (!is_sky) {
                add_textured_floor_or_ceiling(sector.ceiling_texture, ceiling_triangles, sector.light_level);
            }
        }
    }
}


/*
 * Adds a rectangular wall section together with its texture and texture placement.
 *
 * The texture name is DOOM's name for the texture and up to 8 characters long.
 * It MUST NOT be empty or the "no texture" name (which is "-").
 * The vertices are already in 3D. Exactly 4 VERTICES have to be supplied in COUNTER-CLOCKWISE order
 * with the FIRST VERTEX in the UPPER LEFT corner when looking at the front side of the wall.
 * (Therefore the order is: upper left -> lower left -> lower right -> upper right.)
 * The pegging type defines whether the texture is pegged at the top and goes downwards
 * or pegged at the bottom and goes upwards.
 * The pegging height is the height that the texture is pegged at (before offsets).
 * The offsets are the horizontal and vertical offset of the texture (in Pixels), relative to its pegging position.
 * The light level is the light level of the sector the wall is in.
 * It is only used if cmdline.use_light_levels is true.
 * For outer walls, this function can generate the Backface geometry, as well.
 * However, since one-way walls and so-called portals with differing textures on either side exist,
 * this functionality is optional.
 * Also, if cmdline.generate_backfaces is false, no Backfaces are generated,
 * ignoring the parameter of this function.
 *
 * This function is only for walls.
 * For floors and ceilings, use add_textured_floor_or_ceiling(...).
 */
void Textured_geometry::add_textured_wall(string texture_name, const vector<glm::tvec3<int16_t>>& vertices,
                                          const Peg_type& peg_type, int16_t pegged_at_height,
                                          int16_t horizontal_offset, int16_t vertical_offset,
                                          int16_t light_level, bool generate_backface) {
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
    vector<int> geom_vertex_ids_front;
    geom_vertex_ids_front.reserve(4);
    for (const glm::tvec3<int16_t>& vertex : vertices) {
        geom_vertex_ids_front.emplace_back(get_or_create_id_for_vertex(vertex));
    }
    // front triangles
    geometry_triangles.emplace_back(geom_vertex_ids_front[0], geom_vertex_ids_front[1], geom_vertex_ids_front[2]);
    geometry_triangles.emplace_back(geom_vertex_ids_front[2], geom_vertex_ids_front[3], geom_vertex_ids_front[0]);
    // since the walls are always orthogonal to the x-y coordinate plane,
    // the cross product here always yields a vector that is parallel to that plane,
    // meaning its z component is always 0;
    // also vertices a->b->c->d are always counter-clockwise at this point,
    // as they are the Frontface triangle, and the rectangle they form is always planar,
    // which means that the surface normals are the same for both triangles
    // (excluding scaling that is);
    // x component of cross product [(b-a) cross (d-a)] equals (b-a).y * (d-a).z - (b-a).z * (d-a).y
    const int x_component =   (vertices[1].y - vertices[0].y) * (vertices[3].z - vertices[0].z)
                            - (vertices[1].z - vertices[0].z) * (vertices[3].y - vertices[0].y);
    // y component of cross product [(b-a) cross (d-a)] equals (b-a).z * (d-a).x - (b-a).x * (d-a).z
    const int y_component =   (vertices[1].z - vertices[0].z) * (vertices[3].x - vertices[0].x)
                            - (vertices[1].x - vertices[0].x) * (vertices[3].z - vertices[0].z);
    const glm::tvec3<int> normal_front = {x_component, y_component, 0};
    const int normal_ID_front = get_or_create_id_for_surface_normal(normal_front);
    // both triangles have the same normal
    triangle_to_surface_normal_ID.emplace_back(normal_ID_front);
    triangle_to_surface_normal_ID.emplace_back(normal_ID_front);
    if (cmdline.generate_backfaces && generate_backface) {
        // back triangles
        /*
         * In DOOM, the Backfaces of walls (not portals) and floors/ceilings actually don't exist.
         * However, DOOM also doesn't draw walls that you could see by looking past map boundaries
         * (e.g. if you could see another part of the map by looking out from an open air sector).
         * Since you can see the full geometry in the generated result of this project,
         * even past map boundaries, not generating the Backfaces of outer walls and floors/ceilings
         * would lead to being able to see *inside* other sectors in other areas of the map,
         * even if they're not open to the sky, at least in Blender with Backface Culling active.
         * (Backface Culling is needed to properly display one-way walls and such.)
         *
         * If your application doesn't support or doesn't use Backface Culling,
         * the generation of Backfaces can be switched off with '--no-backfaces',
         * which sets cmdline.generate_backfaces to false.
         */
        /*
         * Blender on Windows seems to have problems if the same three vertices form two triangles,
         * one Frontface and one Backface. (For some reason this problem didn't occur to me on Linux.)
         * The problem is that Blender only displays one of the two triangles,
         * which leads to a mess of geometry that becomes see-trough basically every other triangle.
         * Therefore, I add duplicated vertices that are identical to the actual vertices, but have a different ID,
         * and use those for the Backfaces (unless Backface generation is disabled, obviously).
         * Yes, this adds a lot of extra vertices, but I have no better idea.
         */
        vector<int> geom_vertex_ids_back;
        geom_vertex_ids_back.reserve(4);
        for (const glm::tvec3<int16_t>& vertex : vertices) {
            geom_vertex_ids_back.emplace_back(get_or_create_duplicate_id_for_vertex(vertex));
        }
        geometry_triangles.emplace_back(geom_vertex_ids_back[0], geom_vertex_ids_back[3], geom_vertex_ids_back[2]);
        geometry_triangles.emplace_back(geom_vertex_ids_back[2], geom_vertex_ids_back[1], geom_vertex_ids_back[0]);
        // the normal of the Backface is facing the opposite way than the Frontface normal for both triangles
        const int normal_ID_back = get_or_create_id_for_surface_normal(-normal_front);
        triangle_to_surface_normal_ID.emplace_back(normal_ID_back);
        triangle_to_surface_normal_ID.emplace_back(normal_ID_back);
    }


    // textures
    for (auto& c : texture_name) {
        // apparently there is (at least) one instance where
        // they accidentally wrote a texture name in lower case here
        // (but not in the texture definition)
        c = toupper(c);
    }
    const int colormap_index = convert_light_level_to_colormap_index(light_level);
    const fs::path filepath = texture_generator.location_assembled_textures /
            (texture_name
             + (cmdline.use_light_levels
                    ? "_colormap-" + to_string(colormap_index)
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
    group_triangles_by_texture[filepath].emplace_back(texture_triangles.size() - 1);
    texture_triangles.emplace_back(glm::tvec3<int> {texture_vertex_ids[2],
                                                    texture_vertex_ids[3],
                                                    texture_vertex_ids[0]},
                                   filepath);
    group_triangles_by_texture[filepath].emplace_back(texture_triangles.size() - 1);
    if (cmdline.generate_backfaces && generate_backface) {
        // back triangles
        texture_triangles.emplace_back(glm::tvec3<int> {texture_vertex_ids[0],
                                                        texture_vertex_ids[3],
                                                        texture_vertex_ids[2]},
                                       filepath);
        group_triangles_by_texture[filepath].emplace_back(texture_triangles.size() - 1);
        texture_triangles.emplace_back(glm::tvec3<int> {texture_vertex_ids[2],
                                                        texture_vertex_ids[1],
                                                        texture_vertex_ids[0]},
                                       filepath);
        group_triangles_by_texture[filepath].emplace_back(texture_triangles.size() - 1);
    }
}

/*
 * Adds a floor or ceiling together with its texture and texture placement.
 *
 * The texture name is DOOM's name for that texture and up to 8 characters long.
 * It MUST NOT be empty or the "no texture" name (which is "-").
 * The vertices of the triangles are already in 3D
 * (3 coordinates per vertex, 3 vertices per triangle).
 * The input triangles are only for the Frontfaces,
 * the Backfaces will be generated in this function,
 * unless cmdline.generate_backfaces is set to false.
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
        // front vertex IDs
        const int id_front_0 = get_or_create_id_for_vertex(triangle.x);
        const int id_front_1 = get_or_create_id_for_vertex(triangle.y);
        const int id_front_2 = get_or_create_id_for_vertex(triangle.z);
        // front triangle
        geometry_triangles.emplace_back(id_front_0, id_front_1, id_front_2);
        // since the floor and ceiling triangles are always parallel to the x-y coordinate plane,
        // the cross product here always yields a vector that is going straight up or straight down,
        // meaning a multiplicative of (0, 0, 1) [or (0, 0, -1) by using a negative coefficient, obviously];
        // therefore, I can just calculate whether the z component is positive or negative
        // and then use (0, 0, 1) or (0, 0, -1) to reduce the amount of different normals in the final output;
        // also, vertices a->b->c are always counter-clockwise at this point, as they are the Frontface triangle;
        // z component of cross product [(b-a) cross (c-a)] equals (b-a).x * (c-a).y - (b-a).y * (c-a).y
        const int z_component =   (triangle.y.x - triangle.x.x) * (triangle.z.y - triangle.x.y)
                                - (triangle.y.y - triangle.x.y) * (triangle.z.x - triangle.x.x);
        const glm::tvec3<int> normal_front = z_component > 0
                                    ? glm::tvec3<int>{0, 0,  1}
                                    : glm::tvec3<int>{0, 0, -1};
        triangle_to_surface_normal_ID.emplace_back(get_or_create_id_for_surface_normal(normal_front));
        /*
         * In DOOM, the Backfaces of walls (not portals) and floors/ceilings actually don't exist.
         * However, DOOM also doesn't draw walls that you could see by looking past map boundaries
         * (e.g. if you could see another part of the map by looking out from an open air sector).
         * Since you can see the full geometry in the generated result of this project,
         * even past map boundaries, not generating the Backfaces of outer walls and floors/ceilings
         * would lead to being able to see *inside* other sectors in other areas of the map,
         * even if they're not open to the sky, at least in Blender with Backface Culling active.
         * (Backface Culling is needed to properly display one-way walls and such.)
         *
         * If your application doesn't support or doesn't use Backface Culling,
         * the generation of Backfaces can be switched off with '--no-backfaces',
         * which sets cmdline.generate_backfaces to false.
         */
        /*
         * Blender on Windows seems to have problems if the same three vertices form two triangles,
         * one Frontface and one Backface. (For some reason this problem didn't occur to me on Linux.)
         * The problem is that Blender only displays one of the two triangles,
         * which leads to a mess of geometry that becomes see-trough basically every other triangle.
         * Therefore, I add duplicated vertices that are identical to the actual vertices, but have a different ID,
         * and use those for the Backfaces (unless Backface generation is disabled, obviously).
         * Yes, this adds a lot of extra vertices, but I have no better idea.
         */
        if (cmdline.generate_backfaces) {
            // back vertex IDs
            const int id_back_0 = get_or_create_duplicate_id_for_vertex(triangle.x);
            const int id_back_1 = get_or_create_duplicate_id_for_vertex(triangle.y);
            const int id_back_2 = get_or_create_duplicate_id_for_vertex(triangle.z);
            // back triangle
            geometry_triangles.emplace_back(id_back_2, id_back_1, id_back_0);
            // surface normal for Backface goes in the opposite direction of Frontface,
            // therefore switch '>' to '<'
            const glm::tvec3<int> normal_back = z_component < 0
                                        ? glm::tvec3<int>{0, 0,  1}
                                        : glm::tvec3<int>{0, 0, -1};
            triangle_to_surface_normal_ID.emplace_back(get_or_create_id_for_surface_normal(normal_back));
        }
    }


    // textures
    const int colormap_index = convert_light_level_to_colormap_index(light_level);
    const fs::path filepath = texture_generator.location_flats /
            (texture_name
             + (cmdline.use_light_levels
                    ? "_colormap-" + to_string(colormap_index)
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
        group_triangles_by_texture[filepath].emplace_back(texture_triangles.size() - 1);
        if (cmdline.generate_backfaces) {
            // back triangle
            texture_triangles.emplace_back(glm::tvec3<int> {texture_vertex_ID_2,
                                                            texture_vertex_ID_1,
                                                            texture_vertex_ID_0},
                                           filepath);
            group_triangles_by_texture[filepath].emplace_back(texture_triangles.size() - 1);
        }
    }
}


/*
 * Prints the debug info for this object,
 * which is assumed to just have been written to the files given in the parameters.
 */
void Textured_geometry::print_debug_info(const fs::path& filename_obj, const fs::path& filename_mtl) const {
    cout << "DEBUG(3): Wrote " << setw(4) << geometry_vertices.size() << " vertices"
         << ", " << setw(4) << texture_vertices.size() << " texture vertices"
         << ", " << setw(4) << surface_normals.size() << " surface normals"
         << " and " << setw(4) << texture_triangles.size() << " textured triangles"
         << ", using " << setw(3) << group_triangles_by_texture.size() << " different textures,"
         << " for map " << map_name << "\n";
    cout << "DEBUG(3):\t to files " << filename_obj << " and " << filename_mtl << "." << endl;
}


/*
 * Moves the geometry to the coordinate origin
 * by calculating the AABB and shifting the vertices
 * so that the center of the AABB is next to the origin.
 *
 * This uses integer division, so the actual center might be off by up to one unit per axis.
 */
void Textured_geometry::move_geometry_to_coordinate_origin() {
    glm::tvec3<int16_t> lowest  = {  0x7FFF,  0x7FFF,  0x7FFF };
    glm::tvec3<int16_t> highest = { -0x8000, -0x8000, -0x8000 };

    for (const glm::tvec3<int16_t>& vertex : geometry_vertices) {
        if (vertex.x < lowest.x) {
            lowest.x = vertex.x;
        }
        if (vertex.x > highest.x) {
            highest.x = vertex.x;
        }
        if (vertex.y < lowest.y) {
            lowest.y = vertex.y;
        }
        if (vertex.y > highest.y) {
            highest.y = vertex.y;
        }
        if (vertex.z < lowest.z) {
            lowest.z = vertex.z;
        }
        if (vertex.z > highest.z) {
            highest.z = vertex.z;
        }
    }

    const glm::tvec3<int16_t> AABB_center = (lowest + highest) / glm::tvec3<int16_t>{2, 2, 2};

    for (glm::tvec3<int16_t>& vertex : geometry_vertices) {
        vertex = vertex - AABB_center;
    }
}














