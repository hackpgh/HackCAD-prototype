#include "core/history/history.h"

#include "core/eval/plan.h"
#include "core/history/chain.h"
#include "core/naming/names.h"
#include "core/project_commands.h"
#include "core/sketch/args.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::history {
namespace {

using project_commands::place;
using project_commands::replace;
using project_commands::unknown;
using sketch_args::Outcome;
using sketch_args::text;

/** Collects what one step needs, each other step once, the first way found. */
struct Found {
    const std::set<std::string, std::less<>> &ids; ///< Of the steps of the part.
    std::string self;
    std::vector<Need> needs = {};

    void add(const std::string &id, const std::string &what) {
        if (id == self || !ids.contains(id) ||
            std::any_of(needs.begin(), needs.end(), [&](const Need &need) { return need.id == id; }))
            return;
        needs.push_back({id, what});
    }
    /** The steps named in the path of a face or an edge, then the body it is on. */
    void path(const std::string &body, const std::string &named, bool edge) {
        for (const auto &id : naming::ids_in(named))
            add(id, edge ? "edge" : "face");
        add(body, "body");
    }
};

/** The refusal of an empty `args.features`. */
constexpr const char *NO_STEPS = "`args.features` names no step.";

using Types = std::map<std::string, std::string, std::less<>>;

/** What a step names in its settings: a face or an edge by its path, a sketch, plane or body by its ID. */
void scan(const json::Value &value, Found &found, const Types &types) {
    if (const auto *object = value.as<json::Object>()) {
        const auto *body = value.member("feature");
        const auto *named = value.member("path");
        if (body && named && body->as<std::string>() && named->as<std::string>()) {
            const auto &path = *named->as<std::string>();
            found.path(*body->as<std::string>(), path, path.find('+') != std::string::npos);
            return;
        }
        for (const auto &[name, inner] : *object)
            scan(inner, found, types);
    } else if (const auto *list = value.as<json::Array>()) {
        for (const auto &inner : *list)
            scan(inner, found, types);
    } else if (const auto *id = value.as<std::string>()) {
        if (const auto type = types.find(*id); type != types.end())
            found.add(*id, type->second == "sketch" || type->second == "plane" ? type->second : "body");
    }
}

/** What a step takes, in a sentence that names the step that made it. */
std::string needed(const Need &need, const std::string &maker) {
    if (need.what == "face")
        return "a face made by " + maker;
    if (need.what == "edge")
        return "an edge made by " + maker;
    if (need.what == "body")
        return "the body made by " + maker;
    if (need.what == "link")
        return maker + ", which its source " + need.through + " is built from";
    return "the " + need.what + " " + maker;
}

/** The place of the part that has a feature, and the place of the feature in it; none when no part has it. */
std::optional<std::pair<std::size_t, std::size_t>> find_feature(const Model &model, const std::string &id) {
    for (std::size_t p = 0; p < model.parts.size(); ++p)
        if (const auto i = place(model.parts[p]->features, id); i < model.parts[p]->features.size())
            return std::pair{p, i};
    return std::nullopt;
}

/** Puts the bar of a part after `count` steps; at the end when that is all of them. */
void set_marker(Part &part, std::size_t count) {
    part.marker = count < part.features.size() ? std::optional<std::size_t>(count) : std::nullopt;
}

/** The IDs in `args.features`, each once. */
std::vector<std::string> ids_of(const json::Value &args) {
    std::vector<std::string> ids;
    for (const auto &id : sketch_args::names_in(args, "features"))
        if (std::find(ids.begin(), ids.end(), id) == ids.end())
            ids.push_back(id);
    return ids;
}

/** The command `roll_back`: the bar after the step `args.at`, or at the `start` or the `end`. */
Outcome roll_back(const Model &before, const json::Value &args) {
    const auto &at = text(args, "at");
    const auto p = place(before.parts, text(args, "part"));
    if (p == before.parts.size())
        return unknown("part", text(args, "part"));
    const auto &features = before.parts[p]->features;
    Applied result{before, "Roll to end"};
    std::size_t count = features.size();
    if (at == "start") {
        count = 0;
        result.name = "Roll back to the start";
    } else if (at != "end") {
        const auto i = place(features, at);
        if (i == features.size())
            return Refusal{"`args.at` names no step of the part " + before.parts[p]->name + ": " + at};
        count = i + 1;
        result.name = count == features.size() ? "Roll to end" : "Roll back to " + features[i]->name;
    }
    replace(result.model.parts[p], [&](Part &part) { set_marker(part, count); });
    return result;
}

/** The command `suppress_steps`: switches steps off or on again, keeping all their settings. */
Outcome suppress_steps(const Model &before, const json::Value &args) {
    const bool off = *args.member("suppressed")->as<bool>();
    const auto ids = ids_of(args);
    if (ids.empty())
        return Refusal{NO_STEPS};
    Applied result{before, {}};
    for (const auto &id : ids) {
        const auto found = find_feature(result.model, id);
        if (!found)
            return unknown("feature", id);
        replace(result.model.parts[found->first], [&](Part &part) {
            auto &feature = part.features[found->second];
            result.name = feature->name;
            replace(feature, [&](Feature &changed) { changed.suppressed = off; });
        });
    }
    if (ids.size() > 1)
        result.name = std::to_string(ids.size()) + " steps";
    result.name = (off ? "Suppress " : "Switch on ") + result.name;
    return result;
}

/** The features of the part of `args.features` in the order after the move, and the place of the part; or why it cannot be. */
std::variant<std::pair<std::size_t, std::vector<std::shared_ptr<const Feature>>>, Refusal> moved(const Model &model,
                                                                                                const json::Value &args) {
    const auto ids = ids_of(args);
    if (ids.empty())
        return Refusal{NO_STEPS};
    std::optional<std::size_t> part;
    for (const auto &id : ids) {
        const auto found = find_feature(model, id);
        if (!found)
            return unknown("feature", id);
        if (part && *part != found->first)
            return Refusal{"The steps to move are not all in one part."};
        part = found->first;
    }
    const auto &features = model.parts[*part]->features;
    std::vector<std::shared_ptr<const Feature>> taken, rest;
    for (const auto &feature : features)
        (std::find(ids.begin(), ids.end(), feature->id) != ids.end() ? taken : rest).push_back(feature);
    auto at = rest.end();
    if (const auto *before = args.member("before")) {
        const auto &id = *before->as<std::string>();
        if (std::find(ids.begin(), ids.end(), id) != ids.end())
            return Refusal{"A step cannot go before itself."};
        at = std::find_if(rest.begin(), rest.end(), [&](const auto &feature) { return feature->id == id; });
        if (at == rest.end())
            return Refusal{"`args.before` names no step of the part " + model.parts[*part]->name + ": " + id};
    }
    rest.insert(at, taken.begin(), taken.end());
    return std::pair{*part, std::move(rest)};
}

/** The command `move_steps`. The bar stays after the step that it stood after. */
Outcome move_steps(const Model &before, const json::Value &args) {
    auto order = moved(before, args);
    if (const auto *refused = std::get_if<Refusal>(&order))
        return *refused;
    auto &[p, features] = std::get<0>(order);
    const auto &part = *before.parts[p];
    if (auto problem = order_problem(features, needs_of(before, part)))
        return Refusal{*problem};
    const auto ids = ids_of(args);
    Applied result{before, ids.size() == 1 ? "Move " + part.features[place(part.features, ids.front())]->name
                                           : "Move " + std::to_string(ids.size()) + " steps"};
    std::string anchor; // the last built step that stays where it is
    for (std::size_t i = 0; i < built_count(part); ++i)
        if (std::find(ids.begin(), ids.end(), part.features[i]->id) == ids.end())
            anchor = part.features[i]->id;
    replace(result.model.parts[p], [&](Part &changed) {
        const bool rolled = changed.marker.has_value();
        changed.features = std::move(features);
        if (rolled)
            set_marker(changed, anchor.empty() ? 0 : place(changed.features, anchor) + 1);
    });
    return result;
}

} // namespace

