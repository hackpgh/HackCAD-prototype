/**
 * @file
 * The commands and views of fillets and chamfers with edge groups (R-FEAT-010 to R-FEAT-012).
 */
#include "core/features/round_commands.h"

#include "core/attach/body.h"
#include "core/features/shape_commands.h"
#include "core/kernel/rounds.h"
#include "core/session.h"
#include "core/sketch/args.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <initializer_list>
#include <utility>
#include <variant>
#include <vector>

namespace core::round_commands {
namespace {

using Outcome = std::variant<Applied, Refusal>;

constexpr std::string_view LETTERS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

/** A text member of an object; empty when it has none. */
std::string text_of(const json::Value &value, const char *name) {
    const auto *member = value.member(name);
    const auto *text = member ? member->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

/** Why the groups of a fillet or chamfer do not go together (R-FEAT-010 C3, C6); nothing when they do. */
std::optional<Refusal> groups_refused(const json::Object &params) {
    const auto found = params.find("groups");
    const auto *groups = found == params.end() ? nullptr : found->second.as<json::Array>();
    if (!groups || groups->empty())
        return Refusal{"A fillet or chamfer takes one or more `groups`."};
    std::map<std::string, std::string> same;
    std::set<std::string> edges;
    for (const auto &group : *groups) {
        const auto letter = text_of(group, "letter");
        if (letter.size() != 1 || LETTERS.find(letter) == std::string_view::npos || same.contains(letter))
            return Refusal{"Each group needs a letter of its own from A to Z."};
        same[letter] = text_of(group, "same");
        const auto *list = group.member("edges");
        const auto *array = list ? list->as<json::Array>() : nullptr;
        for (const auto &edge : array ? *array : json::Array{}) {
            const auto name = attach::part_name_from(&edge);
            if (!name)
                return Refusal{"An edge of group " + letter + " is not {feature, path}."};
            if (!edges.insert(name->path).second)
                return Refusal{"An edge is in more than one group: " + name->path + "."};
        }
    }
    for (const auto &[letter, from] : same) {
        if (from.empty()) {
            if (!params.contains("size" + letter))
                return Refusal{"Group " + letter + " has no size."};
            continue;
        }
        if (!same.contains(from))
            return Refusal{"Group " + letter + " takes its sizes from group " + from + ", which is not there."};
        auto at = same.find(from);
        for (std::size_t steps = 0; at != same.end() && !at->second.empty(); ++steps) {
            if (steps > same.size())
                return Refusal{"Group " + letter + " and " + from + " take their sizes from each other."};
            at = same.find(at->second);
        }
    }
    return std::nullopt;
}

/** Why the settings of a fillet or chamfer do not go together; nothing when they do. */
std::optional<Refusal> refused(const Model &, const std::string &type, const json::Object &params) {
    if (auto why = groups_refused(params))
        return why;
    for (const auto &[name, value] : params) {
        if (!name.starts_with("angle"))
            continue;
        const auto *angle = value.as<double>();
        if (type != "chamfer" || !angle || *angle <= 0 || *angle >= 90)
            return Refusal{"An angle of a chamfer lies between 0° and 90°."};
    }
    const auto choice = [&](const char *name, std::initializer_list<std::string_view> allowed) {
        const auto found = params.find(name);
        if (found == params.end())
            return true;
        const auto *text = found->second.as<std::string>();
        for (const auto one : allowed)
            if (text && *text == one)
                return true;
        return false;
    };
    if (!choice("corners", {"standard", "smooth"}))
        return Refusal{"`args.corners` is standard or smooth."};
    if (!choice("type", {"equal", "two", "angle"}))
        return Refusal{"`args.type` is equal, two or angle."};
    return std::nullopt;
}

Outcome add_fillet(const Model &before, const json::Value &args) {
    return shape_commands::add_step(before, args, "fillet", "Fillet", &refused);
}
Outcome edit_fillet(const Model &before, const json::Value &args) { return shape_commands::edit_step(before, args, "fillet", &refused); }
Outcome add_chamfer(const Model &before, const json::Value &args) {
    return shape_commands::add_step(before, args, "chamfer", "Chamfer", &refused);
}
Outcome edit_chamfer(const Model &before, const json::Value &args) {
    return shape_commands::edit_step(before, args, "chamfer", &refused);
}

/** Names edges of a body; why not when one of them has no name by which it would be found again. */
json::Value named_edges(const attach::Body &body, const std::string &feature, const std::vector<std::uint32_t> &numbers) {
    json::Array edges, numbered;
    for (const auto number : numbers) {
        const auto name = body.name_of(kernel::Part::edge, number, feature);
        if (!name)
            return sketch_args::problem("HackCAD cannot keep track of this edge yet.");
        edges.push_back(attach::to_json(*name));
        numbered.push_back(json::Value(double(number)));
    }
    return {json::Object{{"edges", {std::move(edges)}}, {"numbers", {std::move(numbered)}}}};
}

/**
 * The edges that a click on an edge of a body takes (R-FEAT-010 C4): with `chain`, which is the default, all edges that go on
 * from it smoothly; else only that one.
 */
json::Value read_edge_pick(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &feature = sketch_args::text(args, "body");
    const auto body = attach::bodies_of(*model)(feature);
    if (!body)
        return sketch_args::problem("There is no body " + feature + ".");
    const auto *given = args.member("edge");
    const auto *number = given ? given->as<double>() : nullptr;
    if (!number || *number < 1 || *number != std::floor(*number))
        return sketch_args::problem("The body has no such edge.");
    const auto edge = static_cast<std::uint32_t>(*number);
    const auto *chain = args.member("chain");
    const auto *follow = chain ? chain->as<bool>() : nullptr;
    if (follow && !*follow)
        return named_edges(*body, feature, {edge});
    const auto edges = kernel::tangent_chain(body->shape(), edge);
    if (!edges)
        return sketch_args::problem(edges.failure().reason);
    return named_edges(*body, feature, *edges);
}

/** Every inside edge of a body (R-FEAT-010 C5). */
json::Value read_inside_edges(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &feature = sketch_args::text(args, "body");
    const auto body = attach::bodies_of(*model)(feature);
    if (!body)
        return sketch_args::problem("There is no body " + feature + ".");
    const auto edges = kernel::inside_edges(body->shape());
    if (!edges)
        return sketch_args::problem(edges.failure().reason);
    return named_edges(*body, feature, *edges);
}

} // namespace

std::vector<Command> commands() {
    return {{"add_fillet", &add_fillet, &always_needs_bodies},
            {"edit_fillet", &edit_fillet, &always_needs_bodies},
            {"add_chamfer", &add_chamfer, &always_needs_bodies},
            {"edit_chamfer", &edit_chamfer, &always_needs_bodies}};
}

std::vector<NamedView> views() { return {{"edge_pick", &read_edge_pick, true}, {"inside_edges", &read_inside_edges, true}}; }

} // namespace core::round_commands
