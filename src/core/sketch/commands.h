/**
 * @file
 * The commands that change what is in a sketch (R-SKT-003, R-SKT-008 to R-SKT-014), and reading what they name.
 */
#pragma once

#include "core/commands.h"
#include "core/session.h"
#include "core/sketch/args.h"
#include "core/sketch/edit.h"
#include "core/sketch/fits.h"
#include "core/sketch/shapes.h"
#include "core/sketch/sizes.h"

#include <functional>
#include <string>
#include <variant>
#include <vector>

namespace core::sketch_commands {

/** The commands that change what is in a sketch. */
std::vector<Command> commands();

/** The sketch with an ID; the refusal when there is none, or it cannot be read. */
std::variant<sketch::Sketch, Refusal> read(const Model &model, const std::string &id);

/**
 * Works the formulas of the arguments out and reads the sketch that `args.feature` names, then gives what `look(model, args,
 * sketch)` makes of them; the problem when either cannot be done. Every view of one sketch opens with it.
 */
template <typename Look> json::Value with_sketch_view(const Session &session, const json::Value &given, Look look) {
    const auto ready = worked(*session.document().snapshot(), given);
    if (const auto *refused = std::get_if<Refusal>(&ready))
        return sketch_args::problem(refused->reason);
    const auto &model = std::get<Worked>(ready).model;
    const auto &args = std::get<Worked>(ready).args;
    auto read = sketch_commands::read(model, sketch_args::text(args, "feature"));
    if (const auto *refused = std::get_if<Refusal>(&read))
        return sketch_args::problem(refused->reason);
    return look(model, args, std::get<sketch::Sketch>(read));
}

/** A sketch feature with another drawing. */
Feature with_drawing(const Feature &feature, const sketch::Sketch &drawing);

/** Puts what `change` makes of the sketch that `args.feature` names in its place. `change` may fill `kept` with formulas for it. */
std::variant<Applied, Refusal> with_sketch(const Model &before, const json::Value &args,
                                           const std::function<std::variant<sketch::Sketch, Refusal>(const sketch::Sketch &)> &change,
                                           const Kept *kept = nullptr);

/** Works the formulas of the arguments out, then changes the sketch as `with_sketch` does; `change` may fill `kept`. */
std::variant<Applied, Refusal> with_work(const Model &before, const json::Value &args,
                                         const std::function<std::variant<sketch::Sketch, Refusal>(const Worked &, const sketch::Sketch &, Kept &)> &change);

/** What `draw_shape` and the view `sketch_shape` are to draw, from their arguments, which follow the schema. */
std::variant<sketch::Request, Refusal> request_of(const Model &model, const json::Value &args);

/** What `edit_sketch` and the view `sketch_edit` are to change, likewise. */
std::variant<sketch::Ask, Refusal> ask_of(const json::Value &args);

/**
 * The rule that `add_rule`, `change_rule` and the views `sketch_rule` and `sketch_clash` are about. The sketch gets the centre
 * lines of slots that the rule measures to.
 */
sketch::Wish wish_of(const json::Value &args, sketch::Sketch &sketch);

/** The items that those and the view `sketch_fits` are about. */
std::vector<sketch::Ref> items_of(const json::Value &args);

/** Writes lengths in the units of a project. */
sketch::Length length_of(const Model &model);

} // namespace core::sketch_commands
