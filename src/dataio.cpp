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
#include <set>
#include <string>
#include <utility>  // for std::pair
#include <vector>

#include "dataio.h"
#include "extractor.h"
#include "geometry.h"
#include "textured_geometry.h"

using namespace std;
namespace fs = std::filesystem;


/*
 * Reads 1 Byte from the file as an unsigned 8-bit number.
 */
uint8_t read_1_byte_as_unsigned_number(ifstream& wad_file) {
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
int16_t read_2_bytes_as_short(ifstream& wad_file) {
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
uint32_t read_4_bytes_as_uint(ifstream& wad_file) {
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
 * Writes the 2D vertices and linedefs for a map into a new file in the '<out folder>/maps/2D' folder.
 *
 * The filename is the map name as an '.obj' file.
 * Returns the relative filename to the file.
 */
const fs::path write_2D_map_to_file(const Map_geom_data& map_geom_data,
                                    const fs::path& out_folder) {
    const fs::path maps_2d_folder = out_folder / "maps" / "2D";
    const fs::path file_name = maps_2d_folder / (map_geom_data.map_name + ".obj");

    fs::create_directories(maps_2d_folder);
    ofstream out_file(file_name);

    // vertices
    const vector<glm::tvec2<int16_t>>& vertices = map_geom_data.vertices;
    for (int i = 0, len = vertices.size(); i < len; i++) {
        out_file << "v " << vertices[i].x << " " << vertices[i].y << endl;
    }
    out_file << endl;

    // linedefs
    const vector<Linedef>& linedefs = map_geom_data.linedefs;
    for (int i = 0, len = linedefs.size(); i < len; i++) {
        // The vertex references from the WAD file are 0-based indices,
        // while the .obj format expects 1-based indices.
        // Therefore, all indices have to be incremented by 1.
        out_file << "l " << (linedefs[i].vertex1 + 1) << " " << (linedefs[i].vertex2 + 1) << endl;
    }
    out_file << endl;

    out_file.close();
    return file_name;
}


/*
 * Writes the 3D vertices and triangles for a map (without textures) into a new file in the '<out folder>/maps/3D' folder.
 *
 * The filename is the map name as an '.obj' file.
 * Returns the relative filename to the file.
 */
const fs::path write_3D_map_to_file(const Map_geom_3D& map_geom_3D,
                                    const fs::path& out_folder) {
    const fs::path maps_3d_folder = out_folder / "maps" / "3D";
    const fs::path file_name = maps_3d_folder / (map_geom_3D.map_name + ".obj");

    fs::create_directories(maps_3d_folder);
    ofstream out_file(file_name);

    for (const glm::tvec3<int16_t>& vertex : map_geom_3D.get_all_vertices()) {
        out_file << "v " << vertex.x << " " << vertex.y << " " << vertex.z << endl;
    }
    out_file << endl;

    for (const glm::tvec3<int>& triangle : map_geom_3D.get_all_triangles()) {
        // The vertex references from the 3D object are 0-based indices,
        // while the .obj format expects 1-based indices.
        // Therefore, all indices have to be incremented by 1.
        out_file << "f " << (triangle.x + 1) << " " << (triangle.y + 1) << " " << (triangle.z + 1) << endl;
    }
    out_file << endl;

    out_file.close();
    return file_name;
}


/*
 * Writes the 3D vertices and triangles, along with their textures, into a new file in the '<out folder>/maps/textured' folder.
 *
 * The filename is the map name as an '.obj' file and an accompanying '.mtl' file.
 * Returns this pair of filenames, first the '.obj' filename, then the '.mtl' filename.
 *
 * (member function of Textured_geometry, which is defined in textured_geometry.h)
 */
const pair<fs::path, fs::path> Textured_geometry::write_textured_3D_map_to_file() const {
    const fs::path maps_textured_folder = texture_generator.out_folder / "maps" / "textured";  // TODO: switch to '3D' after Map_geom_3D has been deleted
    const fs::path file_name_obj = maps_textured_folder / (map_geom_3D.map_name + ".obj");
    const fs::path file_name_mtl = maps_textured_folder / (map_geom_3D.map_name + ".mtl");

    fs::create_directories(maps_textured_folder);
    ofstream obj_file(file_name_obj);
    ofstream mtl_file(file_name_mtl);
    obj_file << "mtllib " << file_name_mtl.filename().string() << endl << endl;

    // texture materials
    set<fs::path> completed;
    for (auto& [_, texture_path] : textures_for_triangles) {
        // if not completed yet
        if (auto it = completed.find(texture_path); it == completed.end()) {
            // texture parent directory name a.k.a. whether it's a wall or floor/ceiling texture
            const string texture_type = texture_path.parent_path().filename().string();
            mtl_file << "newmtl " << texture_type << "-" << texture_path.stem().string() << endl;
            mtl_file << "map_Kd ../../textures/" << texture_type << "/" << texture_path.filename().string() << endl << endl;
            completed.insert(texture_path);
        }
    }

    // vertices
    for (const glm::tvec3<int16_t>& vertex : map_geom_3D.get_all_vertices()) {
        obj_file << "v " << vertex.x << " " << vertex.y << " " << vertex.z << endl;
    }
    obj_file << endl;

    // texture vertices
    for (const glm::tvec2<float>& texture_vertex : texture_coordinate_points) {
        obj_file << "vt " << texture_vertex.x << " " << texture_vertex.y << endl;
    }
    obj_file << endl;

    // textured triangles
    const vector<glm::tvec3<int>>& geometry_triangles = map_geom_3D.get_all_triangles();
    for (int i = 0, len = textures_for_triangles.size(); i < len; i++) {
        const glm::tvec3<int>& geometry_vertices = geometry_triangles[i];
        const glm::tvec3<int>& texture_vertices = textures_for_triangles[i].first;
        const fs::path& texture_path = textures_for_triangles[i].second;
        // texture parent directory name a.k.a. whether it's a wall or floor/ceiling texture
        const string texture_type = texture_path.parent_path().filename().string();
        // The vertex and texture vertex references from the 3D object are 0-based indices,
        // while the .obj format expects 1-based indices.
        // Therefore, all indices have to be incremented by 1.
        obj_file << "usemtl " << texture_type << "-" << texture_path.stem().string() << endl;
        obj_file << "f " << (geometry_vertices.x + 1) << "/" << (texture_vertices.x + 1) << " "
                         << (geometry_vertices.y + 1) << "/" << (texture_vertices.y + 1) << " "
                         << (geometry_vertices.z + 1) << "/" << (texture_vertices.z + 1) << endl;
    }
    obj_file << endl;

    obj_file.close();
    mtl_file.close();
    return { file_name_obj, file_name_mtl };
}


















