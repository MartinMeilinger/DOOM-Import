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
#include <cassert>
#include <cstdint>
#include <deque>
#include <glm/glm.hpp>
#include <iostream>
#include <tuple>
#include <utility>  // for std::pair
#include <vector>

#include "polygon_triangulation.h"

using namespace std;


namespace Polygon_Triangulation {

    /*
     * Returns whether two half-edges are part of the same edge chain.
     * If the edge chain is closed, the inner and outer half-edge chains
     * are considered separate components.
     */
    bool Doubly_connected_edge_list_util::is_same_component(int edge1_id, int edge2_id) const {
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
     * Checks whether the given vertex is inside the AABB of the face with the given id.
     * Returns a pair of whether the vertex is inside the AABB and the lowest x coordinate of the face.
     */
    pair<bool, int> Doubly_connected_edge_list_util::is_inside_AABB_of_face(const glm::tvec2<int16_t>& vertex, int face_id) const {
        int x_min = INT_MAX;
        int x_max = INT_MIN;
        int y_min = INT_MAX;
        int y_max = INT_MIN;
        const int start_edge = faces[face_id].outer_component;
        int next_edge = start_edge;
        do {
            const Vertex& temp_vert = vertices[half_edges[next_edge].origin];
            x_min = min((int) temp_vert.x, x_min);
            x_max = max((int) temp_vert.x, x_max);
            y_min = min((int) temp_vert.y, y_min);
            y_max = max((int) temp_vert.y, y_max);
            next_edge = half_edges[next_edge].next;
        } while (next_edge != start_edge);

        bool is_inside = vertex.x >= x_min && vertex.x <= x_max && vertex.y >= y_min && vertex.y <= y_max;
        return {is_inside, x_min};
    }

    /*
     * Returns whether the given vertex is inside the face with the given id.
     * If the vertex is inside a HOLE within the face (or a hole of the hole, etc), it is considered OUTSIDE the face.
     * Since this function recursively calls itself to check the holes, but doesn't want to check the holes for holes,
     * we have to keep track whether we're in the top-level call or a sub-call of it.
     */
    bool Doubly_connected_edge_list_util::is_inside_polygon_face(const glm::tvec2<int16_t>& vertex, int face_id, bool top_level) const {
        // early return is possible if the vertex is guaranteed to be outside the face,
        // but if it seems to be inside, we have to check whether it's inside a hole
        // (done at end of method)
        bool result = false;

        // everything is inside a face without an outer boundary, unless it's inside a hole
        if (faces[face_id].outer_component == -1) {
            result = true;
        }
        else {
            // AABB test for early out
            auto [is_inside_AABB, x_min] = is_inside_AABB_of_face(vertex, face_id);
            if (!is_inside_AABB) {
                return false;
            }

            // ray cast from outside the polygon to the vertex in question:
            // if an even number of edges are crossed, the vertex is outside,
            // else it's inside
            // special attention has to be put on cases where a vertex itself is intersected,
            // because the ray doesn't intersect the boundary twice there
            // (it might also not intersect the boundary at all in that point if
            // it only touches a point, but stays inside/outside the polygon)
            bool is_inside = false;
            const glm::tvec2<int> start_point = {x_min - 1, vertex.y}; // point outside the polygon
            // ray in linear equation standard form: a*x + b*y + c = 0
            // see: https://en.wikipedia.org/wiki/Linear_equation#Two-point_form
            const int ray_a = start_point.y - vertex.y;  // yes, that's always 0 here in this case
            const int ray_b = vertex.x - start_point.x;  // (the order is no typo)
            const int ray_c = start_point.x * vertex.y - vertex.x * start_point.y;
            const int start_edge = faces[face_id].outer_component;
            int next_edge = start_edge;
            do {
                // insert both points of the edge;
                // if they have the same sign, they're on the same side of the ray
                // and therefore can't intersect the ray;
                // since checking for a direct hit on a vertex is done on the origin vertex,
                // the destination vertex will be ignored to not check it twice (hence <= and >=)
                const Vertex& origin = vertices[half_edges[next_edge].origin];
                const Vertex& destination = vertices[half_edges[half_edges[next_edge].twin].origin];
                const int sign_origin = ray_a * origin.x + ray_b * origin.y + ray_c;
                const int sign_destination = ray_a * destination.x + ray_b * destination.y + ray_c;
                if (   (sign_origin  < 0 && sign_destination <= 0)
                    || (sign_origin  > 0 && sign_destination >= 0)     // doesn't intersect the edge
                    || (sign_origin == 0 && sign_destination == 0)) {  // or is collinear (and penetration check goes to origin on another edge)
                    next_edge = half_edges[next_edge].next;
                    continue;  // no penetration
                }

                // now do the same with the edge as a ray and the search ray as a vector,
                // because we don't want to count intersections that happen after
                // the point (that may or may not be inside the polygon) is hit
                const int edge_ray_a = origin.y - destination.y;
                const int edge_ray_b = destination.x - origin.x;
                const int edge_ray_c = origin.x * destination.y - destination.x * origin.y;
                const int sign_start_point = edge_ray_a * start_point.x + edge_ray_b * start_point.y + edge_ray_c;
                const int sign_vertex = edge_ray_a * vertex.x + edge_ray_b * vertex.y + edge_ray_c;
                if (   (sign_start_point < 0 && sign_vertex < 0)
                    || (sign_start_point > 0 && sign_vertex > 0)) {  // collinearity checked above already
                    next_edge = half_edges[next_edge].next;
                    continue;  // no penetration
                }

                // now we have to have exactly one intersection:
                // - some part of the edge (excluding the destination vertex) has to be on the search ray
                // - some part of the vector for the search ray has to be on the ray created from the edge
                // - they are not collinear
                // -> exactly one intersection
                // the only special case remaining is a direct intersection with the origin vertex
                if (sign_origin == 0) {
                    // direct hit on the origin vertex
                    // if the destination vertex (which we know is not on the ray at this point)
                    // and the first vertex that's not on the ray anymore in the other direction
                    // are both on the same side of the ray, the polygon border is only touched,
                    // but not penetrated, else it is penetrated
                    int previous_edge = half_edges[next_edge].previous;
                    int sign_first_vertex_not_on_ray = 0;
                    do {
                        const Vertex& previous_vertex = vertices[half_edges[previous_edge].origin];
                        sign_first_vertex_not_on_ray = ray_a * previous_vertex.x + ray_b * previous_vertex.y + ray_c;
                        previous_edge = half_edges[previous_edge].previous;
                    } while (sign_first_vertex_not_on_ray == 0);
                    if (   (sign_destination < 0 && sign_first_vertex_not_on_ray < 0)
                        || (sign_destination > 0 && sign_first_vertex_not_on_ray > 0)) {
                        // polygon border touched, but not penetrated
                        /* no-op */
                    }
                    else {
                        // polygon border penetrated
                        is_inside = !is_inside;
                    }
                }
                else {
                    // regular intersection
                    is_inside = !is_inside;
                }
                next_edge = half_edges[next_edge].next;
            } while (next_edge != start_edge);

            result = is_inside;
        }

        if (!result || !top_level) {
            // if we can say for sure that the vertex is outside, we can just return that
            // or, if we are in a sub-call, we don't want to continue checking for recursive holes
            return result;
        }
        else {
            // if we think the vertex might be inside, we have to check the holes,
            // but only on the top-level call to avoid checking holes for holes
            // (because that hole of a hole is still a different face than the one we check in the top-level call)
            for (const int inner_component : faces[face_id].inner_components) {
                if (is_same_component(inner_component, half_edges[inner_component].twin)) {
                    // if the edge is in the same component as its twin, it's an unclosed
                    // edge chain that doesn't form a hole; skip them
                    continue;
                }
                const int inner_face = half_edges[inner_component].incident_face != face_id
                                ? half_edges[inner_component].incident_face
                                : half_edges[half_edges[inner_component].twin].incident_face;
                if (is_inside_polygon_face(vertex, inner_face, false)) {
                    // if the vertex is inside a hole, it's not inside this face
                    return false;
                }
            }

            return true;
        }
    }

    /*
     * Returns the nearest half-edge that starts at vertex_id and is counter-clockwise/clockwise
     * from the edge vertex->reference_vertex.
     * It is assumed that the edge vertex->reference_vertex is not yet connected via the next and previous references,
     * and it is not the incident_edge of the vertex.
     */
    int Doubly_connected_edge_list_util::find_nearest_edge(int vertex_id, int reference_vertex_id, bool counter_clockwise) const {
        // adapted from stackoverflow.com/a/7775459
        const Vertex& a = vertices[vertex_id];
        const Vertex& b = vertices[reference_vertex_id];
        const int start_edge = a.incident_edge;
        int closest_edge = start_edge;
        // skip the first edge, because we wouldn't have one to compare it to yet
        int current_edge = half_edges[half_edges[start_edge].previous].twin;
        while(current_edge != start_edge) {
            // current closest and next to compare
            const Vertex& c1 = vertices[half_edges[half_edges[closest_edge].twin].origin];
            const Vertex& c2 = vertices[half_edges[half_edges[current_edge].twin].origin];

            const int cross_c1 = (b.x - a.x) * (c1.y - a.y) - (b.y - a.y) * (c1.x - a.x);
            if (cross_c1 == 0) {
                const int dot_c1 = (b.x - a.x) * (c1.x - a.x) + (b.y - a.y) * (c1.y - a.y);
                if (dot_c1 >= 0) {
                    cerr << "WARNING: Searching for the closest edge to an edge that is already connected will only yield that edge!" << endl;
                    return closest_edge;
                }
            }

            const int cross_c2 = (b.x - a.x) * (c2.y - a.y) - (b.y - a.y) * (c2.x - a.x);
            if (cross_c2 == 0) {
                const int dot_c2 = (b.x - a.x) * (c2.x - a.x) + (b.y - a.y) * (c2.y - a.y);
                if (dot_c2 >= 0) {
                    cerr << "WARNING: Searching for the closest edge to an edge that is already connected will only yield that edge!" << endl;
                    return current_edge;
                }
            }

            const bool same_side =    (cross_c1 >= 0 && cross_c2 >= 0)
                                   || (cross_c1 <= 0 && cross_c2 <= 0);
            if (same_side) {
                // both on the same side of the reference vertex;
                // compare them directly
                const int cross_c12 = (c1.x - a.x) * (c2.y - a.y) - (c1.y - a.y) * (c2.x - a.x);
                if (cross_c12 < 0 && counter_clockwise) {
                    // c2 is closer in counter-clockwise order
                    closest_edge = current_edge;
                }
                else if (cross_c12 > 0 && !counter_clockwise) {
                    // c1 is closer in counter-clockwise order
                    // therefore, c2 is closer in clockwise order
                    closest_edge = current_edge;
                }
            }
            else if (cross_c2 > 0 && counter_clockwise) {
                // on different sides of the reference vertex;
                // c2 is closer in counter-clockwise order,
                // as c1 has to be negative now
                closest_edge = current_edge;
            }
            else if (cross_c1 > 0 && !counter_clockwise) {
                // on different sides of the reference vertex;
                // c1 is closer in counter-clockwise order,
                // as c2 has to be negative now;
                // therefore, c2 has to be closer in clockwise order
                closest_edge = current_edge;
            }

            // move around the vertex and always point away from it
            current_edge = half_edges[half_edges[current_edge].previous].twin;
        }
        return closest_edge;
    }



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
     * Creates a new Face and splits it off.
     * Assumes that the edge chain is closed
     * (a.k.a. next and previous have been updated on all relevant edges)
     * and a main face is to the left of the supplied edge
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
        // usually doesn't matter whether we go along the inner or outer
        // half-edge chain, as both visit all vertices;
        // however, if neither of the two parts of the face we're splitting contains the other,
        // the results differ and we have to check the possible edge cases
        bool inner_and_outer_chain_have_different_vertices = false;
        int bottom_left_vertex_id = half_edges[fresh_half_edge_id].origin;
        glm::tvec2<int16_t> bottom_left_vertex_position =
                glm::tvec2<int16_t>{vertices[bottom_left_vertex_id].x, vertices[bottom_left_vertex_id].y};
        int next_edge = half_edges[fresh_half_edge_id].next;
        // facing the opposite direction and lagging one behind, so that the origin is the vertex that we want to compare
        int next_edge_on_twin_chain = half_edges[fresh_half_edge_id].twin;
        while (next_edge != fresh_half_edge_id) {
            const int next_vertex_id = half_edges[next_edge].origin;
            if (next_vertex_id != half_edges[next_edge_on_twin_chain].origin) {
                inner_and_outer_chain_have_different_vertices = true;
            }
            if (    vertices[next_vertex_id].y <  bottom_left_vertex_position.y
                || (vertices[next_vertex_id].y == bottom_left_vertex_position.y && vertices[next_vertex_id].x < bottom_left_vertex_position.x)) {
                bottom_left_vertex_id = next_vertex_id;
                bottom_left_vertex_position = glm::tvec2<int16_t>{vertices[bottom_left_vertex_id].x, vertices[bottom_left_vertex_id].y};
            }
            next_edge = half_edges[next_edge].next;
            next_edge_on_twin_chain = half_edges[next_edge_on_twin_chain].previous;
        }
        // finish checking whether the vertices on the inside and outside are the same
        // (in case they start to differ at the vertex we started at)
        if (   half_edges[next_edge].origin != half_edges[next_edge_on_twin_chain].origin
            || half_edges[half_edges[next_edge].next].origin != half_edges[half_edges[next_edge_on_twin_chain].previous].origin) {
            inner_and_outer_chain_have_different_vertices = true;
        }

        bool outer_face_doesnt_surround = false;
        int edge_id_the_face_is_incident_to = -1;
        if (!inner_and_outer_chain_have_different_vertices) {
            // (normal case, see else branch for unusual cases)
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
            edge_id_the_face_is_incident_to = face_is_left_of_edge
                    ? vertices[bottom_left_vertex_id].incident_edge
                    : half_edges[vertices[bottom_left_vertex_id].incident_edge].twin;
        }
        else {
            /*
             * here are all the options that I'm aware of that can lead to this:
             * (1) the face we are splitting shares its outer boundary with the new face in at least one edge
             *      -> the part that contains the 'inner component' of the face that already exists stays that face,
             *          the other part is the new face
             * (2) one or more vertices have one or more "appendices" of unclosed edge chains (it/they might be on the inside of the face)
             *      -> go along the edges of one chain and "ignore" any intermediate cycles
             * (3) the new face shares its outer boundary with another face that is not the one we're splitting in exactly one vertex
             *      -> same as (2)
             * (4) ... or a combination of these
             *
             * Note: I'm pretty sure it can't happen that the new face shares one or more edges with another face that is not covered by case (1),
             *  because that would lead to a main face bordering a main face in some edge(s) and/or a hole bordering a hole in some edge(s),
             *  which is not allowed.
             *
             * order of solving this:
             * - check if the edge chain of the fresh half-edge or the one of its twin contain the 'inner component' of the existing face
             *      -> if yes, the other is the inside of the new face: skip the bottom-left vertex stuff,
             *          set the incident edges as usual, check for main face as usual, set the existing face to the opposite (main face/hole) as the new face,
             *          check for components to be moved, add the new face as an inner component to the face surrounding the existing one instead of to the existing one,
             *          update incident edges on moved components, don't need to worry about the other cases
             * - for the other cases: find and "ignore" any intermediate cycles
             *      -> follow one edge chain, remember the visited vertices and filter out any intermediate cycles; then,
             *          use a temporary edge list creation helper, where only the vertices without intermediate cycles are inserted,
             *          to find out which side is the inside; afterwards, proceed as usual
             */
            // check for case (1)
            next_edge = half_edges[fresh_half_edge_id].next;
            const int outer_face_outer_component = faces[outer_face_id].outer_component;
            // check left chain
            while (next_edge != fresh_half_edge_id) {
                if (next_edge == outer_face_outer_component) {
                    outer_face_doesnt_surround = true;
                    edge_id_the_face_is_incident_to = half_edges[fresh_half_edge_id].twin;
                    break;
                }
                next_edge = half_edges[next_edge].next;
            }
            if (edge_id_the_face_is_incident_to == -1) {
                // not in left chain, so check right chain
                next_edge = half_edges[half_edges[fresh_half_edge_id].twin].next;
                while (next_edge != half_edges[fresh_half_edge_id].twin) {
                    if (next_edge == outer_face_outer_component) {
                        outer_face_doesnt_surround = true;
                        edge_id_the_face_is_incident_to = fresh_half_edge_id;
                        break;
                    }
                    next_edge = half_edges[next_edge].next;
                }
            }

            // other cases
            if (!outer_face_doesnt_surround) {
                vector<int> vertices_in_filtered_boundary;
                vertices_in_filtered_boundary.emplace_back(half_edges[fresh_half_edge_id].origin);
                next_edge = half_edges[fresh_half_edge_id].next;
                while (next_edge != fresh_half_edge_id) {
                    const int next_vertex = half_edges[next_edge].origin;
                    if (next_vertex == half_edges[fresh_half_edge_id].origin) {
                        // if we hit the vertex where we started, we know that every vertex
                        // in what we want as the filtered boundary has been visited at least once;
                        // therefore, there could only be further "appendices" that we don't want,
                        // but no more vertices that we *do* want in the boundary
                        break;
                    }
                    // filter out loops...
                    vertices_in_filtered_boundary.erase(
                            find(vertices_in_filtered_boundary.begin(), vertices_in_filtered_boundary.end(),
                                 next_vertex),
                            vertices_in_filtered_boundary.end());
                    // ...and add the visited vertex
                    vertices_in_filtered_boundary.emplace_back(next_vertex);
                    next_edge = half_edges[next_edge].next;
                }
                // add the loop-free vertex chain to a temporary edge list creation helper to find what side is the inside
                Doubly_connected_edge_list_creation_helper temp_edge_list_helper;
                for (int i = 0, len = vertices_in_filtered_boundary.size(); i < len; i++) {
                    temp_edge_list_helper.add_edge(
                            {vertices[vertices_in_filtered_boundary[i]].x, vertices[vertices_in_filtered_boundary[i]].y},
                            {vertices[vertices_in_filtered_boundary[(i+1) % vertices_in_filtered_boundary.size()]].x,
                             vertices[vertices_in_filtered_boundary[(i+1) % vertices_in_filtered_boundary.size()]].y});
                }

                if (temp_edge_list_helper.main_faces.empty()) {
                    // no main face in the temp edge list -> new face is on the right of the fresh half-edge
                    edge_id_the_face_is_incident_to = half_edges[fresh_half_edge_id].twin;
                }
                else {
                    // completed main face in temp edge list;
                    // since we only insert one boundary, this has to be the face we just closed
                    // -> new face is on the left of the fresh half-edge
                    edge_id_the_face_is_incident_to = fresh_half_edge_id;
                }
            }
        }

        new_face.outer_component = edge_id_the_face_is_incident_to;

        // set incident face of the edge chain
        next_edge = edge_id_the_face_is_incident_to;
        do {
            half_edges[next_edge].incident_face = new_face_id;
            next_edge = half_edges[next_edge].next;
        } while (next_edge != edge_id_the_face_is_incident_to);

        // check if the boundary of a main face has been completed by this
        const bool new_face_is_main_face = is_same_component(edge_id_the_face_is_incident_to, fresh_half_edge_id);
        if (new_face_is_main_face) {
            // both half-edges are on the inside, the new face is a main face
            main_faces.emplace_back(new_face_id);
        }
        // else the new face is a hole of a main face

        // (case (1) from above)
        if (outer_face_doesnt_surround) {
            if (new_face_is_main_face) {
                // old face has to be a hole, but might be declared main face at its split, depending on edge insertion order
                for (vector<int>::iterator  it  = main_faces.begin();
                                            it != main_faces.end();
                                            it++) {
                    if (*it == outer_face_id) {
                        main_faces.erase(it);
                        break;
                    }
                }
            }
            else {
                // old face has to be a main face, as it's left of the new edge
                if (find(main_faces.begin(), main_faces.end(), outer_face_id) == main_faces.end()) {
                    main_faces.emplace_back(outer_face_id);
                }
            }
        }

        // move all inner components of the outer face that are inside the new inner face into it
        // (any components that are already inside other faces don't have to be moved, because they're already an inner component of their face)
        // also remove this component from the list beforehand to not screw up anything
        // and add it as an inner component to the outer face again after
        vector<int>& outer_face_inner_components = faces[outer_face_id].inner_components;
        for (vector<int>::iterator it  = outer_face_inner_components.begin();
                                   it != outer_face_inner_components.end();
                                   it++) {
            if (   is_same_component(*it, fresh_half_edge_id)
                || is_same_component(*it, half_edges[fresh_half_edge_id].twin)) {
                // delete this component
                outer_face_inner_components.erase(it);
                break;
            }
        }
        // incident faces are updated further down, but the point-in-polygon check assumes that
        // all incident faces of the containing components are up-to-date;
        // therefore, we temporarily store the components to move, in case we move multiple at the same face split
        // and move them after the point-in-polygon checks are done
        // (the components can't contain each other anyway, since they're inner components to the same face)
        vector<int> components_to_move;
        for (const int component : outer_face_inner_components) {
            const Vertex& component_vertex = vertices[half_edges[component].origin];
            const glm::tvec2<int16_t> vertex_position = {component_vertex.x, component_vertex.y};
            if (is_inside_polygon_face(vertex_position, new_face_id)) {
                components_to_move.emplace_back(component);
            }
        }
        for (const int component_to_move : components_to_move) {
            new_face.inner_components.emplace_back(component_to_move);
        }
        // remove the moved components from the outer face
        outer_face_inner_components.erase(
                remove_if(outer_face_inner_components.begin(),
                          outer_face_inner_components.end(),
                          [&components_to_move](int component) {
                                return find(components_to_move.begin(), components_to_move.end(), component) != components_to_move.end();
                          }),
                outer_face_inner_components.end());
        // add this component back as an inner component to the outer face, if the outer face surrounds the new face;
        // else add the new face as an inner component to the face that also contains the existing face
        // (see case (1) from further up)
        if (!outer_face_doesnt_surround) {
            outer_face_inner_components.emplace_back(half_edges[edge_id_the_face_is_incident_to].twin);
        }
        else {
            const int old_outer_component = faces[outer_face_id].outer_component;
            for (Face& face : faces) {
                for (vector<int>::iterator it  = face.inner_components.begin();
                                           it != face.inner_components.end();
                                           it++) {
                    if (   is_same_component(*it, old_outer_component)
                        || is_same_component(*it, half_edges[old_outer_component].twin)) {
                        // to make sure the outer face contains both faces once, not one face twice
                        face.inner_components.erase(it);
                        face.inner_components.emplace_back(fresh_half_edge_id);
                        face.inner_components.emplace_back(half_edges[fresh_half_edge_id].twin);
                        goto break_loops;
                    }
                }
            }
        } break_loops:

        // update the incident face indices of the inner components of the new face
        for (const int component : new_face.inner_components) {
            // all references to the outer face now need to be redirected to the new face;
            // component either refers to an unclosed edge chain, where we need to change all incident faces,
            // or a closed edge chain, where only the outer part has changed faces;
            // so, if the incident face of component isn't the outer face, we take its twin to be on the outside again;
            // edge case: there might be two faces side-by-side that are both inside the new face;
            // therefore, we might need to search for the outside border of the component;
            // if we see the id of the new face, it was already updated, because of bordering a different component,
            // which is also contained by the new face
            int start_edge = -1;
            next_edge = component;
            do {
                if (half_edges[next_edge].incident_face == outer_face_id) {
                    start_edge = next_edge;
                    break;
                }
                if (half_edges[half_edges[next_edge].twin].incident_face == outer_face_id) {
                    start_edge = half_edges[next_edge].twin;
                    break;
                }
                if (   half_edges[next_edge].incident_face == new_face_id
                    || half_edges[half_edges[next_edge].twin].incident_face == new_face_id) {
                    // boundary already updated
                    break;
                }
                next_edge = half_edges[next_edge].next;
            } while (next_edge != component);

            if (start_edge != -1) {
                next_edge = start_edge;
                do {
                    half_edges[next_edge].incident_face = new_face_id;
                    next_edge = half_edges[next_edge].next;
                } while (next_edge != start_edge);
            }
        }
    }

