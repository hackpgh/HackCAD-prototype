#include "core/cam/run_time.h"

#include "core/cam/work_parts.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;
using Way = std::array<double, 3>;

/** How far the straight pieces lie beside an arc that Grbl makes of it, in mm: its usual setting for `$12`. */
constexpr double ARC_PIECES = 0.002;

double across_of(const Step &step) {
    return step.move.sweep != 0 ? std::abs(step.move.sweep) * cutting::apart(step.from, step.move.centre) : cutting::apart(step.from, step.move.to);
}

/** The direction of a step at its start or its end. */
Way way_of(const Step &step, bool at_end) {
    Point flat = step.move.to - step.from;
    if (step.move.sweep != 0) {
        const auto out = (at_end ? step.move.to : step.from) - step.move.centre;
        flat = step.move.sweep > 0 ? Point{-out.y, out.x} : Point{out.y, -out.x};
    }
    const double across = across_of(step), down = step.move.z - step.from_z, length = std::hypot(across, down), turned = cutting::size(flat);
    if (length < 1e-9)
        return {};
    const double part = turned > 1e-12 ? across / length / turned : 0;
    return {flat.x * part, flat.y * part, down / length};
}

/** The square of the speed that Grbl keeps from one step to the next, which goes on in another direction. */
double through_corner(const Way &in, const Way &out, double acceleration) {
    const double cosine = -(in[0] * out[0] + in[1] * out[1] + in[2] * out[2]);
    if (cosine > 0.999999)
        return 0;
    const double half = std::sqrt(0.5 * (1 - std::max(-1.0, cosine)));
    return half > 0.999999 ? 1e18 : acceleration * JUNCTION * half / (1 - half);
}

struct Part {
    double length = 0, top = 0, acceleration = 0; ///< Its highest speed squared.
    double entry = 0;                             ///< The speed at its start, squared.
};

double seconds_of(const Part &part, double exit) {
    if (part.length <= 0)
        return 0;
    const double from = std::sqrt(part.entry), to = std::sqrt(exit), a = part.acceleration;
    const double peak = std::sqrt(std::min(part.top, a * part.length + (part.entry + exit) / 2));
    const double up = std::max(0.0, peak * peak - part.entry) / (2 * a), down = std::max(0.0, peak * peak - exit) / (2 * a);
    const double level = std::max(0.0, part.length - up - down);
    return std::max(0.0, peak - from) / a + std::max(0.0, peak - to) / a + (peak > 0 ? level / peak : 0);
}

} // namespace

std::vector<Step> steps_of(const Program &program) {
    std::vector<Step> result;
    for (std::size_t s = 0; s < program.setups.size(); ++s) {
        const auto &setup = program.setups[s];
        const Lying lying(setup.frame);
        const double safe = lying.z_of(lying.side() == Face::top ? program.blank.high.z : -program.blank.low.z) + CLEARANCE;
        Point at; // the zero of the setup
        double z = safe;
        int number = 0;
        for (std::size_t o = 0; o < setup.operations.size(); ++o) {
            const auto &operation = setup.operations[o];
            const auto &numbers = operation.path.numbers;
            const auto go = [&](const Move &move, bool linking) {
                if (cutting::apart(at, move.to) < 1e-9 && std::abs(move.z - z) < 1e-9 && move.sweep == 0)
                    return;
                Step step{.setup = s, .operation = o, .number = ++number, .linking = linking, .from = at, .from_z = z, .move = move};
                if (move.motion != Motion::rapid)
                    step.speed = numbers.feed && numbers.plunge ? feed_of(move, z, numbers) / 60 : 0;
                else {
                    // Each axis goes as fast as it can, and the slowest of them holds the others back.
                    const auto way = way_of(step, false);
                    const double usual = numbers.feed.value_or(0), flat = std::max(std::abs(way[0]), std::abs(way[1]));
                    step.speed = std::min(flat > 1e-9 ? program.limits.feed_xy.value_or(usual) / flat : 1e18, std::abs(way[2]) > 1e-9 ? program.limits.feed_z.value_or(usual) / std::abs(way[2]) : 1e18) / 60;
                }
                result.push_back(step);
                at = move.to;
                z = move.z;
            };
            for (const auto &path : operation.path.paths) {
                if (path->moves.empty())
                    continue;
                const auto &first = path->moves.front();
                const double over = std::max({z, first.z, safe});
                go({.motion = Motion::rapid, .to = at, .z = over}, true);
                go({.motion = Motion::rapid, .to = first.to, .z = over}, true);
                go({.motion = Motion::rapid, .to = first.to, .z = first.z}, true);
                for (std::size_t i = 1; i < path->moves.size(); ++i)
                    go(path->moves[i], false);
            }
        }
        if (z < safe && !result.empty() && result.back().setup == s) // out of the work at the end
            result.push_back({.setup = s, .operation = result.back().operation, .number = ++number, .linking = true, .from = at, .from_z = z, .move = {.motion = Motion::rapid, .to = at, .z = safe}, .speed = program.limits.feed_z.value_or(600) / 60});
    }
    time(result, program);
    return result;
}

// trace: R-CAM-021.C3
void time(std::vector<Step> &steps, const Program &program) {
    const double acceleration = program.acceleration.value_or(USUAL_ACCELERATION);
    std::vector<Part> parts(steps.size());
    std::vector<double> before(steps.size(), 0);
    for (std::size_t i = 0; i < steps.size(); ++i) {
        const auto &step = steps[i];
        const auto way = way_of(step, false);
        // An arc turns through all directions, so nothing is won by an axis that lies aslant.
        const double most = step.move.sweep != 0 ? 1 : std::max({std::abs(way[0]), std::abs(way[1]), std::abs(way[2]), 1e-3});
        auto &part = parts[i];
        part = {.length = std::hypot(across_of(step), step.move.z - step.from_z), .top = step.speed * step.speed, .acceleration = acceleration / most};
        if (step.move.sweep != 0)
            part.top = std::min(part.top, acceleration * cutting::apart(step.from, step.move.centre) * JUNCTION / ARC_PIECES);
        const bool first = i == 0 || steps[i - 1].setup != step.setup;
        const auto tool = [&](const Step &one) { return program.setups[one.setup].operations[one.operation].bit.id; };
        const bool changed = i > 0 && tool(steps[i - 1]) != tool(step);
        before[i] = (changed ? BIT_CHANGE : 0) + (first || changed ? SPINDLE_START : 0);
        if (!first && !changed)
            part.entry = std::min({part.top, parts[i - 1].top, through_corner(way_of(steps[i - 1], true), way, acceleration)});
    }
    for (std::size_t i = parts.size(); i-- > 0;) { // slow enough to stop, seen from the end
        const double exit = i + 1 < parts.size() ? parts[i + 1].entry : 0;
        parts[i].entry = std::min(parts[i].entry, exit + 2 * parts[i].acceleration * parts[i].length);
    }
    double now = 0;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        double exit = 0;
        if (i + 1 < parts.size()) {
            exit = std::min(parts[i + 1].entry, parts[i].entry + 2 * parts[i].acceleration * parts[i].length);
            parts[i + 1].entry = exit;
        }
        steps[i].begin = now + before[i];
        steps[i].end = now = steps[i].begin + seconds_of(parts[i], exit);
    }
}

} // namespace core::cam
