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

#include <glm/glm.hpp>
#include <string>
#include <vector>

#include "extractor.h"
#include "geometry.h"

using namespace std;


/*
 * TODO
 */
const int Map_geom_3D::get_or_create_id_for_vertex(const glm::tvec3<int16_t>& vertex) {
    return 0; // TODO
}

/*
 * TODO
 */
void Map_geom_3D::add_triangle(const glm::tvec3<int>& vertex_ids) {
    // TODO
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













