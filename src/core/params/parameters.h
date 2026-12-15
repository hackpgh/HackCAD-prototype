/**
 * @file
 * The parameters of a model together (A-PRM-1): what each is worth, in the order of their uses, which uses which, and
 * loops. Values are worked out again only for what a change reaches (R-PRM-003).
 */
#pragma once

#include "core/model.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::params {

/** What names stand for in a model: the values of its parameters. */
Lookup lookup(const Model &model);

/** The parameter with a name, or one with that name in other capitals when `any_case`; null when there is none. */
const Parameter *named(const Model &model, std::string_view name, bool any_case = false);

/**
 * Works out the parameters with these IDs again, and all that use them, each after those it uses, and then the values of
 * features that use any of them. Only those are replaced; the rest is shared with what was. A loop gives its members a
 * problem. Gives the names worked out, in that order.
 */
std::vector<std::string> settle(Model &model, const std::vector<std::string> &changed);

/** The same for all parameters, as after reading a file. */
void settle_all(Model &model);

/** The loop that the parameter with a name is in, as names, the first again at the end; nothing when there is none. */
std::optional<std::vector<std::string>> loop_from(const Model &model, std::string_view name);

/** The sentence for a loop: "This goes round in a circle: a → b → a"; one of more than 20 names leaves out those in the middle. */
std::string loop_text(const std::vector<std::string> &names);

/** One place where a parameter is used. */
struct Use {
    std::string kind;  ///< `parameter` or `feature`.
    std::string id;    ///< Of the parameter or the feature.
    std::string field; ///< Of a feature, such as `distance`; empty for a parameter.
    std::string name;  ///< What people see, such as `Extrude 3`.
};

/** Where a parameter is used: other parameters in their order, then features in theirs, a place for each field. */
std::vector<Use> uses(const Model &model, std::string_view name);

/** The value of a setting from its formula (`{"formula", "typed"}`) as a field of a kind takes it. */
Result field_value(const Model &model, const json::Value &formula, Kind field);

/** A value as text that a formula can take in the place of a name, such as `2 mm`; in parentheses when it is below 0. */
std::string as_formula(const Quantity &value);

} // namespace core::params
