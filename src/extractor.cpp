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
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "cmdline.h"
#include "extractor.h"

using namespace std;


/*
 * Extracts the header of the .wad file.
 *
 * The header is comprised of three parts, each 4 Bytes long:
 * - the wad type (internal or patch wad, see Wad_type)
 * - the number of entries in the directory index
 * - the starting location of the directory index
 *
 * The wad stores numbers in little endian format.
 */
Wad_header extract_header(ifstream &wad_file) {
    Wad_header wad_header;

    // make sure we're at the beginning of the file
    wad_file.seekg(0, wad_file.beg);

    // read the wad type, which is 4 Bytes long
    vector<uint8_t> buffer(4);
    wad_file.read((char*) &buffer[0], 4);
    string temp (buffer.begin(), buffer.end());
    if (cmdline.verbose) {
        cout << "VERBOSE: read '" << temp << "' as wad type" << endl;
    }
    if (temp == "IWAD") {
        wad_header.wad_type = Wad_type::IWAD;
    }
    else if (temp == "PWAD") {
        wad_header.wad_type = Wad_type::PWAD;
    }
    else {
        cerr << "ERROR: unrecognized wad type: '" << temp << "'" << endl;
        wad_header.wad_type = Wad_type::INVALID;
        return wad_header;
    }

    // TODO rest of header

    return wad_header;
}
