/**
 * @file
 * What a copy of a sketch on another face and a linked instance have in common (R-SKT-039, R-SKT-043): the source without what ties
 * it to its place, the anchor and the placement, and the formulas and tolerances that go with the sizes.
 */
#pragma once

#include "core/json.h"
#include "core/model.h"
#include "core/sketch/overlay.h"
#include "core/sketch/placed.h"
#include "core/sketch/sketch.h"

#include <array>
#include <string>
#include <variant>

namespace core::attach {

/** A point as two numbers. */
json::Value pair_of(const std::array<double, 2> &at);

/** Two numbers as a point; 0,0 for anything else. */
std::array<double, 2> pair_from(const json::Value *value);

/** Where the anchor of a copy is in its source (R-SKT-039 C2); the refusal when it names nothing there. */
std::variant<std::array<double, 2>, Refusal> anchor_in(const sketch::Sketch &source, const json::Value *anchor);

/** The placement as `args` give it: position, quarter turns and mirror. */
sketch::Placement placement_of(const json::Value &args, const std::array<double, 2> &anchor);

/** The five fields of a placement as a copy keeps them (R-SKT-039 C5). */
json::Value placement_json(const json::Value &face, const json::Value *anchor, const sketch::Placement &placement);

/** A sketch without what other sketches show in it, its projected edges as ordinary locked shapes; the reason when that cannot be. */
std::variant<sketch::Sketch, std::string> as_own(const sketch::Sketch &source);

/** The formulas and the tolerances of the sizes of a sketch, by rule. */
struct Sizes {
    json::Object formulas, tolerances;
};

/** Gives a copy in a part the sizes of its source: a formula stays where it is worth there what the size is, a tolerance unless the move changed the size. */
void give_sizes(Feature &copy, const sketch::Moved &made, const Sizes &sizes, const Model &model, const std::string &part);

} // namespace core::attach
