/**
 * @file
 * The commands `start_turning`, `add_turning` and `edit_turning` (R-WOOD-013).
 */
#include "core/command_support.h"
#include "core/eval/model_stock.h"
#include "core/eval/model_turning.h"
#include "core/eval/plan.h"
#include "core/features/shape_commands.h"
#include "core/sketch/sketch.h"
#include "core/turning/profile.h"
#include "core/turning/turning.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace turning {
namespace {

using namespace core::command_support;
using core::Applied;
using core::Feature;
using core::Model;
using core::Refusal;
using eval::model_turning::TYPE;

/** The step that turns a body already; null when none does. */
const eval::Step *turned_by(const eval::Plan &plan, const std::string &body) {
    const auto *found = eval::body_in(plan, body);
    if (!found)
        return nullptr;
    const auto step = std::ranges::find(found->steps, std::string(TYPE), &eval::Step::type);
    return step == found->steps.end() ? nullptr : &*step;
}

// trace: R-WOOD-013.C1
Outcome start_turning(const Model &before, const json::Value &args) {
    const json::Value onto{json::Object{{"face", *args.member("face")}}};
    const auto place = core::attach::resolve(before, onto);
    if (const auto *why = std::get_if<std::string>(&place))
        return Refusal{*why};
    const auto body = text(*args.member("face"), "feature");
    const auto plan = eval::plan_of(before, body);
    const auto *found = eval::body_in(plan, body);
    if (!found || found->steps.empty())
        return Refusal{"There is no blank " + body + "."};
    const auto facing = eval::model_stock::is_cut(found->steps.front().type)
                            ? eval::model_turning::facing_of(*found, std::get<kernel::FlatFace>(place).plane.normal)
                            : std::string("up");
    const auto blank = eval::model_turning::blank_of(plan, body, facing);
    if (const auto *why = std::get_if<std::string>(&blank))
        return Refusal{*why};
    if (const auto *turned = turned_by(plan, body))
        return Refusal{"This part is turned already: edit the sketch of " + core::attach::feature_of(before, turned->id)->name + "."};
    sketch::Sketch drawing;
    drawing.entities.push_back(centre_line(std::get<eval::model_turning::Blank>(blank).length));
    return with_part(before, found->part, [&](Applied &result, std::size_t i) {
        const auto number = next_number(result.model, "sketch");
        Feature feature{"sketch-" + number, "sketch", "Turning profile " + number, sketch::to_json(drawing)};
        feature.params.emplace("attachment", json::Value{json::Object{{"blank", {body}}, {"facing", {facing}}}});
        result.name = feature.name;
        append(result, i, std::move(feature));
    });
}

std::optional<Refusal> any(const Model & /*model*/, const std::string & /*type*/, const json::Object & /*params*/) { return std::nullopt; }

/** The outcome, or why the blank cannot be turned that way. */
Outcome checked(Outcome outcome, const std::string &step) {
    if (const auto *done = std::get_if<Applied>(&outcome))
        for (const auto &body : eval::plan_of(done->model).bodies)
            for (const auto &one : body.steps)
                if (one.id == step && one.problem)
                    return Refusal{one.problem->reason};
    return outcome;
}

// trace: R-WOOD-013.C4, C5
Outcome add_turning(const Model &before, const json::Value &args) {
    const auto profile = core::attach::feature_of(before, text(args, "sketch"));
    if (!profile || !core::attach::is_turning(*profile))
        return Refusal{"`args.sketch` is no turning profile: " + text(args, "sketch")};
    const auto body = text(profile->params.at("attachment"), "blank");
    const auto plan = eval::plan_of(before, body);
    if (const auto *turned = turned_by(plan, body))
        return Refusal{"This part is turned already, by " + core::attach::feature_of(before, turned->id)->name + "."};
    auto with_part_of = *args.as<json::Object>();
    with_part_of.emplace("part", json::Value{part_id_of(before, profile->id)});
    auto model = before;
    const auto step = std::string(TYPE) + "-" + next_number(model, TYPE); // the number that add_step gives out
    return checked(core::shape_commands::add_step(before, json::Value{std::move(with_part_of)}, TYPE, "Turning", &any), step);
}

Outcome edit_turning(const Model &before, const json::Value &args) {
    const auto &id = text(args, "feature");
    const bool round = args.member("round") && *args.member("round")->as<bool>();
    if (round && args.member("square"))
        return Refusal{"A part is `round` all over or stays square above `square`, not both."};
    if (!round)
        return checked(core::shape_commands::edit_step(before, args, TYPE, &any), id);
    if (auto wrong = not_of_type(before, id, TYPE, "a turning"))
        return *wrong;
    return checked(with_feature(before, id, [&](Applied & /*result*/, auto &features, std::size_t i) {
                       Feature feature = *features[i];
                       feature.params.erase("square");
                       feature.formulas.erase("square");
                       feature.tolerances.erase("square");
                       features[i] = std::make_shared<const Feature>(std::move(feature));
                   }),
                   id);
}

} // namespace

std::vector<core::Command> commands() {
    return {{"start_turning", &start_turning, &core::always_needs_bodies}, {"add_turning", &add_turning}, {"edit_turning", &edit_turning}};
}

} // namespace turning
