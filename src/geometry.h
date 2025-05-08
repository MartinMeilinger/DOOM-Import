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
#include <glm/glm.hpp>
#include <string>
#include <vector>

#include "extractor.h"

using std::string, std::vector;


class Map_geom_3D {
private:
    vector<glm::tvec3<int16_t>> vertices;   // the 3D vertices for the .obj file, not the originals from the .wad file
    vector<glm::tvec3<int>> triangles;      // triangles referring to 3 vertices each, 0-based indexing
public:
    string map_name;

    const int get_or_create_id_for_vertex(const glm::tvec3<int16_t>& vertex);
    void add_triangle(const glm::tvec3<int>& vertex_ids);
    const vector<glm::tvec3<int16_t>>& get_all_vertices() const;
    const vector<glm::tvec3<int>>& get_all_triangles() const;
};

const Map_geom_3D make_3D(const Map_geom_data& data_from_wad);
