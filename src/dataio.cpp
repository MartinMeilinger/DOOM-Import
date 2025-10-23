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
#include <ctime>
#include <filesystem>
#include <fstream>
#include <glm/glm.hpp>
#include <iostream>
#include <string>
#include <vector>

#include "dataio.h"

using namespace std;
namespace fs = std::filesystem;


/*
 * Reads 1 Byte from the file as an unsigned 8-bit number.
 */
const uint8_t read_1_byte_as_unsigned_number(ifstream& wad_file) {
    uint8_t result;
    wad_file.read((char*) &result, 1);
    return result;
}

/*
 * Reads 2 Bytes from the file as a signed 16-bit short.
 *
 * This checks for system endianness and adapts, if needed.
 * The .WAD file is expected to use little endian.
 */
const int16_t read_2_bytes_as_short(ifstream& wad_file) {
    int16_t result;
#if defined(__BYTE_ORDER__) && (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
    wad_file.read((char*) &result, 2);
#else // big endian or undetermined
    vector<uint8_t> buffer(2);
    wad_file.read((char*) &buffer[0], 2);
    result = buffer[0] | buffer[1]<<8;
#endif
    return result;
}

/*
 * Reads 4 Bytes from the file as an unsigned 32-bit integer.
 *
 * This checks for system endianness and adapts, if needed.
 * The .WAD file is expected to use little endian.
 */
const uint32_t read_4_bytes_as_uint(ifstream& wad_file) {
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
 * Reads 4 Bytes from the file as a string.
 */
const string read_4_bytes_as_string(ifstream& wad_file) {
    vector<uint8_t> buffer(4);
    wad_file.read((char*) &buffer[0], 4);
    const string result (buffer.begin(), buffer.end());
    return result;
}

/*
 * Reads 8 Bytes from the file as a string and strips extra padding NUL Bytes at the end.
 */
const string read_8_bytes_as_string_and_strip_NUL_bytes(ifstream& wad_file) {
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
    const string result (buffer.begin(), buffer.begin() + length);
    return result;
}



/*
 * Writes the vertices for a map into a new file in the 'out/maps/2D' folder.
 *
 * The filename is created using the map name and the current date and time.
 * Returns the relative generated filename to be able to append to the file.
 */
const fs::path write_vertices_to_file_2d(const vector<glm::tvec2<int16_t>>& vertices, const string& map_name) {
    const time_t now = time({});
    char formatted[size("yyyy-mm-dd-hh-mm-ss")];
    strftime(formatted, size(formatted), "%Y-%m-%d-%H-%M-%S", localtime(&now));
    const fs::path file_name = fs::path(string("out/maps/2D/") + map_name + "_" + formatted + ".obj");

    fs::create_directories("out/maps/2D");
    ofstream out_file(file_name);

    for (int i = 0; i < vertices.size(); i++) {
        out_file << "v " << vertices[i].x << " " << vertices[i].y << "\n";
    }
    out_file << endl;

    out_file.close();

    return file_name;
}

/*
 * Writes the linedefs for a map into the given file that already contains the vertices.
 *
 * The filename is the relative path obtained from write_vertices_to_file_2d(...).
 */
void write_linedefs_to_file_2d(const vector<Linedef>& linedefs, const fs::path& filename) {
    ofstream out_file(filename, ofstream::out | ofstream::app); // append
    out_file << endl;

    for (int i = 0; i < linedefs.size(); i++) {
        // The vertex references from the WAD file are 0-based indices,
        // while the .obj format expects 1-based indices.
        // Therefore, all indices have to be incremented by 1.
        out_file << "l " << (linedefs[i].vertex1 + 1) << " " << (linedefs[i].vertex2 + 1) << "\n";
    }
    out_file << endl;

    out_file.close();
}


/*
 * Writes the 3D vertices and triangles into a new file in the 'out/maps/3D' folder.
 *
 * The filename is created using the map name and the current date and time.
 * Returns the filename.
 */
const fs::path write_3D_to_file(const Map_geom_3D& map_geom_3D) {
    const time_t now = time({});
    char formatted[size("yyyy-mm-dd-hh-mm-ss")];
    strftime(formatted, size(formatted), "%Y-%m-%d-%H-%M-%S", localtime(&now));
    const fs::path file_name = fs::path(string("out/maps/3D/") + map_geom_3D.map_name + "_" + formatted + ".obj");

    fs::create_directories("out/maps/3D");
    ofstream out_file(file_name);

    for (const glm::tvec3<int16_t>& vertex : map_geom_3D.get_all_vertices()) {
        out_file << "v " << vertex.x << " " << vertex.y << " " << vertex.z << "\n";
    }
    out_file << endl;

    for (const glm::tvec3<int>& triangle : map_geom_3D.get_all_triangles()) {
        // The vertex references from the 3D object are 0-based indices,
        // while the .obj format expects 1-based indices.
        // Therefore, all indices have to be incremented by 1.
        out_file << "f " << (triangle.x + 1) << " " << (triangle.y + 1) << " " << (triangle.z + 1) << "\n";
    }
    out_file << endl;

    out_file.close();

    return file_name;
}








