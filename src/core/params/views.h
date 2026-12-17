/**
 * @file
 * Parameters and formulas as people see them: the views `parameters` and `expression` of hc_query() (R-PRM-002 C5 to C7).
 */
#pragma once

#include "core/params/parameters.h"
#include "core/queries.h"
#include "core/session.h"

#include <string>
#include <string_view>
#include <vector>

namespace core::params {

/** A value as text. */
struct Shown {
    std::string text;     ///< With its unit, such as `3/4 in`, `15°`, `3` or `yes`.
    std::string other;    ///< A length in the other system, such as `0.75 in`, with "≈" when it is rounded; else empty.
    bool rounded = false; ///< Whether the value has more places than `text`.
};

/** Writes a value as a project shows it. Inches beside millimetres are decimal, as inches in fractions are rounded more. */
Shown show(const Quantity &value, const Display &display);

/**
 * A formula as a field shows it in the units a project has now: as it was typed when it still gives the same length, or
 * with the unit it was typed in at its plain numbers that are lengths, such as `2 mm` for `2` (R-PRM-002 C6).
 */
std::string shown_formula(const Model &model, const Parameter &parameter);

/** The same for the formula of a field in a part (Feature::formulas), which gives `value` now. */
std::string shown_formula(const Model &model, const json::Value &formula, std::string_view part, const Quantity &value);

/** A length or an angle as somebody would type it in the units a project has now: without a unit, and with all its places. */
std::string written_size(const Model &model, const Quantity &size);

/** The views of the module `params`: `parameters`, `expression`, `parameter_set`, `parameter_paste` and `shared_size`. */
std::vector<NamedView> views();

/** The view `parameters`. */
json::Value read_parameters(const Session &session, const json::Value &args);

/** The view `expression`: what a formula that somebody is typing comes to. */
json::Value read_expression(const Session &session, const json::Value &args);

} // namespace core::params
