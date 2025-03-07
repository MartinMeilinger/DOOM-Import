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

#include <argp.h>
#include <cstdlib>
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

using namespace std;


const string argp_program_version_string = string("DOOM Import Version 0.7-dev\n")
                                            + "Copyright (C) 2025 Martin Meilinger\n"
                                            + "License GPLv3+: GNU GPL version 3 or later <http://gnu.org/licenses/gpl.html>\n"
                                            + "This is free software: you are free to change and redistribute it.\n"
                                            + "There is NO WARRANTY, to the extent permitted by law.";
const char* argp_program_version = argp_program_version_string.c_str();
static char args_doc[] = "";
static char doc[] = "DOOM Import: Import data from DOOM or DOOM II and export it as .obj files.";

static struct argp_option options[] = {
    // --[opt]          short/const     arg-descr           flag    option-descr
    { "debug-output",       'd',             0,                 0,  "Increase debug output level, up to 3 times" },
    { "wad",                'w',        "file",                 0,  "Specify which .wad file to read"},
    { "wad-file",             0,        "file",      OPTION_ALIAS,  "(alias of --wad)" },
    { 0 }
};

/*
 * Replaces newline characters (both \n and \r) with a space.
 */
string& replace_nl(string& s)
{
    for (int i = 0; i < s.length(); ++i)
        if (s[i] == '\n' || s[i] == '\r')
            s[i] = ' ';
    return s;
}

static error_t parse_options(int key, char* arg, argp_state* state) {
    string arg_no_nl;
    if (arg) {
        arg_no_nl = arg;
        replace_nl(arg_no_nl);
    }

    switch (key) {
        case 'w': {
            cmdline.wad_file_path = arg_no_nl;
            break;
        }
        case 'd': {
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
        default: return ARGP_ERR_UNKNOWN;
    }
    return 0;
}

static struct argp parser = { options, parse_options, args_doc, doc };

const string DEFAULT_WAD_FILE_PATH = "wad_files/DOOM.WAD";
struct cmdline cmdline;

int main(int argc, char** argv) {
    int ret = argp_parse(&parser, argc, argv, 0, 0, 0);

    if (cmdline.wad_file_path.empty()) {
        cmdline.wad_file_path = DEFAULT_WAD_FILE_PATH;
        cout << "INFO: No .WAD file specified, using default: " << DEFAULT_WAD_FILE_PATH << endl;
    }
    if (cmdline.debug_output >= 1) {
        cout << "DEBUG(1): Using .WAD file: " << filesystem::absolute(filesystem::path(cmdline.wad_file_path)) << endl;
    }

    ifstream wad_file(cmdline.wad_file_path, ifstream::binary);
    if (!wad_file.is_open()){
        cerr << "ERROR: File not found: " << cmdline.wad_file_path << endl;
        return EXIT_FAILURE;
    }

    Wad_header wad_header = extract_wad_header(wad_file);
    if (wad_header.wad_type == Wad_type::INVALID) {
        cerr << "ERROR: Could not read WAD header" << endl;
        return EXIT_FAILURE;
    }

    vector<Lump_header> lump_headers = extract_n_lump_headers(wad_file, wad_header.directory_location, wad_header.number_of_entries);
    Lump_headers_structured lump_headers_structured = structure_lump_headers(lump_headers);

    vector<string> map_filenames(lump_headers_structured.maps.size());
    for (int i = 0; i < lump_headers_structured.maps.size(); i++) {
        vector<glm::tvec2<int16_t>> vertices = get_vertices_for_map(wad_file, lump_headers_structured.maps[i]);
        map_filenames[i] = write_vertices_to_file(vertices, lump_headers_structured.maps[i].map_name);

        vector<Linedef> linedefs = get_linedefs_for_map(wad_file, lump_headers_structured.maps[i]);
        write_linedefs_to_file(linedefs, map_filenames[i]);

        vector<Sidedef> sidedefs = get_sidedefs_for_map(wad_file, lump_headers_structured.maps[i]);
        vector<Sector> sectors = get_sectors_for_map(wad_file, lump_headers_structured.maps[i]);

        if (cmdline.debug_output >= 3) {
            cout << "DEBUG(3): Wrote " << setw(4) << vertices.size() << " vertices"
                 << " and " << setw(4) << linedefs.size() << " linedefs"
                 << " for map " << lump_headers_structured.maps[i].map_name
                 << " to file " << map_filenames[i] << "."
                 << " Found " << setw(4) << sidedefs.size() << " sidedefs"
                 << " and " << setw(3) << sectors.size() << " sectors." << endl;
        }
    }

    wad_file.close();
    if (cmdline.debug_output >= 1) {
        cout << "DEBUG(1): .WAD file closed" << endl;
    }

    return ret;
}



