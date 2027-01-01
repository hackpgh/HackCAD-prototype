/**
 * @file
 * Whether the springs of a mechanism fit what it lifts (R-MOT-015): the weight of all that is lifted against the range that is stated
 * for the mechanism. There is a result only when it is sure: nothing of the weight is unknown, left out or in doubt, as many mechanisms
 * are there as the range is stated for, and every weight that it may have gives the same one.
 */
#pragma once

#include "core/assembly/lift_group.h"
#include "core/json.h"
#include "core/library/part.h"
#include "core/model.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace assembly {

/** What a weight does on springs for a range (C2, C3). */
enum class Fit {
    none,    ///< Nobody can say.
    springs, ///< Lighter than half of the lower end: it springs up by itself.
    rises,   ///< Lighter than the range: it rises a little on its own.
    good,
    falls, ///< Heavier than the range: it may fall when one lets go.
};
/** The ends belong to the range. All in the same unit. */
Fit fit_of(double weight, double least, double most);

/** A mechanism that could take the place of another (C4). */
struct Choice {
    std::string id, size, name, kind, pattern;
    double least = 0, most = 0; ///< In kg, for `pieces` of it.
    int pieces = 1;
    bool example = false;
};
/** Those of a library: what the argument `choices` of `lift_checks` takes. */
std::vector<json::Object> mechanisms_in(const library::Library &library);

/** One part that is lifted. */
struct Counted {
    std::string name;
    std::string source;
    std::string made_of;
    double least = 0, most = 0; ///< In kg.
    bool assumed = false;       ///< Of the stock of the project.
    bool partly = false;        ///< How much of its weight is lifted is not known.
};

struct LiftCheck {
    Lifted lifted;
    std::vector<std::string> instances; ///< The mechanisms, by the IDs of their instances, each once.
    std::string part;                   ///< The ID of the part of the first one.
    library::Part mechanism;            ///< What the library says of it.
    double least = 0, most = 0;         ///< What is lifted, in kg; only when all of it is known.
    double from = 0, to = 0;            ///< The range for as many mechanisms as there are, in kg.
    bool known = false;                 ///< Whether `least` and `most` are.
    Fit fit = Fit::none;
    std::string problem;                ///< Why there is no result, as a sentence; empty when there is one.
    std::vector<Counted> counted;
    std::vector<std::string> unknown;   ///< The names of the parts of which nobody knows what they weigh (C7).
    std::vector<std::string> unknown_sources; ///< The IDs of those parts.
    std::vector<std::string> left_out;  ///< The names of the references that are lifted.
    std::optional<Choice> better;       ///< What fits this weight, when this one does not (C4).
};

/** Every set of mechanisms in a model, or nothing when it was stopped. Without `choices` the built-in library is looked through. */
std::optional<std::vector<LiftCheck>> lift_checks(const core::Model &model, const json::Value *choices, const std::function<bool()> &stop);

/** A weight as it is read in a project with these units, with its unit: `10.2 lb`. */
std::string weight_text(double kg, core::Units units);

} // namespace assembly
