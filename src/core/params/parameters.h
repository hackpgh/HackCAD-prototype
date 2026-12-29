/**
 * @file
 * The parameters of a model together (A-PRM-1): what each is worth, in the order of their uses, which uses which, and
 * loops. Values are worked out again only for what a change reaches (R-PRM-003).
 */
#pragma once

#include "core/model.h"
#include "core/params/names.h"

#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace core::params {

/** The shortest and the longest length that a setting can have: `length` in hc_schema.json. */
inline constexpr double SHORTEST = 0.001, LONGEST = 1e6;

/** Why a setting cannot have such a length. */
inline constexpr const char *OUT_OF_RANGE = "must be more than 0.001 mm and at most 1 km";
inline constexpr const char *NOT_POSITIVE = "must be more than 0";

/** The unit that a project's plain numbers are typed in: inches in both inch units. */
Units typed_in(const Model &model);

/**
 * Works out the parameters with these IDs again, and all that use them, each after those it uses, and then the values of
 * features that use any of them. `printer`, `stock` and `part-1.stock` stand for all that use a value of the printer or of a stock.
 * Only those are replaced; the rest is shared with what was. A loop gives its members a problem. A parameter without a
 * value keeps the one it had in Parameter::last. Gives the names worked out, in that order.
 */
std::vector<std::string> settle(Model &model, const std::vector<std::string> &changed);

/** The same for all parameters, as after reading a file. */
void settle_all(Model &model);

/** The loop that the parameter with an ID is in, as names, the first again at the end; nothing when there is none. */
std::optional<std::vector<std::string>> loop_from(const Model &model, std::string_view id);

/** The sentence for a loop: "This goes round in a circle: a → b → a"; one of more than 20 names leaves out those in the middle. */
std::string loop_text(const std::vector<std::string> &names);

/** One place where a parameter is used. */
struct Use {
    std::string kind;  ///< `parameter`, `feature`, `stock` or `mate`, a joint of the assembly.
    std::string id;    ///< Of the parameter, the feature, the stock or the joint.
    std::string field; ///< Of a feature, such as `distance`; `milled` of a stock; `travel.lowest` of a joint; empty for a parameter.
    std::string name;  ///< What people see, such as `Extrude 3`.
    std::string label; ///< The field as people read it, such as `distance` or `diameter of Circle 2`; empty for a parameter.
    std::string part;  ///< The ID of the part that it is in; empty for the project.
};

/** Whether the ID of what a name stands for is one of these, or belongs to one, as `printer.slip` does to `printer`. */
bool is_among(const std::set<std::string, std::less<>> &ids, const std::string &id);

/** Where the parameter, or the value from outside, with an ID is used (Names::meaning()): other parameters in their order, then features in theirs, a place for each field. */
std::vector<Use> uses(const Model &model, std::string_view id);

/** The same for everything that is used, by ID; to look at many, this works out what the names stand for only once. */
std::map<std::string, std::vector<Use>, std::less<>> all_uses(const Model &model);

/** The value of a setting from its formula (`{"formula", "typed"}`) as a field of a kind takes it; `scope` is the ID of its part. */
Result field_value(const Names &names, std::string_view scope, const json::Value &formula, Kind field);

/** Replaces the features that `changed` gives a copy for; every other one, and a part without a change, stays shared with what was. */
void change_features(Model &model, const std::function<std::optional<Feature>(const Part &, const Feature &)> &changed);

/** The text of the formula of a setting. */
std::string formula_text(const json::Value &formula);

/** A value as text that a formula can take in the place of a name, such as `2 mm`; in parentheses when it is below 0. */
std::string as_formula(const Quantity &value);

} // namespace core::params
