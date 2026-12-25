#include "core/library/machines.h"

#include "core/attach/attachment.h"
#include "core/bodies.h"
#include "core/document.h"
#include "core/eval/evaluator.h"
#include "core/kernel/kernel.h"
#include "core/kernel/motion.h"
#include "core/library/part.h"
#include "core/session.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::library_commands {
namespace {

using kernel::Vec3;

/** How far a body has to reach into a travel box, in mm: one that stands against a side of it is outside. */
constexpr double TOUCHES = 0.01;

/** Low and high corner along the axes. */
struct Box {
    Vec3 low, high;
};

Vec3 vec(const std::array<double, 3> &p) { return {p[0], p[1], p[2]}; }

/** The machine data of every library part that is one, by its ID in the project. */
std::map<std::string, library::Machine, std::less<>> machines_of(const Model &model) {
    std::map<std::string, library::Machine, std::less<>> found;
    for (const auto &[id, file] : model.library) {
        if (!file)
            continue;
        auto read = library::read_part(*file, library::Origin::project);
        if (auto *part = std::get_if<library::Part>(&read); part && part->machine)
            found.emplace(id, std::move(*part->machine));
    }
    return found;
}

std::array<Vec3, 8> corners_of(const Box &box, const kernel::Motion &place) {
    std::array<Vec3, 8> corners;
    for (std::size_t i = 0; i < corners.size(); ++i)
        corners.at(i) = kernel::applied(place, {i & 1U ? box.high.x : box.low.x, i & 2U ? box.high.y : box.low.y, i & 4U ? box.high.z : box.low.z});
    return corners;
}

/** The box along the axes of the world about points. */
template <typename Points> Box around(const Points &points) {
    Box box{points.front(), points.front()};
    for (const auto &p : points) {
        box.low = {std::min(box.low.x, p.x), std::min(box.low.y, p.y), std::min(box.low.z, p.z)};
        box.high = {std::max(box.high.x, p.x), std::max(box.high.y, p.y), std::max(box.high.z, p.z)};
    }
    return box;
}

bool apart(const Box &a, const Box &b) {
    return a.high.x < b.low.x || b.high.x < a.low.x || a.high.y < b.low.y || b.high.y < a.low.y || a.high.z < b.low.z || b.high.z < a.low.z;
}

/** What a triangle keeps on one side of a plane across an axis: the points whose coordinate times `sign` is at least `limit`. */
std::vector<Vec3> clipped(const std::vector<Vec3> &polygon, double Vec3::*axis, double sign, double limit) {
    std::vector<Vec3> kept;
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const auto &a = polygon[i], &b = polygon[(i + 1) % polygon.size()];
        const double from = a.*axis * sign - limit, to = b.*axis * sign - limit;
        if (from >= 0)
            kept.push_back(a);
        if ((from < 0) != (to < 0)) {
            const double t = from / (from - to);
            kept.push_back({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t});
        }
    }
    return kept;
}

/** Whether a triangle of a mesh reaches into a box that lies along the axes of `place`. */
bool reaches(const kernel::Mesh &mesh, const Box &box, const kernel::Motion &place) {
    const auto &turn = place.turn;
    const auto inside_out = [&](const Vec3 &p) { // the turn is rigid: its inverse is its transpose
        const Vec3 d{p.x - place.shift.x, p.y - place.shift.y, p.z - place.shift.z};
        return Vec3{turn[0] * d.x + turn[3] * d.y + turn[6] * d.z, turn[1] * d.x + turn[4] * d.y + turn[7] * d.z,
                    turn[2] * d.x + turn[5] * d.y + turn[8] * d.z};
    };
    return std::ranges::any_of(mesh.triangles, [&](const kernel::Triangle &triangle) {
        std::vector<Vec3> polygon;
        for (const auto point : triangle.points)
            polygon.push_back(inside_out(mesh.points[point].position));
        for (const auto axis : {&Vec3::x, &Vec3::y, &Vec3::z}) {
            polygon = clipped(polygon, axis, 1, box.low.*axis);
            polygon = clipped(polygon, axis, -1, -(box.high.*axis));
        }
        return !polygon.empty();
    });
}

