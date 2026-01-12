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
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <glm/glm.hpp>
#include <iomanip>
#include <iostream>
#include <map>
#include <png++/png.hpp>
#include <string>
#include <vector>

#include "cmdline.h"
#include "debug_functions.h"
#include "extractor.h"
#include "geometry.h"
#include "polygon_triangulation.h"
#include "structuring.h"
#include "textured_geometry.h"
#include "textures.h"

using namespace std;
namespace PT = Polygon_Triangulation;
namespace fs = std::filesystem;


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
 * Overloads operator<< for Polygon_Triangulation::Vertex_type.
 */
ostream& operator<<(ostream& out, const PT::Vertex_type vertex_type) {
    switch (vertex_type) {
    case PT::Vertex_type::START:
        out << "START";
        break;
    case PT::Vertex_type::END:
        out << "END";
        break;
    case PT::Vertex_type::SPLIT:
        out << "SPLIT";
        break;
    case PT::Vertex_type::MERGE:
        out << "MERGE";
        break;
    case PT::Vertex_type::REGULAR:
        out << "REGULAR";
        break;
    }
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
    for (int i = 0, len = lump_headers_structured.demos.size(); i < len; i++) {
        cout << lump_headers_structured.demos[i].name << ", ";
    }
    cout << endl;

    cout << "MAPs: ";
    for (int i = 0, len = lump_headers_structured.maps.size(); i < len; i++) {
        cout << lump_headers_structured.maps[i].map_name << ", ";
    }
    cout << endl;

    // idgaf about sound effects and music right now

    cout << "(assumed) SCREENs: ";
    for (int i = 0, len = lump_headers_structured.screens.size(); i < len; i++) {
        cout << lump_headers_structured.screens[i].name << ", ";
    }
    cout << endl;

    // not gonna bother with sprites/textures either rn (at least not here)

    cout << "other stuff:" << endl;
    for (int i = 0, len = lump_headers_structured.other_stuff.size(); i < len; i++) {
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
 * If you want to visualize the result,
 * I recommend using squared paper to draw the vertices and edges.
 * The dimensions are ca. 25x18 units and all coordinates are in the positive.
 */
const PT::Doubly_connected_edge_list_creation_helper Debug::Debug_functions::create_test_edge_list_creation_helper() const {
    PT::Doubly_connected_edge_list_creation_helper edge_list;

    // begin 4-vertex hole, but don't finish it yet
    edge_list.add_edge(glm::tvec2<int16_t>{ 7,  6}, glm::tvec2<int16_t>{ 6,  8});
    edge_list.add_edge(glm::tvec2<int16_t>{ 6,  8}, glm::tvec2<int16_t>{ 8,  8});

    // begin outer boundary of the surrounding polygon on the right
    // in two different parts to test merging them later
    // part 1
    edge_list.add_edge(glm::tvec2<int16_t>{12, 11}, glm::tvec2<int16_t>{12,  9});
    edge_list.add_edge(glm::tvec2<int16_t>{12,  9}, glm::tvec2<int16_t>{12,  7});
    // part 2
    edge_list.add_edge(glm::tvec2<int16_t>{23,  7}, glm::tvec2<int16_t>{19, 11});
    edge_list.add_edge(glm::tvec2<int16_t>{19, 11}, glm::tvec2<int16_t>{19, 13});
    edge_list.add_edge(glm::tvec2<int16_t>{19, 13}, glm::tvec2<int16_t>{18, 16});

    // surrounded polygon on the right
    edge_list.add_edge(glm::tvec2<int16_t>{15, 10}, glm::tvec2<int16_t>{17, 10});
    edge_list.add_edge(glm::tvec2<int16_t>{17, 10}, glm::tvec2<int16_t>{17, 12});
    edge_list.add_edge(glm::tvec2<int16_t>{17, 12}, glm::tvec2<int16_t>{16, 13});
    edge_list.add_edge(glm::tvec2<int16_t>{16, 13}, glm::tvec2<int16_t>{15, 12});
    edge_list.add_edge(glm::tvec2<int16_t>{15, 12}, glm::tvec2<int16_t>{15, 10});

    // hole between the polygons on the right
    edge_list.add_edge(glm::tvec2<int16_t>{18,  9}, glm::tvec2<int16_t>{14,  9});
    edge_list.add_edge(glm::tvec2<int16_t>{14,  9}, glm::tvec2<int16_t>{14, 11});
    edge_list.add_edge(glm::tvec2<int16_t>{14, 11}, glm::tvec2<int16_t>{14, 14});
    edge_list.add_edge(glm::tvec2<int16_t>{14, 14}, glm::tvec2<int16_t>{17, 15});
    edge_list.add_edge(glm::tvec2<int16_t>{17, 15}, glm::tvec2<int16_t>{18,  9});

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

    // finish surrounding polygon on the right
    // merge at top
    edge_list.add_edge(glm::tvec2<int16_t>{18, 16}, glm::tvec2<int16_t>{15, 16});
    edge_list.add_edge(glm::tvec2<int16_t>{15, 16}, glm::tvec2<int16_t>{13, 16});
    edge_list.add_edge(glm::tvec2<int16_t>{13, 16}, glm::tvec2<int16_t>{12, 11});
    // close at its bottom
    // the multiple vertices in a row a for testing collinearity stuff
    edge_list.add_edge(glm::tvec2<int16_t>{12,  7}, glm::tvec2<int16_t>{14,  7});
    edge_list.add_edge(glm::tvec2<int16_t>{14,  7}, glm::tvec2<int16_t>{16,  7});
    edge_list.add_edge(glm::tvec2<int16_t>{16,  7}, glm::tvec2<int16_t>{18,  7});
    edge_list.add_edge(glm::tvec2<int16_t>{18,  7}, glm::tvec2<int16_t>{20,  7});
    edge_list.add_edge(glm::tvec2<int16_t>{20,  7}, glm::tvec2<int16_t>{22,  6});
    edge_list.add_edge(glm::tvec2<int16_t>{22,  6}, glm::tvec2<int16_t>{23,  7});

    return edge_list;
}

/*
 * Tests the creation of a Doubly_connected_edge_list by using the helper returned from
 * create_test_edge_list_creation_helper() and checking the resulting edge_list.
 */
void Debug::Debug_functions::test_edge_list_creation() const {
    const PT::Doubly_connected_edge_list edge_list(create_test_edge_list_creation_helper());

    // print_edge_list(edge_list);
    // cout << endl;

    cout << "The test edge list has " << edge_list.vertices.size() << " vertices,\t\t\t\t\t\t\t\t\t which is "
         << (edge_list.vertices.size() == 46 ? "correct." : "NOT CORRECT!!!") << endl;
    cout << "The test edge list has " << edge_list.half_edges.size() << " half-edges,\t\t\t\t\t\t\t\t\t which is "
         << (edge_list.half_edges.size() == 92 ? "correct." : "NOT CORRECT!!!") << endl;
    cout << "The test edge list has " << edge_list.faces.size() << " faces (including the outer face),\t\t\t\t\t\t which is "
         << (edge_list.faces.size() == 7 ? "correct." : "NOT CORRECT!!!") << endl;
    cout << "Out of those faces, " << edge_list.main_faces.size() << " are main faces,\t\t\t\t\t\t\t\t\t which is "
         << (edge_list.main_faces.size() == 3 ? "correct." : "NOT CORRECT!!!") << endl;
    cout << "The outer face has " << edge_list.faces[0].inner_components.size() << " inner components,\t\t\t\t\t\t\t\t\t which is "
         << (edge_list.faces[0].inner_components.size() == 2 ? "correct." : "NOT CORRECT!!!") << endl;

    if (edge_list.main_faces.size() == 3) {
        cout << "The main faces have "
             << edge_list.faces[edge_list.main_faces[0]].inner_components.size() << ", "
             << edge_list.faces[edge_list.main_faces[1]].inner_components.size() << " and "
             << edge_list.faces[edge_list.main_faces[2]].inner_components.size()
             << " inner components, respectively,\t\t\t\t\t\t which is ";
        vector<int> inner_component_count(5);  // (initialized to zeros, with some buffer)
        for (const int main_face : edge_list.main_faces) {
            inner_component_count[edge_list.faces[main_face].inner_components.size()]++;
        }
        if (   inner_component_count[0] == 1
            && inner_component_count[1] == 1
            && inner_component_count[2] == 1
            && inner_component_count[3] == 0
            && inner_component_count[4] == 0) {
            // one main face has 0 inner components, another 1, and the remaining face has 2
            cout << "correct." << endl;
        }
        else {
            cout << "NOT CORRECT!!!" << endl;
        }
    }

    if (edge_list.faces.size() - edge_list.main_faces.size() == 4) {
        vector<int> non_main_faces;
        non_main_faces.reserve(4);
        for (int face = 0, len = edge_list.faces.size(); face < len; face++) {
            if (find(edge_list.main_faces.begin(), edge_list.main_faces.end(), face) != edge_list.main_faces.end()) {
                continue;  // skip main faces
            }
            non_main_faces.emplace_back(face);
        }
        cout << "The non-main faces have "
             << edge_list.faces[non_main_faces[0]].inner_components.size() << ", "
             << edge_list.faces[non_main_faces[1]].inner_components.size() << ", "
             << edge_list.faces[non_main_faces[2]].inner_components.size() << " and "
             << edge_list.faces[non_main_faces[3]].inner_components.size()
             << " inner components, respectively,\t\t\t\t\t which is ";
        vector<int> inner_component_count(5);  // (initialized to zeros, with some buffer)
        for (const int face : non_main_faces) {
            inner_component_count[edge_list.faces[face].inner_components.size()]++;
        }
        if (   inner_component_count[0] == 2
            && inner_component_count[1] == 1
            && inner_component_count[2] == 1
            && inner_component_count[3] == 0
            && inner_component_count[4] == 0) {
            // two non-main faces have 0 inner components, one has 1 and the other has 2
            cout << "correct." << endl;
        }
        else {
            cout << "NOT CORRECT!!!" << endl;
        }
    }

    map<PT::Vertex_type, int> vertex_types_counter{
            {PT::Vertex_type::START, 0},
            {PT::Vertex_type::END, 0},
            {PT::Vertex_type::SPLIT, 0},
            {PT::Vertex_type::MERGE, 0},
            {PT::Vertex_type::REGULAR, 0}
    };
    for (const PT::Vertex& vertex : edge_list.vertices) {
        for (const auto& [vertex_type, _, __] : vertex.vertex_types) {
            vertex_types_counter[vertex_type]++;
        }
    }
    cout << "There are " << vertex_types_counter[PT::Vertex_type::START] << " START vertices, "
         << vertex_types_counter[PT::Vertex_type::END] << " END vertices, "
         << vertex_types_counter[PT::Vertex_type::SPLIT] << " SPLIT vertices, "
         << vertex_types_counter[PT::Vertex_type::MERGE] << " MERGE vertices and "
         << vertex_types_counter[PT::Vertex_type::REGULAR] << " REGULAR vertices,\t which is ";
    if (   vertex_types_counter[PT::Vertex_type::START]   == 5
        && vertex_types_counter[PT::Vertex_type::END]     == 5
        && vertex_types_counter[PT::Vertex_type::SPLIT]   == 5
        && vertex_types_counter[PT::Vertex_type::MERGE]   == 5
        && vertex_types_counter[PT::Vertex_type::REGULAR] == 26) {
        cout << "correct." << endl;
    }
    else {
        cout << "NOT CORRECT!!!" << endl;
    }

    cout << endl;
    cout << "Checking whether the incident edges of the vertices actually have that vertex as their origin... \t" << std::flush;
    int fail_count = 0;
    for (int vertex_id = 0, len = edge_list.vertices.size(); vertex_id < len; vertex_id++) {
        const int incident_edge = edge_list.vertices[vertex_id].incident_edge;
        const int origin = edge_list.half_edges[incident_edge].origin;
        if (vertex_id != origin) {
            cout << endl << "FAIL: Incident edge " << setw(2) << incident_edge << " of vertex " << setw(2) << vertex_id
                 << " has vertex id " << setw(2) << origin << " as origin!" << std::flush;
            fail_count++;
        }
    }
    if (fail_count == 0) {
        cout << "Success." << endl;
    }
    else {
        cout << endl << "There were " << fail_count << " failures!!" << endl;
    }

    cout << "Checking whether the twin half-edge of the twin half-edge is the half-edge itself... \t\t\t" << std::flush;
    fail_count = 0;
    for (int edge_id = 0, len = edge_list.half_edges.size(); edge_id < len; edge_id++) {
        const int twin_of_twin = edge_list.half_edges[edge_list.half_edges[edge_id].twin].twin;
        if (edge_id != twin_of_twin) {
            cout << endl << "FAIL: The twin of the twin of the half-edge " << setw(2) << edge_id
                 << " is the half-edge with ID " << setw(2) << twin_of_twin << "!" << std::flush;
            fail_count++;
        }
    }
    if (fail_count == 0) {
        cout << "Success." << endl;
    }
    else {
        cout << endl << "There were " << fail_count << " failures!!" << endl;
    }

    cout << "Checking whether the previous half-edge of the next half-edge is the half-edge itself... \t\t" << std::flush;
    fail_count = 0;
    for (int edge_id = 0, len = edge_list.half_edges.size(); edge_id < len; edge_id++) {
        const int previous_of_next = edge_list.half_edges[edge_list.half_edges[edge_id].next].previous;
        if (edge_id != previous_of_next) {
            cout << endl << "FAIL: The previous of the next of the half-edge " << setw(2) << edge_id
                 << " is the half-edge with ID " << setw(2) << previous_of_next << "!" << std::flush;
            fail_count++;
        }
    }
    if (fail_count == 0) {
        cout << "Success." << endl;
    }
    else {
        cout << endl << "There were " << fail_count << " failures!!" << endl;
    }

    cout << "Checking whether the next half-edge of the previous half-edge is the half-edge itself... \t\t" << std::flush;
    fail_count = 0;
    for (int edge_id = 0, len = edge_list.half_edges.size(); edge_id < len; edge_id++) {
        const int next_of_previous = edge_list.half_edges[edge_list.half_edges[edge_id].previous].next;
        if (edge_id != next_of_previous) {
            cout << endl << "FAIL: The next of the previous of the half-edge " << setw(2) << edge_id
                 << " is the half-edge with ID " << setw(2) << next_of_previous << "!" << std::flush;
            fail_count++;
        }
    }
    if (fail_count == 0) {
        cout << "Success." << endl;
    }
    else {
        cout << endl << "There were " << fail_count << " failures!!" << endl;
    }

    // no unclosed components
    cout << "Checking whether the incident face of the twin half-edge is a different face... \t\t\t" << std::flush;
    fail_count = 0;
    for (int edge_id = 0, len = edge_list.half_edges.size(); edge_id < len; edge_id++) {
        const int incident_face = edge_list.half_edges[edge_id].incident_face;
        const int incident_face_of_twin = edge_list.half_edges[edge_list.half_edges[edge_id].twin].incident_face;
        if (incident_face == incident_face_of_twin) {
            cout << endl << "FAIL: The incident face of the half-edge " << setw(2) << edge_id
                 << " is " << incident_face << ", which is the same for the half-edge's twin!" << std::flush;
            fail_count++;
        }
    }
    if (fail_count == 0) {
        cout << "Success." << endl;
    }
    else {
        cout << endl << "There were " << fail_count << " failures!!" << endl;
    }

    cout << "Checking whether the faces don't include their boundary as an inner component... \t\t\t" << std::flush;
    fail_count = 0;
    for (int face = 0, len = edge_list.faces.size(); face < len; face++) {
        for (const int component : edge_list.faces[face].inner_components) {
            if (   edge_list.is_same_component(component, edge_list.faces[face].outer_component)
                || edge_list.is_same_component(edge_list.half_edges[component].twin, edge_list.faces[face].outer_component)) {
                cout << endl << "FAIL: The face " << face
                     << " has its boundary as an inner component!" << std::flush;
                fail_count++;
            }
        }
    }
    if (fail_count == 0) {
        cout << "Success." << endl;
    }
    else {
        cout << endl << "There were " << fail_count << " failures!!" << endl;
    }
}

/*
 * Prints all contents of a Doubly_connected_edge_list.
 */
void Debug::Debug_functions::print_edge_list(const PT::Doubly_connected_edge_list& doubly_connected_edge_list) const {
    cout << "doubly connected edge list:" << endl;
    cout << "  vertices:" << endl;
    const vector<PT::Vertex>& vertices = doubly_connected_edge_list.get_all_vertices();
    for (int i = 0, len = vertices.size(); i < len; i++) {
        cout << "\t id: " << setw(2) << i << ", coords: " << setw(5) << vertices[i].x << "/" << setw(5) << vertices[i].y << ","
             << " incident edge id: " << setw(3) << vertices[i].incident_edge << ","
             << " vertex types and related edges: [";
        const int number_of_vertex_types = vertices[i].vertex_types.size();
        if (number_of_vertex_types > 0) {
            for (int j = 0; j < number_of_vertex_types - 1; j++) {
                const auto [vertex_type, following_edge_id, previous_edge_id] = vertices[i].vertex_types[j];
                cout << "(" << vertex_type << ", " << following_edge_id << ", " << previous_edge_id << "), ";
            }
            const auto [vertex_type, following_edge_id, previous_edge_id] = vertices[i].vertex_types[number_of_vertex_types - 1];
            cout << "(" << vertex_type << ", " << following_edge_id << ", " << previous_edge_id << ")";
        }
        cout << "]" << endl;
    }
    cout << "  half edges:" << endl;
    const vector<PT::Half_edge>& half_edges = doubly_connected_edge_list.get_all_half_edges();
    for (int i = 0, len = half_edges.size(); i < len; i++) {
        cout << "\t id: " << setw(3) << i << ", origin: " << setw(2) << half_edges[i].origin << ", twin: " << setw(3) << half_edges[i].twin << ","
             << " next: " << setw(3) << half_edges[i].next << ", previous: " << setw(3) << half_edges[i].previous << ","
             << " incident face: " << half_edges[i].incident_face << endl;
    }
    cout << "  faces:" << endl;
    const vector<PT::Face>& faces = doubly_connected_edge_list.get_all_faces();
    for (int i = 0, len = faces.size(); i < len; i++) {
        cout << "\t id: " << i << ", outer component: " << setw(3) << faces[i].outer_component << ","
             << " inner components: [";
        const vector<int>& inner_components = faces[i].inner_components;
        if (!inner_components.empty()) {
            for (int i = 0, len = inner_components.size() - 1; i < len; i++) {
                cout << setw(3) << inner_components[i] << ", ";
            }
            cout << setw(3) << inner_components[inner_components.size() - 1];
        }
        cout << "]" << endl;
    }
    cout << "  main faces: [";
    const vector<int>& main_faces = doubly_connected_edge_list.get_main_faces();
    if (!main_faces.empty()) {
        for (int i = 0, len = main_faces.size() - 1; i < len; i++) {
            cout << main_faces[i] << ", ";
        }
        cout << main_faces[main_faces.size() - 1];
    }
    cout << "]" << endl << endl;
}

/*
 * Tests the member function is_inside_polygon_face() of Doubly_connected_edge_list_creation_helper,
 * using create_test_edge_list_creation_helper() for the test cases.
 */
void Debug::Debug_functions::test_is_inside_polygon_face() const {
    PT::Doubly_connected_edge_list_creation_helper edge_list = create_test_edge_list_creation_helper();

    vector<glm::tvec2<int16_t>> test_points(25);
    vector<bool> expected_results(25);
    // outside
    test_points[0] =  { 3,  7};
    test_points[1] =  { 4,  6};
    test_points[2] =  { 5, 13};
    test_points[3] =  { 6,  1};
    test_points[4] =  { 9, 17};
    test_points[5] =  {11,  1};
    test_points[6] =  {11,  7};
    test_points[7] =  {11,  9};
    test_points[8] =  {12,  5};
    test_points[9] =  {24,  4};
    test_points[10] = {24,  7};
    // in holes
    test_points[11] = { 4,  3};
    test_points[12] = { 7,  7};
    test_points[13] = {16, 14};

    for(int i = 0; i <= 13; i++) {
        expected_results[i] = false;
    }

    // inside main polygons
    test_points[14] = { 2,  3};
    test_points[15] = { 5,  8};
    test_points[16] = { 6,  4};
    test_points[17] = { 9,  4};
    test_points[18] = { 9,  8};
    test_points[19] = {13,  9};
    test_points[20] = {16,  8};
    test_points[21] = {16, 11};
    test_points[22] = {16, 12};
    test_points[23] = {18, 12};
    test_points[24] = {22,  7};

    for(int i = 14, len = test_points.size(); i < len; i++) {
        expected_results[i] = true;
    }

    for (int i = 0, len = test_points.size(); i < len; i++) {
        bool result = false;
        for (const int main_face : edge_list.main_faces) {
            result = edge_list.is_inside_polygon_face(test_points[i], main_face);
            if (result) {
                break;
            }
        }

        cout << "The test point (" << setw(2) << test_points[i].x << ", " << setw(2) << test_points[i].y
             << ") is " << (result ? "inside    a main face  " : "outside all main faces ") << "of the test polygons, which is "
             << (result == expected_results[i] ? "correct." : "NOT CORRECT!!!") << endl;
    }
}

/*
 * Prints all contents of a color palette ("Playpal").
 * Assumes that the palette ID matches the one set in cmdline.
 *
 * If showing indices is enabled, the index of each entry is shown in front of its content.
 * Default is to not show indices.
 */
void Debug::Debug_functions::print_palette(const Playpal& playpal, bool show_indices) const {
    cout << endl << "Playpal " << cmdline.palette << " (r, g, b):" << endl;
    for (int i = 0; i < 256; i++) {
        const auto [r, g, b] = playpal[i];
        if (show_indices) {
            cout << setw(3) << i << ": ";
        }
        cout << "(" << setw(3) << (int)r << ", " << setw(3) << (int)g << ", " << setw(3) << (int)b << ") ";
        if ((i+1) % 8 == 0) {
            cout << endl;
        }
        if ((i+1) % 16 == 0) {
            cout << endl;
        }
    }
    cout << endl;
}

/*
 * Prints all contents of the COLORMAP.
 *
 * You can adjust the number of columns that are printed side-by-side, default are 17 columns.
 */
void Debug::Debug_functions::print_colormaps(const Colormap& colormap, int num_columns) const {
    cout << endl << "COLORMAP (indices into the active Playpal):" << endl;
    cout << "(each column is a Colormap, the rows are the color indices)" << endl << endl;

    const int needed_parts = (34 / num_columns)  // 34 Colormaps in total
                    + ((34 % num_columns == 0) ? 0 : 1);  // if division isn't clean, we need one more round
    for (int part = 0; part < needed_parts; part++) {
        cout << "Part " << (part+1) << " of " << needed_parts << endl;
        cout << "      ";  // six spaces, for proper alignment
        // header row
        for (int column = part * num_columns;
             column < (part+1) * num_columns && column < 34;
             column++) {
            cout << "[" << setw(3) << column << "] ";
        }
        cout << endl;
        for (int row = 0; row < 256; row++) {
            // row number
            cout << "[" << setw(3) << row << "]  ";  // yes, two spaces at the end here
            // row content
            for (int column = part * num_columns;
                 column < (part+1) * num_columns && column < 34;
                 column++) {
                cout << setw(3) << colormap[column][row] << "   ";  // the order [column][row] is intentional; 3 spaces at end for alignment
            }
            cout << endl;
        }
        cout << endl << endl;
    }
}

/*
 * Renders the COLORMAP to a png in '<out folder>/debug'.
 */
void Debug::Debug_functions::render_colormap(const Colormap& colormap, const Playpal& playpal, const fs::path& out_folder) const {
    const fs::path debug_folder = out_folder / "debug";
    const fs::path out_file = debug_folder / "colormap.png";
    fs::create_directories(debug_folder);

    png::image<png::rgb_pixel> img(34, 256);
    for (int column = 0; column < 34; column++) {
        for (int row = 0; row < 256; row++) {
            const auto [r, g, b] = playpal[colormap[column][row]];
            img.set_pixel(column, row, {r, g, b});
        }
    }
    img.write(out_file);
}

/*
 * Creates an example textured object for debugging.
 */
/* TODO
const Textured_geometry Debug::Debug_functions::create_test_textured_geometry(ifstream& wad_file,
                                                                              const Lump_headers_structured& lump_headers_structured,
                                                                              const fs::path& out_folder) const {
    const Texture_generator texture_generator(wad_file, lump_headers_structured, out_folder);
    Textured_geometry textured_geometry(texture_generator, "textured-test-object");

    // TODO proper test object with floors, ceilings, portals and generally more stuff

    // full walls
    textured_geometry.add_textured_wall("STONE2",
                                        {glm::tvec3<int16_t>{  0,   0, 128},
                                         glm::tvec3<int16_t>{  0,   0,   0},
                                         glm::tvec3<int16_t>{128,   0,   0},
                                         glm::tvec3<int16_t>{128,   0, 128}},
                                        0,
                                        Textured_geometry::Peg_type::BOTTOM_UP,
                                        0, 0, 0);
    textured_geometry.add_textured_wall("STONE2",
                                        {glm::tvec3<int16_t>{128,   0, 138},
                                         glm::tvec3<int16_t>{128,   0,  10},
                                         glm::tvec3<int16_t>{256,   0,  10},
                                         glm::tvec3<int16_t>{256,   0, 138}},
                                        10,
                                        Textured_geometry::Peg_type::BOTTOM_UP,
                                        0, -10, 0);  // TODO: are offsets inverted?

    // floors and ceilings
    textured_geometry.add_textured_floor_or_ceiling("FLAT8",
                                                    {glm::tvec3<glm::tvec3<int16_t>>{
                                                        glm::tvec3<int16_t>{  0,   0,   0},
                                                        glm::tvec3<int16_t>{128,   0,   0},
                                                        glm::tvec3<int16_t>{100, 100,   0}},
                                                     glm::tvec3<glm::tvec3<int16_t>>{
                                                        glm::tvec3<int16_t>{100, 100,  10},
                                                        glm::tvec3<int16_t>{128,   0,  10},
                                                        glm::tvec3<int16_t>{256, 100,  10}},
                                                     glm::tvec3<glm::tvec3<int16_t>>{
                                                        glm::tvec3<int16_t>{256, 100,  10},
                                                        glm::tvec3<int16_t>{128,   0,  10},
                                                        glm::tvec3<int16_t>{256,   0,  10}},
                                                     glm::tvec3<glm::tvec3<int16_t>>{
                                                        glm::tvec3<int16_t>{100, 100, 138},
                                                        glm::tvec3<int16_t>{128,   0, 138},
                                                        glm::tvec3<int16_t>{256, 100, 138}},
                                                     glm::tvec3<glm::tvec3<int16_t>>{
                                                        glm::tvec3<int16_t>{256, 100, 138},
                                                        glm::tvec3<int16_t>{128,   0, 138},
                                                        glm::tvec3<int16_t>{256,   0, 138}}},
                                                    0);
    textured_geometry.add_textured_floor_or_ceiling("FLAT20",
                                                    {glm::tvec3<glm::tvec3<int16_t>>{
                                                        glm::tvec3<int16_t>{  0,   0, 138},
                                                        glm::tvec3<int16_t>{128,   0, 138},
                                                        glm::tvec3<int16_t>{100, 100, 138}}},
                                                    0);

    return textured_geometry;
}
*/