eval::Plan whole_plan(const Model &model) {
    Model all = model;
    for (auto &part : all.parts)
        replace(part, [](Part &changed) {
            changed.marker.reset();
            for (auto &feature : changed.features)
                if (feature->suppressed)
                    replace(feature, [](Feature &on) { on.suppressed = false; });
        });
    return eval::plan_of(all);
}

std::map<std::string, eval::Step> steps_of(const Model &model) {
    std::map<std::string, eval::Step> steps;
    for (auto &body : whole_plan(model).bodies)
        for (auto &step : body.steps)
            if (!eval::is_added(step))
                steps.emplace(step.id, std::move(step));
    return steps;
}

namespace {

/** What a linked sketch needs in its part: the steps that its source is built from, through other parts too, the first one first (R-SKT-044 C4). */
void linked(const Chain &chain, const Part &part, std::size_t at, Found &found) {
    const auto &self = *part.features[at];
    const auto *named = self.params.at("linkedTo").member("sketch");
    const auto source = chain.step(named && named->as<std::string>() ? *named->as<std::string>() : std::string());
    if (!source.feature)
        return;
    std::set<std::size_t> before; // one that comes later was so before the link, and stops no move
    for (const auto &one : chain.all(source.feature->id))
        if (const auto step = chain.step(one.id); step.part && step.part->id == part.id && step.at < at)
            before.insert(step.at);
    for (const auto i : before) {
        found.add(part.features[i]->id, "link");
        if (found.needs.back().id == part.features[i]->id)
            found.needs.back().through = source.feature->name;
    }
}

} // namespace

