#include "core/print/orient_views.h"

#include "core/print/lying.h"
#include "core/print/orient.h"
#include "core/print/process.h"
#include "core/print/slot_store.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::print {
namespace {

using Outcome = std::variant<Applied, Refusal>;

/** The hatching of overhangs: lines 3 mm apart, across the bed at 45° as the body lies. */
constexpr double HATCH_STEP = 3;

/** That lines mean the same direction. */
constexpr double SAME_DIRECTION = 0.9999;

const std::string &text(const json::Value &args, const char *name) { return *args.member(name)->as<std::string>(); }

json::Value message(const std::string &body, const std::string &text) {
    return {json::Object{{"body", {body}}, {"message", {text}}}};
}

/** The one printed body that `args` names, with its triangles; nothing when stopped, a body without a solid when it has no shape. */
std::optional<PrintedBody> named_body(const Model &model, const std::string &id, const std::function<bool()> &stop) {
    auto found = printed_now(model, {id}, stop);
    if (!found)
        return std::nullopt;
    if (found->empty())
        return PrintedBody{.id = id, .name = id, .entry = {}, .solid = std::nullopt, .key = std::nullopt};
    return std::move(found->front());
}

OrientOptions options_of(const Model &model) { return {.limit = overhang_limit(model), .bed = bed_of(model), .most = 6}; }

/** The way a body lies: as chosen, else as recommended, else as modelled; nothing when stopped. */
std::optional<Vec3> down_of(const Model &model, const PrintedBody &body, const std::function<bool()> &stop) {
    if (const auto chosen = chosen_down(body.entry))
        return chosen;
    const auto found = orientations(*body.solid, options_of(model), stop);
    if (!found && stop && stop())
        return std::nullopt;
    return found && !found->candidates.empty() ? found->candidates.front().down : Vec3{0, 0, -1};
}

void add_point(json::Array &numbers, const Vec3 &p) {
    for (const double n : {p.x, p.y, p.z})
        numbers.push_back({n});
}

/** The pieces of the hatching lines across a triangle, where the planes dot(across, p) = k·step cut it. */
void hatch(json::Array &lines, const std::array<Vec3, 3> &corner, const Vec3 &across) {
    const std::array<double, 3> at{dot_of(across, corner[0]), dot_of(across, corner[1]), dot_of(across, corner[2])};
    const double low = *std::ranges::min_element(at), high = *std::ranges::max_element(at);
    for (double level = std::ceil(low / HATCH_STEP) * HATCH_STEP; level <= high; level += HATCH_STEP) {
        std::vector<Vec3> ends;
        for (std::size_t i = 0; i < 3 && ends.size() < 2; ++i) {
            const std::size_t j = (i + 1) % 3;
            const double a = at.at(i) - level, b = at.at(j) - level;
            if ((a < 0 && b >= 0) || (a >= 0 && b < 0))
                ends.push_back(corner.at(i) + (corner.at(j) - corner.at(i)) * (a / (a - b)));
        }
        if (ends.size() == 2) {
            add_point(lines, ends[0]);
            add_point(lines, ends[1]);
        }
    }
}

json::Value supports_json(const PrintedBody &body, const Vec3 &down, double limit) {
    const auto found = overhangs(*body.solid, down, limit);
    const auto turn = turn_down(down);
    const Vec3 across = unit(turn[0] - turn[1]); // (1, -1, 0) of the bed, in the body's axes
    json::Array triangles, lines;
    for (const auto index : found.triangles) {
        const auto &triangle = body.solid->triangles.at(index);
        const std::array<Vec3, 3> corner{body.solid->points.at(triangle.corners[0]), body.solid->points.at(triangle.corners[1]),
                                         body.solid->points.at(triangle.corners[2])};
        for (const auto &p : corner)
            add_point(triangles, p);
        hatch(lines, corner, across);
    }
    return {json::Object{{"id", {body.id}},
                         {"name", {body.name}},
                         {"down", vector_json(down)},
                         {"areas", {static_cast<double>(found.areas)}},
                         {"area", {found.area}},
                         {"tree", {found.tree}},
                         {"triangles", {std::move(triangles)}},
                         {"hatch", {std::move(lines)}}}};
}

Outcome set_orientation(const Model &before, const json::Value &args) {
    const auto &id = text(args, "body");
    const auto bodies = printed_bodies(before);
    const auto body = std::ranges::find_if(bodies, [&](const eval::Body &one) { return one.id == id; });
    if (body == bodies.end())
        return Refusal{"There is no printed body " + id + "."};
    const auto *given = args.member("down");
    const auto down = vector_from(given);
    if (given && !given->as<std::monostate>() && !down)
        return Refusal{std::string("A direction is three numbers that are not all 0.")};
    auto entry = entry_of(list_of(before, "bodies"), "body", json::Value{id});
    entry.insert_or_assign("body", json::Value{id});
    if (down)
        entry.insert_or_assign("down", vector_json(*down));
    else
        entry.erase("down");
    Applied result{before, "Orientation"};
    store_entry(result.model, "bodies", "body", std::move(entry));
    return result;
}

json::Value read_orient_now(const Session &session, const json::Value &args) {
    return read_orient(*session.document().snapshot(), args, {});
}

json::Value read_supports_now(const Session &session, const json::Value &args) {
    return read_supports(*session.document().snapshot(), args, {});
}

} // namespace

