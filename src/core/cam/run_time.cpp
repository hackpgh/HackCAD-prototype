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

/** Puts the moves of one setup one after the other. */
class JobWay {
  public:
    JobWay(std::vector<Step> &steps, const Program &program, std::size_t setup)
        : steps_(steps), program_(program), setup_(setup), top_(blank_top(program, setup)), safe_(safe_height(program, setup)), z_(safe_) {}

    void cut(std::size_t place, const Planned &operation) {
        operation_ = place;
        numbers_ = operation.path.numbers;
        for (const auto &path : operation.path.paths) {
            if (path->moves.empty())
                continue;
            const auto &first = path->moves.front();
            across(first.to, first.z);
            for (std::size_t i = 1; i < path->moves.size(); ++i)
                take(path->moves[i]);
        }
        // Out of the work, so that another bit is never fitted down in it.
        go({.motion = Motion::rapid, .to = at_, .z = std::max(z_, safe_)}, true);
    }

  private:
    // trace: R-CAM-024.C7, R-CAM-024.C8
    /** A move of a path. One through the air goes up before it goes sideways, and does not come near the blank as fast as the machine can. */
    void take(const Move &move) {
        if (move.motion != Motion::rapid)
            go(move, false);
        else if (cutting::apart(at_, move.to) < 1e-9)
            lower(move, false);
        else if (move.z > top_ - 1e-9)
            across(move.to, move.z);
        else
            go(move, false); // sideways within the blank: nobody makes it right, so that the simulation finds it
    }

    void across(cutting::Point to, double z) {
        const double over = std::max(z_, safe_);
        go({.motion = Motion::rapid, .to = at_, .z = over}, true);
        go({.motion = Motion::rapid, .to = to, .z = over}, true);
        lower({.motion = Motion::rapid, .to = to, .z = z}, true);
    }

    /** Straight up, or down: as fast as the machine can only as far as OVER_BLANK. */
    void lower(Move move, bool linking) {
        const double slow = top_ + OVER_BLANK;
        if (move.z < std::min(z_, slow)) {
            if (z_ > slow)
                go({.motion = Motion::rapid, .to = move.to, .z = slow}, linking);
            move.motion = Motion::plunge;
        }
        go(move, linking);
    }

    void go(const Move &move, bool linking) {
        if (cutting::apart(at_, move.to) < 1e-9 && std::abs(move.z - z_) < 1e-9 && move.sweep == 0)
            return;
        Step step{.setup = setup_, .operation = operation_, .number = ++number_, .linking = linking, .from = at_, .from_z = z_, .move = move};
        if (move.motion != Motion::rapid)
            step.speed = numbers_.feed && numbers_.plunge ? feed_of(move, z_, numbers_) / 60 : 0;
        else {
            // Each axis goes as fast as it can, and the slowest of them holds the others back.
            const auto way = way_of(step, false);
            const auto &limits = program_.limits;
            const double usual = numbers_.feed.value_or(0), flat = std::max(std::abs(way[0]), std::abs(way[1]));
            step.speed = std::min(flat > 1e-9 ? limits.feed_xy.value_or(usual) / flat : 1e18, std::abs(way[2]) > 1e-9 ? limits.feed_z.value_or(usual) / std::abs(way[2]) : 1e18) / 60;
        }
        if (const auto &level = program_.setups[setup_].operations[operation_].path.level) {
            step.raised_from = level->at(at_);
            step.raised_to = level->at(move.to);
        }
        steps_.push_back(step);
        at_ = move.to;
        z_ = move.z;
    }

    std::vector<Step> &steps_;
    const Program &program_;
    std::size_t setup_, operation_ = 0;
    double top_, safe_;
    Point at_ = {}; // the zero of the setup
    double z_;
    int number_ = 0;
    Numbers numbers_ = {};
};

} // namespace

double blank_top(const Program &program, std::size_t setup) {
    const Lying lying(program.setups[setup].frame);
    return lying.z_of(lying.side() == Face::top ? program.blank.high.z : -program.blank.low.z);
}

double blank_bottom(const Program &program, std::size_t setup) {
    const Lying lying(program.setups[setup].frame);
    return lying.z_of(lying.side() == Face::top ? program.blank.low.z : -program.blank.high.z);
}

// trace: R-CAM-024.C4
double safe_height(const Program &program, std::size_t setup) {
    double highest = blank_top(program, setup);
    for (const auto &one : program.setups[setup].obstacles)
        highest = std::max(highest, one.box.high.z);
    return highest + SAFE_ABOVE;
}

std::vector<Step> steps_of(const Program &program) {
    std::vector<Step> result;
    for (std::size_t s = 0; s < program.setups.size(); ++s) {
        JobWay way(result, program, s);
        const auto &operations = program.setups[s].operations;
        for (std::size_t o = 0; o < operations.size(); ++o)
            way.cut(o, operations[o]);
    }
    time(result, program);
    return result;
}

// trace: R-CAM-037.V1
std::vector<Stroke> strokes_in_stock(const Lying &lying, const Step &step, double part) {
    auto flat = step.move;
    flat.z -= step.raised_to;
    return strokes_of(lying, step.from, step.from_z - step.raised_from, flat, part);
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