    /*
     * Returns the id of the face that the vertex is in.
     * Goes through all currently existing faces until the correct one is found.
     */
    int Doubly_connected_edge_list_creation_helper::get_face_id_for_vertex(const glm::tvec2<int16_t>& vertex) const {
        for (int i = 0, len = faces.size(); i < len; i++) {
            if (is_inside_polygon_face(vertex, i)) {
                return i;
            }
        }

        assert(false && "Found no face ID for vertex?!?");
        return -1;
    }

    /*
     * Adds the edge as twin half-edges.
     *
     * IMPORTANT ASSUMPTIONS:
     * 1) NO EDGES CROSS each other.
     * 2) NO MAIN FACE BORDERS ANOTHER MAIN FACE and
     *     no hole borders another hole ON ANY EDGE.
     *     Bordering other faces of the same "type" in a SINGULAR VERTEX is ok.
     * 3) The/A FACE of the polygon(s) to be triangulated is located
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

        // closest edges in clockwise direction (as the face is to the left of the edges)
        // or -1 if there are no connected edges for the vertex
        const int origin_incident_edge_id = vertices[origin_id].incident_edge == -1
                                ? -1
                                : find_nearest_edge(origin_id, destination_id, false);
        const int destination_incident_edge_id = vertices[destination_id].incident_edge == -1
                                ? -1
                                : find_nearest_edge(destination_id, origin_id, false);

        // both vertices have either no connection (freshly created), or
        // one or both of them have at least one edge connected
        // (at the point just before adding this new edge)
        if (origin_incident_edge_id == -1 && destination_incident_edge_id == -1) {
            // no connection to any other edge
            // according to the assumptions, both vertices have to be inside the same face
            const int incident_face = get_face_id_for_vertex(origin);
            edge1.incident_face = incident_face;
            edge2.incident_face = incident_face;
            faces[incident_face].inner_components.emplace_back(next_edge_index);
        }
        else if (origin_incident_edge_id == -1 || destination_incident_edge_id == -1) {
            // exactly one vertex is connected, so this edge is
            // inside the same face as the closest edge of the connected vertex;
            // the edge chain is also already contained in the appropriate inner_components vector
            const int incident_edge = origin_incident_edge_id != -1
                                    ? origin_incident_edge_id
                                    : destination_incident_edge_id;
            const int incident_face = half_edges[incident_edge].incident_face;
            edge1.incident_face = incident_face;
            edge2.incident_face = incident_face;
        }
        else {
            // connected on both sides
            if (is_same_component(origin_incident_edge_id, destination_incident_edge_id)) {
                // same component
                // -> closing an edge chain and splitting a face

                // to be able to split a face, the edge chain has to be closed
                // but this can't be done beforehand, because of the connected component check;
                // therefore, the edge chain has to be closed right here,
                // even tough (for the other cases) the next and previous references are updated
                // at the end of this function
                // (which will be skipped here because of the return)
                Half_edge& origin_incident_edge = half_edges[origin_incident_edge_id];
                Half_edge& origin_incident_edge_old_previous = half_edges[origin_incident_edge.previous];
                edge2.next = origin_incident_edge_id;
                edge1.previous = origin_incident_edge.previous;
                origin_incident_edge.previous = next_edge_index + 1;
                origin_incident_edge_old_previous.next = next_edge_index;

                Half_edge& destination_incident_edge = half_edges[destination_incident_edge_id];
                Half_edge& destination_incident_edge_old_previous = half_edges[destination_incident_edge.previous];
                edge1.next = destination_incident_edge_id;
                edge2.previous = destination_incident_edge.previous;
                destination_incident_edge.previous = next_edge_index;
                destination_incident_edge_old_previous.next = next_edge_index + 1;


                split_face(next_edge_index);
                return;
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
            Half_edge& origin_incident_edge_old_previous = half_edges[origin_incident_edge.previous];
            edge2.next = origin_incident_edge_id;
            edge1.previous = origin_incident_edge.previous;
            origin_incident_edge.previous = next_edge_index + 1;
            origin_incident_edge_old_previous.next = next_edge_index;
        }

        if (destination_incident_edge_id == -1) {
            edge1.next = edge1.twin;
            edge2.previous = edge2.twin;
            vertices[destination_id].incident_edge = next_edge_index + 1;
        }
        else {
            Half_edge& destination_incident_edge = half_edges[destination_incident_edge_id];
            Half_edge& destination_incident_edge_old_previous = half_edges[destination_incident_edge.previous];
            edge1.next = destination_incident_edge_id;
            edge2.previous = destination_incident_edge.previous;
            destination_incident_edge.previous = next_edge_index;
            destination_incident_edge_old_previous.next = next_edge_index + 1;
        }
    }



    /*
     * Calculates the vertex type for all vertices.
     * The different types are:
     *
     * START       both neighboring vertices lie below and interior angle is less than 180°
     * END         both neighboring vertices lie above and interior angle is less than 180°
     * SPLIT       both neighboring vertices lie below and interior angle is greater than 180°
     * MERGE       both neighboring vertices lie above and interior angle is greater than 180°
     * REGULAR     one neighbor lies above and one below
     *
     * Since vertices with the same y coordinate are sorted to "above" or "below" by their x coordinate (same y + lower x = above),
     * no vertex can be exactly "even" with another unless they're the same vertex.
     *
     * Since main faces can only border on each other in exactly one vertex (until the triangulation later, that is),
     * every vertex has to have an even number of outgoing edges, two for each face that uses that vertex.
     * Therefore, a vertex can have multiple types, but only ever one per face
     * (and the two outgoing edges related to that face).
     */
    void Doubly_connected_edge_list::calculate_vertex_types() {
        for (Vertex& vertex : vertices) {
            int number_of_outgoing_edges = 1;
            const int start_edge = vertex.incident_edge;
            int next_edge = half_edges[half_edges[start_edge].previous].twin;
            while (next_edge != start_edge) {
                number_of_outgoing_edges++;
                next_edge = half_edges[half_edges[next_edge].previous].twin;
            }
            if (number_of_outgoing_edges % 2 != 0) {
                cerr << "ERROR: A vertex should have an even number of outgoing edges when calculating vertex types!" << endl;
                return;
            }

            vertex.vertex_types.reserve(number_of_outgoing_edges / 2);
            next_edge = start_edge;
            // start at a main face
            if (find(main_faces.begin(), main_faces.end(), half_edges[start_edge].incident_face) == main_faces.end()) {
                next_edge = half_edges[half_edges[next_edge].previous].twin;
            }

            // calculate the type for all pairs of edges that each belong to the same face
            for (int i = 0; i < number_of_outgoing_edges / 2; i++) {
                const Vertex& neighbor1 = vertices[half_edges[half_edges[next_edge].twin].origin];
                const Vertex& neighbor2 = vertices[half_edges[half_edges[next_edge].previous].origin];
                int neighbors_above_this_vertex = 0;
                if (   (neighbor1.y  > vertex.y)
                    || (neighbor1.y == vertex.y && neighbor1.x < vertex.x)) {
                    neighbors_above_this_vertex++;
                }
                if (   (neighbor2.y  > vertex.y)
                    || (neighbor2.y == vertex.y && neighbor2.x < vertex.x)) {
                    neighbors_above_this_vertex++;
                }

                if (neighbors_above_this_vertex == 1) {  // one above, one below
                    vertex.vertex_types.emplace_back(Vertex_type::REGULAR, next_edge, half_edges[next_edge].previous);
                }
                else {
                    // find out whether neighbor2 is left or right of the edge vertex->neighbor1;
                    // if it's left, the angle has to be less than 180°,
                    // since neighbor1 is incident to a main face
                    // (straight comparison works, because the neighbors are either both above or both below the vertex)
                    const Vertex& a = vertex;
                    const Vertex& b = neighbor1;
                    const Vertex& c = neighbor2;
                    // using cross product
                    const bool neighbor2_is_to_the_left = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0;

                    if (neighbors_above_this_vertex == 0) {  // both below
                        if (neighbor2_is_to_the_left) {
                            vertex.vertex_types.emplace_back(Vertex_type::START, next_edge, half_edges[next_edge].previous);
                        }
                        else {
                            vertex.vertex_types.emplace_back(Vertex_type::SPLIT, next_edge, half_edges[next_edge].previous);
                        }
                    }
                    else {  // both above
                        if (neighbor2_is_to_the_left) {
                            vertex.vertex_types.emplace_back(Vertex_type::END, next_edge, half_edges[next_edge].previous);
                        }
                        else {
                            vertex.vertex_types.emplace_back(Vertex_type::MERGE, next_edge, half_edges[next_edge].previous);
                        }
                    }
                }

                // move to the next pair of edges
                next_edge = half_edges[half_edges[half_edges[half_edges[next_edge]
                                .previous].twin]
                                .previous].twin;
            }
        }
    }

