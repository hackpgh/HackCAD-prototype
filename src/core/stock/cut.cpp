#include "core/stock/cut.h"

#include "core/bodies.h"
#include "core/command_support.h"
#include "core/eval/model_stock.h"
#include "core/eval/model_steps.h"
#include "core/eval/plan.h"
#include "core/features/shape_commands.h"
#include "core/joints/joints.h"
#include "core/kernel/motion.h"
#include "core/params/commands.h"
#include "core/print/process.h"
#include "core/stock/library.h"
#include "core/units.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace stock {
namespace {

using namespace core::command_support;
using core::Applied;
using core::Feature;
using core::Model;
using core::Part;
using core::Refusal;

constexpr const char *TYPE = "stock_cut";

/** Why the step cannot be made, as the plan of the model says it (R-WOOD-003 C4). */
std::optional<Refusal> refused(const Model &model, const std::string &id) {
    for (const auto &body : eval::plan_of(model, id).bodies)
        for (const auto &step : body.steps)
            if (step.id == id && step.problem)
                return Refusal{step.problem->reason};
    return std::nullopt;
}

/** The first of `Part 1`, `Part 2` and so on that no part has. */
std::string free_name(const Model &model) {
    for (std::size_t number = 1;; ++number) {
        auto name = "Part " + std::to_string(number);
        if (std::ranges::none_of(model.parts, [&](const auto &part) { return part->name == name; }))
            return name;
    }
}

/** A part from the stock that new parts are made from, with the rectangle as its first step: one entry in the undo list (C1, C3, C6). */
Outcome add_stock_cut(const Model &before, const json::Value &args) {
    const auto stock = before.next_stock ? before.next_stock : before.stock;
    if (!stock)
        return Refusal{eval::model_stock::NO_STOCK};
    Applied result{before, {}};
    auto &model = result.model;
    const auto *wanted = args.member("name") ? args.member("name")->as<std::string>() : nullptr;
    const bool named = wanted && wanted->find_first_not_of(" \t\r\n") != std::string::npos;
    result.name = named ? core::project_commands::PartNames(before).take(*wanted) : free_name(before);

    const auto part_id = "part-" + next_number(model, "part");
    const auto number = next_number(model, TYPE);
    Feature feature{std::string(TYPE) + "-" + number, TYPE, "Cut from stock " + number, {}};
    take_params(feature.params, args, "name");
    feature.params.erase("create");
    Part part{part_id, result.name, {}};
    part.stock = stock;
    model.parts.push_back(std::make_shared<const Part>(std::move(part)));

    const auto &how = step_type(TYPE);
    if (auto refusal = core::params::take_formulas(model, part_id, feature, args, how.sizes, how.either_way))
        return *refusal;
    // The direction is kept as it is now, whatever stock the part gets later (C3).
    if (const auto grain = eval::model_stock::grain_of(feature, stock.get()); !grain.empty())
        feature.params.insert_or_assign("grain", json::Value{grain});
    const auto id = feature.id;
    append(result, model.parts.size() - 1, std::move(feature));
    if (auto refusal = refused(model, id))
        return *refusal;
    return result;
}

Outcome edit_stock_cut(const Model &before, const json::Value &args) {
    auto outcome = core::shape_commands::edit_step(
        before, args, TYPE, [](const Model &, const std::string &, const json::Object &) -> std::optional<Refusal> { return std::nullopt; });
    if (const auto *done = std::get_if<Applied>(&outcome))
        if (auto refusal = refused(done->model, text(args, "feature")))
            return *refusal;
    return outcome;
}

/** A length as a member reads it: `text`, a fraction in inches, and `exact` with decimals (UXR-WOOD-001 C1). */
json::Value shown(double length, core::Units units) {
    return {json::Object{{"text", {length_text(length, units)}},
                         {"exact", {length_text(length, units == core::Units::mm ? units : core::Units::inch_decimals)}}}};
}

/** The size of the body along the sides of the part, after all its steps (C5). */
std::optional<Sizes> finished_size(const Model &model, const std::string &body, const eval::Step &step) {
    const auto shape = core::shape(model, body);
    if (!shape || !*shape)
        return std::nullopt;
    // The part turned back, so that its length lies along X.
    const auto level = kernel::placed(**shape, kernel::turned({.origin = {}, .direction = {0, 0, 1}}, -eval::model_steps::value(step, "angle")));
    if (!level)
        return std::nullopt;
    const auto box = kernel::bounding_box(level->shape);
    if (!box)
        return std::nullopt;
    return Sizes{.thickness = box->high.z - box->low.z, .width = box->high.y - box->low.y, .length = box->high.x - box->low.x};
}

/** The arrow of the grain: the middle of the top of the rectangle, the direction and the length of the side it runs along. */
json::Value arrow(const eval::Step &step, bool along_length) {
    using eval::model_steps::value;
    const double length = value(step, "length"), width = value(step, "width");
    const auto turn = kernel::turned({.origin = {}, .direction = {0, 0, 1}}, value(step, "angle"));
    const auto middle = kernel::turned_by(turn, {length / 2, width / 2, 0});
    const auto way = kernel::turned_by(turn, along_length ? kernel::Vec3{1, 0, 0} : kernel::Vec3{0, 1, 0});
    return {json::Object{{"at", eval::model_steps::numbers({value(step, "x") + middle.x, value(step, "y") + middle.y, value(step, "thickness")})},
                         {"direction", eval::model_steps::numbers({way.x, way.y, way.z})},
                         {"length", {along_length ? length : width}},
                         {"across", {along_length ? width : length}}}};
}

} // namespace

