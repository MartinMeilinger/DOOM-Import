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

#include <cstdint>
#include <glm/glm.hpp>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "debug_functions.h"
#include "extractor.h"
#include "geometry.h"
#include "polygon_triangulation.h"
#include "structuring.h"

using namespace std;
namespace PT = Polygon_Triangulation;

#ifndef DEBUG_FUNCTIONS
namespace Debug {
    // wrapped in a class, so it can be declared as a friend
    class Debug_functions {
    private:
    public:
        void check_what_lump_headers_are_there(const Lump_headers_structured& lump_headers_structured) const;

        const Map_geom_data create_test_object() const;

        void print_Map_geom_3D(const Map_geom_3D& map_geom_3D) const;

        const PT::Doubly_connected_edge_list_creation_helper create_test_edge_list_creation_helper() const;

        void print_edge_list(const PT::Doubly_connected_edge_list& doubly_connected_edge_list) const;

        void test_is_inside_polygon_face() const;
    };
}
#endif // DEBUG_FUNCTIONS


/*
 * Overloads operator<< for glm::tvec3<int16_t>.
 */
ostream& operator<<(ostream& out, const glm::tvec3<int16_t> vec) {
    out << "(" << vec.x << ", " << vec.y << ", " << vec.z << ")";
    return out;
}

/*
 * Overloads operator<< for glm::tvec3<int>.
 */
ostream& operator<<(ostream& out, const glm::tvec3<int> vec) {
    out << "(" << vec.x << ", " << vec.y << ", " << vec.z << ")";
    return out;
}

/*
 * Goes through the lump headers and prints whether they're present/which are present.
 *
 * Doesn't adhere to debug levels.
 * The checks are not exhaustive.
 */
void Debug::Debug_functions::check_what_lump_headers_are_there(const Lump_headers_structured& lump_headers_structured) const {
    cout << "It is here?" << endl;

    // single values
    cout << "PLAYPAL: " << (lump_headers_structured.playpal.name.compare("PLAYPAL") == 0 ? "yes"
                            : string("no, found ") + (lump_headers_structured.playpal.name.compare("") == 0 ? "empty"
                                : string("'") + lump_headers_structured.playpal.name + "'")) << endl;
    cout << "COLORMAP: " << (lump_headers_structured.colormap.name.compare("COLORMAP") == 0 ? "yes"
                            : string("no, found ") + (lump_headers_structured.colormap.name.compare("") == 0 ? "empty"
                                : string("'") + lump_headers_structured.colormap.name + "'")) << endl;
    cout << "ENDOOM: " << (lump_headers_structured.endoom.name.compare("ENDOOM") == 0 ? "yes"
                            : string("no, found ") + (lump_headers_structured.endoom.name.compare("") == 0 ? "empty"
                                : string("'") + lump_headers_structured.endoom.name + "'")) << endl;
    cout << "TEXTURE1: " << (lump_headers_structured.texture1.name.compare("TEXTURE1") == 0 ? "yes"
                            : string("no, found ") + (lump_headers_structured.texture1.name.compare("") == 0 ? "empty"
                                : string("'") + lump_headers_structured.texture1.name + "'")) << endl;
    cout << "TEXTURE2: " << (lump_headers_structured.texture2.name.compare("TEXTURE2") == 0 ? "yes"
                            : string("no, found ") + (lump_headers_structured.texture2.name.compare("") == 0 ? "empty"
                                : string("'") + lump_headers_structured.texture2.name + "'")) << endl;
    cout << "PNAMES: " << (lump_headers_structured.pnames.name.compare("PNAMES") == 0 ? "yes"
                            : string("no, found ") + (lump_headers_structured.pnames.name.compare("") == 0 ? "empty"
                                : string("'") + lump_headers_structured.pnames.name + "'")) << endl;
    cout << "GENMIDI: " << (lump_headers_structured.genmidi.name.compare("GENMIDI") == 0 ? "yes"
                            : string("no, found ") + (lump_headers_structured.genmidi.name.compare("") == 0 ? "empty"
                                : string("'") + lump_headers_structured.genmidi.name + "'")) << endl;
    cout << "DMXGUS: " << ((lump_headers_structured.dmxgus.name.compare("DMXGUS") == 0 || lump_headers_structured.dmxgus.name.compare("DMXGUSC") == 0) ? "yes"
                            : string("no, found ") + (lump_headers_structured.dmxgus.name.compare("") == 0 ? "empty"
                                : string("'") + lump_headers_structured.dmxgus.name + "'")) << endl;

    // vectors
    cout << "DEMOs: ";
    for (int i = 0; i < lump_headers_structured.demos.size(); i++) {
        cout << lump_headers_structured.demos[i].name << ", ";
    }
    cout << endl;

    cout << "MAPs: ";
    for (int i = 0; i < lump_headers_structured.maps.size(); i++) {
        cout << lump_headers_structured.maps[i].map_name << ", ";
    }
    cout << endl;

    // idgaf about sound effects and music right now

    cout << "(assumed) SCREENs: ";
    for (int i = 0; i < lump_headers_structured.screens.size(); i++) {
        cout << lump_headers_structured.screens[i].name << ", ";
    }
    cout << endl;

    // not gonna bother with sprites/textures either rn (at least not here)

    cout << "other stuff:" << endl;
    for (int i = 0; i < lump_headers_structured.other_stuff.size(); i++) {
        cout << "name: " << std::left << setw(9) << (lump_headers_structured.other_stuff[i].name + ",")
             << " lump location " << std::right << setw(8) << lump_headers_structured.other_stuff[i].location << ","
             << " size " << std::right << setw(5) << lump_headers_structured.other_stuff[i].size << endl;
    }
}

