#include "core/drawing/hatching.h"

#include "core/drawing/ring.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

using kernel::Point2;

/** Cut faces nearer than this touch (mm of the model); the points of a round loop are up to 0.02 mm beside it. */
constexpr double TOUCHING = 0.05;

/** How the lines of a body run: which way, and how far they are shifted. */
struct Way {
    double angle = 45;
    double shift = 0;
};
/** A third body that touches both a 45 and a 135 degree one has its lines between theirs. */
constexpr std::array<Way, 4> WAYS{{{45, 0}, {135, 0}, {45, HATCH_PITCH / 2}, {135, HATCH_PITCH / 2}}};

double away_from(const Point2 &point, const Point2 &from, const Point2 &to) {
    const double x = to.x - from.x, y = to.y - from.y, size = x * x + y * y;
    const double share = size > 0 ? std::clamp(((point.x - from.x) * x + (point.y - from.y) * y) / size, 0.0, 1.0) : 0;
    return std::hypot(point.x - from.x - x * share, point.y - from.y - y * share);
}

/** Whether a corner of one lies on the outline of the other. */
bool reaches(const CutFace &one, const CutFace &other) {
    for (const auto &loop : one.loops)
        for (const auto &point : loop)
            for (const auto &around : other.loops)
                for (std::size_t i = 0; i < around.size(); ++i)
                    if (away_from(point, around[i], around[(i + 1) % around.size()]) <= TOUCHING)
                        return true;
    return false;
}

std::vector<Way> ways_of(const std::vector<CutFace> &cuts) {
    std::vector<std::size_t> chosen;
    std::vector<Way> ways;
    for (std::size_t i = 0; i < cuts.size(); ++i) {
        std::array<bool, WAYS.size()> taken{};
        for (std::size_t j = 0; j < i; ++j)
            if (reaches(cuts[i], cuts[j]) || reaches(cuts[j], cuts[i]))
                taken[chosen[j]] = true;
        const auto free = std::find(taken.begin(), taken.end(), false);
        chosen.push_back(free == taken.end() ? 0 : static_cast<std::size_t>(free - taken.begin()));
        ways.push_back(WAYS[chosen.back()]);
    }
    return ways;
}

} // namespace

std::vector<Hatch> hatching_of(const std::vector<CutFace> &cuts, const OnPaper &paper, const std::optional<Ring> &ring) {
    std::vector<Hatch> hatches;
    const auto ways = ways_of(cuts);
    for (std::size_t i = 0; i < cuts.size(); ++i) {
        const double angle = ways[i].angle * std::numbers::pi / 180;
        const Point2 along{std::cos(angle), std::sin(angle)}, across{-along.y, along.x};
        // The loops on paper from the middle of the view, along the lines and across them, so that the pattern moves with the view.
        std::vector<std::vector<Point2>> loops;
        double low = 1e300, high = -1e300;
        for (const auto &loop : cuts[i].loops) {
            auto &turned = loops.emplace_back();
            for (const auto &point : loop) {
                const auto p = paper.at(point);
                const Point2 from{p.x - paper.x, p.y - paper.y};
                turned.push_back({from.x * along.x + from.y * along.y, from.x * across.x + from.y * across.y - ways[i].shift});
                low = std::min(low, turned.back().y);
                high = std::max(high, turned.back().y);
            }
        }
        Hatch hatch{.body = cuts[i].body, .angle = ways[i].angle, .strokes = {}};
        for (double k = std::ceil(low / HATCH_PITCH); k * HATCH_PITCH < high; ++k) {
            const double y = k * HATCH_PITCH;
            std::vector<double> crossings; // every second piece between them is solid
            for (const auto &loop : loops)
                for (std::size_t j = 0; j < loop.size(); ++j) {
                    const auto &a = loop[j], &b = loop[(j + 1) % loop.size()];
                    if ((a.y <= y) != (b.y <= y))
                        crossings.push_back(a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y));
                }
            std::sort(crossings.begin(), crossings.end());
            const auto at = [&](double x) {
                const double up = y + ways[i].shift;
                return Point2{paper.x + along.x * x + across.x * up, paper.y + along.y * x + across.y * up};
            };
            for (std::size_t j = 0; j + 1 < crossings.size(); j += 2) {
                std::optional stroke{std::pair{at(crossings[j]), at(crossings[j + 1])}};
                if (ring)
                    stroke = within(stroke->first, stroke->second, {.centre = paper.at(ring->centre), .radius = ring->radius * paper.scale});
                if (stroke && std::hypot(stroke->second.x - stroke->first.x, stroke->second.y - stroke->first.y) > 0.01)
                    hatch.strokes.push_back(*stroke);
            }
        }
        hatches.push_back(std::move(hatch));
    }
    return hatches;
}

} // namespace core::drawing
