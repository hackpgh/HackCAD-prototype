/**
 * @file
 * The views cabinets and cabinet_preview.
 */
#include "core/bodies.h"
#include "core/cabinets/cabinets.h"
#include "core/command_support.h"
#include "core/eval/model_cabinets.h"
#include "core/eval/model_steps.h"
#include "core/eval/model_stock.h"
#include "core/joints/joints.h"
#include "core/stock/cut.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <functional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace cabinets {
namespace {

using core::Model;
using core::Refusal;
using eval::model_steps::numbers;
using eval::model_steps::reference;
using eval::model_steps::text_of;
using eval::model_steps::value;
using stock::shown_length;

/** The joint that a panel lies in; for a side, which takes the others in, the first one in it. Empty when it was deleted. */
std::string joint_at(const Model &model, const std::string &panel) {
    std::string in_it;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features) {
            if (feature->type != joints::TYPE)
                continue;
            if (const auto *second = text_of(feature->params, "second"); second && *second == panel)
                return feature->id;
            if (const auto *first = text_of(feature->params, "first"); first && *first == panel && in_it.empty())
                in_it = feature->id;
        }
    return in_it;
}

/** One part of a cabinet or of a drawer; empty when it was deleted. */
json::Object part_json(const Model &model, const eval::Plan &plan, const std::string &id, const std::string &role) {
    const auto feature = member(model, id, role);
    const auto *body = feature.empty() ? nullptr : eval::body_in(plan, feature);
    if (!body)
        return {};
    const auto &step = body->steps.front();
    const auto *part = core::attach::part_of(model, feature);
    json::Object one{{"role", {role}},
                     {"name", {core::body_name(model, body->id, body->name, body->part)}},
                     {"feature", {feature}},
                     {"body", {body->id}},
                     {"part", {body->part}},
                     {"offset", {value(step, "offset")}}};
    if (part && part->stock)
        one.emplace("stock", json::Value{json::Object{{"id", {part->stock->id}}, {"name", {part->stock->name}}}});
    if (const auto joint = joint_at(model, feature); !joint.empty())
        one.emplace("joint", json::Value{joint});
    if (step.problem)
        one.emplace("problem", json::Value{step.problem->reason});
    else if (const auto size = stock::finished_size(model, body->id, step)) {
        one.emplace("finished", stock::to_json(*size));
        one.emplace("shown", json::Value{json::Object{{"length", shown_length(size->length, model.units)},
                                                      {"width", shown_length(size->width, model.units)},
                                                      {"thickness", shown_length(size->thickness, model.units)}}});
    }
    return one;
}

json::Value parts_json(const Model &model, const eval::Plan &plan, const std::string &id, const std::vector<std::string> &roles) {
    json::Array all;
    for (const auto &role : roles)
        if (auto one = part_json(model, plan, id, role); !one.empty())
            all.push_back({std::move(one)});
    return {std::move(all)};
}

json::Object drawers_json(const Model &model, const eval::Plan &plan, const eval::Step &step) {
    const int count = static_cast<int>(value(step, "count", 1));
    std::vector<std::string> roles;
    for (int drawer = 1; drawer <= count; ++drawer)
        for (const auto &part : features::cabinet::drawer_roles())
            roles.push_back(features::cabinet::drawer_role(drawer, part));
    json::Array slides;
    for (const auto &body : plan.bodies)
        if (const auto &one = body.steps.front(); one.type == SLIDES && reference(one, "of") == step.id)
            slides.push_back({json::Object{{"body", {body.id}}, {"part", {body.part}}, {"drawer", {value(one, "drawer", 1)}},
                                           {"name", {core::body_name(model, body.id, body.name, body.part)}}}});
    json::Object result{{"feature", {step.id}},
                        {"name", {step.name}},
                        {"count", {static_cast<double>(count)}},
                        {"heights", {reference(step, "heights")}},
                        {"fronts", {reference(step, "fronts")}},
                        {"slide", {reference(step, "slide")}},
                        {"parts", parts_json(model, plan, step.id, roles)},
                        {"slides", {std::move(slides)}}};
    if (step.problem)
        result.emplace("problem", json::Value{step.problem->reason});
    return result;
}

