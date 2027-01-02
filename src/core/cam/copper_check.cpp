#include "core/cam/copper_check.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;

/** How far apart the places are that are looked at along a move, in mm. */
constexpr double STEP = 0.02;

/** Things that are found again by where they are. */
template <typename Kept> class Squares {
  public:
    explicit Squares(double side) : side_(side) {}

    void add(Point low, Point high, const Kept &one) {
        for (auto y = place(low.y); y <= place(high.y); ++y)
            for (auto x = place(low.x); x <= place(high.x); ++x)
                all_[key(x, y)].push_back(one);
    }
    const std::vector<Kept> &at(Point p) const {
        static const std::vector<Kept> none;
        const auto found = all_.find(key(place(p.x), place(p.y)));
        return found == all_.end() ? none : found->second;
    }

  private:
    std::int64_t place(double value) const { return static_cast<std::int64_t>(std::floor(value / side_)); }
    static std::uint64_t key(std::int64_t x, std::int64_t y) { return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x)) << 32U) | static_cast<std::uint32_t>(y); }

    double side_;
    std::unordered_map<std::uint64_t, std::vector<Kept>> all_;
};

struct Edge {
    Point from, to;
    double radius = 0;
};

double away(const Edge &edge, Point p) {
    const auto way = edge.to - edge.from;
    const double length = cutting::dot(way, way);
    const double along = length > 0 ? std::clamp(cutting::dot(p - edge.from, way) / length, 0.0, 1.0) : 0;
    return cutting::apart(edge.from + way * along, p) - edge.radius;
}

/** The copper of a side, for asking how far many points are from it. */
class Outside {
  public:
    Outside(const Copper &copper, double reach) : copper_(copper), edges_(SIDE), reach_(reach) {
        for (const auto &shape : copper)
            for (const auto &line : shape.lines)
                for (std::size_t i = 0; i < line.size(); ++i) {
                    if (i + 1 == line.size() && !shape.area && line.size() > 1)
                        continue;
                    add({line[i], line[(i + 1) % line.size()], shape.radius});
                }
    }

    /** At most the reach that was asked for; below 0 on an edge that is as wide as a trace, but not inside of an area. */
    double from(Point p) const {
        double least = reach_;
        for (const auto &edge : edges_.at(p))
            least = std::min(least, away(edge, p));
        return least;
    }
    bool in_area(Point p) const {
        return std::ranges::any_of(copper_, [&](const CopperShape &shape) { return shape.area && distance_to(shape, p) < 0; });
    }

  private:
    static constexpr double SIDE = 1;

    /** A long edge goes into the squares piece by piece, or a slanted one would fill a whole field of them. */
    void add(const Edge &edge) {
        const int pieces = std::max(1, static_cast<int>(std::ceil(cutting::apart(edge.from, edge.to) / SIDE)));
        for (int i = 0; i < pieces; ++i) {
            const auto one = edge.from + (edge.to - edge.from) * (static_cast<double>(i) / pieces), other = edge.from + (edge.to - edge.from) * (static_cast<double>(i + 1) / pieces);
            const double grown = edge.radius + reach_;
            edges_.add({std::min(one.x, other.x) - grown, std::min(one.y, other.y) - grown}, {std::max(one.x, other.x) + grown, std::max(one.y, other.y) + grown}, {one, other, edge.radius});
        }
    }

    const Copper &copper_;
    Squares<Edge> edges_;
    double reach_;
};

/** The places along a line or an arc, none farther than STEP from the next. */
template <typename Each> void walk(Point from, Point to, double sweep, Point centre, const Each &each) {
    const auto arm = from - centre;
    const double length = sweep == 0 ? cutting::apart(from, to) : std::abs(sweep) * cutting::size(arm);
    const int pieces = std::max(1, static_cast<int>(std::ceil(length / STEP)));
    for (int i = 0; i <= pieces; ++i) {
        const double part = static_cast<double>(i) / pieces;
        if (sweep == 0)
            each(from + (to - from) * part, part);
        else
            each(centre + Point{arm.x * std::cos(sweep * part) - arm.y * std::sin(sweep * part), arm.x * std::sin(sweep * part) + arm.y * std::cos(sweep * part)}, part);
    }
}

} // namespace

