/**
 * @file
 * Whether the caps over the buttons of switches press them (R-MOT-010 C6): each cap goes along the axis of its switch, as far as the button
 * of that switch goes, and what it meets on its way is told. Nothing in the project moves.
 */
#pragma once

#include "core/assembly/interference.h"
#include "core/model.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace assembly {

/** A cap is looked for no farther than this over its button, in mm. Our own value. */
inline constexpr double CAP_WITHIN = 10;

enum class PressEnd {
    reaches,   ///< It touches the button on its way.
    falls_short,
    binds,     ///< It hits something else before it has gone all its way.
    held_down, ///< It is in the button before it moves.
    unchecked,
};

/** What came of one switch. */
struct Press {
    std::string id, name;       ///< Of the body of the switch.
    std::string cap, cap_name;  ///< Empty when there is none.
    std::string on, on_name;    ///< What it binds on.
    PressEnd end = PressEnd::unchecked;
    double travel = 0;          ///< Of the button, in mm; 0 when nobody stated it.
    double way = 0;             ///< How far the cap goes until it touches the button, or until it binds, in mm.
    double missing = 0;         ///< How much too short its way is, in mm.
    std::string outcome;        ///< Such as `does not reach, 0.15 mm short`.
    std::string words;          ///< All of it, as a sentence without its full stop.
};

struct Presses {
    std::string headline = "Not checked";
    bool good = false; ///< Every switch was checked, and its cap reaches it.
    std::vector<Press> switches;
    std::vector<Unchecked> unchecked; ///< Parts that a cap may hit and nobody can compare.
};

/** Looks at every switch with a button; `references` is whether a cap can hit parts that are only references. Nothing when it was stopped. */
std::optional<Presses> press_buttons(const core::Model &model, bool references, const std::function<bool()> &stop);

} // namespace assembly