/** `view:cabinets` in the schema: the cabinets with their panels, in the order of the list in the panel (R-WOOD-008 C6), and their drawers. */
json::Value read_cabinets(const core::Session &session, const json::Value & /*args*/) {
    const auto model = session.document().snapshot();
    const auto plan = eval::plan_of(*model);
    json::Array list;
    for (const auto &body : plan.bodies) {
        const auto &step = body.steps.front();
        if (step.type != CABINET)
            continue;
        json::Object one{{"feature", {step.id}},
                         {"name", {step.name}},
                         {"panels", parts_json(*model, plan, step.id, {"top", "bottom", "left", "right", "back"})},
                         {"shown", {json::Object{{"width", shown_length(value(step, "outerWidth"), model->units)},
                                                 {"depth", shown_length(value(step, "outerDepth"), model->units)},
                                                 {"height", shown_length(value(step, "outerHeight"), model->units)}}}}};
        if (step.problem)
            one.emplace("problem", json::Value{step.problem->reason});
        for (const auto &other : plan.bodies)
            if (const auto &drawers = other.steps.front(); drawers.type == DRAWERS && reference(drawers, "cabinet") == step.id)
                one.emplace("drawers", json::Value{drawers_json(*model, plan, drawers)});
        list.push_back({std::move(one)});
    }
    return {json::Object{{"cabinets", {std::move(list)}}}};
}

json::Value at(const kernel::Vec3 &point) { return numbers({point.x, point.y, point.z}); }

/** The parts of a draft as plain boxes, before their joints. */
json::Array boxes(const Model &model, const eval::Plan &plan, const std::string &id) {
    json::Array all;
    for (const auto &body : plan.bodies) {
        const auto &step = body.steps.front();
        if ((step.id != id && reference(step, "of") != id) || step.type == SLIDES || step.problem || !step.because.empty())
            continue;
        const auto lying = eval::model_stock::lying(step);
        const auto end = eval::model_stock::point_in(lying, value(step, "length"), value(step, "width"), value(step, "thickness"));
        all.push_back({json::Object{{"role", {reference(step, "role")}}, {"name", {core::body_name(model, body.id, body.name, body.part)}},
                                    {"low", at(lying.corner)}, {"high", at(end)}}});
    }
    return all;
}

/** `view:cabinet_preview` in the schema: what one of the commands would make, or why it cannot. */
json::Value preview(const Model &model, const json::Value &args, const std::function<bool()> & /*stop*/) {
    auto drafting = drafted(model, core::command_support::text(args, "command"), *args.member("args"));
    if (const auto *refusal = std::get_if<Refusal>(&drafting)) {
        json::Object result{{"problem", {refusal->reason}}};
        if (refusal->reason == eval::model_stock::NO_SHEET)
            result.emplace("field", json::Value{std::string("stock")});
        return {std::move(result)};
    }
    const auto &draft = std::get<Draft>(drafting);
    const auto &after = draft.applied.model;
    const auto plan = eval::plan_of(after);
    json::Object result;
    if (const auto *wrong = trouble(plan, draft.id)) {
        result.emplace("problem", json::Value{wrong->problem->reason});
        if (const auto field = reference(*wrong, "field"); !field.empty())
            result.emplace("field", json::Value{field});
        if (const auto smallest = value(*wrong, "smallest"); smallest > 0)
            result.emplace("smallest", shown_length(smallest, after.units));
        if (!draft.shorter.empty())
            result.emplace("shorter", json::Value{draft.shorter});
        return {std::move(result)};
    }
    result.emplace("boards", json::Value{boxes(after, plan, draft.id)});
    if (const auto drawers = eval::model_cabinets::drawers_in(plan, draft.id)) {
        json::Array heights;
        for (const double height : features::cabinet::front_heights(*drawers))
            heights.push_back(shown_length(height, after.units));
        result.emplace("fronts", json::Value{std::move(heights)});
        result.emplace("slide", json::Value{drawers->slide.name});
        result.emplace("gap", shown_length(drawers->slide.gap, after.units));
    }
    return {std::move(result)};
}

json::Value read_preview(const core::Session &session, const json::Value &args) {
    return preview(*session.document().snapshot(), args, [] { return false; });
}

} // namespace

std::vector<core::NamedView> views() { return {{"cabinets", &read_cabinets, true}, {"cabinet_preview", &read_preview, true}}; }
std::vector<core::ApartView> apart_views() { return {{"cabinet_preview", &preview}}; }

} // namespace cabinets
