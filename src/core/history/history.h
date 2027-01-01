/**
 * @file
 * The history of a part (R-HIST-008, R-HIST-009): what each step needs, where the rollback bar stands, and whether steps can
 * go in another order. The commands `roll_back`, `suppress_steps` and `move_steps`, and the views `history` and
 * `history_move`, `step_shapes` for the pictures of the steps (R-HIST-011), `coach` for a failed step (R-APP-017), and `face_steps` and `step_settings` for editing
 * an earlier step (R-HIST-013, R-HIST-015).
 */
#pragma once

#include "core/commands.h"
#include "core/eval/plan.h"
#include "core/queries.h"

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace core::history {

/** A step that another one needs, and what it takes from it: `sketch`, `plane`, `face`, `edge`, `body`, or `link` for what the source of a linked sketch is built from. */
struct Need {
    std::string id;
    std::string what;
    std::string through = {}; ///< Of a `link`: the name of the source.

    friend bool operator==(const Need &, const Need &) = default;
};

/** What each step of a part needs from the other steps of the part, by the ID of the step; the same in any order of the steps. */
std::map<std::string, std::vector<Need>> needs_of(const Model &model, const Part &part);

/** The plan of the model as if every step were built and switched on. */
eval::Plan whole_plan(const Model &model);

/** The steps of the plan of the model by their ID, as if every step were built and switched on. */
std::map<std::string, eval::Step> steps_of(const Model &model);

/** The same as needs_of(model, part) with steps_of(model), which whoever asks about several parts works out once. */
std::map<std::string, std::vector<Need>> needs_of(const Model &model, const Part &part, const std::map<std::string, eval::Step> &steps);

/**
 * Why the features of a part cannot stand in the order `order`, such as "Push-pull 1 needs a face made by Extrude 1": the first
 * step that would come before one that it needs. None when they can.
 */
std::optional<std::string> order_problem(const std::vector<std::shared_ptr<const Feature>> &order,
                                         const std::map<std::string, std::vector<Need>> &needs);

/** Why the steps `args.features` cannot go before `args.before` (at the end when it is not given); none when they can. */
std::optional<std::string> move_problem(const Model &model, const json::Value &args);

/** How many steps of a part are built. */
std::size_t built_count(const Part &part);

/** The table of the module `history`. */
std::vector<Command> commands();

/** The command `replace_step` (replace_step.cpp), which commands() has too: all the settings of a step opened again (R-HIST-013). */
std::vector<Command> edit_commands();

/** The views of the module `history`. */
std::vector<NamedView> views();

/** The view `step_shapes` (step_shapes.cpp), which views() has too. */
std::vector<NamedView> picture_views();

/** The view `coach` (coach.cpp), which views() has too: what a failed step is and the largest size that builds (R-APP-017). */
std::vector<NamedView> coach_views();

/** How the view `coach` is read apart, which apart_views() has. */
ReadApart coach_apart();

/** The views `face_steps` and `step_settings` (face_steps.cpp), which views() has too. */
std::vector<NamedView> edit_views();

/** The view `face_steps`: the steps behind a face of a body, `args.face` of `args.body`, newest first, its sketch last (R-HIST-015). */
json::Value face_steps(const Model &model, const json::Value &args);

/** The view `step_settings`: what the step `args.feature` was given, as its panel shows it again (R-HIST-013). */
json::Value step_settings(const Model &model, const json::Value &args);

/** The setting that the timeline shows beside the name of a step, such as the distance of an extrude; null when it has none. */
json::Value key_value(const Feature &feature);

/** The views of the module that can be read apart: `step_shapes` and `coach`. */
std::vector<ApartView> apart_views();

} // namespace core::history
