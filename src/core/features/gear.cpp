#include "core/features/gear.h"

#include "core/features/fits.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <numbers>
#include <string>
#include <variant>
#include <vector>

namespace features::gear {
namespace {

using kernel::Arc;
using kernel::Bezier;
using kernel::Curve;
using kernel::Point2;
using std::numbers::pi;

/** How far a curve of the outline may be from the true one, in mm: on the side that carries, and at the foot, which touches nothing. */
constexpr double CLOSE = 0.004, CLOSE_AT_FOOT = 0.01;

double radians(double degrees) { return degrees * pi / 180; }

/** The angle between the start of an involute and its point at a pressure angle. */
double involute(double angle) { return std::tan(angle) - angle; }

Point2 polar(double radius, double angle) { return {radius * std::cos(angle), radius * std::sin(angle)}; }
Point2 turned(const Point2 &point, double angle) {
    const double c = std::cos(angle), s = std::sin(angle);
    return {c * point.x - s * point.y, s * point.x + c * point.y};
}
double way(const Point2 &a, const Point2 &b) { return std::hypot(a.x - b.x, a.y - b.y); }

/** The round corner of the rack: how deep its middle lies below the pitch line, how far from the middle of the rack's tooth, and its radius. */
struct Corner {
    double deep = 0, aside = 0, radius = 0;
};

Corner corner_of(const Teeth &teeth) {
    const double m = teeth.module, a = radians(teeth.angle), depth = 1.25 * m;
    const double half = pi * m / 4 + teeth.backlash / 4;
    // As round as leaves the side straight for one module below the pitch line, and leaves a little of the flat tip.
    const double wanted = 0.25 * m / (1 - std::sin(a));
    const double room = (half - depth * std::tan(a) - 0.02 * m) / (1 / std::cos(a) - std::tan(a));
    const double radius = std::min(wanted, room), deep = depth - radius;
    return {deep, half - deep * std::tan(a) - radius / std::cos(a), radius};
}

/** One side of a tooth: the side that lies counter-clockwise of the middle of the tooth on the x axis. */
class Side {
  public:
    explicit Side(const Teeth &teeth) : teeth_(teeth), corner_(corner_of(teeth)) {
        const double a = radians(teeth.angle);
        start_ = (pi / 2 - teeth.backlash / (2 * teeth.module)) / teeth.count + involute(a);
        last_ = corner_.deep / std::tan(a);
        const double straight = corner_.deep + corner_.radius * std::sin(a); // how deep the straight side of the rack goes
        undercut_ = straight > pitch_radius(teeth) * std::sin(a) * std::sin(a);
        if (undercut_)
            last_ = crossing();
        first_roll_ = roll_at(std::hypot(foot(last_).x, foot(last_).y));
        last_roll_ = roll_at(tip_radius(teeth));
    }

    bool undercut() const { return undercut_; }
    double first_roll() const { return first_roll_; }
    double last_roll() const { return last_roll_; }
    double last() const { return last_; }

    double half_at(double radius) const {
        const double roll = roll_at(radius);
        return start_ - (roll - std::atan(roll));
    }
    /** A point of the true curve by its roll, the tangent of the pressure angle there. */
    Point2 flank(double roll) const { return polar(base_radius(teeth_) * std::sqrt(1 + roll * roll), start_ - (roll - std::atan(roll))); }
    /** The way of the true curve there, outwards, of length 1. */
    Point2 flank_way(double roll) const {
        const double angle = start_ - roll;
        return {std::cos(angle), std::sin(angle)};
    }
    /** A point of the foot: what the corner leaves when its middle stands `along` beside the pitch point; 0 at the bottom. */
    Point2 foot(double along) const {
        const double pitch = pitch_radius(teeth_), reach = std::hypot(along, corner_.deep);
        const double x = along + corner_.radius * along / reach, y = pitch - corner_.deep - corner_.radius * corner_.deep / reach;
        const double from_gap = std::atan2(x, y) - (along - corner_.aside) / pitch;
        return polar(std::hypot(x, y), pi / teeth_.count - from_gap);
    }

    double roll_at(double radius) const {
        const double by = radius / base_radius(teeth_);
        return std::sqrt(std::max(0.0, by * by - 1));
    }