    /*
     * Creates a new Face and splits it off.
     * Assumes that the edge chain is closed
     * (a.k.a. next and previous have been updated on all relevant edges).
     * Only main faces can be split at this stage,
     * meaning there is a main face on both sides of the new edge.
     */
    void Doubly_connected_edge_list::split_face(int fresh_half_edge_id) {
        const int new_face_id = faces.size();
        Face& new_face = faces.emplace_back();
        main_faces.emplace_back(new_face_id);

        // set incident face of the two new half edges:
        // one is the face that is about to be split and the other is the new face;
        // arbitrarily chosen: the new face is to the left of the edge
        const int old_face_id = half_edges[half_edges[fresh_half_edge_id].next].incident_face;
        half_edges[fresh_half_edge_id].incident_face = new_face_id;
        half_edges[half_edges[fresh_half_edge_id].twin].incident_face = old_face_id;

        // find the face that contains what was the boundary of the old face
        // and make it contain both the new face and the old face;
        // incident faces don't have to be updated for this one,
        // since the outer face stays the same
        const int old_outer_component = faces[old_face_id].outer_component;
        for (Face& face : faces) {
            for (vector<int>::iterator it  = face.inner_components.begin();
                                       it != face.inner_components.end();
                                       it++) {
                if (   is_same_component(*it, old_outer_component)
                    || is_same_component(*it, half_edges[old_outer_component].twin)) {
                    // to make sure the outer face contains both faces once, not one face twice
                    face.inner_components.erase(it);
                    face.inner_components.emplace_back(fresh_half_edge_id);
                    face.inner_components.emplace_back(half_edges[fresh_half_edge_id].twin);
                    goto break_loops;
                }
            }
        }
        break_loops:

        // set the outer component for the new face and update it for the old one
        new_face.outer_component = fresh_half_edge_id;
        faces[old_face_id].outer_component = half_edges[fresh_half_edge_id].twin;

        // set incident face of the edge chain
        int next_edge = fresh_half_edge_id;
        do {
            half_edges[next_edge].incident_face = new_face_id;
            next_edge = half_edges[next_edge].next;
        } while (next_edge != fresh_half_edge_id);

        // move all inner components of the old face that are inside the new face into it
        vector<int>& old_face_inner_components = faces[old_face_id].inner_components;
        for (const int component : old_face_inner_components) {
            const Vertex& component_vertex = vertices[half_edges[component].origin];
            const glm::tvec2<int16_t> vertex_position = {component_vertex.x, component_vertex.y};
            if (is_inside_polygon_face(vertex_position, new_face_id)) {
                new_face.inner_components.emplace_back(component);
            }
        }
        // remove the moved components from the old face
        vector<int>& moved_components = new_face.inner_components;
        old_face_inner_components.erase(
                remove_if(old_face_inner_components.begin(),
                          old_face_inner_components.end(),
                          [&moved_components](int component) {
                                return find(moved_components.begin(), moved_components.end(), component) != moved_components.end();
                          }),
                old_face_inner_components.end());

        // update the incident face indices of the inner components of the new face
        for (const int component : new_face.inner_components) {
            // all references to the old face now need to be redirected to the new face;
            // component can only be a closed edge chain, where only the outer part has changed faces;
            // so, if the incident face of component isn't the old face, we take its twin to be on the outside again;
            // edge case: there might be two faces side-by-side that are both inside the new face;
            // therefore, we might need to search for the outside border of the component;
            // if we see the id of the new face, it was already updated, because of bordering a different component,
            // which is also contained by the new face
            int start_edge = -1;
            next_edge = component;
            do {
                if (half_edges[next_edge].incident_face == old_face_id) {
                    start_edge = next_edge;
                    break;
                }
                if (half_edges[half_edges[next_edge].twin].incident_face == old_face_id) {
                    start_edge = half_edges[next_edge].twin;
                    break;
                }
                if (   half_edges[next_edge].incident_face == new_face_id
                    || half_edges[half_edges[next_edge].twin].incident_face == new_face_id) {
                    // boundary already updated
                    break;
                }
                next_edge = half_edges[next_edge].next;
            } while (next_edge != component);

            if (start_edge != -1) {
                next_edge = start_edge;
                do {
                    half_edges[next_edge].incident_face = new_face_id;
                    next_edge = half_edges[next_edge].next;
                } while (next_edge != start_edge);
            }
        }
    }

