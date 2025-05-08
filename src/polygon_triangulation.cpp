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

/*
 * The code in this file/header is my implementation after
 * Mark de Berg, Marc van Kreveld, Mark Overmars and Otfried Cheong (2008),
 * Computational Geometry (3rd ed.), Springer-Verlag, ISBN 978-3-540-77973-5,
 * Chapter 2.2 "The Doubly-Connected Edge List", pp. 29-33,
 * and Chapter 3 "Polygon Triangulation", pp. 45-61
 */

#include <algorithm>
#include <cstdint>
#include <glm/glm.hpp>
#include <vector>

#include "polygon_triangulation.h"

using namespace std;


namespace Polygon_Triangulation {

    /*
     * Private member function for internal use.
     * Returns the 0-based index for this vertex.
     * Creates the vertex if it does not exist yet.
     */
    int Doubly_connected_edge_list_creation_helper::get_or_create_id_for_vertex(const glm::tvec2<int16_t>& vertex) {
        auto it = find_if(vertices.begin(), vertices.end(), [&vertex] (const Vertex& other) {
            return vertex.x == other.x && vertex.y == other.y;
        });
        if (it == vertices.end()) {  // doesn't exist -> add to list
            Vertex& temp = vertices.emplace_back();
            temp.x = vertex.x;
            temp.y = vertex.y;
            return vertices.size() - 1;
        }
        return std::distance(vertices.begin(), it);
    }

    /*
     * Returns whether two half-edges are part of the same edge chain.
     * If the edge chain is closed, the inner and outer half-edge chains
     * are considered separate components.
     * However, according to the assumptions for this class (see add_edge(...)),
     * this method will only be called in situations where this is not the case,
     * or where this behavior is intentional/acceptable.
     */
    bool Doubly_connected_edge_list_creation_helper::is_same_component(int edge1_id, int edge2_id) {
        if (edge1_id == edge2_id)
            return true;
        if (edge1_id == -1 || edge2_id == -1) {
            return false;
        }
        int next_edge = half_edges[edge1_id].next;
        while (next_edge != edge1_id) {
            if (next_edge == edge2_id)
                return true;
            next_edge = half_edges[next_edge].next;
        }
        // looped back to itself without finding edge2 in the chain
        return false;
    }