/*
 * Returns a test Map_geom_data object.
 *
 * Only contains the values important for geometry
 * and ignores everything else, for example textures.
 */
const Map_geom_data Debug::Debug_functions::create_test_object() const {
    Map_geom_data test_object;
    test_object.map_name = "test-object";

    test_object.vertices.push_back(glm::tvec2<int16_t>{1, 1});
    test_object.vertices.push_back(glm::tvec2<int16_t>{3, 1});
    test_object.vertices.push_back(glm::tvec2<int16_t>{3, 4});
    test_object.vertices.push_back(glm::tvec2<int16_t>{1, 4});
    test_object.vertices.push_back(glm::tvec2<int16_t>{3, 2});
    test_object.vertices.push_back(glm::tvec2<int16_t>{4, 2});
    test_object.vertices.push_back(glm::tvec2<int16_t>{4, 3});
    test_object.vertices.push_back(glm::tvec2<int16_t>{3, 3});
    test_object.vertices.push_back(glm::tvec2<int16_t>{4, 1});
    test_object.vertices.push_back(glm::tvec2<int16_t>{6, 1});
    test_object.vertices.push_back(glm::tvec2<int16_t>{6, 4});
    test_object.vertices.push_back(glm::tvec2<int16_t>{4, 4});

    Linedef linedef;
    linedef.vertex1 = 0;
    linedef.vertex2 = 1;
    linedef.sidedef_front = 0;
    linedef.sidedef_back = -1;
    test_object.linedefs.push_back(linedef);
    linedef.vertex1 = 1;
    linedef.vertex2 = 4;
    linedef.sidedef_front = 1;
    linedef.sidedef_back = -1;
    test_object.linedefs.push_back(linedef);
    linedef.vertex1 = 4;
    linedef.vertex2 = 7;
    linedef.sidedef_front = 2;
    linedef.sidedef_back = 3;
    test_object.linedefs.push_back(linedef);
    linedef.vertex1 = 7;
    linedef.vertex2 = 2;
    linedef.sidedef_front = 4;
    linedef.sidedef_back = -1;
    test_object.linedefs.push_back(linedef);
    linedef.vertex1 = 2;
    linedef.vertex2 = 3;
    linedef.sidedef_front = 5;
    linedef.sidedef_back = -1;
    test_object.linedefs.push_back(linedef);
    linedef.vertex1 = 3;
    linedef.vertex2 = 0;
    linedef.sidedef_front = 6;
    linedef.sidedef_back = -1;
    test_object.linedefs.push_back(linedef);

    linedef.vertex1 = 4;
    linedef.vertex2 = 5;
    linedef.sidedef_front = 7;
    linedef.sidedef_back = -1;
    test_object.linedefs.push_back(linedef);
    linedef.vertex1 = 5;
    linedef.vertex2 = 6;
    linedef.sidedef_front = 8;
    linedef.sidedef_back = 9;
    test_object.linedefs.push_back(linedef);
    linedef.vertex1 = 6;
    linedef.vertex2 = 7;
    linedef.sidedef_front = 10;
    linedef.sidedef_back = -1;
    test_object.linedefs.push_back(linedef);

    linedef.vertex1 = 5;
    linedef.vertex2 = 8;
    linedef.sidedef_front = 11;
    linedef.sidedef_back = -1;
    test_object.linedefs.push_back(linedef);
    linedef.vertex1 = 8;
    linedef.vertex2 = 9;
    linedef.sidedef_front = 12;
    linedef.sidedef_back = -1;
    test_object.linedefs.push_back(linedef);
    linedef.vertex1 = 9;
    linedef.vertex2 = 10;
    linedef.sidedef_front = 13;
    linedef.sidedef_back = -1;
    test_object.linedefs.push_back(linedef);
    linedef.vertex1 = 10;
    linedef.vertex2 = 11;
    linedef.sidedef_front = 14;
    linedef.sidedef_back = -1;
    test_object.linedefs.push_back(linedef);
    linedef.vertex1 = 11;
    linedef.vertex2 = 6;
    linedef.sidedef_front = 15;
    linedef.sidedef_back = -1;
    test_object.linedefs.push_back(linedef);

    Sidedef sidedef;
    sidedef.sector = 0; // sidedefs 0-2
    test_object.sidedefs.push_back(sidedef);
    test_object.sidedefs.push_back(sidedef);
    test_object.sidedefs.push_back(sidedef);
    sidedef.sector = 1; // sidedef 3
    test_object.sidedefs.push_back(sidedef);
    sidedef.sector = 0; // sidedefs 4-6
    test_object.sidedefs.push_back(sidedef);
    test_object.sidedefs.push_back(sidedef);
    test_object.sidedefs.push_back(sidedef);
    sidedef.sector = 1; // sidedefs 7-8
    test_object.sidedefs.push_back(sidedef);
    test_object.sidedefs.push_back(sidedef);
    sidedef.sector = 2; // sidedef 9
    test_object.sidedefs.push_back(sidedef);
    sidedef.sector = 1; // sidedef 10
    test_object.sidedefs.push_back(sidedef);
    sidedef.sector = 2; // sidedefs 11-15
    test_object.sidedefs.push_back(sidedef);
    test_object.sidedefs.push_back(sidedef);
    test_object.sidedefs.push_back(sidedef);
    test_object.sidedefs.push_back(sidedef);
    test_object.sidedefs.push_back(sidedef);

    Sector sector;
    sector.floor_height = 0;
    sector.ceiling_height = 3;
    test_object.sectors.push_back(sector);
    sector.floor_height = 1;
    sector.ceiling_height = 2;
    test_object.sectors.push_back(sector);
    sector.floor_height = 1;
    sector.ceiling_height = 3;
    test_object.sectors.push_back(sector);

    return test_object;
}

