/**
 * @file
 * The finished boards that stand in a project (R-ELEC-023, R-ELEC-025): modules of the library and boards typed from measurements,
 * as a mounting plate, the design check and an enclosure see them, whichever they are. Their places are those of the design, not
 * those of an assembly.
 */
#pragma once

#include "core/electronics/board_form.h"
#include "core/json.h"
#include "core/kernel/motion.h"
#include "core/library/electronic.h"
#include "core/model.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::electronics {

/** A finished board in the project. */
struct Module {
    std::string feature; ///< The step that it is.
    std::string name;    ///< What people see.
    std::string part;    ///< Of the library; empty for a typed board.
    std::string version; ///< Of the board that was measured; empty for a typed one.
    std::vector<kernel::Point2> outline; ///< Of the board, in its frame, and its corners from the lower left on around.
    std::vector<library::Bore> holes;
    std::vector<library::Port> ports;
    double underside = 0, thickness = 0; ///< Where the lower face of the board is, in its frame.
    double height = 0;                   ///< Of its tallest part, in its frame.
    double below = 0;                    ///< How far parts reach under z = 0 of its frame, where nothing holds it.
    bool warm = false;
    std::optional<library::Picture> picture = {}; ///< Of a display; its middle is at `picture_at`.
    kernel::Point2 picture_at = {};
    bool joined = false; ///< It sits on a body and follows that.
    kernel::Motion at;

    /** Whether its upper side points up, so that a plate can carry it. */
    bool upright() const;
    /** The height in its frame at which it stands on something: the lower face at a hole, its lowest plastic at a corner. */
    double seat() const { return holes.empty() ? 0 : underside; }
};

/** The board that a step is; nothing for any other step, and for a typed board that cannot be. */
std::optional<Module> module_of(const Model &model, const Feature &feature);

/** All of them in history order. */
std::vector<Module> modules_in(const Model &model);

/** The step with an ID; null when there is none. */
const Feature *step_named(const Model &model, std::string_view id);

/** A rectangle along the axes. */
struct Box {
    kernel::Point2 low, high;

    double length() const { return high.x - low.x; }
    double width() const { return high.y - low.y; }
};

/** The rectangle that the board of a module covers, seen from above. */
Box covered(const Module &module);

/** The rectangle around all of them; `boxes` is not empty. */
Box around(const std::vector<Box> &boxes);

/**
 * How far each rectangle moves so that every two are at least `spacing` apart (R-ELEC-024 C2): two that are too near move along the
 * axis on which they lack less, all of them together as little as possible, and none passes another.
 */
std::vector<kernel::Point2> spread(const std::vector<Box> &boxes, double spacing);

/** `view:modules` in the schema: the finished boards and mounting plates of the project, as an enclosure offers them. */
json::Value read_modules(const Model &model);

} // namespace core::electronics
