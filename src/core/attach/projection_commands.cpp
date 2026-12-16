#include "core/attach/projection_commands.h"

#include "core/attach/projection.h"
#include "core/attach/views.h"
#include "core/sketch/views.h"

#include <string>
#include <utility>
#include <variant>

namespace core::attach {
namespace {

using Outcome = std::variant<Applied, Refusal>;
using Changed = std::variant<sketch::Sketch, Refusal>;

const char *const FROM_THIS_SKETCH = "This edge is built from this sketch";

json::Value problem(std::string text) { return {json::Object{{"problem", {std::move(text)}}}}; }

/** A text argument; the schema has made sure that it is there. */
const std::string &text(const json::Value &args, std::string_view name) { return *args.member(name)->as<std::string>(); }

Edge edge_of(const json::Value &value) { return *part_name_from(&value); }

kernel::Plane plane_of(const Model &model, const std::string &sketch) { return place_of(model, *feature_of(model, sketch)).face.plane; }

Outcome project_edges(const Model &before, const json::Value &args) {
    const auto &id = text(args, "feature");
    return sketch_commands::with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed {
        std::vector<Edge> edges;
        for (const auto &value : *args.member("edges")->as<json::Array>()) {
            edges.push_back(edge_of(value));
            if (depends_on(before, edges.back().feature, id))
                return Refusal{FROM_THIS_SKETCH};
        }
        auto made = project(was, plane_of(before, id), edges, bodies_of(before));
        if (auto *why = std::get_if<std::string>(&made))
            return Refusal{std::move(*why)};
        return std::move(std::get<Projected>(made).sketch);
    });
}

Outcome relink_edge(const Model &before, const json::Value &args) {
    const auto &id = text(args, "feature");
    return sketch_commands::with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed {
        const auto edge = edge_of(*args.member("edge"));
        if (depends_on(before, edge.feature, id))
            return Refusal{FROM_THIS_SKETCH};
        auto made = relink(was, plane_of(before, id), text(args, "entity"), edge, bodies_of(before));
        if (auto *why = std::get_if<std::string>(&made))
            return Refusal{std::move(*why)};
        return std::move(std::get<sketch::Sketch>(made));
    });
}

Outcome break_links(const Model &before, const json::Value &args) {
    return sketch_commands::with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed {
        std::vector<std::string> entities;
        for (const auto &value : *args.member("entities")->as<json::Array>())
            entities.push_back(*value.as<std::string>());
        auto made = break_link(was, entities);
        if (auto *why = std::get_if<std::string>(&made))
            return Refusal{std::move(*why)};
        return std::move(std::get<sketch::Sketch>(made));
    });
}

} // namespace

std::vector<sketch_commands::Command> projection_commands() {
    return {{"break_link", &break_links}, {"project_edges", &project_edges}, {"relink_edge", &relink_edge}};
}

json::Value read_projection(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &id = text(args, "feature"), &name = text(args, "body");
    const auto was = sketch_commands::read(*model, id);
    if (const auto *refused = std::get_if<Refusal>(&was))
        return problem(refused->reason);
    if (depends_on(*model, name, id))
        return problem(FROM_THIS_SKETCH);
    const auto bodies = bodies_of(*model);
    const auto body = bodies(name);
    if (!body)
        return problem("There is no body " + name + ".");
    const auto *edge = args.member("edge"), *face = args.member("face");
    if (!edge == !face)
        return problem("Name an edge or a face.");
    const auto number = *(edge ? edge : face)->as<double>();
    std::vector<Edge> edges;
    const auto &all = body->index.anatomy().edges;
    for (std::uint32_t i = 1; i <= all.size(); ++i) {
        const auto &one = all[i - 1];
        if (body->index.is_seam(i) || (edge ? i != number : one.first != number && one.second != number))
            continue;
        auto path = body->name_of(kernel::Part::edge, i, name);
        if (!path)
            return problem(edge ? "HackCAD cannot keep track of this edge yet" : "HackCAD cannot keep track of the edges of this face yet");
        edges.push_back(std::move(*path));
    }
    if (edges.empty())
        return problem(edge ? "This line only closes a round face. Pick an edge between two faces" : "This face has no edges between two faces");
    json::Array sources;
    for (const auto &one : edges)
        sources.push_back(to_json(one));
    json::Object out{{"edges", {std::move(sources)}}};
    const auto made = project(std::get<sketch::Sketch>(was), plane_of(*model, id), edges, bodies);
    if (const auto *why = std::get_if<std::string>(&made)) {
        out.emplace("problem", *why);
    } else {
        const auto &projected = std::get<Projected>(made);
        out.emplace("entities", sketch_views::drawn(projected.sketch, &projected.added));
    }
    return {std::move(out)};
}

} // namespace core::attach
