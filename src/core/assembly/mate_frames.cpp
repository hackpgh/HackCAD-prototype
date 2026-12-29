#include "core/assembly/mate_frames.h"

#include "core/assembly/mates.h"
#include "core/json.h"
#include "core/kernel/face.h"
#include "core/kernel/measure.h"
#include "core/kernel/motion.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace assembly {
namespace {

using kernel::Form;
using kernel::Part;
using kernel::Vec3;
using solver::Type;

double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

At at_point(const Vec3 &point) {
    auto at = HERE;
    at[9] = point.x;
    at[10] = point.y;
    at[11] = point.z;
    return at;
}

/** `top`, `front` and so on for a direction that runs along one of the axes of the part; else nothing. */
std::string side_of(const Vec3 &way) {
    constexpr double ALONG = 0.999;
    constexpr std::array<std::pair<const char *, Vec3>, 6> SIDES{{{"top ", {0, 0, 1}}, {"bottom ", {0, 0, -1}}, {"front ", {0, -1, 0}},
                                                                 {"back ", {0, 1, 0}}, {"left ", {-1, 0, 0}}, {"right ", {1, 0, 0}}}};
    for (const auto &[name, side] : SIDES)
        if (dot(way, side) > ALONG)
            return name;
    return "flat ";
}

} // namespace

std::optional<Part> part_named(std::string_view on) {
    for (const auto part : {Part::face, Part::edge, Part::corner})
        if (on == naming::name(part))
            return part;
    return std::nullopt;
}

std::optional<Found> found_on(const core::attach::Body &body, Part kind, std::uint32_t number) {
    const auto looks = kernel::looks(body.shape(), kind, {number});
    const auto size = kernel::size_of(body.shape(), kind, number);
    if (!looks || !size || looks->empty())
        return std::nullopt;
    const auto &its = looks->front();
    const auto on_line = [](const Vec3 &point, const Vec3 &way) { // where a line comes closest to the origin of the part
        const auto along = dot(point, way);
        return Vec3{point.x - along * way.x, point.y - along * way.y, point.z - along * way.z};
    };
    if (its.form == Form::point)
        return Found{.sort = Sort::point, .frame = at_point(its.centre), .words = "corner"};
    if (its.form == Form::sphere && size->centre)
        return Found{.sort = Sort::point, .frame = at_point(*size->centre), .words = "round face"};
    if (!its.direction)
        return std::nullopt;
    const auto way = *its.direction;
    if (its.form == Form::flat) {
        const auto high = dot(its.centre, way);
        return Found{.sort = Sort::plane, .frame = frame_of({high * way.x, high * way.y, high * way.z}, way, kernel::level_axis(way)), .words = side_of(way) + "face"};
    }
    const auto up = kernel::pointing_up(way);
    if (its.form == Form::line)
        return Found{.sort = Sort::line, .frame = frame_of(on_line(its.centre, up), up, kernel::level_axis(up)), .words = "straight edge"};
    if (its.form == Form::circle && size->centre)
        return Found{.sort = Sort::line, .frame = frame_of(*size->centre, up, kernel::level_axis(up)), .centred = true, .words = "round edge"};
    if (its.form == Form::cylinder && size->centre)
        return Found{.sort = Sort::line, .frame = frame_of(on_line(*size->centre, up), up, kernel::level_axis(up)), .words = "round face"};
    return std::nullopt;
}

At frame_of(const Vec3 &origin, const Vec3 &z, Vec3 x) {
    const auto share = dot(x, z);
    x = {x.x - share * z.x, x.y - share * z.y, x.z - share * z.z};
    auto length = std::sqrt(dot(x, x));
    if (length < 1e-6) {
        x = kernel::level_axis(z);
        length = 1;
    }
    x = {x.x / length, x.y / length, x.z / length};
    const Vec3 y{z.y * x.z - z.z * x.y, z.z * x.x - z.x * x.z, z.x * x.y - z.y * x.x};
    return {x.x, y.x, z.x, x.y, y.y, z.y, x.z, y.z, z.z, origin.x, origin.y, origin.z};
}

std::optional<Found> suited(Type type, Found found) {
    if (type == Type::ball && found.sort == Sort::line && found.centred) {
        found.sort = Sort::point;
        found.frame = at_point({found.frame[9], found.frame[10], found.frame[11]});
    }
    const auto sort = found.sort;
    const bool fits = type == Type::fastened || (type == Type::slider && (sort == Sort::line || sort == Sort::plane)) ||
                      ((type == Type::revolute || type == Type::cylindrical) && sort == Sort::line) || (type == Type::planar && sort == Sort::plane) ||
                      (type == Type::ball && sort == Sort::point);
    return fits ? std::optional(std::move(found)) : std::nullopt;
}

std::string needs(Type type) {
    switch (type) {
    case Type::slider:
        return "a straight edge, a flat face or something round";
    case Type::revolute:
    case Type::cylindrical:
        return "something round, such as a hole or a shaft, or a straight edge";
    case Type::planar:
        return "a flat face";
    case Type::ball:
        return "a ball, a round edge or a corner";
    case Type::fastened:
        break;
    }
    return "a face, an edge or a corner";
}

void read_again(const core::Model &model, const core::attach::Bodies &bodies, const std::string &source, End &end) {
    const auto kind = part_named(end.on);
    if (!kind)
        return;
    using State = naming::Outcome::State;
    const auto *part = core::attach::part_of(model, end.name.feature);
    const auto body = part && part->id == source ? bodies(end.name.feature) : nullptr;
    const auto outcome = body ? body->find(*kind, end.name, end.sort == Sort::plane ? naming::Takes::plane : naming::Takes::one) : naming::Outcome{};
    auto found = outcome.state == State::found ? found_on(*body, *kind, outcome.numbers.front()) : std::nullopt;
    if (found && end.sort == Sort::point)
        found = suited(Type::ball, std::move(*found));
    if (!found || found->sort != end.sort) {
        end.state = naming::name(outcome.state == State::likely ? State::likely : State::lost);
        return;
    }
    end.state.clear();
    end.name.seen = body->looks(*kind, outcome.numbers, end.name.path);
    // Turned as before as far as it can be, so that nothing jumps.
    const auto &was = end.frame, &now = found->frame;
    Vec3 z{now[2], now[5], now[8]};
    if (end.sort == Sort::line && dot(z, {was[2], was[5], was[8]}) < 0)
        z = {-z.x, -z.y, -z.z};
    const auto next = end.sort == Sort::point ? now : frame_of({now[9], now[10], now[11]}, z, {was[0], was[3], was[6]});
    if (!std::ranges::equal(next, was, [](double a, double b) { return std::abs(a - b) < 1e-9; })) // so that reading it twice changes nothing
        end.frame = next;
}

std::vector<std::shared_ptr<const Mate>> read_all_again(const core::Model &model) {
    const auto bodies = core::attach::bodies_of(model);
    auto all = model.mates;
    for (auto &mate : all) {
        auto now = *mate;
        for (auto *end : {&now.still, &now.moving})
            if (const auto there = end->on == "part" ? std::nullopt : reached(model, now.parent, end->place))
                read_again(model, bodies, there->instance->source, *end);
        if (json::write(to_json(now)) != json::write(to_json(*mate)))
            mate = std::make_shared<const Mate>(std::move(now));
    }
    return all;
}

} // namespace assembly
