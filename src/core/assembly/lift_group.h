/**
 * @file
 * What a mechanism with a spring lifts (R-MOT-015 C1): worked out from the joints and placings as they are, through sub-assemblies.
 *
 * Every placed part is one thing, and so is a sub-assembly that holds no mechanism. What is joined to the face of a mechanism that
 * carries the weight (its connector `panel`) is lifted, with all that is fixed to it. What is joined to the rest of it is the frame, with
 * all that is fixed to that. What hangs on a lifted part by a joint that lets it move is lifted too; when it also hangs on the frame, or
 * is only placed by a rule and rests on something else as well, nobody can say how much of its weight is lifted: it is in `partly`. Where
 * the joints do not say what a part belongs to although it touches a lifted one, or where a hinge carries a part of the weight,
 * `problem` says so: a weight without it would be wrong.
 */
#pragma once

#include "core/assembly/placed_parts.h"
#include "core/assembly/shelf_parts.h"
#include "core/model.h"

#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace assembly {

/** A mechanism at one of its places. */
struct Lifter {
    std::string path;   ///< As in Leaf.
    std::string name;   ///< Of its instance.
    std::string source; ///< The ID of its part.
    kernel::Motion at;  ///< In the project.
};

/** The mechanisms that move the same things, and what they are. */
struct Lifted {
    std::vector<std::size_t> lifters; ///< In Lifts::lifters.
    std::vector<std::string> fully;   ///< The paths of the parts whose weight they carry.
    std::vector<std::string> partly;  ///< Of those of which they carry some or all.
    std::string first;                ///< The name of what is joined to them; empty when nothing is.
    std::vector<std::string> notes;
    std::string problem;              ///< Why the weight cannot be known, as a sentence; empty when it can.
    bool stuck = false;               ///< What is lifted is fixed to the frame too.
};

struct Lifts {
    std::vector<Lifter> lifters;
    std::map<std::string, ShelfPart, std::less<>> parts; ///< What the library says of them, by the ID of the part.
    std::vector<Lifted> sets;
};

/** The mechanisms of a model that are placed, and what each set of them lifts. */
Lifts lifts_of(const core::Model &model, const PlacedParts &placed);

} // namespace assembly
