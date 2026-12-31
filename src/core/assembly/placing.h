/**
 * @file
 * What holds placed parts at their place beside joints (M-ASM-4, R-ASM-011): centred on an opening, at a distance from an edge, in a
 * row. The code says `placing`, people read "constraint"; `solver::Rule` is what the solver gets of one, and the rules of a sketch are
 * the module src/core/sketch.
 *
 * It works in one plane, that of the panel or wall that the parts lie on: a part held only by placings shifts and turns in it and
 * keeps its depth. Each end names what was picked as an end of a joint does, with its last frame, so a shape can be worked out again
 * meanwhile, and its source can go.
 */
#pragma once

#include "core/assembly/instance.h"
#include "core/assembly/mate.h"
#include "core/json.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace assembly {

enum class Holds { centre, concentric, distance, align, spacing, symmetric, angle, lock };

/** One thing that a placing is about. */
struct Spot {
    End end = {};
    bool opening = false; ///< The loop that a picked edge belongs to, by its middle.
    std::string words = {}; ///< What was picked, such as `left edge` or the name of the step that cut an opening; empty for a whole part.
    std::string called = {}; ///< The last name of a part that is gone (`state` is `gone`).
    At seat = HERE;       ///< Where its part stands in the axes of the part of the base; only depth and tilt are ever read.
};

struct Placing {
    std::string id = {};     ///< `placing-` and a number.
    std::string parent = {}; ///< As that of a joint.
    Holds kind = Holds::centre;
    std::vector<Spot> ends = {}; ///< The part that was picked first is the one that moves; of a row the first stays.
    At plane = HERE;         ///< A turn in the axes of the part of the base: x to the right, y up, z towards who looks at it.
    std::string along = {};  ///< `x`, `y`, or empty for straight from one to the other.
    std::optional<Limit> value = {}; ///< Of a distance, a row or an angle; a row without one is spread between its ends.
    double side = 1;         ///< On which side of the target, 1 or -1.
    double turn = 0;         ///< Degrees that symmetry and lock keep.
    double u = 0, v = 0;     ///< Where a locked part is.
    bool off = false;        ///< It only says what it measures.
    json::Object unknown = {}; ///< Fields that a newer HackCAD wrote, kept.

    /** The end that the plane belongs to and that stays when nothing else decides: the target, or the first of a row. */
    std::size_t base() const { return kind == Holds::spacing ? 0 : ends.size() - 1; }
    /** Whether it holds anything: it is not off, and none of its parts is gone. */
    bool active() const;
};

/** Its name in files: `centre`, `concentric`, `distance`, `align`, `spacing`, `symmetric`, `angle` or `lock`. */
std::string_view name_of(Holds kind);
std::optional<Holds> holds_named(std::string_view name);
/** What people read on its button: `Centre on`, `Equal spacing`, `Lock position`. */
std::string said(Holds kind);
/** How many ends a kind has, a lock with the part that it is held against; a row has at least so many. */
std::size_t fewest_ends(Holds kind);
/** Whether it has a value that people type. */
bool has_value(const Placing &placing);

json::Value to_json(const Placing &placing);
/** Reads what fits `placing` in the schema. */
Placing placing_of(const json::Value &value);

} // namespace assembly