    /*
     * Adds the edge as twin half-edges.
     *
     * Since this method is used in the next step of triangulating the polygons,
     * namely the step of partitioning the polygons into monotone pieces,
     * the assumptions made in Doubly_connected_edge_list_creation_helper are no longer binding.
     * Instead, two main faces can now border each other on an edge/edges.
     *
     * However, EDGES can still NOT CROSS each other.
     * This method can also ONLY be used to ADD EDGES INSIDE A MAIN FACE, but NO NEW VERTICES.
     * These new edges can, but don't have to split the main face they're added in.
     */
    void Doubly_connected_edge_list::add_edge(int origin_id, int destination_id) {
        const int next_edge_index = half_edges.size();
        half_edges.emplace_back();
        Half_edge& edge2 = half_edges.emplace_back();
        Half_edge& edge1 = half_edges[next_edge_index];
        edge1.origin = origin_id;
        edge2.origin = destination_id;
        edge1.twin = next_edge_index + 1;
        edge2.twin = next_edge_index;

        const int previous_of_edge1_id = half_edges[find_nearest_edge(origin_id, destination_id, true)].twin;
        const int next_of_edge2_id = find_nearest_edge(origin_id, destination_id, false);
        const int previous_of_edge2_id = half_edges[find_nearest_edge(destination_id, origin_id, true)].twin;
        const int next_of_edge1_id = find_nearest_edge(destination_id, origin_id, false);

        // we're either splitting a face or connecting two components that weren't connected before
        const bool splitting_a_face = is_same_component(next_of_edge1_id, next_of_edge2_id);

        // set next and previous
        Half_edge& next_of_edge1 = half_edges[next_of_edge1_id];
        Half_edge& next_of_edge2 = half_edges[next_of_edge2_id];
        Half_edge& previous_of_edge1 = half_edges[previous_of_edge1_id];
        Half_edge& previous_of_edge2 = half_edges[previous_of_edge2_id];
        edge1.next = next_of_edge1_id;
        edge1.previous = previous_of_edge1_id;
        edge2.next = next_of_edge2_id;
        edge2.previous = previous_of_edge2_id;
        next_of_edge1.previous = next_edge_index;
        next_of_edge2.previous = next_edge_index + 1;
        previous_of_edge1.next = next_edge_index;
        previous_of_edge2.next = next_edge_index + 1;

        if (splitting_a_face) {
            split_face(next_edge_index);
        }
        else {
            // connecting two components that weren't connected;
            // incident faces stay the same
            const int incident_face = next_of_edge1.incident_face;
            edge1.incident_face = incident_face;
            edge2.incident_face = incident_face;
            // at least one component was the inner component of the incident face
            // remove one instance of the now connected component
            // if both were inner components of the face, it will only contain one reference to it afterwards
            vector<int>& incident_face_inner_components = faces[incident_face].inner_components;
            for (vector<int>::iterator it  = incident_face_inner_components.begin();
                                       it != incident_face_inner_components.end();
                                       it++) {
                if (is_same_component(*it, next_edge_index)) {
                    incident_face_inner_components.erase(it);
                    break;
                }
            }
        }
    }

