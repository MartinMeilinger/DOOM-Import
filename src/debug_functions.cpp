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
#include "structuring.h"

using namespace std;

// "private" functions
ostream& operator<<(ostream& out, const glm::tvec3<int16_t> vec);
ostream& operator<<(ostream& out, const glm::tvec3<int> vec);


/*
 * Goes through the lump headers and prints whether they're present/which are present.
 *
 * Doesn't adhere to debug levels.
 * The checks are not exhaustive.
 */
void check_what_lump_headers_are_there(const Lump_headers_structured& lump_headers_structured) {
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
const Map_geom_data create_test_object() {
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
void print_Map_geom_3D(const Map_geom_3D map_geom_3D) {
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




