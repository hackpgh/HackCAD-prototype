/**
 * @file
 * The commands for parameters (R-PRM-001 C9, R-PRM-004), and formulas in the settings of features.
 */
#pragma once

#include "core/commands.h"

#include <initializer_list>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace core::params {

/** A command type by name. */
using Command = std::pair<const char *, std::variant<Applied, Refusal> (*)(const Model &, const json::Value &)>;

/** add_parameter, edit_parameter, rename_parameter and delete_parameter. */
std::vector<Command> commands();

/**
 * Takes the length settings of a feature that the arguments give as formulas: works each out (refused when one has no
 * length, or one that cannot be), and keeps its text with the unit that its plain numbers are typed in. A setting given
 * as a number loses its formula. A plain-number parameter that is a whole formula becomes a length (R-PRM-002 C5).
 */
std::optional<Refusal> take_formulas(Model &model, Feature &feature, const json::Value &args,
                                     std::initializer_list<std::string_view> fields);

} // namespace core::params
