#include "core/stock/cut.h"

#include "core/bodies.h"
#include "core/command_support.h"
#include "core/eval/model_stock.h"
#include "core/eval/model_steps.h"
#include "core/eval/model_turning.h"
#include "core/eval/plan.h"
#include "core/features/shape_commands.h"
#include "core/joints/joints.h"
#include "core/kernel/motion.h"
#include "core/params/commands.h"
#include "core/print/process.h"
#include "core/stock/library.h"
#include "core/stock/project.h"
#include "core/units.h"

#include <algorithm>
#include <cmath>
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

/** The first of `Part 1`, `Part 2` and so on that no part has. */
std::string free_name(const Model &model, const std::string &base) {
    for (std::size_t number = 1;; ++number) {
        auto name = base + " " + std::to_string(number);
        if (std::ranges::none_of(model.parts, [&](const auto &part) { return part->name == name; }))
            return name;
    }
}

Outcome add_stock_cut(const Model &before, const json::Value &args) {
    return add_cut(before, args, {.type = TYPE, .step = "Cut from stock", .part = "Part"}, before.next_stock ? before.next_stock : before.stock);
}

Outcome edit_stock_cut(const Model &before, const json::Value &args) { return edit_cut(before, args, TYPE); }

/** The settings of a bar without the stock, which its part has; a refusal when a width is given that comes from the stock. */
std::variant<json::Object, Refusal> bar_settings(const json::Value &args, const core::Source *stock) {
    auto settings = *args.as<json::Object>();
    settings.erase("stock");
    if (settings.contains("width") && stock && entry_of(*stock).form != "plate")
        return Refusal{"Only a part from a plate takes a width. That of " + stock->name + " comes from its stock."};
    return settings;
}

/** A length of metal (R-MACH-001 C3): from the stock given, else from the one for what is drawn next or that of the project. */
Outcome add_stock_bar(const Model &before, const json::Value &args) {
    auto stock = before.next_stock ? before.next_stock : before.stock;
    if (const auto *given = args.member("stock")) {
        stock = core::read_source(*given);
        if (auto own = own_copy(before, stock->id))
            stock = std::move(own);
    }
    const auto form = stock ? entry_of(*stock).form : std::string();
    if (!is_metal(form))
        return Refusal{eval::model_stock::NO_METAL};
    auto settings = bar_settings(args, stock.get());
    if (auto *refusal = std::get_if<Refusal>(&settings))
        return std::move(*refusal);
    auto &wanted = std::get<json::Object>(settings);
    if (!wanted.contains("at"))
        wanted.emplace("at", free_place(before));
    return add_cut(before, json::Value{std::move(wanted)}, {.type = eval::model_stock::BAR, .step = shape_name(form), .part = "Part"}, stock);
}

Outcome edit_stock_bar(const Model &before, const json::Value &args) {
    const auto id = text(args, "feature");
    for (const auto &part : before.parts)
        if (std::ranges::any_of(part->features, [&](const auto &one) { return one->id == id; })) {
            const auto settings = bar_settings(args, part->stock.get());
            if (const auto *refusal = std::get_if<Refusal>(&settings))
                return *refusal;
        }
    return edit_cut(before, args, eval::model_stock::BAR);
}

/** The arrow of the grain: the middle of the top of the box, the direction and the length of the side it runs along, and the way across. */
json::Value arrow(const eval::Step &step, bool along_length) {
    using eval::model_steps::numbers;
    const double length = eval::model_steps::value(step, "length"), width = eval::model_steps::value(step, "width");
    const auto lying = eval::model_stock::lying(step);
    const auto middle = eval::model_stock::point_in(lying, length / 2, width / 2, eval::model_steps::value(step, "thickness"));
    const auto &way = along_length ? lying.along : lying.across, &aside = along_length ? lying.across : lying.along;
    return {json::Object{{"at", numbers({middle.x, middle.y, middle.z})},
                         {"direction", numbers({way.x, way.y, way.z})},
                         {"aside", numbers({aside.x, aside.y, aside.z})},
                         {"length", {along_length ? length : width}},
                         {"across", {along_length ? width : length}}}};
}

} // namespace

std::optional<Refusal> refused(const Model &model, const std::string &id) {
    for (const auto &body : eval::plan_of(model, id).bodies)
        for (const auto &step : body.steps)
            if (step.id == id && step.problem)
                return Refusal{step.problem->reason};
    return std::nullopt;
}

Outcome add_cut(const Model &before, const json::Value &args, const CutType &called, std::shared_ptr<const core::Source> stock) {
    if (!stock)
        return Refusal{eval::model_stock::NO_STOCK};
    return add_part(before, args, called, stock, [&](Model &, Feature &feature) -> std::optional<Refusal> {
        // The direction is kept as it is now, whatever stock the part gets later (R-WOOD-004 C3).
        if (const auto grain = eval::model_stock::grain_of(feature, stock.get()); !grain.empty())
            feature.params.insert_or_assign("grain", json::Value{grain});
        return std::nullopt;
    });
}

Outcome add_part(const Model &before, const json::Value &args, const CutType &called, const std::shared_ptr<const core::Source> &stock, const Prepare &prepare) {
    Applied result{before, {}};
    auto &model = result.model;
    const auto *wanted = args.member("name") ? args.member("name")->as<std::string>() : nullptr;
    const bool named = wanted && wanted->find_first_not_of(" \t\r\n") != std::string::npos;
    result.name = named ? core::project_commands::PartNames(before).take(*wanted) : free_name(before, called.part);

    const auto part_id = "part-" + next_number(model, "part");
    const auto number = next_number(model, called.type);
    Feature feature{called.type + "-" + number, called.type, called.step + " " + number, {}};
    take_params(feature.params, args, "name");
    feature.params.erase("create");
    Part part{part_id, result.name, {}};
    part.stock = stock;
    model.parts.push_back(std::make_shared<const Part>(std::move(part)));

    const auto &how = step_type(called.type);
    if (auto refusal = core::params::take_formulas(model, part_id, feature, args, how.sizes, how.either_way))
        return *refusal;
    if (auto refusal = prepare(model, feature))
        return *refusal;
    const auto id = feature.id;
    append(result, model.parts.size() - 1, std::move(feature));
    if (auto refusal = refused(model, id))
        return *refusal;
    return result;
}

