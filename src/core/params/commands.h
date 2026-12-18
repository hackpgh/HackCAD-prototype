/**
 * @file
 * The commands for parameters (R-PRM-001 C9, R-PRM-004), and formulas in the settings of features.
 */
#pragma once

#include "core/commands.h"

#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::params {

/** add_parameter, edit_parameter, rename_parameter, delete_parameter, move_parameter, set_printer, set_stock and paste_parameters. */
std::vector<Command> commands();

/** After a part got another name in `model`: lets formulas follow, as `rail.length`; refused when one cannot. */
std::optional<Refusal> rename_part(const Model &before, Model &model, const std::string &part);

/** After a part was taken out of `model`: takes its parameters out too; refused while something uses one of its settings. */
std::optional<Refusal> delete_part(const Model &before, Model &model, const std::string &part);

/**
 * Takes the length settings of a feature that the arguments give as formulas: works each out (refused when one has no
 * length, or one that cannot be), and keeps its text with the unit that its plain numbers are typed in. A setting given
 * as a number loses its formula. `part` is the ID of the part that the feature is in, whose names count first. A plain-number parameter that is a whole formula becomes a length (R-PRM-002 C5).
 */
std::optional<Refusal> take_formulas(Model &model, std::string_view part, Feature &feature, const json::Value &args,
                                     const std::vector<std::string> &fields, const std::vector<std::string> &either_way = {});

/**
 * Takes the plain-number settings of a feature that the arguments give as formulas, such as the count of a pattern: refused
 * only when one is no plain number; what it comes to is for the step to judge. A setting given as a number loses its formula.
 */
std::optional<Refusal> take_numbers(const Model &model, std::string_view part, Feature &feature, const json::Value &args,
                                    const std::vector<std::string> &fields);

/** The arguments of a command or a view after its `create`, and the model with those parameters. */
struct Begun {
    Model model;
    json::Value args; ///< Without `create`.
};

/** Adds the parameters of the project that `args.create` describes, in their order (R-PRM-006 C5). */
std::variant<Begun, Refusal> begin(const Model &before, const json::Value &args);

} // namespace core::params
