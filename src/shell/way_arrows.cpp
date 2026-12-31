#include "way_arrows.h"

#include <cmath>
#include <numbers>
#include <utility>
#include <vector>

namespace way_arrows {

using render::Vec3;

namespace {

/** Half of a straight arrow, the radius of a bent one and the length of a head, in pixels. */
constexpr double REACH = 60, RADIUS = 28, HEAD = 9;

} // namespace

void addSlide(render::Lines &lines, const render::Placement &at, const Vec3 &along, const Vec3 &beside, Scale scale) {
    const auto tip = along * (REACH * scale.pixel);
    lines.push_back({at.point(tip * -1), at.point(tip)});
    for (const double side : {1.0, -1.0})
        lines.push_back({at.point(tip * side + (along * -side + beside * 0.6) * (HEAD * scale.pixel)), at.point(tip * side),
                         at.point(tip * side + (along * -side - beside * 0.6) * (HEAD * scale.pixel))});
}

void addTurn(render::Lines &lines, const render::Placement &at, const Vec3 &x, const Vec3 &y, Scale scale) {
    std::vector<Vec3> arc;
    for (int step = 0; step <= 27; ++step) { // three quarters of a circle
        const double angle = step * std::numbers::pi / 18;
        arc.push_back(at.point((x * std::cos(angle) + y * std::sin(angle)) * (RADIUS * scale.pixel)));
    }
    lines.push_back(std::move(arc));
    const auto end = y * (-RADIUS * scale.pixel);
    for (const double side : {1.0, -1.0})
        lines.push_back({at.point(end), at.point(end + (x * -1.0 + y * (0.6 * side)) * (HEAD * scale.pixel))});
}

} // namespace way_arrows
