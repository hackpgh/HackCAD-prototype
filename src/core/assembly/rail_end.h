/**
 * @file
 * A motor at the end of a rail (R-MOT-007): beside it with its shaft upright, at offsets from that end, and held there, so that it stays
 * with the end when the rail gets longer.
 */
#pragma once

#include "core/assembly/mate.h"
#include "core/attach/body.h"
#include "core/commands.h"
#include "core/json.h"
#include "core/kernel/motion.h"
#include "core/model.h"

#include <functional>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace assembly {

/** The offsets that a motor starts at, in mm: out of the end of the rail, and from the middle of the rail to its side. */
inline constexpr double SNAP_OUT = 32, SNAP_BESIDE = 64;
/** A motor and its pulley stay this far, in mm, from the rail and from the wheels on it (C3). */
inline constexpr double SNAP_CLEAR = 2;

/** One end of a rail or an extrusion of the library. */
struct RailEnd {
    std::string name;     ///< `start` or `end`, as the part has them.
    double out = 1;       ///< 1 when the x axis of `frame` points out of this end, -1 when it points into the rail.
    kernel::Motion frame; ///< In the sub-assembly: the middle of the end, x along the rail, y to the back, z where the shaft goes.
};
/** Both ends of the part at a place in a sub-assembly; none when that is no rail. */
std::vector<RailEnd> rail_ends(const core::Model &model, const std::string &parent, const std::string &place);

/** The end face of a rail as one side of a joint: found by its name, it goes along with the length of the rail. */
std::optional<End> end_face(const core::Model &model, const core::attach::Bodies &bodies, const std::string &parent, const std::string &place, const RailEnd &end);

/** The command `snap_motor`. */
std::variant<core::Applied, core::Refusal> snap_motor(const core::Model &before, const json::Value &args);
/** The view `snap_plan`: where the motor would stand. */
json::Value snap_plan(const core::Model &model, const json::Value &args, const std::function<bool()> &stop);
/** The view `snap_ends`: the ends of the rails that stand in a sub-assembly, and the motors that can go to one of them. */
json::Value snap_ends(const core::Model &model, const json::Value &args);

} // namespace assembly
