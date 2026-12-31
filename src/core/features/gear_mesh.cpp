#include "core/features/gear_mesh.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <map>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace features::gear {
namespace {

using kernel::Point2;
using std::numbers::pi;

constexpr double ROOM = 0.002;   // mm: how far the points may be from the outline
constexpr int STEPS = 20;        // for each tooth (C5)
constexpr int BESIDE = 3;        // teeth on each side of the nearest: at 14.5 degrees not three pairs carry at a time

/** Some teeth of a gear beside its middle, as one line of points, and how wide a tooth is at each radius. */
class ToothRow {
  public:
    explicit ToothRow(const Teeth &teeth) : pitch_(2 * pi / teeth.count), tooth_(tooth_points(teeth, ROOM)) {
        for (std::size_t i = tooth_.size() / 2 + 1; i-- > 0;) { // from the tip back into the gap before the tooth
            const double radius = std::hypot(tooth_[i].x, tooth_[i].y), half = std::abs(std::atan2(tooth_[i].y, tooth_[i].x));
            if (widths_.empty() || radius < widths_.back().first)
                widths_.emplace_back(radius, half);
        }
        std::ranges::reverse(widths_);
    }

    /** The points of the teeth that are nearest to an angle, about the middle of the gear, with its first tooth at `turn`. */
    std::vector<Point2> near_to(double angle, double turn) const {
        const double nearest = std::round((angle - turn) / pitch_);
        std::vector<Point2> all;
        for (int k = -BESIDE; k <= BESIDE; ++k) {
            const double at = turn + (nearest + k) * pitch_, c = std::cos(at), s = std::sin(at);
            for (const auto &point : tooth_)
                all.push_back({c * point.x - s * point.y, s * point.x + c * point.y});
        }
        return all;
    }

    bool holds(const Point2 &point, double turn) const {
        const double radius = std::hypot(point.x, point.y);
        if (radius >= widths_.back().first)
            return false;
        if (radius <= widths_.front().first)
            return true;
        const auto above = std::ranges::upper_bound(widths_, radius, {}, &std::pair<double, double>::first);
        const auto below = above - 1;
        const double part = (radius - below->first) / (above->first - below->first);
        const double half = below->second + part * (above->second - below->second);
        return std::abs(std::remainder(std::atan2(point.y, point.x) - turn, pitch_)) < half;
    }

  private:
    double pitch_;
    std::vector<Point2> tooth_;
    std::vector<std::pair<double, double>> widths_; ///< Radius and half the angle of the tooth there, from the root out.
};

double distance_to(const Point2 &point, const std::vector<Point2> &line) {
    double least = std::numeric_limits<double>::max();
    for (std::size_t i = 1; i < line.size(); ++i) {
        const auto &a = line[i - 1], &b = line[i];
        const double x = b.x - a.x, y = b.y - a.y, px = point.x - a.x, py = point.y - a.y;
        const double along = std::clamp((px * x + py * y) / std::max(x * x + y * y, 1e-30), 0.0, 1.0);
        const double dx = px - along * x, dy = py - along * y;
        least = std::min(least, dx * dx + dy * dy);
    }
    return std::sqrt(least);
}

/** How deep the teeth go into each other at one position, and how far they are apart where they are nearest. */
std::pair<double, double> look(const ToothRow &pinion, const ToothRow &gear, const Standing &standing, double pinion_turn, double gear_turn) {
    const double toward = standing.direction * pi / 180;
    const Point2 middle{standing.distance * std::cos(toward), standing.distance * std::sin(toward)};
    auto lesser = pinion.near_to(toward + pi, pinion_turn);
    const auto large = gear.near_to(toward, gear_turn);
    double deep = 0, apart = std::numeric_limits<double>::max();
    for (auto &point : lesser) {
        const bool inside = gear.holds({point.x + middle.x, point.y + middle.y}, gear_turn);
        point = {point.x + middle.x, point.y + middle.y};
        const double off = distance_to(point, large);
        if (inside)
            deep = std::max(deep, off);
        apart = std::min(apart, inside ? 0 : off);
    }
    for (const auto &point : large) {
        const bool inside = pinion.holds({point.x - middle.x, point.y - middle.y}, pinion_turn);
        const double off = distance_to(point, lesser);
        if (inside)
            deep = std::max(deep, off);
        apart = std::min(apart, inside ? 0 : off);
    }
    return {deep, apart};
}

} // namespace

std::optional<Mesh> check(const Standing &standing, const std::function<bool()> &stop) {
    const ToothRow pinion(standing.pinion), gear(standing.gear);
    // The teeth of a gear are alike: a position that differs from one before by whole teeth is that one.
    std::map<std::pair<long long, long long>, std::pair<double, double>> seen;
    const auto part_of = [](double turn, int teeth) {
        const double part = turn * teeth / 360;
        return std::llround((part - std::floor(part)) * 1e7) % 10'000'000;
    };
    Mesh mesh;
    // Past the end of the teeth the steps are those of the gear that turns more teeth by.
    const double finer = std::max(1.0, std::abs(standing.per_turn) * standing.pinion.count / standing.gear.count);
    const int steps = static_cast<int>(std::ceil(STEPS * finer)) * standing.gear.count;
    for (int i = 0; i < steps; ++i) {
        const double angle = 360.0 * i / steps, gear_turn = standing.gear_turn + angle, pinion_turn = standing.pinion_turn + angle * standing.per_turn;
        const auto [found, is_new] = seen.try_emplace({part_of(pinion_turn, standing.pinion.count), part_of(gear_turn, standing.gear.count)});
        if (is_new) {
            if (stop())
                return std::nullopt;
            found->second = look(pinion, gear, standing, pinion_turn * pi / 180, gear_turn * pi / 180);
        }
        const auto [deep, apart] = found->second;
        if (deep > OVERLAP && !mesh.overlap)
            mesh.overlap = Place{angle, deep};
        if (apart > standing.gear.backlash + LOOSE && !mesh.apart)
            mesh.apart = Place{angle, apart};
        mesh.deepest = std::max(mesh.deepest, deep);
        mesh.widest = std::max(mesh.widest, apart);
        ++mesh.looked;
    }
    return mesh;
}

} // namespace features::gear
