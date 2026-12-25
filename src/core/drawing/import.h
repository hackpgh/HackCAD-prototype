/**
 * @file
 * Bringing the sizes that drive the parts of a sheet into its views (R-DRW-005): each once, where it is seen at its true length
 * and has room. What finds no place is listed with the reason.
 */
#pragma once

#include "core/drawing/dimensions.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace core::drawing {

/** A size that got no dimension. */
struct Unplaced {
    Source source;
    std::string name;   ///< Such as `Extrude 1 · distance`.
    std::string text;   ///< Its value as a label shows it.
    std::string reason;
};

struct Import {
    std::vector<SheetDimension> dimensions; ///< New ones, without IDs.
    std::vector<Unplaced> unplaced;         ///< C6.
};

/** What an import would add to a sheet; those that it has are left out of both lists (C7). Nothing when it was stopped. */
std::optional<Import> import_of(const Evaluated &evaluated, const Sheet &sheet, const std::function<bool()> &stop);

} // namespace core::drawing
