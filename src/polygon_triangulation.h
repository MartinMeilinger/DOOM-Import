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

/*
 * The code in this file/header is my implementation after
 * Mark de Berg, Marc van Kreveld, Mark Overmars and Otfried Cheong (2008),
 * Computational Geometry (3rd ed.), Springer-Verlag, ISBN 978-3-540-77973-5,
 * Chapter 2.2 "The Doubly-Connected Edge List", pp. 29-33,
 * and Chapter 3 "Polygon Triangulation", pp. 45-61
 */

#include <cstdint>
#include <glm/glm.hpp>
#include <map>
#include <tuple>
#include <utility>  // for std::pair
#include <vector>

using std::vector, std::pair, std::tuple, std::map;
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

        // the types the vertex has for partitioning the polygon into monotone pieces,
        // together with the edge IDs the type counts for:
        // the first edge points away from the vertex and the second towards it,
        // meaning both are incident to the same main face;
        // set by Doubly_connected_edge_list::calculate_vertex_types()
        vector<tuple<Vertex_type, int, int>> vertex_types;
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

    class Doubly_connected_edge_list_util {
    protected:
        Doubly_connected_edge_list_util(vector<Vertex> vertices, vector<Face> faces, vector<Half_edge> half_edges, vector<int> main_faces)
                : vertices(vertices), faces(faces), half_edges(half_edges), main_faces(main_faces) {};

        vector<Vertex> vertices;
        vector<Face> faces;
        vector<Half_edge> half_edges;

        // the IDs of the faces that we want to triangulate;
        // will be set based on the direction of the edges in add_edge(...) when building the edge list
        // or when splitting the polygons into monotone pieces
        vector<int> main_faces;

        bool is_same_component(int edge1_id, int edge2_id) const;
        pair<bool, int> is_inside_AABB_of_face(const glm::tvec2<int16_t>& vertex, int face_id) const;
        bool is_inside_polygon_face(const glm::tvec2<int16_t>& vertex, int face_id, bool top_level = true) const;
        int find_nearest_edge(int vertex_id, int reference_vertex_id, bool counter_clockwise) const;
        // the other functions are not moved into the super class as they have distinct implementations;
        // I know that I could make them virtual and all,
        // but I think this way it's more visible that they represent two different stages of the process
        // and should not be used out of order or context
    };

    // forward declaration, because the compiler is being a little bitch
    class Doubly_connected_edge_list;
    // to help create the doubly connected edge list
    class Doubly_connected_edge_list_creation_helper : public Doubly_connected_edge_list_util {
    private:
        int get_or_create_id_for_vertex(const glm::tvec2<int16_t>& vertex);
        void split_face(int fresh_half_edge_id);
        int get_face_id_for_vertex(const glm::tvec2<int16_t>& vertex) const;

        friend Polygon_Triangulation::Doubly_connected_edge_list;
        friend Debug::Debug_functions;
    public:
        Doubly_connected_edge_list_creation_helper()
                : Doubly_connected_edge_list_util(vector<Vertex>{}, vector<Face>{}, vector<Half_edge>{}, vector<int>{}) {
            // initially blank outer face
            faces.emplace_back();
        };
        void add_edge(const glm::tvec2<int16_t>& origin, const glm::tvec2<int16_t>& destination);
    };

    // forward declaration for the compiler
    class Active_edges_store;

    class Doubly_connected_edge_list : public Doubly_connected_edge_list_util {
    private:
        void calculate_vertex_types();
        void split_face(int fresh_half_edge_id);
        void add_edge(int origin_id, int destination_id);
        void partition_into_monotone_pieces();
        void add_triangles_for_geometry(int floor_height, int ceiling_height,
                                        int last_popped_vertex, int popped_vertex, int vertices_of_face_i,
                                        bool vertex_is_from_left_chain,
                                        vector<glm::tvec3<glm::tvec3<int16_t>>>& floor_triangles,
                                        vector<glm::tvec3<glm::tvec3<int16_t>>>& ceiling_triangles);

        friend Debug::Debug_functions;
        friend Polygon_Triangulation::Active_edges_store;
        const vector<Vertex>& get_all_vertices() const { return vertices; };
        const vector<Face>& get_all_faces() const { return faces; };
        const vector<Half_edge>& get_all_half_edges() const { return half_edges; };
        const vector<int> get_main_faces() const { return main_faces; };
    public:
        Doubly_connected_edge_list(const Doubly_connected_edge_list_creation_helper& helper)
                : Doubly_connected_edge_list_util(helper.vertices, helper.faces, helper.half_edges, helper.main_faces) {
            calculate_vertex_types();
        };
        // pair<floor triangles, ceiling triangles>
        const pair<vector<glm::tvec3<glm::tvec3<int16_t>>>,
                   vector<glm::tvec3<glm::tvec3<int16_t>>>> triangulate(int floor_height, int ceiling_height);
    };

    // for keeping the active edges during the partitioning of the polygons into monotone pieces
    class Active_edges_store {
    private:
        // binary tree stored as list:
        // index 0 is root, index 1 is right successor of root, index 2 is left succ. of root
        // index 3 is right succ. of right succ. of root, etc...
        vector<int> active_edge_ids;
        map<int, int> edge_to_helper;
        const Doubly_connected_edge_list& edge_list;

        pair<int, int> get_index(int vertex_id, int excluded_vertex_id = -1) const;
        pair<int, int> get_index_and_allocate(int vertex_id, int excluded_vertex_id = -1);
        void move_node_with_children(int source, int destination);
    public:
        Active_edges_store(const Doubly_connected_edge_list& doubly_connected_edge_list)
                : edge_list(doubly_connected_edge_list) {};

        void activate_edge(int edge_id);
        int get_edge_to_the_left(int vertex_id) const;
        void deactivate_edge(int edge_id);

        void set_helper(int edge_id, int vertex_id);
        int get_helper(int edge_id) const;  // get help... er
    };
}
























