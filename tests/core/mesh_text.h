// Mesh files as text and bytes, for the tests of importing (R-XCH-008): written here by hand, not by HackCAD's own export.
#pragma once

#include "core/zip.h"

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace mesh_text {

using Corner = std::array<float, 3>;
using Sides = std::array<std::array<int, 3>, 12>;

// A cube from 0 to `size`: its corners, and its triangles counter-clockwise from outside.
inline std::vector<Corner> cube_corners(float size) {
    std::vector<Corner> result;
    for (int i = 0; i < 8; ++i)
        result.push_back({(i & 1) ? size : 0, (i & 2) ? size : 0, (i & 4) ? size : 0});
    return result;
}
inline constexpr Sides CUBE{{{0, 2, 3}, {0, 3, 1}, {4, 5, 7}, {4, 7, 6}, {0, 1, 5}, {0, 5, 4}, {2, 6, 7}, {2, 7, 3}, {0, 4, 6}, {0, 6, 2}, {1, 3, 7}, {1, 7, 5}}};

inline void add_number(std::string &bytes, std::uint32_t number) {
    for (int shift = 0; shift < 32; shift += 8)
        bytes += static_cast<char>((number >> shift) & 0xFFU);
}

// `copies` cubes in a row, 2 sizes apart.
inline std::string binary_stl(float size, std::size_t copies = 1, const std::string &title = "made by a test") {
    std::string bytes = title;
    bytes.resize(80, ' ');
    add_number(bytes, static_cast<std::uint32_t>(12 * copies));
    bytes.reserve(84 + 600 * copies);
    const auto corners = cube_corners(size);
    for (std::size_t copy = 0; copy < copies; ++copy)
        for (const auto &side : CUBE) {
            bytes.append(12, '\0');
            for (const int corner : side) {
                const auto &at = corners[static_cast<std::size_t>(corner)];
                add_number(bytes, std::bit_cast<std::uint32_t>(at[0] + static_cast<float>(copy % 1000) * 2 * size));
                add_number(bytes, std::bit_cast<std::uint32_t>(at[1] + static_cast<float>(copy / 1000) * 2 * size));
                add_number(bytes, std::bit_cast<std::uint32_t>(at[2]));
            }
            bytes.append(2, '\0');
        }
    return bytes;
}

inline std::string text_stl(float size) {
    std::ostringstream text;
    text << "solid cube\n";
    const auto corners = cube_corners(size);
    for (const auto &side : CUBE) {
        text << "  facet normal 0 0 0\n    outer loop\n";
        for (const int corner : side) {
            const auto &at = corners[static_cast<std::size_t>(corner)];
            text << "      vertex " << at[0] << ' ' << at[1] << " " << at[2] << "\n";
        }
        text << "    endloop\n  endfacet\n";
    }
    text << "endsolid cube\n";
    return text.str();
}

inline std::string obj(float size) {
    std::ostringstream text;
    text << "# a cube\nmtllib none.mtl\no cube\n";
    for (const auto &at : cube_corners(size))
        text << "v " << at[0] << ' ' << at[1] << ' ' << at[2] << "\n";
    text << "vt 0 0\nvn 0 0 1\n";
    for (const auto &side : CUBE)
        text << "f " << side[0] + 1 << "/1/1 " << side[1] + 1 << "//1 " << side[2] + 1 << "/1\n";
    return text.str();
}

inline std::string archive(const std::vector<std::pair<std::string, std::string>> &files) {
    std::vector<zip::Entry> entries;
    for (const auto &[name, content] : files)
        entries.push_back(zip::pack(name, content));
    return zip::write(entries);
}

inline std::string mesh_object(float size, const std::string &id) {
    std::ostringstream text;
    text << "<object id=\"" << id << "\" type=\"model\"><mesh><vertices>";
    for (const auto &at : cube_corners(size))
        text << "<vertex x=\"" << at[0] << "\" y='" << at[1] << "' z=\"" << at[2] << "\"/>";
    text << "</vertices><triangles>";
    for (const auto &side : CUBE)
        text << "<triangle v1=\"" << side[0] << "\" v2=\"" << side[1] << "\" v3=\"" << side[2] << "\" />";
    text << "</triangles></mesh></object>";
    return text.str();
}

inline constexpr const char *RELATIONS =
    R"(<?xml version="1.0"?><Relationships><Relationship Target="/3D/m.model" Id="a" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>)";

// `unit` as the attribute, such as ` unit="inch"`; `content` stands inside of <model>.
inline std::string three_mf(const std::string &unit, const std::string &content) {
    return archive({{"_rels/.rels", RELATIONS},
                    {"3D/m.model", "<?xml version=\"1.0\"?><!-- <model> --><model" + unit + " xmlns=\"x\">" + content + "</model>"}});
}
inline std::string cube_3mf(const std::string &unit, float size) {
    return three_mf(unit, "<resources>" + mesh_object(size, "1") + "</resources><build><item objectid=\"1\"/></build>");
}

} // namespace mesh_text
