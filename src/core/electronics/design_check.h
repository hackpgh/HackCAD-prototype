/**
 * @file
 * What is around the modules of a project (R-ELEC-023 C6, SCR-ELEC-09): the least room beside each, and whether each port has an
 * opening in front of it. It looks at the parts where they stand: in the assembly, or in the design while nothing is placed.
 */
#pragma once

#include "core/assembly/placed_parts.h"
#include "core/electronics/modules.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/model.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace core::electronics {

/** Less room than this around a module is a warning, and so is an opening whose middle is further from that of the port, in mm. */
inline constexpr double LEAST_ROOM = 1, MOST_OFFSET = 1;

/** One thing that was looked at. */
struct ModuleFinding {
    enum class Kind { clearance, port, unchecked };
    enum class Level { ok, warning, error };
    enum class State { aligned, off, blocked, open };
    std::string feature, name; ///< The module.
    Kind kind = Kind::clearance;
    Level level = Level::ok;
    std::string other = {}; ///< The body that is nearest, or in front of the port.
    double distance = 0;    ///< The least room.
    std::string port = {};
    State state = State::aligned;
    double offset = 0; ///< Between the middles of the port and of the opening.
    kernel::Vec3 at = {};
};

/** The room that a module takes: its body, and for a typed board the block up to its tallest parts. */
kernel::Result<kernel::Shape> room_of(const Module &module, const assembly::PlacedBody &body);

/** Nothing when it was stopped. */
std::optional<std::vector<ModuleFinding>> design_check(const Model &model, const std::function<bool()> &stop);
/** The same for parts whose places are known. */
std::optional<std::vector<ModuleFinding>> design_check(const Model &model, const assembly::PlacedParts &parts, const std::function<bool()> &stop);

/** `view:design_check` in the schema: they with what is found of emergency stops and batteries. */
json::Value read_design_check(const Model &model, const json::Value &args, const std::function<bool()> &stop);

} // namespace core::electronics