/** Whether a body reaches into the travel box of a machine. */
bool reaches(const eval::Solid &body, const Box &box, const kernel::Motion &place) {
    if (body.mesh)
        return reaches(*body.mesh, box, place);
    const auto size = kernel::bounding_box(body.shape);
    if (!size || apart(around(corners_of(box, place)), {size->low, size->high}))
        return false;
    const auto block = kernel::box(box.high.x - box.low.x, box.high.y - box.low.y, box.high.z - box.low.z);
    if (!block)
        return false;
    const auto there = kernel::placed(*block, kernel::then(kernel::shifted(box.low), place));
    if (!there)
        return false;
    const auto gap = kernel::gap(there->shape, body.shape);
    return gap && *gap < 1e-6; // far below TOUCHES, which the box is smaller by
}

json::Value json_of(const Vec3 &p) { return {json::Array{{p.x}, {p.y}, {p.z}}}; }

template <typename Points> json::Value list_of(const Points &points) {
    json::Array list;
    for (const auto &p : points)
        list.push_back(json_of(p));
    return {std::move(list)};
}

json::Value read_apart(const Model &model, const json::Value & /*args*/, const std::function<bool()> &stop) { return machine_travel(model, stop); }

json::Value read_here(const Session &session, const json::Value & /*args*/) { return machine_travel(*session.document().snapshot()); }

} // namespace

json::Value machine_travel(const Model &model, const std::function<bool()> &stop) {
    json::Array list;
    const auto found = [&] { return json::Value{json::Object{{"machines", {std::move(list)}}}}; };
    const auto machines = machines_of(model);
    if (machines.empty())
        return found();
    const auto machine_of = [&](const std::string &body) -> const library::Machine * {
        const auto feature = attach::feature_of(model, body);
        if (!feature || feature->type != "library_part")
            return nullptr;
        const auto part = feature->params.find("part");
        const auto *id = part == feature->params.end() ? nullptr : part->second.as<std::string>();
        const auto found = id ? machines.find(*id) : machines.end();
        return found == machines.end() ? nullptr : &found->second;
    };
    const auto results = eval::evaluate(eval::plan_of(model), {eval::shared_cache()});
    if (!results)
        return found();
    for (const auto &body : results->bodies) {
        const auto *machine = machine_of(body.id);
        if (!machine || !body.solid || !body.solid->copies || body.solid->copies->empty())
            continue;
        const auto &place = body.solid->copies->front().at;
        const Box travel{vec(machine->from), vec(machine->to)};
        const Box within{{travel.low.x + TOUCHES, travel.low.y + TOUCHES, travel.low.z + TOUCHES},
                         {travel.high.x - TOUCHES, travel.high.y - TOUCHES, travel.high.z - TOUCHES}};
        json::Array feet, inside;
        for (const auto &foot : machine->feet) {
            const double x = foot.width / 2, y = foot.length / 2;
            feet.push_back(list_of(std::array{kernel::applied(place, {foot.x - x, foot.y - y, 0}), kernel::applied(place, {foot.x + x, foot.y - y, 0}),
                                              kernel::applied(place, {foot.x + x, foot.y + y, 0}), kernel::applied(place, {foot.x - x, foot.y + y, 0})}));
        }
        for (const auto &other : results->bodies) {
            if (stop && stop())
                return found();
            if (other.solid && other.merged_into.empty() && !machine_of(other.id) && reaches(*other.solid, within, place))
                inside.push_back({json::Object{{"body", {other.id}}, {"name", {body_name(model, other.id, other.name, other.part)}}}});
        }
        list.push_back({json::Object{{"feature", {body.id}},
                                     {"name", {attach::feature_of(model, body.id)->name}},
                                     {"corners", list_of(corners_of(travel, place))},
                                     {"feet", {std::move(feet)}},
                                     {"inside", {std::move(inside)}}}});
    }
    return found();
}

NamedView machine_view() { return {.name = "machine_travel", .read = &read_here, .needs_bodies = false}; }

ApartView machine_apart_view() { return {.name = "machine_travel", .read = &read_apart}; }

} // namespace core::library_commands