// trace: R-CAM-035.C5, R-CAM-035.V1
void check_copper(Simulation &result, const Program &program, std::size_t setup) {
    const auto &planned = program.setups[setup];
    const Lying lying(planned.frame);
    const auto in_model = [&](Point p, double z) {
        const auto plan = lying.plan(p);
        const double height = lying.height(z);
        return kernel::Vec3{plan.x, plan.y, lying.side() == Face::top ? height : -height};
    };
    for (std::size_t i = 0; i < planned.operations.size(); ++i) {
        const auto &operation = planned.operations[i];
        const auto &wanted = operation.path.wanted;
        if (wanted.empty() || wanted.front().kind != Wanted::Kind::strip || !wanted.front().copper)
            continue;
        const auto &first = wanted.front();
        const BitShape bit(operation.bit);
        const Outside copper(*first.copper, first.radius + 2 * STEP);
        // How wide the bit is at the surface when its tip is at a height.
        const auto half = [&](double z) { return bit.slope() > 0 ? std::min(bit.radius(), bit.tip() + (first.surface - z) / bit.slope()) : bit.radius(); };
        Squares<Point> cut(2 * STEP); // wider than the steps that look for a place, or rounding on the edge of a square can skip one
        const Step *last = nullptr;
        bool was_down = false;
        const double gives = operation.path.level ? LEVEL_GIVES + 1e-6 : COPPER_GIVES;
        for (const auto &step : result.steps) {
            if (step.setup != setup || step.operation != i)
                continue;
            last = &step;
            double worst = 0;
            Point worst_at;
            bool deep = false;
            walk(step.from, step.move.to, step.move.sweep, step.move.centre, [&](Point p, double part) {
                // trace: R-CAM-037.V1
                // Over the copper where it was measured, and not only at the ends of a move: between them the height may bend.
                const double z = step.from_z + (step.move.z - step.from_z) * part - (operation.path.level ? operation.path.level->at(p) : 0);
                if (z >= first.surface - 1e-6) {
                    was_down = false;
                    return;
                }
                deep = deep || z < first.z - gives;
                double into = half(z) - copper.from(p);
                if (!was_down && copper.in_area(p))
                    into = 2 * half(z);
                was_down = true;
                if (into > worst) {
                    worst = into;
                    worst_at = p;
                }
                if (z <= first.z + (operation.path.level ? LEVEL_GIVES : 1e-6))
                    cut.add(p, p, p);
            });
            if (worst > COPPER_GIVES + 1e-6 || deep) {
                const auto at = in_model(deep ? step.move.to : worst_at, first.surface);
                add_place(result.findings, {.kind = Trouble::gouge, .setup = setup, .operation = i, .move = step.number, .moment = step.end, .at = at, .around = {at, at}, .size = deep ? first.z - std::min(step.from_z, step.move.z) : worst, .what = deep ? "" : INTO_COPPER});
            }
        }
        if (!last)
            continue;
        for (const auto &one : wanted)
            for (const auto &ring : one.rings)
                for (const auto &piece : ring)
                    walk(piece.from, piece.to, piece.sweep, piece.centre, [&](Point p, double) {
                        for (const double x : {-STEP, 0.0, STEP})
                            for (const double y : {-STEP, 0.0, STEP})
                                if (std::ranges::any_of(cut.at({p.x + x, p.y + y}), [&](Point other) { return cutting::apart(other, p) <= STEP; }))
                                    return;
                        const auto at = in_model(p, one.surface);
                        add_place(result.findings, {.kind = Trouble::uncut, .setup = setup, .operation = i, .move = last->number, .moment = last->end, .at = at, .around = {at, at}, .size = one.surface - one.z});
                    });
    }
}

} // namespace core::cam
