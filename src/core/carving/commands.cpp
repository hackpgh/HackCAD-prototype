/**
 * @file
 * The commands `add_carved_relief` and `edit_carved_relief` (R-CAM-031).
 */
#include "core/artwork/artwork.h"
#include "core/carving/carving.h"
#include "core/carving/depths.h"
#include "core/command_support.h"
#include "core/eval/model_carving.h"
#include "core/eval/plan.h"
#include "core/features/command_params.h"
#include "core/features/shape_commands.h"

#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::carving {
namespace {

using namespace core::command_support;
using ::features::param;
using ::features::text_of;

const std::string TYPE{eval::model_carving::TYPE};
constexpr double USUAL_BASE = 3;

/** Why the settings do not go together; nothing when they do. */
std::optional<Refusal> refused(const Model & /*model*/, const std::string & /*type*/, const json::Object &params) {
    if (param(params, "at") && !param(params, "face"))
        return Refusal{"`at` is a place on a `face`."};
    return std::nullopt;
}

/** Puts the picture into the project (R-CAM-031 C3); nothing of its file but the samples goes with it. */
std::optional<Refusal> keep_picture(Model &model, const json::Value &args, json::Object &ready) {
    const auto *given = args.member("depths");
    if (!given)
        return std::nullopt;
    const auto depths = depths_from(*given->as<std::string>());
    if (!depths)
        return Refusal{"`depths` is not a depth picture that hc_get_depths() or the view `depths_of_model` gave."};
    ready.erase("depths");
    ready.insert_or_assign("data", artwork::keep_text(model, kept_text(*depths))); // written again, so that nothing else gets in
    return std::nullopt;
}

/** The outcome, or why there is no such relief (C6, C7): then nothing changes. */
Outcome checked(Outcome outcome, const std::string &id) {
    if (const auto *done = std::get_if<Applied>(&outcome))
        for (const auto &body : eval::plan_of(done->model).bodies)
            for (const auto &step : body.steps)
                if (step.id == id) {
                    if (step.problem)
                        return Refusal{step.problem->reason};
                    if (const auto why = eval::model_carving::problem_of(step); !why.empty())
                        return Refusal{why};
                }
    return outcome;
}

/** Takes out what is 0: no smoothing and no fade are settings that are not there. */
std::vector<std::string> take_zeros(json::Object &ready) {
    std::vector<std::string> none;
    for (const char *name : {"smoothing", "fade"})
        if (const auto found = ready.find(name); found != ready.end())
            if (const auto *number = found->second.as<double>(); number && *number == 0) {
                ready.erase(found);
                none.emplace_back(name);
            }
    return none;
}

// trace: R-CAM-031.C3, C4, C5, C6, C7, C8, C9
Outcome add_carved_relief(const Model &before, const json::Value &args) {
    auto model = before;
    auto ready = *args.as<json::Object>();
    if (auto why = keep_picture(model, args, ready))
        return *why;
    if (args.member("face"))
        if (auto why = artwork::keep_part(before, args, ready))
            return *why;
    if (!ready.contains("part")) {
        if (before.parts.empty())
            return Refusal{"The project has no part for the relief."};
        ready.insert_or_assign("part", json::Value{before.parts.front()->id});
    }
    take_zeros(ready);
    ready.try_emplace("base", json::Value{USUAL_BASE});
    ready.try_emplace("high", json::Value{std::string("white")});
    auto numbered = model;
    const auto id = TYPE + "-" + next_number(numbered, TYPE); // the number that add_step gives out
    return checked(shape_commands::add_step(model, json::Value{std::move(ready)}, TYPE, "Relief", &refused), id);
}

// trace: R-CAM-031.C4, C5, C6, C7
Outcome edit_carved_relief(const Model &before, const json::Value &args) {
    const auto &id = text(args, "feature");
    if (auto wrong = not_of_type(before, id, TYPE, "a relief"))
        return *wrong;
    auto model = before;
    auto ready = *args.as<json::Object>();
    if (auto why = keep_picture(model, args, ready))
        return *why;
    auto gone = take_zeros(ready);
    if (const auto *clear = args.member("clear"))
        for (const auto &name : *clear->as<json::Array>())
            gone.push_back(*name.as<std::string>());
    ready.erase("clear");
    const auto less = artwork::without(model, id, gone);
    if (const auto *why = std::get_if<Refusal>(&less))
        return *why;
    return checked(shape_commands::edit_step(std::get<Applied>(less).model, json::Value{std::move(ready)}, TYPE, &refused), id);
}

} // namespace

std::vector<Command> commands() {
    return {{"add_carved_relief", &add_carved_relief, &always_needs_bodies}, {"edit_carved_relief", &edit_carved_relief, &always_needs_bodies}};
}

} // namespace core::carving