    /*
     * Partitions the polygons into monotone pieces.
     */
    void Doubly_connected_edge_list::partition_into_monotone_pieces() {
        vector<int> vertex_order;
        vertex_order.reserve(vertices.size());
        for (int i = 0, len = vertices.size(); i < len; i++) {
            vertex_order.emplace_back(i);
        }
        // sort the vertices by their y coordinate (highest first);
        // on equal y, the vertex with lower x comes first
        const vector<Vertex>& vertices_for_lambda = vertices;
        std::sort(vertex_order.begin(), vertex_order.end(),
                  [&vertices_for_lambda](int a, int b) {
                      return    (vertices_for_lambda[a].y  > vertices_for_lambda[b].y)
                             || (vertices_for_lambda[a].y == vertices_for_lambda[b].y && vertices_for_lambda[a].x < vertices_for_lambda[b].x);
                  });

        Active_edges_store active_edges_store(*this);
        for (const int vertex_id : vertex_order) {
            const Vertex& vertex = vertices[vertex_id];
            for (const auto& [vertex_type, following_edge_id, previous_edge_id] : vertex.vertex_types) {
                // the 'following edge' is the edge that comes after the current vertex:
                // counter-clockwise for the boundary and clockwise for holes,
                // i.e. always with a main face to the left;
                // the 'previous edge' is the previous of the 'following edge'
                //
                // a note on querying whether a vertex is a MERGE vertex:
                // if we query for a vertex (a) whether it's a MERGE vertex,
                // the potential MERGE vertex (a) has to be above the current vertex (b);
                // therefore, if (a) has a MERGE vertex type in its list of types,
                // this has to be the active type;
                // as a result, asking if (a) is a merge vertex is equivalent to
                // asking whether it has a MERGE vertex in its list of types
                //
                // a note on getting the edge to the left:
                // since a vertex can have multiple types, an edge could be active at that vertex
                // for a different face;
                // to not accidentally use that edge, we have to exclude the vertex from the search
                // (done automatically in that function)

                switch(vertex_type) {
                case Vertex_type::START:
                    active_edges_store.activate_edge(following_edge_id);
                    active_edges_store.set_helper(following_edge_id, vertex_id);
                    break;
                case Vertex_type::END:
                    {
                        const int helper_id = active_edges_store.get_helper(previous_edge_id);
                        for (const auto& [v_type, _, __] : vertices[helper_id].vertex_types) {
                            if (v_type == Vertex_type::MERGE) {
                                add_edge(vertex_id, helper_id);
                                break;
                            }
                        }
                        active_edges_store.deactivate_edge(previous_edge_id);
                    }
                    break;
                case Vertex_type::SPLIT:
                    {
                        const int edge_to_the_left = active_edges_store.get_edge_to_the_left(vertex_id);
                        add_edge(vertex_id, active_edges_store.get_helper(edge_to_the_left));
                        active_edges_store.set_helper(edge_to_the_left, vertex_id);
                        active_edges_store.activate_edge(following_edge_id);
                        active_edges_store.set_helper(following_edge_id, vertex_id);
                    }
                    break;
                case Vertex_type::MERGE:
                    {
                        const int helper_id_prev_edge = active_edges_store.get_helper(previous_edge_id);
                        for (const auto& [v_type, _, __] : vertices[helper_id_prev_edge].vertex_types) {
                            if (v_type == Vertex_type::MERGE) {
                                add_edge(vertex_id, helper_id_prev_edge);
                            }
                        }
                        active_edges_store.deactivate_edge(previous_edge_id);
                        const int edge_to_the_left = active_edges_store.get_edge_to_the_left(vertex_id);
                        const int helper_id_left_edge = active_edges_store.get_helper(edge_to_the_left);
                        for (const auto& [v_type, _, __] : vertices[helper_id_left_edge].vertex_types) {
                            if (v_type == Vertex_type::MERGE) {
                                add_edge(vertex_id, helper_id_left_edge);
                            }
                        }
                        active_edges_store.set_helper(edge_to_the_left, vertex_id);
                    }
                    break;
                case Vertex_type::REGULAR:
                    // regular vertices have exactly one edge pointing upwards and one pointing downwards;
                    // if the regular vertex is on the left (face is to the right of the vertex),
                    // then the 'following edge' points downwards, else it points upwards,
                    // as the face is always to the left of the edge (in view direction of the edge)
                    {
                        const Vertex& destination_of_following_edge = vertices[half_edges[half_edges[following_edge_id].twin].origin];
                        const bool face_is_to_the_right_of_vertex =
                                   (vertex.y  > destination_of_following_edge.y)
                                || (vertex.y == destination_of_following_edge.y && vertex.x < destination_of_following_edge.x);
                        if (face_is_to_the_right_of_vertex) {
                            const int helper_id_prev_edge = active_edges_store.get_helper(previous_edge_id);
                            for (const auto& [v_type, _, __] : vertices[helper_id_prev_edge].vertex_types) {
                                if (v_type == Vertex_type::MERGE) {
                                    add_edge(vertex_id, helper_id_prev_edge);
                                }
                            }
                            active_edges_store.deactivate_edge(previous_edge_id);
                            active_edges_store.activate_edge(following_edge_id);
                            active_edges_store.set_helper(following_edge_id, vertex_id);
                        }
                        else {
                            const int edge_to_the_left = active_edges_store.get_edge_to_the_left(vertex_id);
                            const int helper_id_left_edge = active_edges_store.get_helper(edge_to_the_left);
                            for (const auto& [v_type, _, __] : vertices[helper_id_left_edge].vertex_types) {
                                if (v_type == Vertex_type::MERGE) {
                                    add_edge(vertex_id, helper_id_left_edge);
                                }
                            }
                            active_edges_store.set_helper(edge_to_the_left, vertex_id);
                        }
                    }
                    break;
                }
            }
        }
    }

