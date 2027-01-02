#include "core/assembly/interference.h"

#include "core/assembly/instances.h"
#include "core/assembly/mates.h"
#include "core/assembly/meant.h"
#include "core/assembly/meetings.h"
#include "core/assembly/placed_parts.h"
#include "core/eval/key.h"
#include "core/kernel/kernel.h"
#include "core/kernel/motion.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace assembly {
namespace {

/** Brings every sliding joint that has a limit there to it (C6). The names of those that do not get there go into `not_reached`. */
void slide_all(core::Model &model, bool open, std::vector<std::string> &not_reached) {
    for (const auto &parent : jointed(model)) {
        const auto there = held(model, parent);
        std::vector<solver::Drive> wanted, drives;
        for (std::size_t i = 0; i < there.mates.size(); ++i) {
            const auto &link = there.assembly.links[i];
            const auto &names = solver::freedoms(link.type);
            const auto travel = std::ranges::find(names, "travel");
            if (travel == names.end())
                continue;
            const auto freedom = static_cast<std::size_t>(travel - names.begin());
            const double value = open ? link.ranges[freedom].highest : link.ranges[freedom].lowest;
            if (!std::isfinite(value))
                continue;
            wanted.push_back({.link = i, .freedom = freedom, .value = value});
            const auto with = solver::carried_by(there.assembly, {i, freedom}); // links (R-MOT-001) bring some of these joints along
            const bool goes_along = std::ranges::any_of(
                drives, [&](const auto &drive) { return std::ranges::find(with, solver::Way{drive.link, drive.freedom}, &solver::Carried::way) != with.end(); });
            if (!goes_along)
                drives.push_back(wanted.back());
        }
        if (drives.empty())
            continue;
        const auto solved = solver::drive(there.assembly, drives);
        for (const auto &drive : wanted)
            if (!solved.holds || std::abs(solved.values[drive.link][drive.freedom] - drive.value) > TOUCHING)
                if (const auto mate = find_mate(model, there.mates[drive.link]))
                    not_reached.push_back(name_at(model, mate->moving.place));
        if (solved.holds)
            put(model, there, solved);
    }
}

/** A pair of numbers in the list of bodies, with how far their boxes are apart. */
struct Near {
    double apart = 0;
    std::size_t a = 0, b = 0;
};

/** The pairs whose boxes are apart by more than `from` and at most `to`, the nearest first; nothing when it was stopped. */
std::optional<std::vector<Near>> near_ones(const std::vector<const PlacedBody *> &bodies, double from, double to, const std::function<bool()> &stop) {
    std::vector<std::size_t> along(bodies.size());
    std::iota(along.begin(), along.end(), std::size_t{0});
    std::ranges::stable_sort(along, {}, [&](std::size_t i) { return bodies[i]->box.low.x; });
    std::vector<Near> pairs;
    for (std::size_t i = 0; i < along.size(); ++i) {
        if (stop())
            return std::nullopt;
        const auto &box = bodies[along[i]]->box;
        for (std::size_t k = i + 1; k < along.size() && bodies[along[k]]->box.low.x - box.high.x <= to; ++k)
            if (const double way = apart(box, bodies[along[k]]->box); way > from && way <= to)
                pairs.push_back({.apart = way, .a = std::min(along[i], along[k]), .b = std::max(along[i], along[k])});
    }
    std::ranges::sort(pairs, {}, [](const Near &one) { return std::tuple(one.apart, one.a, one.b); });
    return pairs;
}

/** Looks at one pair, and adds what it finds. */
void look_at(const PlacedBody &a, const PlacedBody &b, Meetings &meetings, MeantOverlaps &meant, Interference &result) {
    const auto &meeting = meetings.of(a, b);
    if (!meeting.gap) {
        result.unchecked.push_back(not_compared(a, b));
    } else if (*meeting.gap > 0) {
        if (!result.nearest || *meeting.gap < result.nearest->distance)
            result.nearest = Nearest{pair_of(a, b), *meeting.gap, between(a.box, b.box)};
    } else if (meeting.volume > LEAST_SHARED) {
        auto one = overlap_of(a, b, meeting);
        one.why = why_meant(meeting, meant.between(a, b));
        (one.why.empty() ? result.overlaps : result.meant).push_back(std::move(one));
    }
}

} // namespace