Outcome edit_cut(const Model &before, const json::Value &args, const std::string &type) {
    auto outcome = core::shape_commands::edit_step(
        before, args, type, [](const Model &, const std::string &, const json::Object &) -> std::optional<Refusal> { return std::nullopt; });
    if (const auto *done = std::get_if<Applied>(&outcome))
        if (auto refusal = refused(done->model, text(args, "feature")))
            return *refusal;
    return outcome;
}

const eval::Step *cut_step(const eval::Plan &plan, const eval::Body &body) {
    const auto *at = &body;
    for (std::size_t i = 0; i <= plan.bodies.size() && at && !at->steps.empty(); ++i) {
        const auto &step = at->steps.front();
        if (eval::model_stock::is_cut(step.type))
            return &step;
        if (step.type != "split")
            return nullptr;
        at = eval::body_in(plan, eval::model_steps::reference(step, "original")); // a piece that was split off
    }
    return nullptr;
}

std::optional<Sizes> finished_size(const Model &model, const std::string &body, const eval::Step &step) {
    const auto shape = core::shape(model, body);
    return shape && *shape ? finished_size(**shape, step) : std::nullopt;
}

std::optional<Sizes> finished_size(const kernel::Shape &shape, const eval::Step &step) {
    using kernel::Vec3;
    // The part turned back, so that its sides lie along the axes.
    const auto back = kernel::turned({.origin = {}, .direction = {0, 0, 1}}, -eval::model_steps::value(step, "angle"));
    const auto level = kernel::placed(shape, back);
    if (!level)
        return std::nullopt;
    const auto box = kernel::bounding_box(level->shape);
    if (!box)
        return std::nullopt;
    const auto lying = eval::model_stock::lying(step);
    const auto along = [&](const Vec3 &way) {
        const auto axis = kernel::turned_by(back, way);
        return std::abs(axis.x) * (box->high.x - box->low.x) + std::abs(axis.y) * (box->high.y - box->low.y) + std::abs(axis.z) * (box->high.z - box->low.z);
    };
    return Sizes{.thickness = along(lying.up), .width = along(lying.across), .length = along(lying.along)};
}

std::optional<Sizes> blank_size(const eval::Body &body, const eval::Step &step) {
    using eval::model_steps::value;
    if (std::ranges::none_of(body.steps, [](const auto &made) { return made.type == eval::model_turning::TYPE; }))
        return std::nullopt;
    return Sizes{.thickness = value(step, "thickness"), .width = value(step, "width"), .length = value(step, "length")};
}

json::Value free_place(const Model &model) {
    constexpr double GAP = 4 * 25.4;
    std::optional<double> right;
    for (const auto &body : eval::plan_of(model).bodies) {
        const auto shape = body.merged_into.empty() ? core::shape(model, body.id) : std::nullopt;
        if (!shape || !*shape)
            continue;
        if (const auto box = kernel::bounding_box(**shape))
            right = std::max(right.value_or(box->high.x), box->high.x);
    }
    const double step = model.units == core::Units::mm ? 10 : 25.4;
    return eval::model_steps::numbers({right ? std::ceil((*right + GAP) / step) * step : 0, 0});
}

std::vector<core::Command> cut_commands() {
    return {{"add_stock_cut", &add_stock_cut}, {"edit_stock_cut", &edit_stock_cut},
            {"add_stock_bar", &add_stock_bar}, {"edit_stock_bar", &edit_stock_bar}};
}

json::Value read_cuts(const core::Session &session, const json::Value & /*args*/) {
    const auto model = session.document().snapshot();
    const auto plan = eval::plan_of(*model);
    const auto longer = joints::longer_parts(*model, joints::worked(*model));
    json::Array list;
    for (const auto &body : plan.bodies) {
        const auto *from = body.merged_into.empty() ? cut_step(plan, body) : nullptr;
        if (!from)
            continue;
        const auto part = std::ranges::find_if(model->parts, [&](const auto &one) { return one->id == body.part; });
        const auto feature = core::attach::feature_of(*model, from->id);
        if (part == model->parts.end() || !(*part)->stock || !feature)
            continue;
        const auto &stock = *(*part)->stock;
        const auto &step = *from;
        json::Object one{{"body", {body.id}},
                         {"part", {body.part}},
                         {"name", {core::body_name(*model, body.id, body.name, body.part)}},
                         {"process", {core::print::process_of(*model, plan, body)}},
                         {"stock", {json::Object{{"id", {stock.id}}, {"name", {stock.name}}}}}};
        if (const auto grain = eval::model_stock::grain_of(*feature, &stock); !grain.empty()) {
            one.emplace("grain", json::Value{grain});
            if (!step.problem && step.because.empty() && step.id == body.id) // a piece split off has its own middle
                one.emplace("arrow", arrow(step, grain == "length"));
        }
        const auto blank = blank_size(body, step);
        if (const auto size = blank ? blank : finished_size(*model, body.id, step)) {
            one.emplace("finished", to_json(*size));
            one.emplace("shown", json::Value{json::Object{{"length", shown_length(size->length, model->units)},
                                                          {"width", shown_length(size->width, model->units)},
                                                          {"thickness", shown_length(size->thickness, model->units)}}});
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