/*
 * Prints all vertices and triangles of the Map_geom_3D object.
 */
void Debug::Debug_functions::print_Map_geom_3D(const Map_geom_3D& map_geom_3D) const {
    cout << endl << "vertices:" << endl;
    for (auto vert : map_geom_3D.get_all_vertices()) {
        cout << vert << endl;
    }
    cout << endl << "triangles:" << endl;
    for (auto tri : map_geom_3D.get_all_triangles()) {
        cout << tri << endl;
    }
}

/*
 * Creates an example Doubly_connected_edge_list_creation_helper.
 */
const PT::Doubly_connected_edge_list_creation_helper Debug::Debug_functions::create_test_edge_list_creation_helper() const {
    PT::Doubly_connected_edge_list_creation_helper edge_list;

    // begin 4-vertex hole, but don't finish it yet
    edge_list.add_edge(glm::tvec2<int16_t>{ 7,  6}, glm::tvec2<int16_t>{ 6,  8});
    edge_list.add_edge(glm::tvec2<int16_t>{ 6,  8}, glm::tvec2<int16_t>{ 8,  8});

    // main boundary
    edge_list.add_edge(glm::tvec2<int16_t>{ 6, 10}, glm::tvec2<int16_t>{ 3,  8});
    edge_list.add_edge(glm::tvec2<int16_t>{ 3,  8}, glm::tvec2<int16_t>{ 5,  7});
    edge_list.add_edge(glm::tvec2<int16_t>{ 5,  7}, glm::tvec2<int16_t>{ 4,  5});
    edge_list.add_edge(glm::tvec2<int16_t>{ 4,  5}, glm::tvec2<int16_t>{ 2,  6});
    edge_list.add_edge(glm::tvec2<int16_t>{ 2,  6}, glm::tvec2<int16_t>{ 1,  3});
    edge_list.add_edge(glm::tvec2<int16_t>{ 1,  3}, glm::tvec2<int16_t>{ 3,  1});
    edge_list.add_edge(glm::tvec2<int16_t>{ 3,  1}, glm::tvec2<int16_t>{ 6,  2});
    edge_list.add_edge(glm::tvec2<int16_t>{ 6,  2}, glm::tvec2<int16_t>{ 9,  1});
    edge_list.add_edge(glm::tvec2<int16_t>{ 9,  1}, glm::tvec2<int16_t>{ 8,  4});
    edge_list.add_edge(glm::tvec2<int16_t>{ 8,  4}, glm::tvec2<int16_t>{10,  3});
    edge_list.add_edge(glm::tvec2<int16_t>{10,  3}, glm::tvec2<int16_t>{11,  5});
    edge_list.add_edge(glm::tvec2<int16_t>{11,  5}, glm::tvec2<int16_t>{ 9,  6});
    edge_list.add_edge(glm::tvec2<int16_t>{ 9,  6}, glm::tvec2<int16_t>{10, 10});
    edge_list.add_edge(glm::tvec2<int16_t>{10, 10}, glm::tvec2<int16_t>{ 8,  9});
    edge_list.add_edge(glm::tvec2<int16_t>{ 8,  9}, glm::tvec2<int16_t>{ 6, 10});

    // continue 4-vertex hole, but still don't finish it
    edge_list.add_edge(glm::tvec2<int16_t>{ 8,  8}, glm::tvec2<int16_t>{ 9,  7});

    // 3-vertex hole
    edge_list.add_edge(glm::tvec2<int16_t>{ 3,  4}, glm::tvec2<int16_t>{ 5,  3});
    edge_list.add_edge(glm::tvec2<int16_t>{ 5,  3}, glm::tvec2<int16_t>{ 4,  2});
    edge_list.add_edge(glm::tvec2<int16_t>{ 4,  2}, glm::tvec2<int16_t>{ 3,  4});

    // finish 4-vertex hole
    edge_list.add_edge(glm::tvec2<int16_t>{ 9,  7}, glm::tvec2<int16_t>{ 7,  6});

    return edge_list;
}