    /*
     * Creates and returns the (Frontface) floor and ceiling triangles.
     * Expects the vertices in the order dictated by the parameter names.
     * If the sector is open to the sky, only the floor is returned.
     */
    const vector<glm::tvec3<glm::tvec3<int16_t>>> Doubly_connected_edge_list::create_triangles_for_geometry(int floor_height, int ceiling_height,
                                                                                                            int last_popped_vertex, int popped_vertex, int vertices_of_face_i,
                                                                                                            bool vertex_is_from_left_chain, bool is_sky) {
        vector<glm::tvec3<glm::tvec3<int16_t>>> triangles;

        const glm::tvec3<int16_t> floor1 = {vertices[last_popped_vertex].x, vertices[last_popped_vertex].y, floor_height};
        const glm::tvec3<int16_t> floor2 = {vertices[popped_vertex].x, vertices[popped_vertex].y, floor_height};
        const glm::tvec3<int16_t> floor3 = {vertices[vertices_of_face_i].x, vertices[vertices_of_face_i].y, floor_height};

        const glm::tvec3<int16_t> ceiling1 = {vertices[last_popped_vertex].x, vertices[last_popped_vertex].y, ceiling_height};
        const glm::tvec3<int16_t> ceiling2 = {vertices[popped_vertex].x, vertices[popped_vertex].y, ceiling_height};
        const glm::tvec3<int16_t> ceiling3 = {vertices[vertices_of_face_i].x, vertices[vertices_of_face_i].y, ceiling_height};

        const glm::tvec3<glm::tvec3<int16_t>> tri_floor = vertex_is_from_left_chain
                    ? glm::tvec3<glm::tvec3<int16_t>> {floor1, floor3, floor2}
                    : glm::tvec3<glm::tvec3<int16_t>> {floor1, floor2, floor3};
        const glm::tvec3<glm::tvec3<int16_t>> tri_ceiling = vertex_is_from_left_chain
                    ? glm::tvec3<glm::tvec3<int16_t>> {ceiling1, ceiling2, ceiling3}
                    : glm::tvec3<glm::tvec3<int16_t>> {ceiling1, ceiling3, ceiling2};

        triangles.push_back(tri_floor);
        if (!is_sky) {
            triangles.push_back(tri_ceiling);
        }
        return triangles;
    }

