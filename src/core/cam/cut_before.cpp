#include "core/cam/cut_before.h"

#include "core/cam/height_map.h"
#include "core/cam/isolate.h"
#include "core/cam/run_time.h"
#include "core/cam/surface_map.h"
#include "core/json_fields.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

namespace core::cam {
namespace {

/** A cut that only just gets to a surface counts as one that goes through it, in mm. */
constexpr double REACHES = 0.01;
/** So long the straight pieces of an arc are at the most, in mm, and in radians. */
constexpr double PIECE = 0.5, TURN = 0.2;

double away(cutting::Point p, cutting::Point from, cutting::Point to) {
    const double x = to.x - from.x, y = to.y - from.y, length = x * x + y * y;
    const double part = length > 0 ? std::clamp(((p.x - from.x) * x + (p.y - from.y) * y) / length, 0.0, 1.0) : 0;
    return std::hypot(p.x - from.x - part * x, p.y - from.y - part * y);
}

/** Whether a contour goes around an opening, so that what it encloses falls out. */
bool is_inside(const Job &job, const std::string &id) {
    for (const auto &setup : job.setups)
        for (const auto &operation : setup.operations)
            if (operation.id == id)
                return operation.type == "contour" && json_fields::text_of(json::Value{operation.settings}, "side") == "inside";
    return false;
}

} // namespace

CutBefore::CutBefore(const Program &program, const Job &job, std::size_t setup) : frame_(program.setups[setup].frame) {
    for (std::size_t i = 0; i <= setup; ++i)
        for (const auto &operation : program.setups[i].operations) {
            if (i == setup && operation.type == ISOLATE)
                return;
            add(program, i, operation, is_inside(job, operation.id));
        }
}

void CutBefore::add(const Program &program, std::size_t from, const Planned &operation, bool inside) {
    const auto &before = program.setups[from].frame, &now = frame_;
    const auto here = [&](cutting::Point p) {
        const auto point = now.in_machine(before.in_model({p.x, p.y, 0}));
        return cutting::Point{point.x, point.y};
    };
    const bool same_side = (before.z.z > 0) == (now.z.z > 0);
    // From the other side only what goes through gets to this one.
    // What follows measured copper may stay over the flat top where that is raised.
    const double raised = operation.path.level ? std::max(0.0, operation.path.level->highest()) : 0;
    const double level = same_side ? blank_top(program, from) + raised - REACHES : blank_bottom(program, from) + REACHES;
    const double radius = operation.path.isolated ? operation.path.isolated->width / 2 : operation.bit.width() / 2;
    const auto name = names_.size();
    names_.push_back(operation.name + " in setup " + program.setups[from].name);
    for (const auto &path : operation.path.paths) {
        cutting::Point at;
        double z = safe_height(program, from);
        for (const auto &move : path->moves) {
            if (move.motion != Motion::rapid && std::min(z, move.z) <= level) {
                const double length = std::abs(move.sweep) * cutting::apart(at, move.centre);
                const int parts = move.sweep == 0 ? 1 : static_cast<int>(std::ceil(std::max({1.0, std::abs(move.sweep) / TURN, length / PIECE})));
                auto last = here(at);
                for (int i = 1; i <= parts; ++i) {
                    const auto next = here(i == parts ? move.to : point_on(at, move, static_cast<double>(i) / parts));
                    ways_.push_back({.from = last, .to = next, .radius = radius, .name = name});
                    last = next;
                }
            }
            at = move.to;
            z = move.z;
        }
    }
    for (const auto &one : operation.path.wanted)
        if (inside && one.kind == Wanted::Kind::contour && one.z <= blank_bottom(program, from) + REACHES)
            openings_.push_back({.edge = Space(one.rings), .frame = before, .name = name});
}

std::string CutBefore::cut_at(cutting::Point p, double radius) const {
    for (const auto &one : ways_)
        if (away(p, one.from, one.to) < one.radius + radius)
            return names_[one.name];
    for (const auto &one : openings_) {
        const auto there = one.frame.in_machine(frame_.in_model({p.x, p.y, 0}));
        if (one.edge.holds({there.x, there.y}))
            return names_[one.name];
    }
    return {};
}

double bit_radius(const PlannedSetup &setup) {
    double radius = 0;
    for (const auto &one : setup.operations)
        if (one.type == ISOLATE)
            radius = std::max(radius, one.bit.width() / 2);
    return radius;
}

std::string cut_away_fault(const CutBefore &cut, const PlannedSetup &setup, const HeightMap &map) {
    if (map.heights.size() != map.size())
        return {};
    const auto points = grid_points(map.area, map.columns, map.rows);
    for (std::size_t i = 0; i < points.size(); ++i)
        if (const auto what = map.heights[i] ? cut.cut_at(points[i], bit_radius(setup) + BESIDE_A_CUT) : std::string(); !what.empty())
            return "Point " + std::to_string(i + 1) + " was measured on or next to a place that " + what + " cuts away before, so its height may be that of a hole. Choose another number of columns or rows and measure again, or put that cut after the isolation.";
    return {};
}

} // namespace core::cam
