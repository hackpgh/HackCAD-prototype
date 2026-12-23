/**
 * @file
 * Bodies as a 3MF file (R-XCH-004, R-XCH-005, A-XCH-1 K1, K2): a pure function from triangles, filament slots and places
 * to bytes. A 3MF file is a zip archive of XML; it is written with core/zip.h, stored and not compressed.
 */
#pragma once

#include "core/exchange/facets.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::exchange {

/** The program that a file is for: how it says which slot prints what (R-XCH-004 C4). */
enum class Slicer { bambu, prusa };

/** `bambustudio` or `prusaslicer`, as printer profiles name them (M-PRT-1 F8); nothing for anything else. */
std::optional<Slicer> slicer_named(std::string_view id);

/** The highest slot that a triangle can be painted with: the slicers know 16. */
inline constexpr int MOST_PAINTED = 16;

/** How a slicer writes that a triangle is printed from a slot: `4` for 1, `8` for 2, `0C` for 3, `1C` for 4 and so on to 16. */
std::string painted(int slot);

/** Where a copy of a body lies, as 3MF writes it: the point p of the body is at p·M, a row in front of the matrix and its shift. */
using Transform = std::array<double, 12>;

/** A body of the file: one object with its name (C1). */
struct BodyIn3mf {
    std::string name;
    const Facets *facets = nullptr;          ///< With the numbers of the faces.
    int slot = 1;                            ///< Its own (C2).
    std::map<std::uint32_t, int> face_slots; ///< Faces with a slot of their own, by number (C3).
};

/** A copy of a body on a plate. */
struct ItemIn3mf {
    std::size_t body = 0; ///< In ThreeMf::bodies.
    Transform at{1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};
    int plate = 1; ///< From 1.
};

/** What a slot holds. */
struct SlotIn3mf {
    std::string material, colour; ///< Such as `PLA` and `#C0C0C0`.
};

/** Everything a file has. */
struct ThreeMf {
    Slicer slicer = Slicer::prusa;
    std::string title;       ///< The name of the project (C6).
    std::string application; ///< HackCAD and its version (C6).
    std::vector<BodyIn3mf> bodies;
    std::map<int, SlotIn3mf> slots; ///< What each slot used holds; a slot it lacks is white PLA.
    std::vector<ItemIn3mf> items;   ///< On the bed of their plate, in mm from its corner.
    double bed_x = 0, bed_y = 0;    ///< The size of a plate: Bambu Studio lays its plates out by it.
};

/** Where Bambu Studio puts plate `plate` (from 1) of `plates`: they lie in rows, with a fifth of a plate between them. */
std::array<double, 2> bambu_plate_at(int plate, int plates, double bed_x, double bed_y);

/** The bytes of the file: the same for the same input, on every computer (A-XCH-1 K2). */
std::string write_3mf(const ThreeMf &file);

} // namespace core::exchange
