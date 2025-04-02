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
#include <glm/glm.hpp>
#include <string>
#include <vector>

#include "extractor.h"
#include "geometry.h"

using namespace std;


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
const vector<glm::tvec3<int16_t>> Map_geom_3D::get_all_vertices() const {
    return vertices;
}

/*
 * Returns all triangles (0-based indexing on the vertices of this object).
 */
const vector<glm::tvec3<int>> Map_geom_3D::get_all_triangles() const {
    return triangles;
}


/*
 * TODO
 */
const Map_geom_3D make_3D(const Map_geom_data& data_from_wad) {
    return Map_geom_3D{}; // TODO
}