    /*
     * Triangulates the polygons by first partitioning them into monotone pieces and then creating the triangles.
     * Returns the (Frontface) triangles for both the floor and ceiling.
     * If the sector is open to the sky, only the floor triangles are returned.
     */
    const vector<glm::tvec3<glm::tvec3<int16_t>>> Doubly_connected_edge_list::triangulate(int floor_height, int ceiling_height, bool is_sky) {
        partition_into_monotone_pieces();
        vector<glm::tvec3<glm::tvec3<int16_t>>> triangles;

        for (const int face_id : main_faces) {
            // find the top-most and bottom-most vertices to know which vertices are on the left chain
            // and which are on the right, as well as in what order
            // (reminder: same y, but lower x, is higher)
            // guarantee the start edge is on the inside
            const int start_edge = (half_edges[faces[face_id].outer_component].incident_face == face_id)
                        ? faces[face_id].outer_component
                        : half_edges[faces[face_id].outer_component].twin;
            int next_edge = half_edges[start_edge].next;
            int top_vertex_id = half_edges[start_edge].origin;
            glm::tvec2<int> top_vertex_pos {vertices[top_vertex_id].x, vertices[top_vertex_id].y};
            int edge_leaving_top_vertex = start_edge;
            int bottom_vertex_id = half_edges[start_edge].origin;
            glm::tvec2<int> bottom_vertex_pos {vertices[bottom_vertex_id].x, vertices[bottom_vertex_id].y};
            while (next_edge != start_edge) {
                const int next_vertex_id = half_edges[next_edge].origin;
                if (   (vertices[next_vertex_id].y  > top_vertex_pos.y)
                    || (vertices[next_vertex_id].y == top_vertex_pos.y && vertices[next_vertex_id].x < top_vertex_pos.x)) {
                    // above current top vertex
                    top_vertex_id = next_vertex_id;
                    top_vertex_pos = {vertices[next_vertex_id].x, vertices[next_vertex_id].y};
                    edge_leaving_top_vertex = next_edge;
                }
                if (   (vertices[next_vertex_id].y  < bottom_vertex_pos.y)
                    || (vertices[next_vertex_id].y == bottom_vertex_pos.y && vertices[next_vertex_id].x > bottom_vertex_pos.x)) {
                    // below current bottom vertex
                    bottom_vertex_id = next_vertex_id;
                    bottom_vertex_pos = {vertices[next_vertex_id].x, vertices[next_vertex_id].y};
                }
                next_edge = half_edges[next_edge].next;
            }
            // go down the left and right vertex chains and merge them in order from the highest to lowest
            vector<int> vertices_of_face;
            vector<bool> vertex_is_from_left_chain;  // (top and bottom vertices count towards left chain)
            // next edge to visit on the respective edge chain, always on the inside of the polygon;
            // -1 signals the chain's end is reached
            int edge_to_left = edge_leaving_top_vertex;
            int edge_from_right = half_edges[edge_leaving_top_vertex].previous;
            if (half_edges[edge_from_right].origin == bottom_vertex_id) {
                edge_from_right = -1;  // bottom vertex counts as on the left
            }
            vertices_of_face.emplace_back(top_vertex_id);
            vertex_is_from_left_chain.emplace_back(true);
            while (edge_to_left != -1 || edge_from_right != -1) {
                const bool use_left_chain =
                       (edge_from_right == -1)
                    || (edge_to_left    != -1 &&
                        (   (vertices[half_edges[half_edges[edge_to_left].next].origin].y  > vertices[half_edges[edge_from_right].origin].y)
                         || (   vertices[half_edges[half_edges[edge_to_left].next].origin].y == vertices[half_edges[edge_from_right].origin].y
                             && vertices[half_edges[half_edges[edge_to_left].next].origin].x < vertices[half_edges[edge_from_right].origin].x)));

                if (use_left_chain) {
                    // left chain vertex is higher or right chain is exhausted
                    edge_to_left = half_edges[edge_to_left].next;
                    vertices_of_face.emplace_back(half_edges[edge_to_left].origin);
                    vertex_is_from_left_chain.emplace_back(true);
                    if (half_edges[edge_to_left].origin == bottom_vertex_id) {
                        edge_to_left = -1;
                    }
                }
                else {
                    // right chain vertex is higher or left chain is exhausted
                    vertices_of_face.emplace_back(half_edges[edge_from_right].origin);
                    vertex_is_from_left_chain.emplace_back(false);
                    edge_from_right = half_edges[edge_from_right].previous;
                    if (half_edges[edge_from_right].origin == bottom_vertex_id) {
                        edge_from_right = -1;  // bottom vertex counts as on the left
                    }
                }
            }

            // go through the vertices in order and triangulate along the way
            deque<int> vertex_stack;  // used as a stack, but I need to access the bottom/front for proper triangles (hence "stack")
            vertex_stack.push_back(vertices_of_face[0]);
            vertex_stack.push_back(vertices_of_face[1]);
            bool last_vertex_was_on_left = vertex_is_from_left_chain[1];
            for (int i = 2, len = vertices_of_face.size(); i < len; i++) {  // all vertices except the first two
                if (last_vertex_was_on_left != vertex_is_from_left_chain[i]) {
                    // different chains;
                    // pop and triangulate all vertices (start at the bottom of the "stack" to get proper triangles),
                    // then push the one that was at the top of the "stack" and the currently processing one back on it
                    int last_popped_vertex = vertex_stack.front();
                    vertex_stack.pop_front();
                    for (int j = vertex_stack.size(); j > 0; j--) {
                        const int popped_vertex = vertex_stack.front();
                        vertex_stack.pop_front();
                        const vector<glm::tvec3<glm::tvec3<int16_t>>> temp =
                                create_triangles_for_geometry(floor_height, ceiling_height,
                                                              last_popped_vertex, popped_vertex, vertices_of_face[i],
                                                              vertex_is_from_left_chain[i], is_sky);
                        for (const glm::tvec3<glm::tvec3<int16_t>>& tri : temp) {
                            triangles.push_back(tri);
                        }
                        last_popped_vertex = popped_vertex;
                    }
                    vertex_stack.push_back(last_popped_vertex);
                    vertex_stack.push_back(vertices_of_face[i]);
                    last_vertex_was_on_left = vertex_is_from_left_chain[i];
                }
                else {
                    // same chain;
                    // here, use the vertices from the top of the "stack" for proper triangles
                    int last_popped_vertex = vertex_stack.back();
                    vertex_stack.pop_back();
                    glm::tvec2<int> a = {vertices[vertices_of_face[i]].x, vertices[vertices_of_face[i]].y};
                    glm::tvec2<int> b = {vertices[last_popped_vertex].x, vertices[last_popped_vertex].y};
                    glm::tvec2<int> c = {vertices[vertex_stack.back()].x, vertices[vertex_stack.back()].y};
                    int cross_prod = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
                    while (   (cross_prod <= 0 &&  vertex_is_from_left_chain[i])
                           || (cross_prod >= 0 && !vertex_is_from_left_chain[i])) {
                        const int popped_vertex = vertex_stack.back();
                        vertex_stack.pop_back();
                        if (cross_prod != 0) {
                            // skip the triangle if the vertices are collinear, as it would be a line
                            const vector<glm::tvec3<glm::tvec3<int16_t>>> temp =
                                    create_triangles_for_geometry(floor_height, ceiling_height,
                                                                  last_popped_vertex, popped_vertex, vertices_of_face[i],
                                                                  vertex_is_from_left_chain[i], is_sky);
                            for (const glm::tvec3<glm::tvec3<int16_t>>& tri : temp) {
                                triangles.push_back(tri);
                            }
                        }
                        last_popped_vertex = popped_vertex;
                        if (vertex_stack.empty()) {
                            break;
                        }
                        glm::tvec2<int> b = {vertices[last_popped_vertex].x, vertices[last_popped_vertex].y};
                        glm::tvec2<int> c = {vertices[vertex_stack.back()].x, vertices[vertex_stack.back()].y};
                        cross_prod = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
                    }
                    vertex_stack.push_back(last_popped_vertex);
                    vertex_stack.push_back(vertices_of_face[i]);
                }
            }
        }

        return triangles;
    }



