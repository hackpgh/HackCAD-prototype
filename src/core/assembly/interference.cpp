#include "core/assembly/interference.h"

#include "core/assembly/instances.h"
#include "core/assembly/mates.h"
#include "core/assembly/meant.h"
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

/** A picture of an overlap has no more triangles than this. */
constexpr std::size_t MOST_TRIANGLES = 3000;

/** One closed piece of what two bodies share. */
struct Piece {
    double thickness = 0; ///< In the middle, in mm: twice its volume for its surface, which is right for a thin one.
    bool flat = false;    ///< Whether its largest face is.
};

/** What two shapes that stand like this to each other have in common. */
struct Meeting {
    std::optional<double> gap; ///< 0 when they touch or share volume; nothing when the kernel could not tell.
    double volume = 0;
    std::vector<Piece> pieces;
    std::shared_ptr<const kernel::Mesh> mesh; ///< In the axes of the first.
};

/** Works out what two shapes share; false when the kernel could not. */
bool find_shared(const kernel::Shape &first, const kernel::Shape &second, Meeting &all) {
    const auto shared = kernel::combine(kernel::Boolean::intersect, first, second);
    if (!shared)
        return shared.failure().error == kernel::Error::empty_result; // nothing is left: they only touch
    for (const auto &solid : kernel::solids(*shared)) {
        const auto its = kernel::measure(solid);
        if (!its)
            return false;
        if (its->volume <= LEAST_SHARED)
            continue;
        all.volume += its->volume;
        Piece piece{.thickness = its->surface > 0 ? 2 * its->volume / its->surface : 0, .flat = false};
        double largest = 0;
        for (int i = 1; i <= its->faces; ++i)
            if (const auto face = kernel::measure_face(solid, static_cast<std::uint32_t>(i)); face && face->area > largest) {
                largest = face->area;
                piece.flat = face->flat;
            }
        all.pieces.push_back(piece);
    }
    if (all.volume > LEAST_SHARED)
        if (auto mesh = kernel::tessellate(*shared, eval::SCREEN_CHORD, eval::SCREEN_ANGLE); mesh && mesh->triangles.size() <= MOST_TRIANGLES)
            all.mesh = std::make_shared<const kernel::Mesh>(std::move(*mesh));
    return true;
}

Meeting meeting_of(const kernel::Shape &first, const kernel::Shape &second) {
    Meeting all;
    const auto gap = kernel::gap(first, second);
    if (!gap)
        return all;
    if (*gap > TOUCHING || find_shared(first, second, all))
        all.gap = *gap > TOUCHING ? *gap : 0;
    return all;
}

/** Why an overlap is meant; empty when no reason reaches as deep as it goes. */
std::string why_meant(const Meeting &meeting, const std::vector<Meant> &reasons) {
    for (const auto &one : reasons)
        if (std::ranges::all_of(meeting.pieces, [&](const Piece &piece) {
                return !one.depth || (piece.thickness <= *one.depth * 1.02 + TOUCHING && !(one.round && piece.flat));
            }))
            return one.why;
    return {};
}

/** The shortest way between two boxes; 0 when they meet. */
double apart(const Box &a, const Box &b) {
    const auto way = [](double low_a, double high_a, double low_b, double high_b) { return std::max({0.0, low_a - high_b, low_b - high_a}); };
    return std::hypot(way(a.low.x, a.high.x, b.low.x, b.high.x), way(a.low.y, a.high.y, b.low.y, b.high.y), way(a.low.z, a.high.z, b.low.z, b.high.z));
}

/** The middle of what lies between two boxes, or of what they share. */
Vec3 between(const Box &a, const Box &b) {
    const auto side = [](double low_a, double high_a, double low_b, double high_b) { return (std::max(low_a, low_b) + std::min(high_a, high_b)) / 2; };
    return {side(a.low.x, a.high.x, b.low.x, b.high.x), side(a.low.y, a.high.y, b.low.y, b.high.y), side(a.low.z, a.high.z, b.low.z, b.high.z)};
}

/** Brings every sliding joint that has a limit there to it (C6). The names of those that do not get there go into `not_reached`. */
void slide_all(core::Model &model, bool open, std::vector<std::string> &not_reached) {
    for (const auto &parent : jointed(model)) {
        const auto there = held(model, parent);
        std::vector<solver::Drive> wanted, drives;
        for (std::size_t i = 0; i < there.assembly.links.size(); ++i) {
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

/** Remembers how shapes meet, so that parts that stand to each other as others do are worked out once. */
class Meetings {
  public:
    const Meeting &of(const PlacedBody &a, const PlacedBody &b) {
        const auto rest = kernel::then(b.at, back(a.at)); // from the axes of b to those of a
        Key key{a.solid.get(), b.solid.get(), {}};
        auto &numbers = std::get<2>(key);
        for (std::size_t i = 0; i < 9; ++i)
            numbers[i] = std::llround(rest.turn[i] * 1e9);
        numbers[9] = std::llround(rest.shift.x * 1e6);
        numbers[10] = std::llround(rest.shift.y * 1e6);
        numbers[11] = std::llround(rest.shift.z * 1e6);
        const auto [found, is_new] = known_.try_emplace(key);
        if (is_new)
            if (const auto other = kernel::placed(b.solid->shape, rest))
                found->second = meeting_of(a.solid->shape, other->shape);
        return found->second;
    }

  private:
    using Key = std::tuple<const eval::Solid *, const eval::Solid *, std::array<long long, 12>>;
    std::map<Key, Meeting> known_;
};

Pair pair_of(const PlacedBody &a, const PlacedBody &b) { return {.first = a.id(), .second = b.id(), .first_name = a.name, .second_name = b.name}; }

Overlap overlap_of(const PlacedBody &a, const PlacedBody &b, const Meeting &meeting) {
    Overlap one{pair_of(a, b), meeting.volume, {}, {}, {}};
    if (!meeting.mesh) {
        one.box = {between(a.box, b.box), between(a.box, b.box)};
        return one;
    }
    std::vector<Vec3> points;
    for (const auto &point : meeting.mesh->points)
        points.push_back(kernel::applied(a.at, point.position));
    for (const auto &triangle : meeting.mesh->triangles)
        one.triangles.push_back({points[triangle.points[0]], points[triangle.points[1]], points[triangle.points[2]]});
    one.box = box_around(points);
    return one;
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
        result.unchecked.push_back({.id = a.id(), .name = a.name + " and " + b.name, .reason = "These two could not be compared."});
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
    std::vector<const PlacedBody *> bodies;
    for (const auto &one : parts->bodies) {
        if (one.reference && !what.references)
            continue;
        if (!one.trouble.empty())
            result.unchecked.push_back({.id = one.id(), .name = one.name, .reason = one.trouble});
        else if (kernel::solid_count(one.solid->shape) == 0)
            result.unchecked.push_back({.id = one.id(), .name = one.name, .reason = "It is only a surface, so it has no volume to share."});
        else
            bodies.push_back(&one);
    }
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
