/**
 * @file
 * What a case needs to know of the board in it (R-ELEC-026, R-ELEC-027, R-ELEC-028), whichever it is: a board that is drawn here, a
 * module of the library, a board typed from measurements or a mounting plate. All of it in a frame of its own: z = 0 is the face that
 * rests on the standoffs, and the parts are above it.
 */
#pragma once

#include "core/electronics/board_shape.h"
#include "core/electronics/flat.h"
#include "core/kernel/motion.h"
#include "core/model.h"
#include "core/refusal.h"

#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::electronics {

/** Where something plugs in. */
struct CarrierPort {
    std::string id;   ///< Such as `J1/USB-C`: the part that has it and its name.
    std::string name;
    kernel::Point2 at, out;
    double width = 0, height = 0;
    std::optional<double> up = {}; ///< Its middle; nothing when nobody knows it.
    bool card = false;        ///< A card goes into it.
};

/** The picture of a display (R-ELEC-038): its middle, its turn in degrees, and its size along that turn. */
struct PictureArea {
    kernel::Point2 at;
    double turn = 0, width = 0, height = 0;
};

/** What stands on it, or hangs below it. */
struct CarrierBody {
    std::string id, name;
    std::string library = {}; ///< The library part, for one on a board that is drawn here.
    std::vector<kernel::Point2> outline;
    kernel::Point2 at;
    double rotation = 0;
    bool top = true, warm = false;
    std::optional<double> height; ///< Of its far end above z = 0, or below it; nothing when nobody knows it.
    std::optional<PictureArea> picture = {}; ///< Of a display whose picture the library knows.
};

/** A board or a mounting plate to go into a case. */
struct Carrier {
    std::string feature, name;
    bool plate = false;
    BoardShape shape;
    double thickness = 0;     ///< Of the board alone, from z = 0.
    std::vector<Flat> holes;  ///< For its screws.
    double below = 0;         ///< How far parts reach under z = 0.
    double above = 0;         ///< The height of the tallest part, at least the thickness.
    std::vector<CarrierPort> ports;
    std::vector<CarrierBody> bodies;
    std::vector<std::string> unknown; ///< Parts whose height nobody knows; they count as 1 mm.
    kernel::Motion at;                ///< Where it is in the project.
};

/** What `feature` is as a case sees it; refused when it is none of them. */
std::variant<Carrier, Refusal> carrier_of(const Model &model, std::string_view feature);

/** Whether a step can go into a case. */
bool is_carrier(const Feature &feature);

/** How a port meets the wall that it faces. */
struct Facing {
    double gap = 0;    ///< From the port to the inside of the wall; below 0 when it reaches into the wall.
    double lean = 1;   ///< The cosine of the angle between the way out of the port and that out of the wall.
};
/** The wall runs `clearance` outside the outline. Nothing when the port faces no wall. */
std::optional<Facing> facing_of(const Carrier &carrier, const CarrierPort &port, double clearance);

} // namespace core::electronics
