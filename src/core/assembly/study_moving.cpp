#include "core/assembly/study_moving.h"

#include "core/assembly/instances.h"
#include "core/assembly/meetings.h"
#include "core/eval/evaluator.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <numbers>
#include <string_view>
#include <utility>
#include <vector>

namespace assembly {
namespace {

using kernel::Motion;

/** How far a motion turns, in radians; exact for small turns too. */
double turn_of(const Motion &motion) {
    double all = 0;
    for (std::size_t i = 0; i < 9; ++i) {
        const double by = motion.turn[i] - (i % 4 == 0 ? 1 : 0);
        all += by * by;
    }
    return 2 * std::asin(std::min(1.0, std::sqrt(all / 8)));
}

/** A part of the way between two places: along the screw that leads from one to the other, as joints move parts. */
Motion part_way(const Motion &from, const Motion &to, double share) {
    if (share <= 0)
        return from;
    if (share >= 1)
        return to;
    const auto step = kernel::then(back(from), to);
    const double angle = turn_of(step);
    if (angle < 1e-9)
        return kernel::then(from, kernel::shifted(add({}, step.shift, share)));
    const auto &t = step.turn;
    const auto axis = unit({t[7] - t[5], t[2] - t[6], t[3] - t[1]});
    const double along = dot(step.shift, axis);
    const auto beside_axis = add(step.shift, axis, -along);
    const auto origin = add(add({}, beside_axis, 0.5), cross(axis, beside_axis), 0.5 / std::tan(angle / 2));
    return kernel::then(kernel::then(from, kernel::turned({origin, axis}, angle * share * 180 / std::numbers::pi)), kernel::shifted(add({}, axis, along * share)));
}

double distance(const Vec3 &a, const Vec3 &b) { return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z); }

Box box_at(const Box &box, const Motion &at) {
    std::vector<Vec3> all;
    for (const auto &corner : corners(box))
        all.push_back(kernel::applied(at, corner));
    return box_around(all);
}

} // namespace

std::array<Vec3, 8> corners(const Box &box) {
    std::array<Vec3, 8> all;
    for (std::size_t i = 0; i < 8; ++i)
        all[i] = {(i & 1U) != 0 ? box.high.x : box.low.x, (i & 2U) != 0 ? box.high.y : box.low.y, (i & 4U) != 0 ? box.high.z : box.low.z};
    return all;
}

MovingBodies::MovingBodies(const core::Model &model, const StudyRun &run, const std::vector<const PlacedBody *> &bodies) : run_(run) {
    std::map<const kernel::Mesh *, Box> boxes;
    for (const auto *body : bodies) {
        const auto [found, is_new] = boxes.try_emplace(body->mesh.get());
        if (is_new) {
            std::vector<Vec3> points;
            for (const auto &point : body->mesh->points)
                points.push_back(point.position);
            found->second = box_around(points);
        }
        Body one{.body = body, .box = found->second, .chain = {}};
        for (std::string_view rest = body->path; !rest.empty();) {
            const auto cut = rest.rfind('/');
            const auto id = cut == std::string_view::npos ? rest : rest.substr(cut + 1);
            const auto moved = std::ranges::find(run.moved, id);
            if (moved != run.moved.end())
                one.chain.push_back({.moved = static_cast<std::size_t>(moved - run.moved.begin()), .at = {}});
            else
                one.chain.push_back({.moved = {}, .at = motion_of(find(model, id)->at)});
            rest = cut == std::string_view::npos ? std::string_view{} : rest.substr(0, cut);
        }
        bodies_.push_back(std::move(one));
    }
}

double MovingBodies::time(const Instant &when) const {
    const double from = run_.times[when.moment];
    return when.share <= 0 ? from : from + (run_.times[when.moment + 1] - from) * when.share;
}

Motion MovingBodies::instance_at(std::size_t moved, const Instant &when) const {
    const auto &from = run_.places[when.moment][moved];
    return when.share <= 0 ? from : part_way(from, run_.places[when.moment + 1][moved], when.share);
}