/*
 * Prints all contents of a Doubly_connected_edge_list.
 */
void Debug::Debug_functions::print_edge_list(const PT::Doubly_connected_edge_list& doubly_connected_edge_list) const {
    cout << "doubly connected edge list:" << endl;
    cout << "  vertices:" << endl;
    const vector<PT::Vertex>& vertices = doubly_connected_edge_list.get_all_vertices();
    for (int i = 0; i < vertices.size(); i++) {
        cout << "\t id: " << setw(2) << i << ", coords: " << setw(5) << vertices[i].x << "/" << setw(5) << vertices[i].y << ","
             << " incident edge id: " << setw(3) << vertices[i].incident_edge << endl;
    }
    cout << "  half edges:" << endl;
    const vector<PT::Half_edge>& half_edges = doubly_connected_edge_list.get_all_half_edges();
    for (int i = 0; i < half_edges.size(); i++) {
        cout << "\t id: " << setw(3) << i << ", origin: " << setw(2) << half_edges[i].origin << ", twin: " << setw(3) << half_edges[i].twin << ","
             << " next: " << setw(3) << half_edges[i].next << ", previous: " << setw(3) << half_edges[i].previous << ","
             << " incident face: " << half_edges[i].incident_face << endl;
    }
    cout << "  faces:" << endl;
    const vector<PT::Face>& faces = doubly_connected_edge_list.get_all_faces();
    for (int i = 0; i < faces.size(); i++) {
        cout << "\t id: " << i << ", outer component: " << setw(3) << faces[i].outer_component << ","
             << " inner components: [";
        const vector<int>& inner_components = faces[i].inner_components;
        if (!inner_components.empty()) {
            for (int i = 0; i < inner_components.size() - 1; i++) {
                cout << setw(3) << inner_components[i] << ", ";
            }
            cout << setw(3) << inner_components[inner_components.size() - 1];
        }
        cout << "]" << endl;
    }
    cout << "  main faces: [";
    const vector<int>& main_faces = doubly_connected_edge_list.get_main_faces();
    if (!main_faces.empty()) {
        for (int i = 0; i < main_faces.size() - 1; i++) {
            cout << main_faces[i] << ", ";
        }
        cout << main_faces[main_faces.size() - 1];
    }
    cout << "]" << endl << endl;
}

