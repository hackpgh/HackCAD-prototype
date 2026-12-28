/**
 * @file
 * Formulas for the sizes in a sketch (R-PRM-006, R-PRM-007): commands and views take one wherever they take a number.
 */
#pragma once

#include "core/commands.h"
#include "core/sketch/edit.h"
#include "core/sketch/fits.h"
#include "core/sketch/shapes.h"

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <variant>

namespace core::sketch_commands {

/** What dimensions get, by the ID of the rule: a formula as Feature::formulas keeps it, or none any more. */
using Kept = std::map<std::string, std::optional<json::Value>>;

/** The arguments of a command or a view with a number in the place of each formula. */
struct Worked {
    Model model;                               ///< With the new parameters of `create`.
    json::Value args;
    std::map<std::string, json::Value> taken;  ///< The formulas, by `value`, `size`, `height` or the place in `values`.

    Kept kept(const sketch::Drawn &drawn) const;
    Kept kept(const sketch::Ruled &ruled, const sketch::Wish &wish) const;
    Kept kept(const sketch::Sketch &was, const sketch::Edited &edited) const;
};

/** Works the formulas out; the refusal, in words for below the field, when one gives no size. */
std::variant<Worked, Refusal> worked(const Model &before, const json::Value &args);

/** Gives a sketch feature these formulas, and takes out those of dimensions that are gone or only measure. */
void keep_formulas(Feature &feature, const sketch::Sketch &drawing, const Kept &kept);

} // namespace core::sketch_commands
