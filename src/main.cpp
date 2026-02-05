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

#include <argp.h>
#include <cstdlib>
#include <errno.h>
#include <filesystem>
#include <fstream>
#include <glm/glm.hpp>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "cmdline.h"
#include "dataio.h"
#include "extractor.h"
#include "structuring.h"
#include "textured_geometry.h"
#include "textures.h"

#define DEBUG_FUNCTIONS
#undef DEBUG_FUNCTIONS
#ifdef DEBUG_FUNCTIONS
#include "debug_functions.h"
#endif // DEBUG_FUNCTIONS

using namespace std;
namespace fs = std::filesystem;


static const string argp_program_version_string = string("DOOM Import Version 2.1\n")
                                            + "Copyright (C) 2026 Martin Meilinger\n"
                                            + "License GPLv3+: GNU GPL version 3 or later <http://gnu.org/licenses/gpl.html>\n"
                                            + "This is free software: you are free to change and redistribute it.\n"
                                            + "There is NO WARRANTY, to the extent permitted by law.";
const char* argp_program_version = argp_program_version_string.c_str();
static const char args_doc[] = "";
static const char doc[] = "DOOM Import: Read the textures and map geometry from DOOM or DOOM II .WAD files and export them as .png, .obj and .mtl files.";

static const argp_option options[] = {
    // --[opt]                      short/const     arg descr           flags   option description                                                                              group
    { "print-directory-content",        'c',             0,                 0,  "Print the content of the WAD directory",                                                           0 },
    { "debug-output",                   'd',             0,                 0,  "Increase debug output level, up to 3 times",                                                       0 },
    { "palette",                        'p',         "num",                 0,  "Choose which of DOOM's color palettes (0--13) to use, defaults to 0",                              0 },
    { "use-light-levels",               'l',             0,                 0,  "Use the light levels of the sectors instead of full brightness (generates a lot more textures)",   0 },
    { "wad",                            'w',        "file",                 0,  "Specify which .WAD file to read",                                                                  0 },
    { "wad-file",                         0,        "file",      OPTION_ALIAS,  "(alias of --wad)",                                                                                 0 },
    { "no-buggy-linedef-replacement",   128,             0,                 0,  "Suppress the replacement of buggy linedefs in the DOOM WAD files; WARNING: using this with regular DOOM 1 or DOOM 2 WAD files WILL CRASH!",   0 },
    { "no-move-to-origin",              129,             0,                 0,  "Don't move the maps to the coordinate origin",                                                     0 },
    { "no-backfaces",                   130,             0,                 0,  "Don't generate Backfaces",                                                                         0 },
    { 0,                                  0,             0,                 0,  0,                                                                                                  0 }
};

/*
 * Replaces newline characters (both \n and \r) with a space.
 */
string& replace_nl(string& s)
{
    for (int i = 0, len = s.length(); i < len; ++i)
        if (s[i] == '\n' || s[i] == '\r')
            s[i] = ' ';
    return s;
}

// ignore the unused parameter warning
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
static error_t parse_options(int key, char* arg, argp_state* state) {
    string arg_no_nl;
    if (arg) {
        arg_no_nl = arg;
        replace_nl(arg_no_nl);
    }

    switch (key) {
        case 'c': {  // --print-directory-content
            cmdline.print_wad_directory_content = true;
            break;
        }
        case 'd': {  // --debug-output
            if (cmdline.debug_output < 3)
                cmdline.debug_output++;
            else if (cmdline.debug_output == 3) {
                cout << "INFO: Maximum debug output level is 3, ignoring any surplus requests to increase it." << endl;
                cmdline.debug_output++;
                // This way the warning is only printed once.
                // However, debug level needs to always be compared with '>=',
                // to not lose debug level 3 output if the warning has been triggered.
            }
            break;
        }
        case 'p': {  // --palette <palette ID>
            const int temp = atoi(arg);
            if (temp >= 0 && temp <= 13) {
                cmdline.palette = temp;
            }
            else {
                cerr << "Palette ID (" << temp << ") out of range. Allowed range: 0--13." << endl;
                return EINVAL;
            }
            break;
        }
        case 'l': {  // --use-light-levels
            cmdline.use_light_levels = true;
            break;
        }
        case 'w': {  // --wad <file> or --wad-file <file>
            cmdline.wad_file_path = arg_no_nl;
            break;
        }
        case 128: {  // --no-buggy-linedef-replacement
            cmdline.suppress_buggy_linedef_replacement = true;
            break;
        }
        case 129: {  // --no-move-to-origin
            cmdline.move_geometry_to_coordinate_origin = false;
            break;
        }
        case 130: {  // --no-backfaces
            cmdline.generate_backfaces = false;
            break;
        }
        default: return ARGP_ERR_UNKNOWN;
    }
    return 0;
}
// stop ignoring the unused parameter warning
#pragma GCC diagnostic pop