/*
 * Tests the member function is_inside_polygon_face() of Doubly_connected_edge_list_creation_helper.
 */
void Debug::Debug_functions::test_is_inside_polygon_face() const {
    PT::Doubly_connected_edge_list_creation_helper edge_list;

    // outer boundary
    edge_list.add_edge(glm::tvec2<int16_t>{ 5, 10}, glm::tvec2<int16_t>{ 2,  6});
    edge_list.add_edge(glm::tvec2<int16_t>{ 2,  6}, glm::tvec2<int16_t>{ 2,  4});
    edge_list.add_edge(glm::tvec2<int16_t>{ 2,  4}, glm::tvec2<int16_t>{ 5,  4});
    edge_list.add_edge(glm::tvec2<int16_t>{ 5,  4}, glm::tvec2<int16_t>{ 8,  2});
    edge_list.add_edge(glm::tvec2<int16_t>{ 8,  2}, glm::tvec2<int16_t>{ 8,  4});
    edge_list.add_edge(glm::tvec2<int16_t>{ 8,  4}, glm::tvec2<int16_t>{ 8,  6});
    edge_list.add_edge(glm::tvec2<int16_t>{ 8,  6}, glm::tvec2<int16_t>{ 5, 10});

    // hole
    edge_list.add_edge(glm::tvec2<int16_t>{ 5,  8}, glm::tvec2<int16_t>{ 6,  6});
    edge_list.add_edge(glm::tvec2<int16_t>{ 6,  6}, glm::tvec2<int16_t>{ 4,  6});
    edge_list.add_edge(glm::tvec2<int16_t>{ 4,  6}, glm::tvec2<int16_t>{ 5,  8});

    vector<glm::tvec2<int16_t>> test_points(12);
    vector<bool> expected_results(12);
    test_points[0] = {3, 9};   expected_results[0]  = false;
    test_points[1] = {5, 9};   expected_results[1]  = true;
    test_points[2] = {7, 9};   expected_results[2]  = false;
    test_points[3] = {5, 7};   expected_results[3]  = false;
    test_points[4] = {10, 6};  expected_results[4]  = false;
    test_points[5] = {3, 5};   expected_results[5]  = true;
    test_points[6] = {5, 5};   expected_results[6]  = true;
    test_points[7] = {1, 4};   expected_results[7]  = false;
    test_points[8] = {7, 4};   expected_results[8]  = true;
    test_points[9] = {10, 4};  expected_results[9]  = false;
    test_points[10] = {4, 3};  expected_results[10] = false;
    test_points[11] = {4, 1};  expected_results[11] = false;

    for (int i = 0; i < test_points.size(); i++) {
        const bool result = edge_list.is_inside_polygon_face(test_points[i], edge_list.main_faces[0]);
        cout << "point (" << setw(2) << test_points[i].x << ", " << setw(2) << test_points[i].y
             << ") is " << (result ? "inside  " : "outside ") << "the polygon, which is "
             << (result == expected_results[i] ? "correct." : "NOT CORRECT!!!") << endl;
    }
}












