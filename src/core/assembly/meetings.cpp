#include "core/assembly/meetings.h"

#include "core/assembly/instances.h"
#include "core/kernel/motion.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace assembly {
namespace {

/** A picture of an overlap has no more triangles than this. */
constexpr std::size_t MOST_TRIANGLES = 3000;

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

} // namespace

std::string why_meant(const Meeting &meeting, const std::vector<Meant> &reasons) {
    for (const auto &one : reasons)
        if (std::ranges::all_of(meeting.pieces, [&](const Piece &piece) {
                return !one.depth || (piece.thickness <= *one.depth * 1.02 + TOUCHING && !(one.round && piece.flat));
            }))
            return one.why;
    return {};
}

double apart(const Box &a, const Box &b) {
    const auto way = [](double low_a, double high_a, double low_b, double high_b) { return std::max({0.0, low_a - high_b, low_b - high_a}); };
    return std::hypot(way(a.low.x, a.high.x, b.low.x, b.high.x), way(a.low.y, a.high.y, b.low.y, b.high.y), way(a.low.z, a.high.z, b.low.z, b.high.z));
}

Vec3 between(const Box &a, const Box &b) {
    const auto side = [](double low_a, double high_a, double low_b, double high_b) { return (std::max(low_a, low_b) + std::min(high_a, high_b)) / 2; };
    return {side(a.low.x, a.high.x, b.low.x, b.high.x), side(a.low.y, a.high.y, b.low.y, b.high.y), side(a.low.z, a.high.z, b.low.z, b.high.z)};
}

const Meeting &Meetings::of(const PlacedBody &a, const PlacedBody &b) {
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

std::vector<const PlacedBody *> comparable(const PlacedParts &parts, bool references, std::vector<Unchecked> &unchecked) {
    std::vector<const PlacedBody *> bodies;
    for (const auto &one : parts.bodies) {
        if (one.reference && !references)
            continue;
        if (!one.trouble.empty())
            unchecked.push_back({.id = one.id(), .name = one.name, .reason = one.trouble});
        else if (kernel::solid_count(one.solid->shape) == 0)
            unchecked.push_back({.id = one.id(), .name = one.name, .reason = "It is only a surface, so it has no volume to share."});
        else
            bodies.push_back(&one);
    }
    return bodies;
}

Unchecked not_compared(const PlacedBody &a, const PlacedBody &b) { return {.id = a.id(), .name = a.name + " and " + b.name, .reason = "These two could not be compared."}; }

} // namespace assembly
