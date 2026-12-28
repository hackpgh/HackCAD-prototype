/**
 * @file
 * Router plates (R-LIB-016): the part file of a plate with its holes, and what a plate that a member measures still lacks.
 */
#pragma once

#include "core/json.h"
#include "core/kernel/kernel.h"

#include <string>
#include <vector>

namespace library {

/** The shelf of router bases and insert plates, as in the catalogue. */
inline constexpr auto ROUTER_SHELF = "router_bases";

/** A plate, in mm, about the middle of the bit. Its top is the seat, so that it lies flush in a table. */
struct Plate {
    bool round = false;
    double diameter = 0;                        ///< Of a round one.
    double width = 0, height = 0, corner = 0;   ///< Of a rectangular one: along x, along y, and the radius of its corners.
    double thickness = 0;
    double hole = 0;                            ///< The diameter of its holes.
    double opening = 0;                         ///< The diameter of the opening in its middle; 0 for none.
    std::vector<kernel::Point2> holes = {};
};

/** What the file of a plate says besides its shape. */
struct PlateFacts {
    std::string id, name, source;
    std::string screw = {};   ///< Such as `#8-32`; empty when nobody says.
    std::string bom = {};
    std::vector<std::string> tags = {};
    bool bought = false;
    bool recess = false;      ///< It cuts the recess that it lies in, and not its holes and opening.
};

/** The middles of `count` holes at even steps around a circle, so that the pattern is the same left and right of the y axis. */
std::vector<kernel::Point2> on_circle(int count, double diameter);

/** The part file of a plate, as JSON. What it cuts into a table or a blank plate are its holes and its opening, or its recess. */
json::Value plate_file(const PlateFacts &facts, const Plate &plate);

/**
 * What is known of a plate that somebody measures (R-LIB-016 C3 to C6).
 * @param described as `measured_plate` of the schema has it
 * @return as `measured_plate_answer` has it: the first missing measure, what is wrong, the holes, and the file once it is complete
 */
json::Value measured_plate(const json::Value &described);

} // namespace library
