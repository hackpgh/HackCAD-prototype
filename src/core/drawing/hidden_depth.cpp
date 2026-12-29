#include "core/drawing/hidden_depth.h"

#include "core/drawing/sections.h"
#include "core/eval/model_imports.h"
#include "core/eval/plan.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/project.h"
#include "core/kernel/rounds.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

using kernel::Point2;
using kernel::Vec3;

/** Directions are square to each other, and heights the same, within this. */
constexpr double CLOSE = 1e-6, LEVEL = 1e-3;

double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 minus(const Vec3 &a, const Vec3 &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }

/** The floor of a pocket or of a blind hole. */
struct Floor {
    std::string body;
    Vec3 centre, up; ///< `up` points out of the pocket.
    double size = 0; ///< Its area.
    std::vector<std::uint32_t> edges;
    std::vector<kernel::Looks> looks; ///< Of the edges.
};

/** Whether what lies beside an edge of a face rises from it, as the wall of a pocket does. */
bool rises(const kernel::Looks &other, const kernel::Looks &edge, const Vec3 &up) { return dot(minus(other.centre, edge.centre), up) > LEVEL; }

/** Whether a face is a floor: a flat one with walls around at least half of it, or the tip that a drill leaves. */
std::optional<Vec3> way_up(const kernel::Anatomy &anatomy, const std::vector<kernel::Looks> &faces, std::size_t face, const Floor &floor,
                           const std::vector<std::uint32_t> &inside) {
    const auto &own = faces[face];
    if (!own.direction || floor.edges.empty())
        return std::nullopt;
    const auto beside = [&](std::size_t i) -> const kernel::Looks & {
        const auto &edge = anatomy.edges[floor.edges[i] - 1];
        return faces[(edge.first == face + 1 && edge.second ? edge.second : edge.first) - 1];
    };
    if (own.form == kernel::Form::flat) {
        double walls = 0, all = 0;
        for (std::size_t i = 0; i < floor.edges.size(); ++i) {
            all += floor.looks[i].size;
            if (rises(beside(i), floor.looks[i], *own.direction))
                walls += floor.looks[i].size;
        }
        return walls >= all / 2 && walls > 0 ? own.direction : std::nullopt;
    }
    if (own.form != kernel::Form::cone || floor.edges.size() != 1 || std::find(inside.begin(), inside.end(), floor.edges[0]) == inside.end())
        return std::nullopt;
    const auto &axis = *own.direction;
    const bool along = dot(minus(floor.looks[0].centre, own.centre), axis) > 0; // the tip is deeper than its rim
    return along ? axis : Vec3{-axis.x, -axis.y, -axis.z};
}

void add_floors(const std::string &id, const kernel::Shape &shape, std::vector<Floor> &floors) {
    const auto anatomy = kernel::anatomy(shape);
    const auto inside = kernel::inside_edges(shape);
    if (!anatomy || !inside)
        return;
    std::vector<std::uint32_t> numbers;
    for (std::size_t i = 0; i < anatomy->faces.size(); ++i)
        numbers.push_back(static_cast<std::uint32_t>(i + 1));
    const auto faces = kernel::looks(shape, kernel::Part::face, numbers);
    if (!faces)
        return;
    for (std::size_t i = 0; i < faces->size(); ++i) {
        const auto form = (*faces)[i].form;
        if (form != kernel::Form::flat && form != kernel::Form::cone)
            continue;
        Floor floor{.body = id, .centre = (*faces)[i].centre, .up = {}, .size = (*faces)[i].size, .edges = {}, .looks = {}};
        for (const auto edge : anatomy->faces[i])
            if (const auto &one = anatomy->edges[edge - 1]; !one.tip && one.first != one.second)
                floor.edges.push_back(edge);
        auto looks = kernel::looks(shape, kernel::Part::edge, floor.edges);
        if (!looks)
            continue;
        floor.looks = *std::move(looks);
        const auto up = way_up(*anatomy, *faces, i, floor, *inside);
        if (!up)
            continue;
        floor.up = *up;
        if (form == kernel::Form::cone)
            floor.centre = floor.looks[0].centre;
        floors.push_back(std::move(floor));
    }
}

/** How far the edges of a floor reach on both sides of a plane. */
std::pair<double, double> sides(const kernel::Shape &shape, const kernel::Anatomy &anatomy, const Floor &floor, const kernel::Plane &plane) {
    double low = 1e300, high = -1e300;
    const auto note = [&](const Vec3 &at, double reach) {
        const double away = dot(minus(at, plane.origin), plane.normal);
        low = std::min(low, away - reach);
        high = std::max(high, away + reach);
    };
    for (std::size_t i = 0; i < floor.edges.size(); ++i) {
        const auto &edge = anatomy.edges[floor.edges[i] - 1];
        const auto &looks = floor.looks[i];
        if (looks.form == kernel::Form::circle && edge.from == edge.to) {
            note(looks.centre, looks.size / (2 * std::numbers::pi));
            continue;
        }
        note(looks.centre, 0);
        if (const auto ends = kernel::looks(shape, kernel::Part::corner, {edge.from, edge.to}))
            for (const auto &end : *ends)
                note(end.centre, 0);
    }
    return {low, high};
}

