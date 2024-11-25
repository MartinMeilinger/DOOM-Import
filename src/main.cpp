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
#include <iostream>
#include <string>

using namespace std;


const string argp_program_version_string = string("DOOM Import Version 0.1-dev\n")
                                            + "Copyright (C) 2025 Martin Meilinger\n"
                                            + "License GPLv3+: GNU GPL version 3 or later <http://gnu.org/licenses/gpl.html>\n"
                                            + "This is free software: you are free to change and redistribute it.\n"
                                            + "There is NO WARRANTY, to the extent permitted by law.";
const char* argp_program_version = argp_program_version_string.c_str();
static char args_doc[] = "";
static char doc[] = "DOOM Import: Import data from DOOM or DOOM II and export it as .obj files.";

static struct argp_option options[] = {
    // --[opt]      short/const     arg-descr                   flag    option-descr
    { "test",               't',        "NUM",  OPTION_ARG_OPTIONAL,    "test option"},
    { 0 }
};

static error_t parse_options(int key, char* arg, argp_state* state) {
    switch (key) {
        case 't': {
            if (arg) {
                printf("test option (-t) on with argument %d\n", atoi(arg));
            }
            else {
                printf("test option (-t) on without argument\n");
            }
            break;
        }
        default: return ARGP_ERR_UNKNOWN;
    }
    return 0;
}

static struct argp parser = { options, parse_options, args_doc, doc };

int main(int argc, char** argv) {
    cout << "test1" << endl;
    int ret = argp_parse(&parser, argc, argv, 0, 0, 0);
    cout << "test2" << endl;
    return ret;
}