//                      cmdline options     parser function     usage examples      summary/doc     child parsers   filter for custom --help    argp domain
static const argp parser = { options,       parse_options,      args_doc,           doc,            0,              0,                          0 };

static const fs::path DEFAULT_WAD_FILE_PATH = "wad_files/DOOM.WAD";
Cmdline cmdline;

/*
 * Generates the stem of the output path for this run of the software:
 * 'out/<timestamp>_palette-<paletteID>'
 * This doesn't actually create the folder.
 * Assumes that the cmdline.wad_file_path was already checked
 * and substituted by the default path, if necessary.
 */
const fs::path generate_out_path() {
    const time_t now = time({});
    char formatted[size("yyyy-mm-dd-hh-mm-ss")];
    strftime(formatted, size(formatted), "%Y-%m-%d-%H-%M-%S", localtime(&now));
    const fs::path out_path = fs::path(string("out/") + formatted + "_" + cmdline.wad_file_path.stem().string() + "_palette-" + to_string(cmdline.palette));

    if (cmdline.debug_output >= 1) {
        cout << "DEBUG(1): Using output folder " << fs::absolute(out_path) << endl;
    }
    return out_path;
}


int main(int argc, char** argv) {
    const int ret = argp_parse(&parser, argc, argv, 0, 0, 0);

    if (ret == EINVAL) {
        cerr << "Invalid argument, see error above for details." << endl;
        return ret;
    }

    if (cmdline.wad_file_path.empty()) {
        cmdline.wad_file_path = DEFAULT_WAD_FILE_PATH;
        cout << "INFO: No .WAD file specified, using default: " << DEFAULT_WAD_FILE_PATH << endl;
    }
    if (cmdline.debug_output >= 1) {
        cout << "DEBUG(1): Using .WAD file: " << fs::absolute(cmdline.wad_file_path) << endl;
    }

    ifstream wad_file(cmdline.wad_file_path, ifstream::binary);
    if (!wad_file.is_open()){
        cerr << "ERROR: File not found: " << cmdline.wad_file_path << endl;
        return EXIT_FAILURE;
    }

    const Wad_header wad_header = extract_wad_header(wad_file);
    if (wad_header.wad_type == Wad_type::INVALID) {
        cerr << "ERROR: Could not read WAD header" << endl;
        return EXIT_FAILURE;
    }

    const vector<Lump_header> lump_headers = extract_n_lump_headers(wad_file, wad_header.directory_location, wad_header.number_of_entries);
    const Lump_headers_structured lump_headers_structured = structure_lump_headers(lump_headers);
    const fs::path out_folder = generate_out_path();

    // get geometrical data from the WAD file
    const int number_of_maps = lump_headers_structured.maps.size();
    vector<Map_geom_data> map_data;
    map_data.reserve(number_of_maps);
    for (int i = 0; i < number_of_maps; i++) {
        map_data.emplace_back(get_map_geom_data(wad_file, lump_headers_structured.maps[i]));
    }

    if (cmdline.debug_output >= 1) {
        cout << "DEBUG(1): Writing the untextured 2D geometry of the maps to files" << endl;
    }
    for (int i = 0; i < number_of_maps; i++) {
        const fs::path filename = cmdline.move_geometry_to_coordinate_origin
                            ? write_2D_map_to_file(map_data[i].move_geometry_to_coordinate_origin(), out_folder)
                            : write_2D_map_to_file(map_data[i], out_folder);

        if (cmdline.debug_output >= 3) {
            cout << "DEBUG(3): Wrote " << setw(4) << map_data[i].vertices.size() << " vertices"
                 << " and " << setw(4) << map_data[i].linedefs.size() << " linedefs"
                 << " for map " << map_data[i].map_name
                 << " to file " << filename << "."
                 << " Found " << setw(4) << map_data[i].sidedefs.size() << " sidedefs"
                 << " and " << setw(3) << map_data[i].sectors.size() << " sectors." << endl;
        }
    }

    const Texture_generator texture_generator(wad_file, lump_headers_structured, out_folder);
    if (cmdline.debug_output >= 1) {
        cout << "DEBUG(1): Writing the textured 3D geometry of the maps to files" << endl;
    }
    for (int i = 0; i < number_of_maps; i++) {
        Textured_geometry textured_geometry(texture_generator, map_data[i]);
        if (cmdline.move_geometry_to_coordinate_origin) {
            textured_geometry.move_geometry_to_coordinate_origin();
        }
        const auto [filename_obj, filename_mtl] = textured_geometry.write_textured_3D_map_to_file();

        if (cmdline.debug_output >= 3) {
            textured_geometry.print_debug_info(filename_obj, filename_mtl);
        }
    }

    wad_file.close();
    if (cmdline.debug_output >= 1) {
        cout << "DEBUG(1): .WAD file closed" << endl;
    }

    return ret;
}