    /*
     * Creates a new Face and splits it off.
     * Assumes that the edge chain is closed
     * (a.k.a. next and previous have been updated on all relevant edges)
     * and the main face is to the left of the supplied edge
     * (whether it's already completed or not).
     */
    void Doubly_connected_edge_list_creation_helper::split_face(int fresh_half_edge_id) {
        const int new_face_id = faces.size();
        Face& new_face = faces.emplace_back();

        // set incident face of the two new half edges to the outer face;
        // whichever half edge happens to be on the inside of the new face
        // will be updated to the correct value further down
        const int outer_face_id = half_edges[half_edges[fresh_half_edge_id].next].incident_face;
        half_edges[fresh_half_edge_id].incident_face = outer_face_id;
        half_edges[half_edges[fresh_half_edge_id].twin].incident_face = outer_face_id;

        // search the bottom/bottom-left vertex
        // doesn't matter whether we go along the inner or outer
        // half-edge chain, as both visit all vertices
        int bottom_left_vertex_id = half_edges[fresh_half_edge_id].origin;
        glm::tvec2<int16_t> bottom_left_vertex_position =
                glm::tvec2<int16_t>{vertices[bottom_left_vertex_id].x, vertices[bottom_left_vertex_id].y};
        int next_edge = half_edges[fresh_half_edge_id].next;
        while (next_edge != fresh_half_edge_id) {
            const int next_vertex_id = half_edges[next_edge].origin;
            if (      vertices[next_vertex_id].y <  bottom_left_vertex_position.y
                  || (vertices[next_vertex_id].y == bottom_left_vertex_position.y && vertices[next_vertex_id].x < bottom_left_vertex_position.x)) {
                bottom_left_vertex_id = next_vertex_id;
                bottom_left_vertex_position = glm::tvec2<int16_t>{vertices[bottom_left_vertex_id].x, vertices[bottom_left_vertex_id].y};
            }
            next_edge = half_edges[next_edge].next;
        }

        // now every vertex is either higher or directly to the right of the found vertex (a),
        // including its two neighbors (b and c), meaning the face can also only be above (or directly right);
        // the incident edge of the bottom-left vertex obviously points to one of its neighbors (a->b);
        // due to having a half-edge (a->b) and the second neighbor (c), we can compute whether the second neighbor (c)
        // and consequently the face is left or right of that half-edge (a->b);
        // if its to the left, the face is incident to the half-edge (a->b),
        // else the face is incident to the twin of the half-edge (meaning a<-b)
        const glm::tvec2<int16_t>& a = bottom_left_vertex_position;
        const int b_id = half_edges[half_edges[vertices[bottom_left_vertex_id].incident_edge].twin].origin;
        const glm::tvec2<int16_t> b = glm::tvec2<int16_t>{vertices[b_id].x, vertices[b_id].y};
        const int c_id = half_edges[half_edges[vertices[bottom_left_vertex_id].incident_edge].previous].origin;
        const glm::tvec2<int16_t> c = glm::tvec2<int16_t>{vertices[c_id].x, vertices[c_id].y};
        // using cross product
        const bool face_is_left_of_edge = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0;
        const int edge_id_the_face_is_incident_to = face_is_left_of_edge
                ? vertices[bottom_left_vertex_id].incident_edge
                : half_edges[vertices[bottom_left_vertex_id].incident_edge].twin;

        new_face.outer_component = edge_id_the_face_is_incident_to;

        // set incident face of the edge chain
        next_edge = edge_id_the_face_is_incident_to;
        do {
            half_edges[next_edge].incident_face = new_face_id;
            next_edge = half_edges[next_edge].next;
        } while (next_edge != edge_id_the_face_is_incident_to);

        // check if the boundary of the main face has been completed by this
        if (is_same_component(edge_id_the_face_is_incident_to, fresh_half_edge_id)) {
            // both half-edges are on the inside, the new face is the main face
            main_face = new_face_id;
            // the inner components of the outer face move into the inner (main) face,
            // *except* the now closed edge chain
            vector<int>& outer_face_inner_components = faces[outer_face_id].inner_components;
            for (const int component : outer_face_inner_components) {
                // neither part of the outer nor inner edge chain
                if (     !is_same_component(component, edge_id_the_face_is_incident_to)
                      && !is_same_component(component, half_edges[edge_id_the_face_is_incident_to].twin)) {
                    new_face.inner_components.push_back(component);
                }
            }
            outer_face_inner_components.clear();
            outer_face_inner_components.push_back(half_edges[edge_id_the_face_is_incident_to].twin);
            // update the incident face indices of the inner components of the main face
            for (const int component : new_face.inner_components) {
                // all references to the outer face now need to be redirected to the main face;
                // component either refers to an unclosed edge chain, where we need to change all incident faces,
                // or a closed edge chain, where only the outer part has changed faces;
                // so, if the incident face of component isn't the outer face, we take its twin to be on the outside again
                const int start_edge = (half_edges[component].incident_face != outer_face_id)
                                        ? half_edges[component].twin
                                        : component;
                next_edge = start_edge;
                do {
                    half_edges[next_edge].incident_face = main_face;
                    next_edge = half_edges[next_edge].next;
                } while (next_edge != start_edge);
            }
        }
        else {
            // the new face is a hole of the main face (which might not yet be completed)
            // as per the assumptions, the inner components of the outer (main) face
            // stay in the outer face, including the now closed edge chain
            /*no-op*/
        }
    }

