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

#include <filesystem>
#include <fstream>

#include "extractor.h"
#include "geometry.h"
#include "polygon_triangulation.h"
#include "structuring.h"
#include "textured_geometry.h"

namespace PT = Polygon_Triangulation;
namespace fs = std::filesystem;


namespace Debug {
    // wrapped in a class, so it can be declared as a friend
    class Debug_functions {
    private:
    public:
        void check_what_lump_headers_are_there(const Lump_headers_structured& lump_headers_structured) const;

        const Map_geom_data create_test_object() const;

        void print_Map_geom_3D(const Map_geom_3D& map_geom_3D) const;

        const PT::Doubly_connected_edge_list_creation_helper create_test_edge_list_creation_helper() const;

        void test_edge_list_creation() const;

        void print_edge_list(const PT::Doubly_connected_edge_list& doubly_connected_edge_list) const;

        void test_is_inside_polygon_face() const;

        void print_palette(const Playpal& playpal, bool show_indices = false) const;

        void print_colormaps(const Colormap& colormap, int num_columns = 17) const;

        void render_colormap(const Colormap& colormap, const Playpal& playpal, const fs::path& out_folder) const;

        //const Textured_geometry create_test_textured_geometry(ifstream& wad_file, const Lump_headers_structured& lump_headers_structured, const fs::path& out_folder) const;
    };
}