/** A view that may show a depth. */
struct Shown {
    std::string kind;
    Place place;
    std::shared_ptr<const ViewLines> lines;
};

/** Whether a view that looks along a floor draws it solid, or cuts through it. */
bool shows(const Shown &view, const kernel::Shape &shape, const Floor &floor) {
    const auto &look = view.place.outlook.look;
    if (std::abs(dot(look.direction, floor.up)) > CLOSE)
        return false;
    if (const auto &cut = view.place.outlook.cut) {
        const auto anatomy = kernel::anatomy(shape);
        const auto [low, high] = anatomy ? sides(shape, *anatomy, floor, *cut) : std::pair{0.0, 0.0};
        if (low < -LEVEL && high > LEVEL)
            return true;
    }
    const kernel::Plane plane{.origin = {}, .x_axis = look.right, .normal = {-look.direction.x, -look.direction.y, -look.direction.z}};
    const auto shadows = kernel::project(shape, floor.edges, plane);
    return shadows && std::any_of(shadows->begin(), shadows->end(), [&](const kernel::Shadow &shadow) {
               const auto &n = shadow.numbers;
               return shadow.form == kernel::Shadow::Form::line &&
                      line_at(*view.lines, {(n[0] + n[2]) / 2, (n[1] + n[3]) / 2}) == On::visible;
           });
}

/** The line of a section through a floor: across the view that looks into the pocket, else one that looks along its floor. */
std::optional<HiddenDepth> line_through(const Evaluated &bodies, const Floor &floor, const std::vector<Shown> &views) {
    const Shown *chosen = nullptr;
    int best = 0;
    for (const auto &view : views) {
        if (view.place.outlook.cut)
            continue;
        const double along = dot(view.place.outlook.look.direction, floor.up);
        const int rank = along < -1 + CLOSE ? 3 : along > 1 - CLOSE ? 2 : std::abs(along) < CLOSE ? 1 : 0;
        if (rank > best) {
            best = rank;
            chosen = &view;
        }
    }
    if (!chosen)
        return std::nullopt;
    const auto &[gathered, outlook, paper, box, whole] = chosen->place;
    const auto middle = seen_at(outlook.look, floor.centre);
    HiddenDepth result{.view = chosen->kind, .from = {}, .to = {}};
    if (best == 1) { // across the floor's edge, along the way out of the pocket
        const auto up = seen_at(outlook.look, floor.up);
        const double reach = std::hypot(box.second.x - box.first.x, box.second.y - box.first.y) / 2;
        result.from = paper.at(middle.x - up.x * reach, middle.y - up.y * reach);
        result.to = paper.at(middle.x + up.x * reach, middle.y + up.y * reach);
        return result;
    }
    result.from = paper.at(box.first.x, middle.y);
    result.to = paper.at(box.second.x, middle.y);
    if (floor.edges.size() == 1 && floor.looks[0].form == kernel::Form::circle) {
        result.on = anchor_of(bodies, {.body = floor.body, .corner = false, .number = floor.edges[0], .shape = {}, .depth = 0});
        if (result.on)
            result.from = paper.at(middle);
    }
    return result;
}

} // namespace

std::optional<HiddenDepth> hidden_depth(const Evaluated &bodies, const Sheet &sheet, const std::function<bool()> &stop) {
    std::vector<Shown> views;
    for (const auto &view : sheet.views) {
        if (stop && stop())
            return std::nullopt;
        auto place = view.taken && view.taken->radius > 0 ? std::nullopt : place_in(bodies, sheet, view.kind); // a detail shows no more than its view
        if (!place || !place->outlook.flat() || !place->gathered.failed.empty())
            continue;
        if (const auto lines = lines_of(*place, view))
            views.push_back({.kind = view.kind, .place = *std::move(place), .lines = *lines});
    }
    std::vector<Floor> floors;
    const auto gathered = gather(bodies.model, bodies.results, sheet.parts, false);
    for (std::size_t i = 0; i < gathered.ids.size(); ++i) {
        const auto *body = eval::body_in(bodies.plan, gathered.ids[i]);
        if (body && !body->steps.empty() && (body->steps.front().type == "library_part" || body->steps.front().type == "board_component"))
            continue; // nobody makes a bought part from this sheet
        add_floors(gathered.ids[i], gathered.shapes[i], floors);
    }
    std::stable_sort(floors.begin(), floors.end(), [](const Floor &a, const Floor &b) { return a.size > b.size; });
    for (const auto &floor : floors) {
        if (stop && stop())
            return std::nullopt;
        const auto body = std::find(gathered.ids.begin(), gathered.ids.end(), floor.body);
        const auto &shape = gathered.shapes[static_cast<std::size_t>(body - gathered.ids.begin())];
        if (std::none_of(views.begin(), views.end(), [&](const Shown &view) { return shows(view, shape, floor); }))
            if (auto line = line_through(bodies, floor, views))
                return line;
    }
    return std::nullopt;
}

} // namespace core::drawing
