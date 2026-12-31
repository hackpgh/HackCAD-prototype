#include "core/features/belt_loop.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <variant>
#include <vector>

namespace features::belt {
namespace {

constexpr double TURN = 2 * std::numbers::pi;
/** Angles that differ by less are the same. */
constexpr double SAME = 1e-9;

double apart(const Point &a, const Point &b) { return std::hypot(b.x - a.x, b.y - a.y); }

Point on(const Wheel &wheel, double angle) { return {wheel.at.x + wheel.radius * std::cos(angle), wheel.at.y + wheel.radius * std::sin(angle)}; }

/** The angle at which the belt from one wheel to the next touches both. */
double touches(const Wheel &from, const Wheel &to) {
    const double way = std::atan2(to.at.y - from.at.y, to.at.x - from.at.x);
    return way - std::acos((from.radius - to.radius) / apart(from.at, to.at));
}

double within_turn(double angle) {
    angle = std::fmod(angle, TURN);
    if (angle < -SAME)
        angle += TURN;
    return std::max(angle, 0.0);
}

/** The belt goes over from one wheel to another at an angle, which grows on the way round. */
struct Change {
    std::size_t from = 0, to = 0;
    double angle = 0;
};

/** Goes once round the outside of the wheels, counter-clockwise. A wide wheel between two others is passed twice. */
std::vector<Change> once_round(const std::vector<Wheel> &wheels) {
    const auto lowest = std::ranges::min_element(wheels, {}, [](const Wheel &one) { return one.at.y - one.radius; });
    auto here = static_cast<std::size_t>(lowest - wheels.begin());
    double angle = -TURN / 4;
    const double end = angle + TURN;
    std::vector<Change> changes;
    while (changes.size() < 4 * wheels.size()) {
        Change next{here, here, end + TURN};
        for (std::size_t to = 0; to < wheels.size(); ++to) {
            if (to == here)
                continue;
            const double at = angle + within_turn(touches(wheels[here], wheels[to]) - angle);
            const bool nearer = next.to == here || apart(wheels[here].at, wheels[to].at) < apart(wheels[here].at, wheels[next.to].at);
            if (at < next.angle - SAME || (at < next.angle + SAME && nearer))
                next = {here, to, at};
        }
        if (next.angle >= end)
            break;
        changes.push_back(next);
        here = next.to;
        angle = next.angle;
    }
    return changes;
}

} // namespace

double pitch_radius(double teeth, double pitch) { return teeth * pitch / TURN; }

double Run::length() const { return apart(start, end); }

std::variant<Loop, Fault> loop_round(const std::vector<Wheel> &wheels) {
    if (wheels.size() < 2)
        return Fault{};
    for (std::size_t i = 0; i < wheels.size(); ++i)
        for (std::size_t k = 0; k < i; ++k)
            if (apart(wheels[i].at, wheels[k].at) <= wheels[i].radius + wheels[k].radius)
                return Fault{Fault::Kind::overlap, k, i};
    auto changes = once_round(wheels);
    for (std::size_t i = 0; i < wheels.size(); ++i)
        if (std::ranges::find(changes, i, &Change::from) == changes.end())
            return Fault{Fault::Kind::inside, i, i};
    std::ranges::rotate(changes, std::ranges::find(changes, std::size_t{0}, &Change::from));
    Loop loop;
    for (std::size_t i = 0; i < changes.size(); ++i) {
        const auto &change = changes[i];
        const auto &wheel = wheels[change.from];
        const double from = changes[(i + changes.size() - 1) % changes.size()].angle, wrap = within_turn(change.angle - from);
        loop.arcs.push_back({change.from, from, wrap});
        loop.runs.push_back({on(wheel, change.angle), on(wheels[change.to], change.angle)});
        loop.length += wheel.radius * wrap + loop.runs.back().length();
    }
    return loop;
}

double teeth_in_contact(const Arc &arc, double teeth) { return teeth * arc.wrap / TURN; }

std::optional<double> move_for(const std::vector<Wheel> &wheels, std::size_t moved, double length, double most) {
    if (moved == 0 || moved >= wheels.size())
        return std::nullopt;
    const auto &from = wheels.front().at, &at = wheels[moved].at;
    const double distance = apart(from, at);
    if (distance <= 0)
        return std::nullopt;
    const auto length_at = [&](double move) -> std::optional<double> {
        auto now = wheels;
        now[moved].at = {at.x + (at.x - from.x) / distance * move, at.y + (at.y - from.y) / distance * move};
        const auto loop = loop_round(now);
        const auto *its = std::get_if<Loop>(&loop);
        return its ? std::optional(its->length) : std::nullopt;
    };
    const auto here = length_at(0);
    if (!here)
        return std::nullopt;
    // A loop gets longer as the wheel goes away, by at most 2 mm for each mm. So this end is not reached before `length` is.
    const double way = length > *here ? 1 : -1;
    double low = 0, high = 0;
    for (double step = std::max(std::abs(length - *here) / 2, 1e-6); high < most; step *= 2) {
        high = std::min(high + step, most);
        const auto there = length_at(way * high);
        if (!there) { // the wheels meet before: look nearer
            most = high;
            for (int i = 0; i < 60 && !length_at(way * most); ++i)
                most = (low + most) / 2;
            high = most;
        }
        if (const auto last = length_at(way * high); last && (*last - length) * way >= 0)
            break;
        if (high >= most)
            return std::abs(*here - length) < 1e-9 ? std::optional(0.0) : std::nullopt;
        low = high;
    }
    for (int i = 0; i < 80; ++i) {
        const double middle = (low + high) / 2;
        const auto there = length_at(way * middle);
        ((there && (*there - length) * way >= 0) ? high : low) = middle;
    }
    return way * (low + high) / 2;
}

std::optional<Stock> nearest(const std::vector<Wheel> &wheels, std::size_t moved, const std::vector<double> &stock) {
    std::optional<Stock> best;
    for (const double length : stock)
        if (const auto move = move_for(wheels, moved, length, length); move && (!best || std::abs(*move) < std::abs(best->move) - 1e-9))
            best = {length, *move};
    return best;
}

} // namespace features::belt
