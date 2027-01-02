#include "core/electronics/cutout_commands.h"

#include "core/command_support.h"
#include "core/electronics/cutouts.h"
#include "core/electronics/modules.h"
#include "core/electronics/previews.h"
#include "core/eval/evaluator.h"
#include "core/eval/model_steps.h"
#include "core/eval/preview.h"
#include "core/features/shape_commands.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using command_support::Outcome;
using command_support::text;
using eval::model_steps::numbers;

std::optional<Refusal> refused(const Model &model, const std::string &type, const json::Object &params) {
    const auto made = cutouts_of(model, {.id = {}, .type = type, .name = {}, .params = params});
    const auto *refusal = std::get_if<Refusal>(&made);
    return refusal ? std::optional(*refusal) : std::nullopt;
}

json::Value lengths(const Model &before, const json::Value &args) { return with_zeros(before, args, {"clearance", "chamfer"}); }

Outcome add_board_cutouts(const Model &before, const json::Value &args) { return shape_commands::add_step(before, lengths(before, args), BOARD_CUTOUTS, "Cutout", &refused); }
Outcome edit_board_cutouts(const Model &before, const json::Value &args) { return shape_commands::edit_step(before, lengths(before, args), BOARD_CUTOUTS, &refused); }

/** The boards, and how much there is on each that an opening can be for. */
json::Array boards_of(const Model &model) {
    json::Array boards;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features) {
            if (!is_carrier(*feature))
                continue;
            const auto read = carrier_of(model, feature->id);
            if (const auto *carrier = std::get_if<Carrier>(&read))
                boards.push_back({json::Object{{"feature", {feature->id}},
                                               {"name", {carrier->name}},
                                               {"controls", {static_cast<double>(controls_of(model, *carrier).size())}},
                                               {"ports", {static_cast<double>(carrier->ports.size())}},
                                               {"displays", {static_cast<double>(displays_of(*carrier).size())}}}});
        }
    return boards;
}

/** The body as it is before a step, which is the last of the preview. */
std::shared_ptr<const eval::Solid> before(const Model &model, const std::string &step) {
    auto preview = eval::preview_plan(model, step);
    if (!preview)
        return nullptr;
    for (auto &body : preview->plan.bodies)
        if (body.id == preview->body)
            std::erase_if(body.steps, [&](const eval::Step &one) { return one.id == step; });
    const auto results = eval::evaluate(preview->plan, {.cache = eval::shared_cache()});
    const auto *body = results ? results->body(preview->body) : nullptr;
    return body ? body->solid : nullptr;
}

/** The edges of an opening on the outside of the shell. */
json::Value lines_of(const Cutouts &all, const Capped &control, double outside) {
    json::Array lines;
    for (const auto &flat : opening_of(control, all.clearance)) {
        std::vector<kernel::Point2> points = flat.core;
        if (flat.radius > 0) {
            points.clear();
            for (int i = 0; i < 32; ++i) {
                const double angle = i * std::numbers::pi / 16;
                points.push_back({flat.core[0].x + flat.radius * std::cos(angle), flat.core[0].y + flat.radius * std::sin(angle)});
            }
        }
        points.push_back(points.front());
        json::Array line;
        for (const auto &point : points) {
            const auto at = kernel::applied(all.at, {point.x, point.y, control.top ? outside : -outside});
            line.push_back(numbers({at.x, at.y, at.z}));
        }
        lines.push_back({std::move(line)});
    }
    return {std::move(lines)};
}

