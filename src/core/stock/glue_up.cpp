#include "core/stock/glue_up.h"

#include "core/bodies.h"
#include "core/command_support.h"
#include "core/eval/model_steps.h"
#include "core/eval/model_stock.h"
#include "core/eval/plan.h"
#include "core/stock/cut.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace stock {
namespace {

using core::Applied;
using core::Model;
using core::Refusal;
using core::command_support::Outcome;
using eval::model_steps::numbers;
using eval::model_steps::value;

constexpr const char *TYPE = "glue_up";
constexpr double SAME = 0.01; // mm

/** The lumber that a panel is made from: that for the next parts, else that of the project. */
std::shared_ptr<const core::Source> lumber_of(const Model &model) {
    for (const auto &one : {model.next_stock, model.stock})
        if (const auto form = one ? entry_of(*one).form : std::string(); form == "board" || form == "rough")
            return one;
    return nullptr;
}

Outcome add_glue_up(const Model &before, const json::Value &args) {
    const auto lumber = lumber_of(before);
    if (!lumber)
        return Refusal{eval::model_stock::NO_LUMBER};
    auto all = *args.as<json::Object>();
    if (!all.contains("at"))
        all.emplace("at", free_place(before));
    return add_cut(before, json::Value{std::move(all)}, {.type = TYPE, .step = "Panel from boards", .part = "Panel"}, lumber);
}

Outcome edit_glue_up(const Model &before, const json::Value &args) { return edit_cut(before, args, TYPE); }

/** What the boards are, in one line, such as `4 boards, 5 1/2 in each`. */
std::string in_words(const std::vector<double> &widths, core::Units units) {
    const auto [least, most] = std::ranges::minmax(widths);
    const auto count = std::to_string(widths.size()) + (widths.size() == 1 ? " board, " : " boards, ");
    if (widths.size() == 1)
        return count + length_text(least, units) + " wide";
    return count + (most - least < SAME ? length_text(least, units) + " each" : length_text(least, units) + " to " + length_text(most, units));
}

/** The boards with their widths, and the rings of every second one turned over (C2). */
json::Object boards_json(const std::vector<double> &widths, core::Units units) {
    json::Array boards;
    for (std::size_t i = 0; i < widths.size(); ++i)
        boards.push_back({json::Object{{"width", {widths[i]}},
                                       {"shown", shown_length(widths[i], units)},
                                       {"rings", {std::string(i % 2 == 0 ? "up" : "down")}}}});
    return {{"boards", {std::move(boards)}},
            {"text", {in_words(widths, units)}},
            {"hint", {std::string(widths.size() == 1 ? "One board is wide enough" : "Alternating rings keep the top flatter")}}};
}

/** The boards of a body: those of its step, or, for a piece that was made narrower, as few of one width as the piece needs (C5). */
std::vector<double> boards_in(const eval::Body &body, const eval::Step &step, double width) {
    const auto is_split = [](const eval::Step &one) { return one.type == "split" && !one.suppressed && one.because.empty(); };
    if (std::ranges::any_of(body.steps, is_split) && std::abs(width - value(step, "width")) > SAME)
        return eval::model_stock::equal_boards(width, value(step, "board"));
    return eval::model_stock::boards_of(step);
}

/** `view:glue_ups` in the schema: the panels glued up from boards, and their pieces, in history order. */
json::Value read_glue_ups(const core::Session &session, const json::Value & /*args*/) {
    const auto model = session.document().snapshot();
    const auto plan = eval::plan_of(*model);
    json::Array panels;
    for (const auto &body : plan.bodies) {
        const auto *step = body.merged_into.empty() ? cut_step(plan, body) : nullptr;
        if (!step || step->type != TYPE || step->problem || !step->because.empty())
            continue;
        const auto size = finished_size(*model, body.id, *step);
        if (!size)
            continue;
        auto one = boards_json(boards_in(body, *step, size->width), model->units);
        one.emplace("body", json::Value{body.id});
        one.emplace("part", json::Value{body.part});
        one.emplace("feature", json::Value{step->id});
        one.emplace("name", json::Value{core::body_name(*model, body.id, body.name, body.part)});
        one.emplace("length", json::Value{size->length});
        one.emplace("thickness", json::Value{size->thickness});
        panels.push_back({std::move(one)});
    }
    return {json::Object{{"panels", {std::move(panels)}}}};
}

/** `view:glue_up_preview` in the schema: what a command would make, or why it cannot. */
json::Value preview(const Model &model, const json::Value &args, const std::function<bool()> & /*stop*/) {
    const auto &settings = *args.member("args");
    const bool edits = settings.member("feature");
    auto outcome = edits ? edit_glue_up(model, settings) : add_glue_up(model, settings);
    if (const auto *refusal = std::get_if<Refusal>(&outcome))
        return {refusal->reason == eval::model_stock::NO_LUMBER ? json::Object{{"problem", {refusal->reason}}, {"field", {std::string("stock")}}}
                                                                : json::Object{{"problem", {refusal->reason}}}};
    const auto &after = std::get<Applied>(outcome).model;
    const auto id = edits ? core::command_support::text(settings, "feature") : after.parts.back()->features.back()->id;
    const auto plan = eval::plan_of(after);
    const auto &step = eval::body_in(plan, id)->steps.front();
    auto result = boards_json(eval::model_stock::boards_of(step), after.units);
    result.emplace("at", numbers({value(step, "x"), value(step, "y")}));
    for (const char *size : {"length", "width", "thickness"})
        result.emplace(size, json::Value{value(step, size)});
    return {std::move(result)};
}

json::Value read_preview(const core::Session &session, const json::Value &args) {
    return preview(*session.document().snapshot(), args, [] { return false; });
}

} // namespace

std::vector<core::Command> glue_up_commands() {
    return {{"add_glue_up", &add_glue_up, &core::always_needs_bodies}, {"edit_glue_up", &edit_glue_up}};
}
std::vector<core::NamedView> glue_up_views() { return {{"glue_ups", &read_glue_ups, true}, {"glue_up_preview", &read_preview, true}}; }
std::vector<core::ApartView> glue_up_apart_views() { return {{"glue_up_preview", &preview}}; }

} // namespace stock
