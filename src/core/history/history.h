/**
 * @file
 * The history of a part (R-HIST-008, R-HIST-009): what each step needs, where the rollback bar stands, and whether steps can
 * go in another order. The commands `roll_back`, `suppress_steps` and `move_steps`, and the views `history` and
 * `history_move`, and `step_shapes` for the pictures of the steps (R-HIST-011).
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace core::history {

/** A step that another one needs, and what it takes from it: `sketch`, `plane`, `face`, `edge` or `body`. */
struct Need {
    std::string id;
    std::string what;

    friend bool operator==(const Need &, const Need &) = default;
};

/** What each step of a part needs from the other steps of the part, by the ID of the step; the same in any order of the steps. */
std::map<std::string, std::vector<Need>> needs_of(const Model &model, const Part &part);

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

/** The views of the module `history`. */
std::vector<NamedView> views();

/** The view `step_shapes` (step_shapes.cpp), which views() has too. */
std::vector<NamedView> picture_views();

/** The views of the module that can be read apart: `step_shapes`. */
std::vector<ApartView> apart_views();

} // namespace core::history
