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

/*
 * The code in this file/header is my implementation after
 * Mark de Berg, Marc van Kreveld, Mark Overmars and Otfried Cheong (2008),
 * Computational Geometry (3rd ed.), Springer-Verlag, ISBN 978-3-540-77973-5,
 * Chapter 2.2 "The Doubly-Connected Edge List", pp. 29-33,
 * and Chapter 3 "Polygon Triangulation", pp. 45-61
 */

#include <cstdint>
#include <glm/glm.hpp>
#include <utility>  // for std::pair
#include <vector>

using std::vector, std::pair;
// so I can add debug stuff as a friend
namespace Debug {
    class Debug_functions;
}


// namespace PT = Polygon_Triangulation;
namespace Polygon_Triangulation {
    enum class Vertex_type {
        START,      // both neighboring vertices lie below and interior angle is less than 180°
        END,        // both neighboring vertices lie above and interior angle is less than 180°
        SPLIT,      // both neighboring vertices lie below and interior angle is greater than 180°
        MERGE,      // both neighboring vertices lie above and interior angle is greater than 180°
        REGULAR     // one neighbor lies above and one below
    };
    // since vertices with the same y coordinate are sorted to "above" or "below" by their x coordinate (same y + lower x = above),
    // no vertex can be exactly "even" with another unless they're the same vertex

    struct Vertex {
        int16_t x;                  // x coordinate
        int16_t y;                  // y coordinate
        int incident_edge = -1;     // one half-edge that has this vertex as origin; 0-based index (-1 if this vertex doesn't have any edges assigned yet)
        Vertex_type vertex_type;    // the type of vertex for partitioning the polygon into monotone pieces; set by Doubly_connected_edge_list::calculate_vertex_types()
    };

    struct Face {
        int outer_component = -1;       // one half-edge on the outer boundary of the face (-1 if non-existent); 0-based index
        vector<int> inner_components;   // one half-edge for each of the inner boundaries (holes); 0-based index
    };

    // half of an edge; always has a twin going in the inverse direction
    struct Half_edge {
        int origin;             // the start vertex of the half-edge; for the end vertex use the origin of the twin
        int twin;               // the twin edge going in the inverse direction
        int incident_face;      // the face to the left of this half-edge
        int next;               // the next half-edge when traversing the boundary of the incident face in counter-clockwise direction
        int previous;           // the previous half-edge when traversing the boundary of the incident face in counter-clockwise direction
        // all are 0-based indices
    };

    // forward declaration, because the compiler is being a little bitch
    class Doubly_connected_edge_list;
    // to help create the doubly connected edge list
    class Doubly_connected_edge_list_creation_helper {
    private:
        vector<Vertex> vertices;
        vector<Face> faces;
        vector<Half_edge> half_edges;

        // the ID for the face that we want to triangulate
        // will be set based on the direction of the edges in add_edge(...)
        // -1 if its boundary hasn't been completed yet
        int main_face = -1;

        int get_or_create_id_for_vertex(const glm::tvec2<int16_t>& vertex);
        bool is_same_component(int edge1_id, int edge2_id) const;
        void split_face(int fresh_half_edge_id);
        pair<bool, int> is_inside_AABB_of_face(const glm::tvec2<int16_t>& vertex, int face_id) const;
        bool is_inside_polygon_face(const glm::tvec2<int16_t>& vertex, int face_id, bool top_level = true) const;
        int get_face_id_for_vertex(const glm::tvec2<int16_t>& vertex, int next_face_to_check = 0) const;

        friend Polygon_Triangulation::Doubly_connected_edge_list;
        friend Debug::Debug_functions;
    public:
        Doubly_connected_edge_list_creation_helper() {
            // initially blank outer face
            faces.emplace_back();
        };
        void add_edge(const glm::tvec2<int16_t>& origin, const glm::tvec2<int16_t>& destination);
    };

    class Doubly_connected_edge_list {
    private:
        vector<Vertex> vertices;
        vector<Face> faces;
        vector<Half_edge> half_edges;

        // the IDs for the face(s) that we want to triangulate
        // might contain multiple IDs after splitting the polygon into monotone pieces
        vector<int> main_faces;

        void calculate_vertex_types();
        void add_edge(int origin_id, int destination_id);

        friend Debug::Debug_functions;
        const vector<int> get_main_faces() const { return main_faces; };
    public:
        Doubly_connected_edge_list(const Doubly_connected_edge_list_creation_helper& helper)
                : vertices(helper.vertices), faces(helper.faces), half_edges(helper.half_edges), main_faces{helper.main_face} {
            calculate_vertex_types();
        };
        const vector<Vertex>& get_all_vertices() const { return vertices; };
        const vector<Face>& get_all_faces() const { return faces; };
        const vector<Half_edge>& get_all_half_edges() const { return half_edges; };
        // void triangulate_and_add_result(Map_geom_3D& map_geom_3D); or something
    };
}
























