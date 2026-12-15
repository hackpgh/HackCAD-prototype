/**
 * @file
 * What the commands for parameters share: finding, changing and checking parameters and the formulas that use them.
 */
#pragma once

#include "core/commands.h"
#include "core/params/parameters.h"

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::params {

using Outcome = std::variant<Applied, Refusal>;

/** A text argument that the schema has made sure of. */
const std::string &text_of(const json::Value &args, std::string_view name);

/** The text of an argument that may be missing. */
const std::string *optional_text(const json::Value &args, std::string_view name);

/** The place of the parameter with an ID; the number of parameters when there is none. */
std::size_t place(const Model &model, std::string_view id);

/** Replaces a parameter by a changed copy. */
void change(Model &model, std::size_t i, const std::function<void(Parameter &)> &how);

/** Adds a parameter at the end of its group in its scope, or at the end of the list, with the next ID, which it returns. */
std::string insert(Model &model, Parameter parameter);

/** Why a name cannot be given to a parameter in a scope, besides the one with the ID `self`. */
std::optional<std::string> refused_name(const Model &model, const std::string &name, std::string_view scope, std::string_view self = {});

/** What to write for a name, from the ID of what it stands for and the scope that its formula looks names up in; nothing keeps it. */
using Rewriting = std::function<std::optional<std::string>(const std::string &id, std::string_view scope)>;

/** Rewrites the names in every formula; `before` says what they stood for. Gives the IDs of the parameters that changed. */
std::vector<std::string> rewrite(Model &model, const Names &before, const Rewriting &with);

/** Writes the parameters with these IDs in every formula as `after` calls them. Gives the IDs of the parameters that changed. */
std::vector<std::string> follow_names(const Model &before, Model &after, const std::vector<std::string> &ids);

/**
 * The places whose formulas have names that stood for something and stand for something else now, or for nothing, as "Front
 * (Extrude 1: depth)". `became` says what took the place of something, by ID; empty when its value did.
 */
std::vector<std::string> misread(const Model &before, const Model &after, const std::map<std::string, std::string> &became = {});

/** A few places in one sentence: "a, b, c and 4 more". */
std::string in_short(const std::vector<std::string> &places);

/** The refusal for a parameter that a change leaves in a loop or without a value; nothing when it has one. */
std::optional<Refusal> check(const Model &model, const Parameter &parameter);

/** The values of all parameters besides the one with an ID, and of all settings with a formula, in their order. */
std::vector<std::optional<double>> all_values(const Model &model, std::string_view besides = {});

/** Whether two lists say the same, but for the last digits. */
bool same(const std::vector<std::optional<double>> &a, const std::vector<std::optional<double>> &b);

/** The places that have a value in one model and none in the other, named as in misread(). */
std::vector<std::string> lost(const Model &before, const Model &after);

} // namespace core::params