    /*
     * Returns a pair of index and edge id.
     * The index is either the index where an edge was hit directly (for deleting that edge)
     * or the leaf where the new edge goes for insertion.
     * The edge id is either the edge that was hit exactly
     * or the closest edge to the left of the vertex (if any).
     *
     * Ignores the excluded_vertex_id in the search.
     * (Only checks origin and destination of the edge, since edges can't cross anyway.)
     * Defaults to -1 to not ignore any.
     *
     * Important: This method does not guarantee that the returned index is in range for the vector!
     * If you need to be able to write to that index, use get_index_and_allocate(vertex_id)
     * (which then calls this method).
     */
    pair<int, int> Active_edges_store::get_index(int vertex_id, int excluded_vertex_id) const {
        int current_closest_edge_id = -1;
        int index = 0;
        const int size_of_active_edge_ids = active_edge_ids.size();
        while (size_of_active_edge_ids > index && active_edge_ids[index] != -1) {
            // the direction of the edge to compare with has to be switched, so that "left of the edge"
            // actually refers to "left of the edge if positive y is up"
            // (only downward edges can be active)
            const int destination_id = edge_list.half_edges[edge_list.half_edges[active_edge_ids[index]].twin].origin;
            const Vertex& a = edge_list.vertices[destination_id];
            const int origin_id = edge_list.half_edges[active_edge_ids[index]].origin;
            const Vertex& b = edge_list.vertices[origin_id];
            const Vertex& c = edge_list.vertices[vertex_id];
            const int cross_prod = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
            if (cross_prod == 0) {
                // direct hit on edge
                if (   excluded_vertex_id == origin_id
                    || excluded_vertex_id == destination_id) {
                    // this edge has to be excluded from the search,
                    // pretend the vertex is barely to the left of the edge
                    index = index * 2 + 1;
                }
                else {
                    current_closest_edge_id = active_edge_ids[index];
                    return {index, current_closest_edge_id};
                }
            }
            else if (cross_prod > 0) {
                // vertex is left of edge at index
                // -> we are searching for an edge that is further left
                // -> left successor
                index = index * 2 + 1;
            }
            else {
                // remember this edge, in case we don't find a closer one
                current_closest_edge_id = active_edge_ids[index];
                // vertex is right of edge at index
                // -> we search if an edge that is further right exists
                // -> right successor
                index = index * 2 + 2;
            }
        }

        return {index, current_closest_edge_id};
    }

    /*
     * Calls get_index(...) and makes sure the returned index is in range for the vector
     * and can be accessed without going out of bounds.
     */
    pair<int, int> Active_edges_store::get_index_and_allocate(int vertex_id, int excluded_vertex_id) {
        const auto [index, edge_id] = get_index(vertex_id, excluded_vertex_id);
        const int size_of_active_edge_ids = active_edge_ids.size();
        if (size_of_active_edge_ids <= index) {
            active_edge_ids.reserve(index + 1);
            for (int i = active_edge_ids.size(); i < index + 1; i++) {
                active_edge_ids.emplace_back(-1);
            }
        }
        return {index, edge_id};
    }

    /*
     * Moves a node and its children.
     */
    void Active_edges_store::move_node_with_children(int source, int destination) {
        deque<pair<int, int>> to_move;  // from, to
        to_move.emplace_back(source, destination);

        // breadth-first execution to avoid overwriting child elements too early
        while (!to_move.empty()) {
            const auto [from, to] = to_move.front();
            to_move.pop_front();
            const int size_of_active_edge_ids = active_edge_ids.size();
            if (size_of_active_edge_ids <= from || active_edge_ids[from] == -1) {
                // from is leaf
                if (size_of_active_edge_ids > to) {
                    active_edge_ids[to] = -1;
                }
            }
            else {
                active_edge_ids[to] = active_edge_ids[from];
                active_edge_ids[from] = -1;
                // move children as well
                to_move.emplace_back(from * 2 + 1, to * 2 + 1);
                to_move.emplace_back(from * 2 + 2, to * 2 + 2);
            }
        }
    }

    /*
     * Adds an edge to the active edges.
     */
    void Active_edges_store::activate_edge(int edge_id) {
        // since edges are not allowed to cross each other,
        // we can check if one edge is left of another by only looking at its top-most vertex (which is origin);
        // for an edge to switch sides relative to another,
        // they'd have to intersect (which is not allowed!)
        // or one ends before they'd cross and is no longer active, making the problem obsolete;
        // in case we have two (or more) active edges with the same origin (but on different faces),
        // we have to exclude the origin vertex from the search to not overwrite another edge
        const int origin_id = edge_list.half_edges[edge_id].origin;
        const int index = get_index_and_allocate(origin_id, origin_id).first;
        active_edge_ids[index] = edge_id;
    }

    /*
     * Returns the ID of the edge directly to the left of the vertex.
     * Ignores the excluded_vertex_id in the search.
     */
    int Active_edges_store::get_edge_to_the_left(int vertex_id) const {
        return get_index(vertex_id, vertex_id).second;
    }

    /*
     * Removes an edge from the active edges.
     */
    void Active_edges_store::deactivate_edge(int edge_id) {
        edge_to_helper.erase(edge_id);

        // search the index of the edge to delete;
        // if multiple edges with the same origin vertex are active,
        // we need to pay attention to deactivate the correct one;
        // therefore, fuck the tree structure and just go through the vector, lol
        // (the other solution would have gotten quite messy,
        // because the tree nodes can get moved when deactivating edges)
        int index = -1;
        for (int i = 0, len = active_edge_ids.size(); i < len; i++) {
            if (active_edge_ids[i] == edge_id) {
                index = i;
                break;
            }
        }
        if (index == -1) {
            // edge not found
            cerr << "WARNING: Tried to deactivate an edge that was not found active!" << endl;
            return;
        }

        // delete the edge from the tree
        const int left_successor_index  = index * 2 + 1;
        const int right_successor_index = index * 2 + 2;
        const int size_of_active_edge_ids = active_edge_ids.size();
        const bool has_left_successor   = size_of_active_edge_ids > left_successor_index  && active_edge_ids[left_successor_index]  != -1;
        const bool has_right_successor  = size_of_active_edge_ids > right_successor_index && active_edge_ids[right_successor_index] != -1;
        if (!has_left_successor) {
            // has no left successor
            // -> replace edge to be deleted by its right successor if that exists
            move_node_with_children(right_successor_index, index);
        }
        else if (!has_right_successor) {
            // has no right successor
            // -> replace edge to be deleted by its left successor
            move_node_with_children(left_successor_index, index);
        }
        else {
            // find and replace by in-order successor
            int in_order_successor = right_successor_index;
            int in_order_succ_left_succ = in_order_successor * 2 + 1;
            while (size_of_active_edge_ids > in_order_succ_left_succ && active_edge_ids[in_order_succ_left_succ] != -1) {
                in_order_successor = in_order_succ_left_succ;
                in_order_succ_left_succ = in_order_succ_left_succ * 2 + 1;
            }

            active_edge_ids[index] = active_edge_ids[in_order_successor];
            int in_order_succ_right_succ = in_order_successor * 2 + 2;
            move_node_with_children(in_order_succ_right_succ, in_order_successor);
        }
    }

    /*
     * Sets the helper vertex for the edge.
     */
    void Active_edges_store::set_helper(int edge_id, int vertex_id) {
        edge_to_helper[edge_id] = vertex_id;
    }

    /*
     * Returns the ID of the current helper vertex for the edge.
     */
    int Active_edges_store::get_helper(int edge_id) const {
        return edge_to_helper.at(edge_id);
    }
}






















