/**
 * @file
 * The limits of the joints of an assembly as places for formulas (R-ASM-005 C1, C4): a limit is a formula of the project like the size
 * of a stock. What a joint is says core/assembly/mate.h.
 */
#pragma once

#include "core/model.h"
#include "core/params/expression.h"

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace core::params {

class Names;

/** One limit that has a formula. */
struct LimitFormula {
    std::shared_ptr<const assembly::Mate> mate;
    std::size_t freedom;   ///< Its number in solver::freedoms().
    bool highest;
    json::Value formula;   ///< As Feature::formulas keeps one.
    Kind kind;             ///< An angle for a turn, else a length.
    std::string field;     ///< `travel.lowest`.
    std::string label;     ///< `lowest limit`.
};
std::vector<LimitFormula> limit_formulas(const Model &model);

/** Gives each formula of a limit what `change` makes of it; nothing leaves it as it is. */
void change_limits(Model &model, const std::function<std::optional<json::Value>(const json::Value &)> &change);

/** Works out the limits whose formula uses one of these. A pair of which the lowest would then be above the highest keeps its values. */
void settle_limits(Model &model, const Names &names, const std::set<std::string, std::less<>> &ids);

} // namespace core::params
