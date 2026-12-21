/**
 * @file
 * Triangles from files (R-XCH-008): STL, OBJ and 3MF. A file comes from anywhere: any bytes give triangles, or a reason in plain words.
 */
#pragma once

#include "core/kernel/step.h"
#include "core/refusal.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::exchange {

/** The most triangles that a reference may have (R-XCH-008 C1). */
inline constexpr std::size_t MOST_TRIANGLES = 2000000;
/** The most bytes that a compressed file may unpack to. */
inline constexpr std::size_t MOST_UNPACKED = std::size_t{600} * 1024 * 1024;

/** Triangles with shared corners, in the numbers that the file has. */
struct MeshFile {
    std::vector<std::array<float, 3>> points;
    std::vector<std::array<std::uint32_t, 3>> triangles;
    std::optional<double> unit; ///< How many mm its number 1 is; nothing when the file does not say (C3).
};

using MeshRead = std::variant<MeshFile, Refusal>;

/** Reads an STL file, binary or as text: its content decides, not how it starts, because some binary files say `solid`. */
MeshRead read_stl(std::string_view bytes, const kernel::Watch &watch = {});
/** Reads the faces of an OBJ file. Those with more than three corners become triangles; what is not a face is passed over. */
MeshRead read_obj(std::string_view bytes, const kernel::Watch &watch = {});
/** Reads what a 3MF file builds, all of it as one mesh. */
MeshRead read_3mf(std::string_view bytes, const kernel::Watch &watch = {});

/** The refusal of a file with too many triangles, with its size and the limit. */
Refusal too_many_triangles(std::size_t count);
/** Takes out triangles without three different corners, and refuses a mesh that has none left, or numbers out of the kernel's range. */
MeshRead checked_mesh(MeshFile mesh);

/**
 * Reads the number at the start of a text and steps over it: digits with a point and an exponent, whatever the language of the computer
 * writes. Nothing when there is none, or when it is too large for a float.
 */
std::optional<double> take_number(std::string_view &text);

} // namespace core::exchange
