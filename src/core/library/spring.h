/**
 * @file
 * What the maker of a library part with a spring states of the weight that it moves (R-MOT-015), such as of a lift-top mechanism.
 *
 * In a file it is the member `spring`: `kind`, what such a part is called, by which another one is suggested in its place; `least` and
 * `most`, the ends of the range of weights, in `unit`, `lb` or `kg`; `pieces`, for how many of the part together the range is stated,
 * such as 2 for a pair; `pattern`, the name of its holes: parts with the same one take each other's place; `rules`, what to know when
 * mounting it, one sentence each; and `example` true for figures of our own that no maker states. The connector `panel` is the face
 * that carries what it moves, its direction the way out of the part.
 */
#pragma once

#include "core/json.h"
#include "core/refusal.h"

#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace library {

/** The connector on which the weight rests. */
inline constexpr std::string_view SPRING_CONNECTOR = "panel";
/** One pound in kilograms: by definition. */
inline constexpr double KG_PER_LB = 0.45359237;

/** What the file says of a part as one with a spring. */
struct Spring {
    std::string kind;
    double least = 0, most = 0; ///< In `unit`, as its source has them.
    std::string unit = "lb";    ///< Or `kg`.
    int pieces = 1;
    std::string pattern;
    std::vector<std::string> rules;
    bool example = false; ///< Whether the figures are made up, to show how the check works.

    /** How many kilograms its unit is. */
    double kg() const { return unit == "kg" ? 1 : KG_PER_LB; }
};

/** Reads the member `spring` of a library file; refused with the fault named. */
std::variant<Spring, core::Refusal> read_spring(const json::Value &value);

} // namespace library