json::Value row_of(const Cutouts &all, std::size_t index, const CutoutsFound &found) {
    using State = CapFound::State;
    const auto &control = all.controls[index];
    const auto &one = found.controls[index];
    const auto &cap = control.cap;
    const double up = control.top ? 1 : -1;
    const auto at = kernel::applied(all.at, {control.at.x, control.at.y, up * control.face});
    const char *state = one.state == State::opening ? "opening" : one.state == State::off ? "off" : one.state == State::size ? "size" : "none";
    json::Object row{{"id", {control.id}}, {"controls", {json::Array(cap.controls.begin(), cap.controls.end())}}, {"name", {control.name}}, {"state", {std::string(state)}},
                     {"on", {control.on}}, {"shape", {std::string(name_of(cap.shape))}}, {"at", numbers({at.x, at.y, at.z})}};
    const auto put = [&](const char *name, const std::optional<double> &value, double from = 0) {
        if (value)
            row.emplace(name, json::Value{*value - from});
    };
    put("size", cap.size);
    put("arm", cap.arm);
    put("height", cap.height);
    put("neck", cap.neck);
    put("thick", cap.thick);
    put("pivot", cap.pivot);
    put("tilt", cap.tilt);
    put("control", control.stands, control.face);
    if (one.state != State::opening)
        return {std::move(row)};
    row.emplace("lines", lines_of(all, control, one.outside));
    put("inside", one.inside, control.face);
    put("outside", one.outside, control.face);
    put("above", one.above);
    put("touches", one.touches);
    put("wall", one.wall);
    row.emplace("curved", json::Value{one.curved});
    row.emplace("beside", json::Value{one.beside});
    if (one.wall)
        row.emplace("nearest", json::Value{all.controls[one.nearest].name});
    return {std::move(row)};
}

/** `view:board_cutouts_preview` in the schema. */
json::Value preview(const Model &model, const json::Value &args, const std::function<bool()> & /*stop*/) {
    const auto &settings = *args.member("args");
    json::Object answer{{"boards", {boards_of(model)}}};
    if (!settings.member("board") && !settings.member("feature"))
        return {std::move(answer)};
    const auto outcome = settings.member("feature") ? edit_board_cutouts(model, settings) : add_board_cutouts(model, settings);
    if (const auto *refusal = std::get_if<Refusal>(&outcome)) {
        answer.emplace("problem", json::Value{refusal->reason});
        return {std::move(answer)};
    }
    const auto &after = std::get<Applied>(outcome).model;
    const auto id = settings.member("feature") ? text(settings, "feature") : eval::changed_feature(model, after);
    const auto all = std::get<Cutouts>(cutouts_of(after, *step_named(after, id)));
    const auto shell = before(after, id);
    if (!shell) {
        answer.emplace("problem", json::Value{std::string("The part that the openings go into is not built.")});
        return {std::move(answer)};
    }
    const auto found = look(all, shell->shape);
    if (!found) {
        answer.emplace("problem", json::Value{found.failure().reason});
        return {std::move(answer)};
    }
    if (const auto reason = impossible(all, *found))
        answer.emplace("problem", json::Value{*reason});
    json::Array controls, ports;
    for (std::size_t i = 0; i < all.controls.size(); ++i)
        controls.push_back(row_of(all, i, *found));
    for (std::size_t i = 0; i < all.openings.size(); ++i)
        ports.push_back(port_json(all.openings[i].port, found->ports[i].made, all.at, found->ports[i].outside));
    const auto pad = dpad_of(after, std::get<Carrier>(carrier_of(after, all.board)));
    if (!pad.empty())
        answer.emplace("dpad", json::Value{json::Array(pad.begin(), pad.end())});
    answer.emplace("controls", json::Value{std::move(controls)});
    answer.emplace("ports", json::Value{std::move(ports)});
    answer.emplace("count", json::Value{static_cast<double>(found->count())});
    answer.emplace("clearance", json::Value{all.clearance});
    answer.emplace("chamfer", json::Value{all.chamfer});
    return {std::move(answer)};
}

} // namespace

std::vector<Command> cutout_commands() {
    return {{"add_board_cutouts", &add_board_cutouts, &always_needs_bodies}, {"edit_board_cutouts", &edit_board_cutouts, &always_needs_bodies}};
}

std::vector<NamedView> cutout_views() { return {{"board_cutouts_preview", &beside<&preview>, true}}; }

std::vector<ApartView> cutout_apart_views() { return {{"board_cutouts_preview", &preview}}; }

} // namespace core::electronics
