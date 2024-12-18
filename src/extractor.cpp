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
 * - The wad type (internal or patch wad, see Wad_type)
 * - The number of entries in the directory index
 * - The starting location of the directory index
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

    wad_header.number_of_entries = read_4_bytes_as_int(wad_file);
    if (cmdline.verbose) {
        cout << "VERBOSE: read '" << wad_header.number_of_entries << "' as number of entries" << endl;
    }

    wad_header.directory_location = read_4_bytes_as_int(wad_file);
    if (cmdline.verbose) {
        cout << "VERBOSE: read '" << wad_header.directory_location << "' as directory location" << endl;
    }

    return wad_header;
}

/*
 * Extracts a number of lump headers from the file.
 *
 * Each lump header is comprised of three parts:
 * - The location of the lump (4 Bytes)
 * - The size of the lump (4 Bytes)
 * - The name of the lump (8 Bytes)
 * The name of the lump is padded with NUL Bytes in the file.
 * This method strips those, so the returned names can be shorter than 8 Bytes.
 * I'm unsure if it's possible that all 8 Bytes of the name are used for characters, and no NUL Bytes.
 * If that can be the case, the extracted string would have 9 Bytes in length, due to its termination Byte.
 *
 * Arguments:
 * - wad_file               The file to read from.
 * - directory_location     The location of the directory in the given wad file. See extract_header(ifstream).
 * - n                      The number of lump headers to read.
 * - offset                 The number of lump headers to skip from the beginning of the directory, before starting to read (default 0).
 */
vector<Lump_header> extract_n_lump_headers(ifstream &wad_file, uint32_t directory_location, int n, int offset) {
    vector<Lump_header> lump_headers(n);

    // go to right location in file
    wad_file.seekg(directory_location + 16*offset, wad_file.beg);

    // read the requested amount of lump headers
    for (int i = 0; i < n; i++) {
        lump_headers[i].location = read_4_bytes_as_int(wad_file);
        if (cmdline.verbose) {
            cout << "VERBOSE: read '" << lump_headers[i].location << "' as lump location for lump " << i + offset << endl;
        }

        lump_headers[i].size = read_4_bytes_as_int(wad_file);
        if (cmdline.verbose) {
            cout << "VERBOSE: read '" << lump_headers[i].size << "' as lump size for lump " << i + offset << endl;
        }

        lump_headers[i].name = read_8_bytes_as_string_and_strip_NUL_bytes(wad_file);
        if (cmdline.verbose) {
            cout << "VERBOSE: read '" << lump_headers[i].name << "' as lump name for lump " << i + offset << endl;
        }
    }

    return lump_headers;
}

/*
 * Reads 4 Bytes from the file as a 32-bit integer.
 *
 * This checks for system endianness and adapts, if needed.
 * The .wad file is expected to use little endian.
 */
uint32_t read_4_bytes_as_int(ifstream &wad_file) {
    uint32_t result;
#if defined(__BYTE_ORDER__) && (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
    wad_file.read((char*) &result, 4);
#else // big endian or undetermined
    vector<uint8_t> buffer(4);
    wad_file.read((char*) &buffer[0], 4);
    result = buffer[0] | buffer[1]<<8 | buffer[2]<<16 | buffer[3]<<24;
#endif
    return result;
}

/*
 * Reads 8 Bytes from the file as string and strips extra padding NUL Bytes at the end.
 */
string read_8_bytes_as_string_and_strip_NUL_bytes(ifstream &wad_file) {
    vector<uint8_t> buffer(8);
    wad_file.read((char*) &buffer[0], 8);

    // find out how many NUL Bytes are at the end
    int length = 0;
    for (int i = 7; i >= 0; i--) {
        if (buffer[i] != '\0') {
            length = i+1;
            break;
        }
    }

    // create string without the extra NUL bytes
    string temp (buffer.begin(), buffer.begin() + length);
    return temp;
}




