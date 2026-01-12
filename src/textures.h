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
#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>

#include "extractor.h"
#include "structuring.h"

namespace fs = std::filesystem;


/*
 * Class that generates the textures.
 *
 * All textures contained in the selected WAD file will be generated
 * upon instantiation of this class.
 * Multiple instantiations of this class will NOT result
 * in repeated (and redundant) texture generation.
 */
class Texture_generator {
private:
    ifstream& wad_file;
    const Lump_headers_structured& lump_headers_structured;

    const Playpal playpal;
    const Colormap colormap;

    void generate_textures();
    void read_texture_patch_from_file(const Lump_header& patch);
    void read_flat_from_file(const Lump_header& flat);
    void assemble_textures(uint32_t texture_1_or_texture_2_location);
    void assemble_one_texture(uint32_t absolute_offset);
public:
    // remember the out folder
    const fs::path& out_folder;
    // the folder where the wall patches are generated in
    const fs::path location_patches;
    // the folder where all flats textures are generated in
    const fs::path location_flats;
    // the folder where the assembled textures (made up of patches) are generated in
    const fs::path location_assembled_textures;
    // the transparent texture file
    const fs::path location_transparent_texture_file;

    Texture_generator(ifstream& wad_file, const Lump_headers_structured& lump_headers_structured, const fs::path& out_folder)
            : wad_file(wad_file),
              lump_headers_structured(lump_headers_structured),
              playpal(wad_file, lump_headers_structured),
              colormap(wad_file, lump_headers_structured),
              out_folder(out_folder),
              location_patches(out_folder / "textures" / "patches"),
              location_flats(out_folder / "textures" / "flats"),
              location_assembled_textures(out_folder / "textures" / "assembled_textures"),
              location_transparent_texture_file(location_assembled_textures / "transparent.png") {
        fs::create_directories(location_patches);
        fs::create_directories(location_flats);
        fs::create_directories(location_assembled_textures);

        generate_textures();
    }
};



























