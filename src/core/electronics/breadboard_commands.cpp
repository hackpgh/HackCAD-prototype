/**
 * @file
 * Show as breadboard (R-ELEC-045): the command that makes the breadboard of a circuit and keeps it, and the view that says beforehand
 * what it will be and which parts it cannot show.
 */
#include "core/at_once.h"
#include "core/electronics/boards.h"
#include "core/electronics/breadboard_maker.h"
#include "core/json_fields.h"
#include "core/project_commands.h"

#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

/** Adds the breadboard, or with `args.layout` draws that one again in its place. The circuit and its boards stay as they are (C5). */
std::variant<Applied, Refusal> show_as_breadboard(const Model &before, const json::Value &args) {
    const auto id = json_fields::text_of(args, "layout");
    const auto place = project_commands::place(before.layouts, id);
    if (!id.empty() && (place == before.layouts.size() || !has_gap(before.layouts[place]->type) || before.layouts[place]->type == "buspattern"))
        return Refusal{"The project has no breadboard " + id + "."};
    if (const auto *there = breadboard_of(before); id.empty() && there)
        return Refusal{"breadboard_exists: The project has a breadboard already, " + there->id + ". Name it as `args.layout` to draw it again."};
    if (id.empty() && before.layouts.size() >= MOST_LAYOUTS)
        return Refusal{"A project has " + std::to_string(MOST_LAYOUTS) + " layouts at most."};
    auto made = make_breadboard(before, {});
    if (!made.problem.empty())
        return Refusal{std::move(made.problem)};
    Applied result{before, layout_name(made.layout)};
    made.layout.id = id.empty() ? "layout-" + project_commands::next_number(result.model, "layout") : id;
    auto kept = std::make_shared<const Layout>(std::move(made.layout));
    if (id.empty())
        result.model.layouts.push_back(std::move(kept));
    else
        result.model.layouts[place] = std::move(kept);
    return result;
}

json::Value read_plan(const Model &model, const json::Value &, const std::function<bool()> &stop) {
    const auto made = make_breadboard(model, stop);
    json::Array left_out;
    for (const auto &one : made.left_out)
        left_out.push_back({json::Object{{"part", {one.part}}, {"reason", {one.reason}}, {"text", {one.text}}}});
    const auto *there = breadboard_of(model);
    json::Object result{{"problem", {made.problem}}, {"left_out", {std::move(left_out)}}, {"existing", {there ? there->id : std::string()}}};
    if (made.problem.empty()) {
        result.emplace("name", json::Value{layout_name(made.layout)});
        result.emplace("placed", json::Value{double(made.layout.placements.size())});
        result.emplace("unmade", json::Value{double(made.unmade)});
        result.emplace("flexible", json::Value{double(made.flexible)});
    }
    return {std::move(result)};
}

} // namespace

std::vector<Command> breadboard_commands() { return {{"show_as_breadboard", &show_as_breadboard}}; }

std::vector<NamedView> breadboard_views() { return {{"breadboard_plan", &at_once<&read_plan>}}; }

std::vector<ApartView> breadboard_apart_views() { return {{"breadboard_plan", &read_plan}}; }

} // namespace core::electronics
