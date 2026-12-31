#include "core/print/lying.h"

#include "core/bodies.h"
#include "core/eval/evaluator.h"
#include "core/eval/plan.h"
#include "core/history/stoppable.h"
#include "core/print/process.h"
#include "core/print/slot_store.h"
#include "core/print/slots.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::print {
namespace {

/** Twelve numbers, three of a turn's rows and the shift: at least the turn must be one. */
constexpr std::size_t PLACE_NUMBERS = 12;

std::optional<double> number_of(const json::Value &value) {
    const auto *number = value.as<double>();
    return number ? std::optional(*number) : std::nullopt;
}

} // namespace

std::optional<std::vector<PrintedBody>> printed_now(const Model &model, const std::vector<std::string> &only,
                                                    const std::function<bool()> &stop, bool triangles) {
    auto bodies = printed_bodies(model);
    if (!only.empty())
        std::erase_if(bodies, [&](const eval::Body &body) { return std::ranges::find(only, body.id) == only.end(); });
    std::atomic<bool> halt{false};
    auto how = history::stoppable_how(halt, stop, false);
    how.meshes = triangles;
    eval::Plan plan;
    if (bodies.size() == 1)
        plan = eval::plan_of(model, bodies.front().id);
    else
        plan = eval::plan_of(model);
    const auto results = eval::evaluate(plan, how);
    if (!results || (stop && stop()))
        return std::nullopt;
    const auto list = list_of(model, "bodies");
    const assembly::Placings placings(model);
    std::vector<PrintedBody> result;
    for (const auto &body : bodies) {
        auto entry = entry_of(list, "body", json::Value{body.id});
        const int quantity = quantity_of(placings, body.part, entry);
        PrintedBody one{.id = body.id,
                        .name = body_name(model, body.id, body.name, body.part),
                        .entry = std::move(entry),
                        .quantity = quantity,
                        .solid = std::nullopt,
                        .key = std::nullopt};
        if (const auto *report = results->body(body.id); report && report->solid) {
            one.key = report->key;
            if (triangles) {
                auto mesh = report->mesh;
                if (!mesh)
                    if (auto made = eval::triangles_of(*report->solid, eval::SCREEN_CHORD, eval::SCREEN_ANGLE); made)
                        mesh = *made;
                if (mesh)
                    one.solid = solid_of(*mesh, report->solid->mesh != nullptr);
            }
        }
        result.push_back(std::move(one));
        if (stop && stop())
            return std::nullopt;
    }
    return result;
}

double overhang_limit(const Model &model) {
    if (!model.printer)
        return OVERHANG_LIMIT;
    const auto found = model.printer->unknown.find("overhangLimit");
    const auto *number = found == model.printer->unknown.end() ? nullptr : found->second.as<double>();
    return number && *number > 0 && *number < 90 ? *number : OVERHANG_LIMIT;
}

std::optional<Vec3> chosen_down(const json::Object &entry) {
    const auto found = entry.find("down");
    return found == entry.end() ? std::nullopt : vector_from(&found->second);
}

json::Value vector_json(const Vec3 &v) { return {json::Array{{v.x}, {v.y}, {v.z}}}; }

std::optional<Vec3> vector_from(const json::Value *value) {
    const auto *list = value ? value->as<json::Array>() : nullptr;
    if (!list || list->size() != 3)
        return std::nullopt;
    const auto x = number_of((*list)[0]), y = number_of((*list)[1]), z = number_of((*list)[2]);
    if (!x || !y || !z || length_of({*x, *y, *z}) < 1e-9)
        return std::nullopt;
    return unit({*x, *y, *z});
}

json::Value placement_json(const Placement &placement) {
    json::Array numbers;
    for (const auto &row : placement.turn)
        for (const double n : {row.x, row.y, row.z})
            numbers.push_back({n});
    for (const double n : {placement.shift.x, placement.shift.y, placement.shift.z})
        numbers.push_back({n});
    return {std::move(numbers)};
}

std::optional<Placement> placement_from(const json::Value *value) {
    const auto *list = value ? value->as<json::Array>() : nullptr;
    if (!list || list->size() != PLACE_NUMBERS)
        return std::nullopt;
    std::array<double, PLACE_NUMBERS> n{};
    for (std::size_t i = 0; i < PLACE_NUMBERS; ++i) {
        const auto one = number_of((*list)[i]);
        if (!one)
            return std::nullopt;
        n.at(i) = *one;
    }
    return Placement{.turn = {Vec3{n[0], n[1], n[2]}, Vec3{n[3], n[4], n[5]}, Vec3{n[6], n[7], n[8]}}, .shift = {n[9], n[10], n[11]}};
}

std::pair<Placement, Size> lying_at(const Solid &solid, const Vec3 &down, bool quarter, double x, double y) {
    auto turn = turn_down(down);
    if (quarter) // a quarter turn about Z: x becomes y, y becomes -x
        turn = {Vec3{-turn[1].x, -turn[1].y, -turn[1].z}, turn[0], turn[2]};
    constexpr double big = std::numeric_limits<double>::max();
    Vec3 low{big, big, big}, high{-big, -big, -big};
    for (const auto &point : solid.points) {
        const auto p = turned(turn, point);
        low = {std::min(low.x, p.x), std::min(low.y, p.y), std::min(low.z, p.z)};
        high = {std::max(high.x, p.x), std::max(high.y, p.y), std::max(high.z, p.z)};
    }
    if (solid.points.empty())
        low = high = {};
    return {Placement{.turn = turn, .shift = {x - low.x, y - low.y, -low.z}}, Size{.x = high.x - low.x, .y = high.y - low.y, .z = high.z - low.z}};
}

json::Value candidate_json(const Solid &solid, const Candidate &candidate) {
    const auto [placement, size] = lying_at(solid, candidate.down, false, 0, 0);
    return {json::Object{{"down", vector_json(candidate.down)},
                         {"contact", {candidate.contact}},
                         {"height", {candidate.height}},
                         {"size", {json::Object{{"x", {size.x}}, {"y", {size.y}}, {"z", {size.z}}}}},
                         {"supportAreas", {static_cast<double>(candidate.support.areas)}},
                         {"supportArea", {candidate.support.area}},
                         {"tree", {candidate.support.tree}},
                         {"finish", {candidate.finish}},
                         {"slopeShare", {candidate.slope_share}},
                         {"flat", {candidate.flat}},
                         {"stable", {candidate.stable}},
                         {"at", placement_json(placement)}}};
}

} // namespace core::print