    /*
     * Adds the edge as twin half-edges.
     *
     * IMPORTANT ASSUMPTIONS:
     * 1) There is only EXACTLY ONE POLYGON to be triangulated.
     * 2) The polygon to be triangulated must be a CONNECTED FACE, but may contain holes.
     * 3) NO EDGES CROSS each other.
     * 4) The FACE of the polygon to be triangulated is located
     *     ON THE LEFT of the half-edge going from origin to destination.
     */
    void Doubly_connected_edge_list_creation_helper::add_edge(const glm::tvec2<int16_t>& origin, const glm::tvec2<int16_t>& destination) {
        const int origin_id = get_or_create_id_for_vertex(origin);
        const int destination_id = get_or_create_id_for_vertex(destination);

        const int next_edge_index = half_edges.size();
        /*
        I originally made the mistake of using this:

        Half_edge& edge1 = half_edges.emplace_back();
        Half_edge& edge2 = half_edges.emplace_back();

        However, if the vector re-allocates memory for the second half edge, it invalidates any prior references.
        This lead to the unhelpful error "malloc(): unaligned tcache chunk detected",
        but only *much* later in the program.
        Goddamn, that error took me a while to find.
        */
        half_edges.emplace_back();
        Half_edge& edge2 = half_edges.emplace_back();
        Half_edge& edge1 = half_edges[next_edge_index];
        edge1.origin = origin_id;
        edge2.origin = destination_id;
        edge1.twin = next_edge_index + 1;
        edge2.twin = next_edge_index;

        const int origin_incident_edge_id = vertices[origin_id].incident_edge;
        const int destination_incident_edge_id = vertices[destination_id].incident_edge;

        // since the main face has to be connected, both vertices have either no connection (freshly created), or
        // one or both of them have exactly one outgoing and one incoming half-edge
        // (at the point just before adding this new edge)
        if (origin_incident_edge_id == -1 && destination_incident_edge_id == -1) {
            // no connection to any other edge, therefore this edge
            // has to be inside the main face if its boundary is complete,
            // or inside the outer face, otherwise
            if (main_face != -1) {  // boundary of main polygon already completed, edge has to belong to a hole
                edge1.incident_face = main_face;
                edge2.incident_face = main_face;
                faces[main_face].inner_components.emplace_back(next_edge_index);
            }
            else {  // the boundary of the main polygon isn't completed yet
                edge1.incident_face = 0;
                edge2.incident_face = 0;
                faces[0].inner_components.emplace_back(next_edge_index);
            }
        }
        else if (origin_incident_edge_id == -1 || destination_incident_edge_id == -1) {
            // exactly one vertex is connected, so this edge is
            // inside the same face as the connected vertex;
            // the edge chain is also already contained in the appropriate inner_components vector
            const int connected_vertex_id = origin_incident_edge_id != -1
                                            ? origin_id
                                            : destination_id;
            const int incident_face = half_edges[vertices[connected_vertex_id].incident_edge].incident_face;
            edge1.incident_face = incident_face;
            edge2.incident_face = incident_face;
        }
        else {
            // connected on both sides
            if (is_same_component(origin_incident_edge_id, destination_incident_edge_id)) {
                // same component
                // -> closing an edge chain and splitting a face

                // to be able to split a face, the edge chain has to be closed
                // but this can't be done beforehand, because of the connected component check
                // therefore, the edge chain has to be closed right here,
                // even tough (for the other cases) the next and previous references are updated
                // at the end of this function
                // and thus in this case will be updated twice
                // (but both times to the same value)
                Half_edge& origin_incident_edge = half_edges[origin_incident_edge_id];
                edge2.next = origin_incident_edge_id;
                edge1.previous = origin_incident_edge.twin;
                origin_incident_edge.previous = next_edge_index + 1;
                half_edges[origin_incident_edge.twin].next = next_edge_index;

                Half_edge& destination_incident_edge = half_edges[destination_incident_edge_id];
                edge1.next = destination_incident_edge_id;
                edge2.previous = destination_incident_edge.twin;
                destination_incident_edge.previous = next_edge_index;
                half_edges[destination_incident_edge.twin].next = next_edge_index + 1;


                split_face(next_edge_index);
            }
            else {
                // not the same component
                // -> connecting two components, but not splitting any faces
                // according to the assumptions, both components have to be inside the same face
                const int incident_face = half_edges[origin_incident_edge_id].incident_face;
                edge1.incident_face = incident_face;
                edge2.incident_face = incident_face;
                // only keep one reference to the now connected component
                // by removing the reference to one of the previously separate components
                vector<int>& incident_face_inner_components = faces[incident_face].inner_components;
                for (vector<int>::iterator it  = incident_face_inner_components.begin();
                                           it != incident_face_inner_components.end();
                                           it++) {
                    if (is_same_component(*it, origin_incident_edge_id)) {
                        incident_face_inner_components.erase(it);
                        break;
                    }
                }
            }
        }

        // update next and previous references for the origin and destination vertices' edges
        if (origin_incident_edge_id == -1) {
            edge2.next = edge2.twin;
            edge1.previous = edge1.twin;
            vertices[origin_id].incident_edge = next_edge_index;
        }
        else {
            Half_edge& origin_incident_edge = half_edges[origin_incident_edge_id];
            edge2.next = origin_incident_edge_id;
            edge1.previous = origin_incident_edge.twin;
            origin_incident_edge.previous = next_edge_index + 1;
            half_edges[origin_incident_edge.twin].next = next_edge_index;
        }

        if (destination_incident_edge_id == -1) {
            edge1.next = edge1.twin;
            edge2.previous = edge2.twin;
            vertices[destination_id].incident_edge = next_edge_index + 1;
        }
        else {
            Half_edge& destination_incident_edge = half_edges[destination_incident_edge_id];
            edge1.next = destination_incident_edge_id;
            edge2.previous = destination_incident_edge.twin;
            destination_incident_edge.previous = next_edge_index;
            half_edges[destination_incident_edge.twin].next = next_edge_index + 1;
        }
    }

    /*
     * TODO
     */
    void Doubly_connected_edge_list::calculate_vertex_types() {
        // TODO
    }

    /*
     * TODO
     */
    void Doubly_connected_edge_list::add_edge(int origin_id, int destination_id) {
        // TODO
    }

}






