Motion MovingBodies::at(std::size_t body, const Instant &when) const {
    Motion all;
    for (const auto &one : bodies_[body].chain)
        all = kernel::then(all, one.moved ? instance_at(*one.moved, when) : one.at);
    return all;
}

Box MovingBodies::swept(std::size_t body, std::size_t first, std::size_t last) const {
    auto all = box_at(box(body), at(body, {first, 0}));
    if (std::ranges::none_of(bodies_[body].chain, [](const auto &one) { return one.moved.has_value(); }))
        return all;
    auto before = at(body, {first, 0});
    double farthest = 0;
    for (std::size_t i = first + 1; i <= last; ++i) {
        const auto now = at(body, {i, 0});
        for (const auto &corner : corners(box(body)))
            farthest = std::max(farthest, distance(kernel::applied(before, corner), kernel::applied(now, corner)));
        all = around(all, box_at(box(body), now));
        before = now;
    }
    // On an arc a point leaves the straight line between two moments by less than half of its way.
    const double room = farthest / 2;
    return {add(all.low, {room, room, room}, -1), add(all.high, {room, room, room})};
}

bool MovingBodies::move_against(std::size_t a, std::size_t b, std::size_t first, std::size_t last) const {
    const auto moves = [&](std::size_t i) { return std::ranges::any_of(bodies_[i].chain, [](const auto &one) { return one.moved.has_value(); }); };
    if (!moves(a) && !moves(b))
        return false;
    const auto stand = [&](std::size_t moment) { return kernel::then(at(b, {moment, 0}), back(at(a, {moment, 0}))); };
    const auto apart_from = back(stand(first));
    for (auto i = first + 1; i <= last; ++i) {
        const auto by = kernel::then(apart_from, stand(i));
        if (turn_of(by) > 1e-8 || std::sqrt(dot(by.shift, by.shift)) > 1e-6)
            return true;
    }
    return false;
}

MovingBodies::Movement MovingBodies::between(std::size_t a, std::size_t b, std::size_t moment, double from, double to) const {
    // In short pieces, so that a point that goes there and back counts twice. A point of a box that goes farthest is a corner.
    constexpr int PIECES = 4;
    const auto of_a = corners(box(a)), of_b = corners(box(b));
    std::array<Vec3, 8> last_a{}, last_b{};
    std::array<double, 8> way_a{}, way_b{};
    Movement all;
    Motion before;
    for (int i = 0; i <= PIECES; ++i) {
        const Instant when{moment, from + (to - from) * i / PIECES};
        const auto rest = kernel::then(at(b, when), back(at(a, when))), other = back(rest);
        for (std::size_t k = 0; k < 8; ++k) {
            const auto now_a = kernel::applied(other, of_a[k]), now_b = kernel::applied(rest, of_b[k]);
            if (i > 0) {
                way_a[k] += distance(now_a, last_a[k]);
                way_b[k] += distance(now_b, last_b[k]);
            }
            last_a[k] = now_a;
            last_b[k] = now_b;
        }
        if (i > 0)
            all.turn += turn_of(kernel::then(back(before), rest)) * 180 / std::numbers::pi;
        before = rest;
    }
    constexpr double ROOM = 1.1; // for what the pieces leave out of an arc
    all.way = ROOM * std::min(std::ranges::max(way_a), std::ranges::max(way_b));
    return all;
}

double MovingBodies::least_gap(std::size_t a, std::size_t b, const Instant &when) const {
    const auto rest = kernel::then(at(b, when), back(at(a, when)));
    const double boxes = std::max(apart(box(a), box_at(box(b), rest)), apart(box_at(box(a), back(rest)), box(b)));
    return std::max(0.0, boxes - 2 * eval::SCREEN_CHORD); // the box of a round part goes round its triangles, which lie a little inside it
}

} // namespace assembly