  private:
    /** Between two places of the corner, the last one before `is_past` holds: it must hold from there on. */
    static double last_before(double low, double high, const std::function<bool(double)> &is_past) {
        for (int i = 0; i < 60; ++i) {
            const double middle = (low + high) / 2;
            (is_past(middle) ? high : low) = middle;
        }
        return high;
    }
    /** Where the foot of an undercut tooth meets the true curve, which begins at the base circle. */
    double crossing() const {
        const auto radius_at = [&](double along) { return std::hypot(foot(along).x, foot(along).y); };
        const double whole = corner_.deep / std::tan(radians(teeth_.angle));
        const double base = last_before(0, whole, [&](double along) { return radius_at(along) >= base_radius(teeth_); });
        return last_before(base, whole, [&](double along) {
            const auto point = foot(along);
            return std::atan2(point.y, point.x) >= half_at(radius_at(along));
        });
    }

    Teeth teeth_;
    Corner corner_;
    double start_ = 0, last_ = 0, first_roll_ = 0, last_roll_ = 0;
    bool undercut_ = false;
};

/** The curve from the first to the last of these points, with these ways of length 1 there, that comes nearest to those between. */
Bezier through(const std::vector<Point2> &points, const Point2 &from_way, const Point2 &to_way) {
    const auto &from = points.front(), &to = points.back();
    std::vector<double> places{0}; // of each point along the curve, 0 to 1
    for (std::size_t i = 1; i < points.size(); ++i)
        places.push_back(places.back() + way(points[i - 1], points[i]));
    const double length = places.back();
    for (auto &place : places)
        place /= length;
    double first = length / 3, second = length / 3; // how far the two poles between lie from the ends
    Bezier curve;
    for (int round = 0; round < 6; ++round) {
        double aa = 0, ab = 0, bb = 0, ac = 0, bc = 0;
        for (std::size_t i = 1; i + 1 < points.size(); ++i) {
            const double t = places[i], u = 1 - t, one = 3 * u * u * t, two = 3 * u * t * t;
            const double start = u * u * u + one, end = two + t * t * t;
            const Point2 left{points[i].x - start * from.x - end * to.x, points[i].y - start * from.y - end * to.y};
            aa += one * one;
            ab -= one * two * (from_way.x * to_way.x + from_way.y * to_way.y);
            bb += two * two;
            ac += one * (left.x * from_way.x + left.y * from_way.y);
            bc -= two * (left.x * to_way.x + left.y * to_way.y);
        }
        const double whole = aa * bb - ab * ab;
        if (whole > 1e-9 * aa * bb) {
            const double a = (ac * bb - bc * ab) / whole, b = (bc * aa - ac * ab) / whole;
            if (a > 0 && b > 0 && a < length && b < length) {
                first = a;
                second = b;
            }
        }
        curve = {{from, {from.x + from_way.x * first, from.y + from_way.y * first}, {to.x - to_way.x * second, to.y - to_way.y * second}, to}};
        for (std::size_t i = 1; i + 1 < points.size(); ++i) { // the place that is nearest to each point now
            const auto at = kernel::point_on(curve, places[i]);
            constexpr double STEP = 1e-4;
            const auto before = kernel::point_on(curve, places[i] - STEP), after = kernel::point_on(curve, places[i] + STEP);
            const double x = (after.x - before.x) / (2 * STEP), y = (after.y - before.y) / (2 * STEP);
            places[i] = std::clamp(places[i] + ((points[i].x - at.x) * x + (points[i].y - at.y) * y) / std::max(x * x + y * y, 1e-30), 0.001, 0.999);
        }
    }
    return curve;
}

/** How far a curve is from the line through points of the true one. */
double off(const Bezier &curve, const std::vector<Point2> &points) {
    double worst = 0;
    for (int k = 1; k < 16; ++k) {
        const auto point = kernel::point_on(curve, k / 16.0);
        double nearest = way(point, points.front());
        for (std::size_t i = 1; i < points.size(); ++i) {
            const auto &a = points[i - 1], &b = points[i];
            const double x = b.x - a.x, y = b.y - a.y;
            const double along = std::clamp(((point.x - a.x) * x + (point.y - a.y) * y) / std::max(x * x + y * y, 1e-30), 0.0, 1.0);
            nearest = std::min(nearest, way(point, {a.x + along * x, a.y + along * y}));
        }
        worst = std::max(worst, nearest);
    }
    return worst;
}

/** The circle of an arc: its middle and its radius. */
kernel::Circle circle_of(const Arc &arc) {
    const double ax = arc.through.x - arc.from.x, ay = arc.through.y - arc.from.y, bx = arc.to.x - arc.from.x, by = arc.to.y - arc.from.y;
    const double twice = 2 * (ax * by - ay * bx), a = ax * ax + ay * ay, b = bx * bx + by * by;
    const Point2 aside{(by * a - ay * b) / twice, (ax * b - bx * a) / twice};
    return {{arc.from.x + aside.x, arc.from.y + aside.y}, std::hypot(aside.x, aside.y)};
}

/** The arc from a point, which it leaves this `way` of length 1, to another. */
Arc arc_from(const Point2 &from, const Point2 &heading, const Point2 &to) {
    const double x = to.x - from.x, y = to.y - from.y, length = std::hypot(x, y);
    const double sine = (x * heading.y - y * heading.x) / length, cosine = (x * heading.x + y * heading.y) / length;
    const double high = sine / (1 + cosine) / 2; // of the arc over the line between its ends, as a part of that line
    return {from, {(from.x + to.x) / 2 - y * high, (from.y + to.y) / 2 + x * high}, to};
}

/** Two arcs that go over into each other, from the first to the last of these points, with these ways of length 1 there. */
std::array<Arc, 2> two_arcs(const std::vector<Point2> &points, const Point2 &from_way, const Point2 &to_way) {
    const auto &from = points.front(), &to = points.back();
    const double x = to.x - from.x, y = to.y - from.y;
    const double along = x * (from_way.x + to_way.x) + y * (from_way.y + to_way.y);
    const double bend = 2 * (1 - from_way.x * to_way.x - from_way.y * to_way.y), square = x * x + y * y;
    // How far the place where they meet lies from each end along its way; written so that it holds for hardly bent curves too.
    const double reach = square / (along + std::sqrt(along * along + bend * square));
    const Point2 before{from.x + reach * from_way.x, from.y + reach * from_way.y}, after{to.x - reach * to_way.x, to.y - reach * to_way.y};
    const Point2 middle{(before.x + after.x) / 2, (before.y + after.y) / 2};
    const double length = way(before, after);
    return {arc_from(from, from_way, middle), arc_from(middle, {(after.x - before.x) / length, (after.y - before.y) / length}, to)};
}

/** How far these points are from the arc of the two that is beside them. */
double off(const std::array<Arc, 2> &arcs, const std::vector<Point2> &points) {
    const std::array circles{circle_of(arcs[0]), circle_of(arcs[1])};
    const auto &meeting = arcs[0].to;
    double worst = 0;
    for (const auto &point : points) {
        const auto &circle = circles[way(point, points.front()) < way(meeting, points.front()) ? 0 : 1];
        worst = std::max(worst, std::abs(way(point, circle.centre) - circle.radius));
    }
    return worst;
}

/** Curves along `at` from one value to another, as few as stay so `close` to it. `way_at` has length 1. */
template <typename Make>
auto curves(double from, double to, double close, const std::function<Point2(double)> &at, const std::function<Point2(double)> &way_at, const Make &make) {
    constexpr int MOST = 8, LOOKS = 32;
    std::vector<decltype(make({}, {}, {}))> made;
    for (int count = 1; count <= MOST; ++count) {
        made.clear();
        double worst = 0;
        for (int i = 0; i < count; ++i) {
            const auto value = [&](int look) { return from + (to - from) * (i + static_cast<double>(look) / LOOKS) / count; };
            std::vector<Point2> points;
            for (int look = 0; look <= LOOKS; ++look)
                points.push_back(at(value(look)));
            made.push_back(make(points, way_at(value(0)), way_at(value(LOOKS))));
            worst = std::max(worst, off(made.back(), points));
        }
        if (worst < close)
            break;
    }
    return made;
}

/** The side of a tooth from the bottom of the gap to the tip. The foot is of arcs: its small round would be drawn with hundreds of triangles
 * as a free curve, and with a few as arcs. */
kernel::Outline side_curves(const Teeth &teeth) {
    const Side side(teeth);
    const auto foot = [&](double along) { return side.foot(along); };
    const auto foot_way = [&](double along) {
        // The last piece of a foot that goes over into the true curve has its way.
        if (!side.undercut() && along >= side.last())
            return side.flank_way(side.first_roll());
        const double step = side.last() * 1e-5;
        const auto a = side.foot(along - step), b = side.foot(along + step);
        const double length = way(a, b);
        return Point2{(b.x - a.x) / length, (b.y - a.y) / length};
    };
    kernel::Outline all;
    for (const auto &[one, other] : curves(0, side.last(), CLOSE_AT_FOOT, foot, foot_way, two_arcs)) {
        all.push_back(one);
        all.push_back(other);
    }
    const auto flank = curves(
        side.first_roll(), side.last_roll(), CLOSE, [&](double roll) { return side.flank(roll); }, [&](double roll) { return side.flank_way(roll); }, through);
    all.insert(all.end(), flank.begin(), flank.end());
    return all;
}

/** Does the same to every point that makes a curve of the side. */
template <typename Do> Curve each_point(const Curve &curve, const Do &change) {
    if (const auto *arc = std::get_if<Arc>(&curve))
        return Arc{change(arc->from), change(arc->through), change(arc->to)};
    Bezier result = std::get<Bezier>(curve);
    for (auto &pole : result.poles)
        pole = change(pole);
    return result;
}
Point2 start_of(const Curve &curve) {
    const auto *arc = std::get_if<Arc>(&curve);
    return arc ? arc->from : std::get<Bezier>(curve).poles.front();
}
Point2 end_of(const Curve &curve) {
    const auto *arc = std::get_if<Arc>(&curve);
    return arc ? arc->to : std::get<Bezier>(curve).poles.back();
}
Curve starting_at(Curve curve, const Point2 &start) {
    if (auto *arc = std::get_if<Arc>(&curve))
        arc->from = start;
    else
        std::get<Bezier>(curve).poles.front() = start;
    return curve;
}

/** The same curve about another tooth; `other_side` gives the side that lies clockwise of its middle. */
Curve placed(const Curve &curve, double angle, bool other_side) {
    return each_point(curve, [&](const Point2 &point) { return turned({point.x, other_side ? -point.y : point.y}, angle); });
}
Curve backwards(const Curve &curve) {
    if (const auto *arc = std::get_if<Arc>(&curve))
        return Arc{arc->to, arc->through, arc->from};
    Bezier result = std::get<Bezier>(curve);
    std::ranges::reverse(result.poles);
    return result;
}

} // namespace

double pitch_radius(const Teeth &teeth) { return teeth.module * teeth.count / 2; }
double tip_radius(const Teeth &teeth) { return pitch_radius(teeth) + teeth.module; }
double root_radius(const Teeth &teeth) { return pitch_radius(teeth) - 1.25 * teeth.module; }
double base_radius(const Teeth &teeth) { return pitch_radius(teeth) * std::cos(radians(teeth.angle)); }
double form_radius(const Teeth &teeth) {
    const Side side(teeth);
    return base_radius(teeth) * std::sqrt(1 + side.first_roll() * side.first_roll());
}
double half_angle(const Teeth &teeth, double radius) { return Side(teeth).half_at(radius); }
double tip_width(const Teeth &teeth) { return 2 * tip_radius(teeth) * half_angle(teeth, tip_radius(teeth)); }
bool is_undercut(const Teeth &teeth) { return Side(teeth).undercut(); }

std::string problem_of(const Teeth &teeth) {
    const auto from_to = [](double low, double high, const char *unit) { return " from " + number_text(low) + " to " + number_text(high) + unit; };
    if (!(teeth.module >= LEAST_MODULE && teeth.module <= MOST_MODULE))
        return "The module can be" + from_to(LEAST_MODULE, MOST_MODULE, " mm.");
    if (!(teeth.angle >= LEAST_ANGLE && teeth.angle <= MOST_ANGLE))
        return "The pressure angle can be" + from_to(LEAST_ANGLE, MOST_ANGLE, "°.");
    if (teeth.count < LEAST_TEETH || teeth.count > MOST_TEETH)
        return "A gear can have" + from_to(LEAST_TEETH, MOST_TEETH, " teeth.");
    if (!(teeth.backlash >= 0 && teeth.backlash <= teeth.module / 2))
        return "The backlash can be" + from_to(0, teeth.module / 2, " mm for this tooth size.");
    return {};
}

kernel::Outline outline(const Teeth &teeth) {
    const auto side = side_curves(teeth);
    const double pitch = 2 * pi / teeth.count, tip = tip_radius(teeth), root = root_radius(teeth);
    kernel::Outline all;
    Point2 last; // where the piece before ends, to the last digit
    const auto add = [&](const Curve &curve) {
        all.push_back(all.empty() ? curve : starting_at(curve, last));
        last = end_of(curve);
    };
    const auto start = start_of(placed(side.front(), 0, true));
    for (int tooth = 0; tooth < teeth.count; ++tooth) {
        const double angle = pitch * tooth;
        for (const auto &curve : side)
            add(placed(curve, angle, true));
        const auto over = end_of(placed(side.back(), angle, false));
        all.push_back(Arc{last, polar(tip, angle), over});
        last = over;
        for (auto curve = side.rbegin(); curve != side.rend(); ++curve)
            add(backwards(placed(*curve, angle, false)));
        const auto next = tooth + 1 == teeth.count ? start : start_of(placed(side.front(), angle + pitch, true));
        all.push_back(Arc{last, polar(root, angle + pitch / 2), next});
        last = next;
    }
    return all;
}

std::vector<Point2> tooth_points(const Teeth &teeth, double room) {
    std::vector<Point2> half; // from the middle of the gap to the tip, on the side counter-clockwise of the middle
    const auto arc = [&](double radius, double from, double to, bool with_end, const Point2 &centre = {}) {
        const auto parts = std::max(1, static_cast<int>(std::ceil(std::abs(to - from) / (2 * std::acos(std::max(0.0, 1 - room / radius))))));
        for (int i = 0; i < parts + (with_end ? 1 : 0); ++i) {
            const auto point = polar(radius, from + (to - from) * i / parts);
            half.push_back({centre.x + point.x, centre.y + point.y});
        }
    };
    const auto side = side_curves(teeth);
    const auto first = start_of(side.front());
    arc(root_radius(teeth), pi / teeth.count, std::atan2(first.y, first.x), false);
    for (const auto &curve : side) {
        if (const auto *round = std::get_if<Arc>(&curve)) {
            const auto [centre, radius] = circle_of(*round);
            const auto towards = [&centre](const Point2 &point) { return std::atan2(point.y - centre.y, point.x - centre.x); };
            const double from = towards(round->from);
            arc(radius, from, from + std::remainder(towards(round->to) - from, 2 * pi), false, centre); // it turns by less than half a circle
            continue;
        }
        const auto &free = std::get<Bezier>(curve);
        const auto &p = free.poles;
        const double bend = std::max(std::hypot(p[0].x - 2 * p[1].x + p[2].x, p[0].y - 2 * p[1].y + p[2].y),
                                     std::hypot(p[1].x - 2 * p[2].x + p[3].x, p[1].y - 2 * p[2].y + p[3].y));
        const int parts = std::max(1, static_cast<int>(std::ceil(std::sqrt(0.75 * bend / room)))); // the usual bound for a cubic
        for (int i = 0; i < parts; ++i)
            half.push_back(kernel::point_on(free, static_cast<double>(i) / parts));
    }
    const auto tip = end_of(side.back());
    arc(tip_radius(teeth), std::atan2(tip.y, tip.x), 0, true);
    std::vector<Point2> all;
    for (const auto &point : half)
        all.push_back({point.x, -point.y});
    for (auto point = half.rbegin() + 1; point != half.rend(); ++point)
        all.push_back(*point);
    return all;
}

double contact_ratio(const Teeth &one, const Teeth &other, double distance) {
    const double base = base_radius(one), other_base = base_radius(other);
    if (distance <= base + other_base)
        return 0;
    const double slope = std::sqrt(distance * distance / ((base + other_base) * (base + other_base)) - 1); // the tangent of the working angle
    const auto along = [](double radius, double its_base) { return std::sqrt(std::max(0.0, radius * radius - its_base * its_base)); };
    // Along the line of contact, from the pitch point to where each tip, or the foot of the other gear, ends it.
    const auto reach = [&](const Teeth &tip, double tip_base, const Teeth &foot, double foot_base) {
        return std::min(along(tip_radius(tip), tip_base) - tip_base * slope, foot_base * slope - along(form_radius(foot), foot_base));
    };
    const double length = reach(one, base, other, other_base) + reach(other, other_base, one, base);
    return std::max(0.0, length / (pi * one.module * std::cos(radians(one.angle))));
}

kernel::Outline bore(double diameter, double flat) {
    const double radius = diameter / 2, away = flat - radius;
    if (!(flat > 0) || away >= radius)
        return {kernel::Circle{{0, 0}, radius}};
    const double half = std::sqrt(std::max(0.0, radius * radius - away * away));
    const Point2 low{away, -half}, high{away, half};
    return {kernel::Line{low, high}, kernel::Arc{high, {-radius, 0}, low}};
}

} // namespace features::gear