std::map<std::string, std::vector<Need>> needs_of(const Model &model, const Part &part) { return needs_of(model, part, steps_of(model)); }

std::map<std::string, std::vector<Need>> needs_of(const Model &model, const Part &part, const std::map<std::string, eval::Step> &steps) {
    std::set<std::string, std::less<>> ids;
    Types types;
    for (const auto &feature : part.features) {
        ids.insert(feature->id);
        types.emplace(feature->id, feature->type);
    }
    std::map<std::string, std::vector<Need>> result;
    std::optional<Chain> chain; // only a part with a linked sketch asks for it
    for (std::size_t i = 0; i < part.features.size(); ++i) {
        const auto &feature = part.features[i];
        Found found{.ids = ids, .self = feature->id, .needs = {}};
        if (feature->params.contains("linkedTo")) {
            if (!chain)
                chain.emplace(model);
            linked(*chain, part, i, found);
        }
        scan(json::Value{feature->params}, found, types);
        if (const auto step = steps.find(feature->id); step != steps.end()) {
            const auto &references = step->second.references;
            const auto reference = [&](const char *name) {
                const auto at = references.find(name);
                return at == references.end() ? std::string() : at->second;
            };
            for (const auto &pick : step->second.picks)
                found.path(reference("body"), pick.path, pick.part == kernel::Part::edge);
            found.path(reference("sketchBody"), reference("sketchFace"), false);
            found.path(reference("toFaceBody"), reference("toFace"), false);
            found.add(reference("body"), "body");
            for (const auto &used : step->second.uses)
                found.add(used, "body");
        }
        result.emplace(feature->id, std::move(found.needs));
    }
    return result;
}

std::optional<std::string> order_problem(const std::vector<std::shared_ptr<const Feature>> &order,
                                         const std::map<std::string, std::vector<Need>> &needs) {
    std::map<std::string, std::size_t, std::less<>> at;
    for (std::size_t i = 0; i < order.size(); ++i)
        at.emplace(order[i]->id, i);
    for (std::size_t i = 0; i < order.size(); ++i) {
        const auto own = needs.find(order[i]->id);
        if (own == needs.end())
            continue;
        for (const auto &need : own->second)
            if (const auto other = at.find(need.id); other != at.end() && other->second > i)
                return order[i]->name + " needs " + needed(need, order[other->second]->name);
    }
    return std::nullopt;
}

std::optional<std::string> move_problem(const Model &model, const json::Value &args) {
    const auto order = moved(model, args);
    if (const auto *refused = std::get_if<Refusal>(&order))
        return refused->reason;
    const auto &[p, features] = std::get<0>(order);
    return order_problem(features, needs_of(model, *model.parts[p]));
}

std::size_t built_count(const Part &part) { return part.marker ? *part.marker : part.features.size(); }

std::vector<Command> commands() {
    std::vector<Command> all{{.name = "roll_back", .apply = &roll_back, .needs_bodies = nullptr},
                             {.name = "suppress_steps", .apply = &suppress_steps, .needs_bodies = nullptr},
                             {.name = "move_steps", .apply = &move_steps, .needs_bodies = nullptr}};
    for (auto &command : edit_commands())
        all.push_back(command);
    return all;
}

} // namespace core::history
