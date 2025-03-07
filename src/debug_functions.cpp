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

#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "debug_functions.h"
#include "structuring.h"

using namespace std;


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






