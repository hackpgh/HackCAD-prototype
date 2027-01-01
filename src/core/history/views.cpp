#include "core/history/history.h"

#include "core/attach/attachment.h"
#include "core/attach/links.h"
#include "core/params/conditions.h"
#include "core/session.h"
#include "core/sketch/commands.h"
#include "core/sketch/solver.h"

#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::history {
namespace {

/** Whether a sketch can still move (SCR-MODEL-02 E5); not for a sketch that cannot be read. */
bool free_sketch(const Model &model, const Feature &feature) {
    if (feature.type != "sketch")
        return false;
    const auto drawing = sketch_commands::read(model, feature.id);
    const auto *read = std::get_if<sketch::Sketch>(&drawing);
    return read && sketch::analyse(*read).state == sketch::State::free;
}

/** The view `history`: the steps of every part, where the bar stands and what each step needs (R-HIST-008, R-HIST-009). */
json::Value read_history(const Session &session, const json::Value &) {
    const auto model = session.document().snapshot();
    const auto planned = steps_of(*model); // for all parts at once: it copies and plans the whole model
    json::Array parts;
    for (const auto &part : model->parts) {
        const auto needs = needs_of(*model, *part, planned);
        json::Array steps;
        for (const auto &feature : part->features) {
            json::Object step{{"id", {feature->id}}, {"type", {feature->type}}, {"name", {feature->name}}};
            if (feature->suppressed)
                step.emplace("suppressed", json::Value{true});
            if (const auto text = params::condition_text(*model, *feature)) {
                json::Object condition{{"parameter", {feature->condition->parameter}},
                                       {"value", json::Value{feature->condition->value}},
                                       {"text", {*text}}};
                if (params::is_off(*model, *feature))
                    condition.emplace("off", json::Value{true});
                step.emplace("condition", json::Value{std::move(condition)});
            }
            if (const auto of = feature->params.find("of"); feature->type == "footprint" && of != feature->params.end() &&
                                                            of->second.as<std::string>() && !attach::feature_of(*model, *of->second.as<std::string>()))
                step.emplace("gone", json::Value{"The part that " + feature->name + " belongs to was deleted."}); // R-ASM-007 C4
            if (free_sketch(*model, *feature))
                step.emplace("free", json::Value{true});
            if (attach::link_of(*feature))
                step.emplace("link", attach::link_view(*model, *feature));
            if (auto value = key_value(*feature); value.as<json::Object>())
                step.emplace("value", std::move(value));
            json::Array needed;
            if (const auto own = needs.find(feature->id); own != needs.end())
                for (const auto &need : own->second)
                    needed.push_back(need.through.empty() ? json::Value{json::Object{{"id", {need.id}}, {"what", {need.what}}}}
                                                          : json::Value{json::Object{{"id", {need.id}}, {"what", {need.what}}, {"through", {need.through}}}});
            step.emplace("needs", json::Value{std::move(needed)});
            steps.push_back({std::move(step)});
        }
        parts.push_back({json::Object{{"id", {part->id}},
                                      {"marker", {static_cast<double>(built_count(*part))}},
                                      {"steps", {std::move(steps)}}}});
    }
    return {json::Object{{"parts", {std::move(parts)}}}};
}

/** The view `history_move`: whether steps can go to another place, and why not (SCR-MODEL-02 I5). */
json::Value read_history_move(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    if (auto problem = move_problem(*model, args))
        return {json::Object{{"allowed", json::Value{false}}, {"reason", {std::move(*problem)}}}};
    return {json::Object{{"allowed", json::Value{true}}}};
}

} // namespace

/** As SCR-MODEL-02 E1 shows it. */
json::Value key_value(const Feature &feature) {
    static constexpr std::array names{"distance", "radius", "size", "thickness", "width"};
    static constexpr std::array of_cuts{"length", "width"}; // a part cut from a stock goes by its length (R-WOOD-003)
    static constexpr std::array of_joints{"depth", "length", "diameter"}; // a groove by its depth, a tenon by its length (R-WOOD-005)
    static constexpr std::array of_interfaces{"depth"};
    const auto wanted = feature.type == "stock_cut" || feature.type == "stock_bar" || feature.type == "glue_up" ? std::span<const char *const>(of_cuts)
                        : feature.type == "joint"                                ? std::span<const char *const>(of_joints)
                        : feature.type == "interface"                            ? std::span<const char *const>(of_interfaces)
                                                                                 : std::span<const char *const>(names);
    for (const auto *name : wanted) {
        const auto found = feature.params.find(name);
        if (found == feature.params.end() || !found->second.as<double>())
            continue;
        json::Object value{{"name", {std::string(name)}}, {"mm", {*found->second.as<double>()}}};
        if (const auto formula = feature.formulas.find(name); formula != feature.formulas.end())
            if (const auto *typed = formula->second.member("formula"); typed && typed->as<std::string>())
                value.emplace("formula", *typed);
        return {std::move(value)};
    }
    return {};
}

std::vector<NamedView> views() {
    std::vector<NamedView> all{{.name = "history", .read = &read_history, .needs_bodies = false},
                               {.name = "history_move", .read = &read_history_move, .needs_bodies = false}};
    for (auto &one : picture_views())
        all.push_back(one);
    for (auto &one : edit_views())
        all.push_back(one);
    for (auto &one : coach_views())
        all.push_back(one);
    return all;
}

} // namespace core::history