json::Value read_orient(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto &id = text(args, "body");
    const auto body = named_body(model, id, stop);
    if (!body)
        return message(id, "Stopped");
    if (!body->solid || body->solid->triangles.empty())
        return message(id, body->name + " has no shape to lie on the bed.");
    const auto options = options_of(model);
    json::Object result{{"body", {id}}, {"name", {body->name}}};
    if (const auto *face = args.member("face")) {
        const auto normal = face_normal(*body->solid, static_cast<std::uint32_t>(*face->as<double>()));
        if (!normal)
            return message(id, "That face is not flat: pick a flat face to lie on.");
        result.emplace("picked", candidate_json(*body->solid, candidate_on(*body->solid, *normal, options.limit)));
        return {std::move(result)};
    }
    const auto found = orientations(*body->solid, options, stop);
    if (!found)
        return message(id, stop && stop() ? "Stopped" : body->name + " has no volume to lie on the bed.");
    json::Array candidates;
    for (const auto &candidate : found->candidates)
        candidates.push_back(candidate_json(*body->solid, candidate));
    result.emplace("candidates", json::Value{std::move(candidates)});
    result.emplace("reason", json::Value{found->reason});
    if (const auto chosen = chosen_down(body->entry)) {
        const auto same = std::ranges::find_if(found->candidates, [&](const Candidate &c) { return dot_of(c.down, *chosen) > SAME_DIRECTION; });
        result.emplace("chosen", same == found->candidates.end()
                                     ? candidate_json(*body->solid, candidate_on(*body->solid, *chosen, options.limit))
                                     : candidate_json(*body->solid, *same));
    }
    return {std::move(result)};
}

json::Value read_supports(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    std::vector<std::string> only;
    if (const auto *list = args.member("bodies"); list && list->as<json::Array>())
        for (const auto &item : *list->as<json::Array>())
            only.push_back(*item.as<std::string>());
    const auto bodies = printed_now(model, only, stop);
    json::Array result;
    if (!bodies)
        return {json::Object{{"bodies", {std::move(result)}}, {"limit", {overhang_limit(model)}}}};
    for (const auto &body : *bodies) {
        if (!body.solid || body.solid->triangles.empty())
            continue;
        const auto down = down_of(model, body, stop);
        if (!down)
            break;
        result.push_back(supports_json(body, *down, overhang_limit(model)));
    }
    return {json::Object{{"bodies", {std::move(result)}}, {"limit", {overhang_limit(model)}}}};
}

std::vector<NamedView> orient_views() { return {{"print_orient", &read_orient_now}, {"print_supports", &read_supports_now}}; }

std::vector<ApartView> orient_apart_views() { return {{"print_orient", &read_orient}, {"print_supports", &read_supports}}; }

std::vector<Command> orient_commands() { return {{"set_orientation", &set_orientation}}; }

} // namespace core::print
