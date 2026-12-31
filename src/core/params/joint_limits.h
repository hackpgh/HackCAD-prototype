/**
 * @file
 * The limits of the joints of an assembly (R-ASM-005 C1, C4) and the values of its placings (R-ASM-011 C9) as places for formulas: each
 * is a formula of the project like the size of a stock. core/assembly/mate.h and placing.h say what they are.
 */
#pragma once

#include "core/model.h"
#include "core/params/expression.h"

#include <functional>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace core::params {

class Names;

/** One limit of a joint, or value of a placing, that has a formula. */
struct LimitFormula {
    std::string kind_of;   ///< `mate` or `placing`.
    std::string id;
    std::string words;     ///< What people call it.
    json::Value formula;   ///< As Feature::formulas keeps one.
    Kind kind;             ///< An angle for a turn, else a length.
    std::string field;     ///< `travel.lowest`, or `value`.
    std::string label;     ///< `lowest limit`, `distance` or `angle`.
};
std::vector<LimitFormula> limit_formulas(const Model &model);

/** Gives each of these formulas what `change` makes of it; nothing leaves it as it is. */
void change_limits(Model &model, const std::function<std::optional<json::Value>(const json::Value &)> &change);

/** Works out the limits and values whose formula uses one of these. A pair of which the lowest would then be above the highest keeps its values. */
void settle_limits(Model &model, const Names &names, const std::set<std::string, std::less<>> &ids);

} // namespace core::params