std::optional<Interference> interference(const core::Model &model, const Checking &what, const std::function<bool()> &stop) {
    Interference result;
    result.key = interference_key(model);
    auto standing = model;
    if (what.positions != Positions::shown)
        slide_all(standing, what.positions == Positions::open, result.not_reached);
    for (std::size_t i = 0; i < standing.instances.size(); ++i) // sliding adds and removes none
        if (standing.instances[i]->at != model.instances[i]->at)
            result.stand.emplace_back(standing.instances[i]->id, standing.instances[i]->at);
    const auto parts = placed_parts(standing, stop);
    if (!parts)
        return std::nullopt;
    result.placed = parts->placed;
    const auto bodies = comparable(*parts, what.references, result.unchecked);
    result.checked = bodies.size();

    // The box of a round part goes round its triangles, which lie a little inside it.
    constexpr double ROUND = 2 * eval::SCREEN_CHORD;
    Meetings meetings;
    MeantOverlaps meant(parts->plan);
    // In rings that grow: what is farther than the nearest pair so far shares nothing either, and most projects end with the first.
    double widest = 0;
    if (!bodies.empty()) {
        auto whole = bodies.front()->box;
        for (const auto *one : bodies)
            whole = around(whole, one->box);
        widest = std::hypot(whole.high.x - whole.low.x, whole.high.y - whole.low.y, whole.high.z - whole.low.z);
    }
    for (double from = -1, to = ROUND; from < widest; from = to, to = std::max(1.0, to * 4)) {
        const auto pairs = near_ones(bodies, from, to, stop);
        if (!pairs)
            return std::nullopt;
        for (const auto &one : *pairs) {
            if (result.nearest && one.apart - ROUND >= result.nearest->distance)
                break;
            if (stop())
                return std::nullopt;
            look_at(*bodies[one.a], *bodies[one.b], meetings, meant, result);
        }
        if (result.nearest && to - ROUND >= result.nearest->distance)
            break;
    }
    for (auto *list : {&result.overlaps, &result.meant})
        std::ranges::stable_sort(*list, std::ranges::greater{}, &Overlap::volume);
    return result;
}

std::string interference_key(const core::Model &model) {
    eval::Hasher all;
    const auto count = [&](std::size_t number) { all.add(static_cast<std::uint64_t>(number)); };
    const auto plan = eval::plan_of(model);
    count(plan.bodies.size());
    for (const auto &body : plan.bodies) {
        all.add(body.id).add(body.part).add(body.merged_into);
        count(body.steps.size());
        for (const auto &step : body.steps) {
            all.add(step.id).add(step.type);
            count((step.suppressed ? 1U : 0U) + (step.problem ? 2U : 0U));
            count(step.values.size());
            for (const auto &[name, value] : step.values)
                all.add(name).add(value);
            count(step.references.size());
            for (const auto &[name, value] : step.references)
                all.add(name).add(value);
            count(step.picks.size());
            for (const auto &pick : step.picks)
                all.add(pick.path);
        }
    }
    for (const auto &leaf : leaves(model)) {
        all.add(leaf.path).add(leaf.instance->source);
        count((leaf.missing ? 1U : 0U) + (leaf.reference ? 2U : 0U));
        for (const double number : leaf.at.turn)
            all.add(number);
        all.add(leaf.at.shift.x).add(leaf.at.shift.y).add(leaf.at.shift.z);
    }
    for (const auto &mate : model.mates)
        for (const auto &limits : mate->limits)
            for (const auto &limit : {limits.lowest, limits.highest})
                all.add(limit ? limit->value : std::numeric_limits<double>::infinity());
    if (!model.links.empty()) // they decide how far joints get when all are open or closed
        for (const auto &parent : jointed(model))
            for (const auto &ratio : held(model, parent).assembly.ratios) {
                for (const auto &way : {ratio.driver, ratio.driven})
                    all.add(static_cast<std::uint64_t>(way.link)).add(static_cast<std::uint64_t>(way.freedom));
                all.add(ratio.per).add(ratio.offset);
            }
    return eval::text_of(all.key());
}

} // namespace assembly