std::vector<core::Command> cut_commands() { return {{"add_stock_cut", &add_stock_cut}, {"edit_stock_cut", &edit_stock_cut}}; }

json::Value read_cuts(const core::Session &session, const json::Value & /*args*/) {
    const auto model = session.document().snapshot();
    const auto plan = eval::plan_of(*model);
    const auto longer = joints::longer_parts(*model, joints::worked(*model));
    json::Array list;
    for (const auto &body : plan.bodies) {
        if (!body.merged_into.empty() || body.steps.empty() || body.steps.front().type != TYPE)
            continue;
        const auto part = std::ranges::find_if(model->parts, [&](const auto &one) { return one->id == body.part; });
        const auto feature = core::attach::feature_of(*model, body.id);
        if (part == model->parts.end() || !(*part)->stock || !feature)
            continue;
        const auto &stock = *(*part)->stock;
        const auto &step = body.steps.front();
        json::Object one{{"body", {body.id}},
                         {"part", {body.part}},
                         {"name", {core::body_name(*model, body.id, body.name, body.part)}},
                         {"process", {core::print::process_of(*model, plan, body)}},
                         {"stock", {json::Object{{"id", {stock.id}}, {"name", {stock.name}}}}}};
        if (const auto grain = eval::model_stock::grain_of(*feature, &stock); !grain.empty()) {
            one.emplace("grain", json::Value{grain});
            if (!step.problem)
                one.emplace("arrow", arrow(step, grain == "length"));
        }
        if (const auto size = finished_size(*model, body.id, step)) {
            one.emplace("finished", to_json(*size));
            one.emplace("shown", json::Value{json::Object{{"length", shown(size->length, model->units)},
                                                          {"width", shown(size->width, model->units)},
                                                          {"thickness", shown(size->thickness, model->units)}}});
        }
        if (const auto saw = feature->params.find("saw"); saw != feature->params.end())
            one.emplace("saw", saw->second);
        if (const auto its = longer.find(body.id); its != longer.end())
            one.emplace("note", json::Value{its->second.note});
        list.push_back({std::move(one)});
    }
    return {json::Object{{"cuts", {std::move(list)}}}};
}

std::vector<core::NamedView> cut_views() { return {{"stock_cuts", &read_cuts, true}}; }

} // namespace stock
