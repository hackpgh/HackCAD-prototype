/**
 * @file
 * The commands `add_inlay` and `edit_inlay` (R-WOOD-015).
 */
#include "core/artwork/artwork.h"
#include "core/command_support.h"
#include "core/eval/model_inlay.h"
#include "core/eval/plan.h"
#include "core/features/command_params.h"
#include "core/features/shape_commands.h"
#include "core/inlay/inlay.h"
#include "core/stock/project.h"

#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace inlay {
namespace {

using namespace core::command_support;
using core::Applied;
using core::Model;
using core::Refusal;
using ::features::param;
using ::features::text_of;

const std::string TYPE{eval::model_inlay::TYPE};

/** Why the settings do not go together; nothing when they do. */
std::optional<Refusal> refused(const Model &model, const std::string & /*type*/, const json::Object &params) {
    const auto source = text_of(params, "source");
    if (source == "sketch" && (!is_sketch(model, param(params, "sketch")) || !param(params, "regions")))
        return Refusal{"An inlay from a sketch takes a sketch and `regions`."};
    if (source == "drawing" && !param(params, "data"))
        return Refusal{"An inlay from a file takes `drawing`."};
    return std::nullopt;
}

/** The arguments with what comes from outside kept in the project: the drawing, and the stock as the project has it. */
std::variant<json::Object, Refusal> settled(Model &model, const json::Value &args) {
    auto ready = *args.as<json::Object>();
    ready.erase("drawing");
    if (auto why = core::artwork::keep_drawing(model, args, ready))
        return *why;
    if (const auto *given = args.member("stock"))
        if (const auto own = stock::own_copy(model, text(*given, "id")))
            ready.insert_or_assign("stock", core::source_to_json(*own));
    return ready;
}

/** The outcome, or why there is no such inlay. */
Outcome checked(Outcome outcome, const std::string &id) {
    if (const auto *done = std::get_if<Applied>(&outcome))
        for (const auto &body : eval::plan_of(done->model).bodies)
            for (const auto &step : body.steps)
                if (step.id == id && step.problem)
                    return Refusal{step.problem->reason};
    return outcome;
}

// trace: R-WOOD-015.C1, C2, C4, C6
Outcome add_inlay(const Model &before, const json::Value &args) {
    auto model = before;
    auto ready = settled(model, args);
    if (const auto *why = std::get_if<Refusal>(&ready))
        return *why;
    auto &all = std::get<json::Object>(ready);
    if (auto why = core::artwork::keep_part(before, args, all))
        return *why;
    all.try_emplace("depth", json::Value{3.175});
    all.try_emplace("fit", json::Value{std::string("standard")});
    auto numbered = model;
    const auto id = TYPE + "-" + next_number(numbered, TYPE); // the number that add_step gives out
    return checked(core::shape_commands::add_step(model, json::Value{std::move(all)}, TYPE, "Inlay", &refused), id);
}

// trace: R-WOOD-015.C2, C4, C7
Outcome edit_inlay(const Model &before, const json::Value &args) {
    const auto &id = text(args, "feature");
    if (auto wrong = not_of_type(before, id, TYPE, "an inlay"))
        return *wrong;
    auto model = before;
    auto ready = settled(model, args);
    if (const auto *why = std::get_if<Refusal>(&ready))
        return *why;
    auto &all = std::get<json::Object>(ready);
    std::vector<std::string> gone;
    if (const auto *clear = args.member("clear"))
        for (const auto &name : *clear->as<json::Array>())
            gone.push_back(*name.as<std::string>());
    if (args.member("fit") && !args.member("gap")) // the number of the fit counts, not the one typed before
        gone.emplace_back("gap");
    all.erase("clear");
    const auto less = core::artwork::without(model, id, gone);
    if (const auto *why = std::get_if<Refusal>(&less))
        return *why;
    return checked(core::shape_commands::edit_step(std::get<Applied>(less).model, json::Value{std::move(all)}, TYPE, &refused), id);
}

} // namespace

std::vector<core::Command> commands() {
    return {{"add_inlay", &add_inlay, &core::always_needs_bodies}, {"edit_inlay", &edit_inlay, &core::always_needs_bodies}};
}

} // namespace inlay
