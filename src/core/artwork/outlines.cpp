#include "core/artwork/outlines.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <numbers>
#include <numeric>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace core::artwork {

using kernel::Arc;
using kernel::Bezier;
using kernel::Circle;
using kernel::Curve;
using kernel::Line;
using kernel::Outline;
using kernel::Point2;

namespace {

constexpr double PI = std::numbers::pi;

template <typename... Cases> struct Either : Cases... {
    using Cases::operator()...;
};

/** The part of a turn of a quarter or less as an exact free curve. */
Bezier as_bezier(const Turn &turn) {
    const double half = turn.by / 2, weight = std::cos(half);
    const Point2 from = turn.at(0), to = turn.at(1);
    const double middle = turn.from + half, out = turn.radius / weight;
    const Point2 corner{turn.centre.x + out * std::cos(middle), turn.centre.y + out * std::sin(middle)};
    // The weighted curve of three poles, raised to four.
    const double inner = (1 + 2 * weight) / 3;
    const auto pole = [&](const Point2 &end) {
        return Point2{(end.x + 2 * weight * corner.x) / (3 * inner), (end.y + 2 * weight * corner.y) / (3 * inner)};
    };
    return {{from, pole(from), pole(to), to}, {1, inner, inner, 1}};
}

/** Twice the area between a piece and 0,0. */
double swept(const Curve &curve) {
    const auto cross = [](const Point2 &a, const Point2 &b) { return a.x * b.y - a.y * b.x; };
    const auto round = [&](const Turn &turn) {
        const Point2 from = turn.at(0), to = turn.at(1);
        return cross(from, to) + turn.radius * turn.radius * (turn.by - std::sin(turn.by));
    };
    return std::visit(Either{[&](const Line &line) { return cross(line.from, line.to); },
                             [&](const Arc &arc) {
                                 const auto turn = turn_of(arc);
                                 return turn ? round(*turn) : cross(arc.from, arc.to);
                             },
                             [&](const Circle &circle) { return 2 * PI * circle.radius * circle.radius; },
                             [&](const Bezier &free) {
                                 const auto &p = free.poles;
                                 if (free.weights == std::array<double, 4>{1, 1, 1, 1})
                                     return 0.3 * (2 * cross(p[0], p[1]) + cross(p[1], p[2]) + 2 * cross(p[2], p[3]) + cross(p[0], p[2]) +
                                                   cross(p[1], p[3])) + 0.1 * cross(p[0], p[3]);
                                 constexpr int STEPS = 256;
                                 double sum = 0;
                                 for (int i = 0; i < STEPS; ++i)
                                     sum += cross(kernel::point_on(free, double(i) / STEPS), kernel::point_on(free, double(i + 1) / STEPS));
                                 return sum;
                             }},
                      curve);
}

} // namespace

Point2 Turn::at(double along) const {
    const double angle = from + by * along;
    return {centre.x + radius * std::cos(angle), centre.y + radius * std::sin(angle)};
}

std::optional<Turn> turn_of(const Arc &arc) {
    const double ax = arc.through.x - arc.from.x, ay = arc.through.y - arc.from.y, bx = arc.to.x - arc.from.x, by = arc.to.y - arc.from.y;
    const double cross = 2 * (ax * by - ay * bx), a = ax * ax + ay * ay, b = bx * bx + by * by;
    if (std::abs(cross) <= 1e-12 * (a + b))
        return std::nullopt;
    const Point2 off{(by * a - ay * b) / cross, (ax * b - bx * a) / cross};
    Turn turn{{arc.from.x + off.x, arc.from.y + off.y}, std::hypot(off.x, off.y), std::atan2(-off.y, -off.x), 0};
    const auto angle = [&](const Point2 &point) {
        const double more = std::atan2(point.y - turn.centre.y, point.x - turn.centre.x) - turn.from;
        return more < 0 ? more + 2 * PI : more;
    };
    const double to = angle(arc.to);
    turn.by = angle(arc.through) < to ? to : to - 2 * PI;
    return turn;
}

Turn turn_of(const Circle &circle) { return {circle.centre, circle.radius, 0, 2 * PI}; }

Curve as_curve(const Turn &turn) {
    if (std::abs(turn.by) >= 2 * PI - 1e-9)
        return Circle{turn.centre, turn.radius};
    return Arc{turn.at(0), turn.at(0.5), turn.at(1)};
}

Point2 start_of(const Curve &curve) {
    return std::visit(Either{[](const Circle &circle) { return Point2{circle.centre.x + circle.radius, circle.centre.y}; },
                             [](const Bezier &free) { return free.poles[0]; }, [](const auto &piece) { return piece.from; }},
                      curve);
}

Point2 end_of(const Curve &curve) {
    return std::visit(Either{[&](const Circle &) { return start_of(curve); }, [](const Bezier &free) { return free.poles[3]; },
                             [](const auto &piece) { return piece.to; }},
                      curve);
}

Curve reversed(const Curve &curve) {
    return std::visit(Either{[](const Line &line) -> Curve { return Line{line.to, line.from}; },
                             [](const Arc &arc) -> Curve { return Arc{arc.to, arc.through, arc.from}; },
                             [](const Circle &circle) -> Curve { return circle; },
                             [](Bezier free) -> Curve {
                                 std::ranges::reverse(free.poles);
                                 std::ranges::reverse(free.weights);
                                 return free;
                             }},
                      curve);
}

Outline reversed(const Outline &outline) {
    Outline back;
    back.reserve(outline.size());
    for (auto piece = outline.rbegin(); piece != outline.rend(); ++piece)
        back.push_back(reversed(*piece));
    return back;
}

Move Move::after(const Move &first) const {
    return {a * first.a + c * first.b,     b * first.a + d * first.b,     a * first.c + c * first.d,
            b * first.c + d * first.d, a * first.e + c * first.f + e, b * first.e + d * first.f + f};
}

bool Move::keeps_circles() const {
    const double size = std::abs(a) + std::abs(b) + std::abs(c) + std::abs(d);
    return (std::abs(a - d) + std::abs(b + c) <= 1e-9 * size) || (std::abs(a + d) + std::abs(b - c) <= 1e-9 * size);
}

double Move::scale() const { return std::sqrt(std::abs(a * d - b * c)); }

Move turned(double degrees, Point2 to) {
    // Quarter turns are exact, so that artwork stays on its lines.
    const double quarters = degrees / 90;
    double cos = std::cos(degrees * PI / 180), sin = std::sin(degrees * PI / 180);
    if (std::round(quarters) == quarters)
        cos = std::round(cos), sin = std::round(sin);
    return {cos, sin, -sin, cos, to.x, to.y};
}

void add_moved(Outline &to, const Curve &curve, const Move &move) {
    const auto as_pieces = [&](const Turn &turn) {
        const double quarters = std::ceil(std::abs(turn.by) / (PI / 2) - 1e-9);
        const int count = quarters > 1 && quarters <= 4 ? static_cast<int>(quarters) : 1; // 1 also when it is not a number
        for (int i = 0; i < count; ++i) {
            auto piece = as_bezier({turn.centre, turn.radius, turn.from + turn.by * i / count, turn.by / count});
            for (auto &pole : piece.poles)
                pole = move.of(pole);
            // The next one starts exactly where this one ends.
            if (i > 0)
                piece.poles[0] = std::get<Bezier>(to.back()).poles[3];
            to.push_back(piece);
        }
    };
    std::visit(Either{[&](const Line &line) { to.push_back(Line{move.of(line.from), move.of(line.to)}); },
                      [&](const Arc &arc) {
                          const auto turn = turn_of(arc);
                          if (!turn)
                              to.push_back(Line{move.of(arc.from), move.of(arc.to)});
                          else if (move.keeps_circles())
                              to.push_back(Arc{move.of(arc.from), move.of(arc.through), move.of(arc.to)});
                          else
                              as_pieces(*turn);
                      },
                      [&](const Circle &circle) {
                          if (move.keeps_circles())
                              to.push_back(Circle{move.of(circle.centre), circle.radius * move.scale()});
                          else {
                              const auto first = to.size();
                              as_pieces(turn_of(circle));
                              std::get<Bezier>(to.back()).poles[3] = std::get<Bezier>(to[first]).poles[0];
                          }
                      },
                      [&](Bezier free) {
                          for (auto &pole : free.poles)
                              pole = move.of(pole);
                          to.push_back(free);
                      }},
               curve);
}

Outline moved(const Outline &outline, const Move &move) {
    Outline to;
    to.reserve(outline.size());
    for (const auto &curve : outline)
        add_moved(to, curve, move);
    return to;
}

Shapes moved(const Shapes &shapes, const Move &move) {
    Shapes to;
    to.reserve(shapes.size());
    for (const auto &shape : shapes) {
        auto &added = to.emplace_back(kernel::Profile{moved(shape.outer, move), {}, {}});
        for (const auto &hole : shape.holes)
            added.holes.push_back(moved(hole, move));
    }
    return to;
}

void Box::add(const Point2 &point) {
    low = {std::min(low.x, point.x), std::min(low.y, point.y)};
    high = {std::max(high.x, point.x), std::max(high.y, point.y)};
}

void Box::add(const Box &other) {
    if (!other.empty())
        add(other.low), add(other.high);
}

Point2 point_on(const Curve &curve, double along) {
    return std::visit(Either{[&](const Line &line) {
                                 return Point2{std::lerp(line.from.x, line.to.x, along), std::lerp(line.from.y, line.to.y, along)};
                             },
                             [&](const Arc &arc) {
                                 const auto turn = turn_of(arc);
                                 return turn ? turn->at(along) : point_on(Line{arc.from, arc.to}, along);
                             },
                             [&](const Circle &circle) { return turn_of(circle).at(along); },
                             [&](const Bezier &free) { return kernel::point_on(free, along); }},
                      curve);
}

Box box_of(const Curve &curve) {
    Box box;
    box.add(start_of(curve));
    box.add(end_of(curve));
    const auto round = [&](const Turn &turn) {
        for (int quarter = -8; quarter <= 8; ++quarter) {
            const double along = (quarter * PI / 2 - turn.from) / turn.by;
            if (along > 0 && along < 1)
                box.add(turn.at(along));
        }
    };
    if (const auto *arc = std::get_if<Arc>(&curve)) {
        if (const auto turn = turn_of(*arc))
            round(*turn);
    } else if (const auto *circle = std::get_if<Circle>(&curve)) {
        box.add(Point2{circle->centre.x - circle->radius, circle->centre.y - circle->radius});
        box.add(Point2{circle->centre.x + circle->radius, circle->centre.y + circle->radius});
    } else if (const auto *free = std::get_if<Bezier>(&curve)) {
        // The turning points of x and y lie where the derivative changes sign; between two samples they are found by halving.
        constexpr int SAMPLES = 24;
        for (const auto axis : {&Point2::x, &Point2::y}) {
            const auto slope = [&](double t) { return kernel::point_on(*free, t + 1e-6).*axis - kernel::point_on(*free, t - 1e-6).*axis; };
            for (int i = 0; i < SAMPLES; ++i) {
                double from = double(i) / SAMPLES, to = double(i + 1) / SAMPLES;
                const bool rises = slope(from) > 0;
                if (rises == (slope(to) > 0))
                    continue;
                for (int step = 0; step < 40; ++step)
                    ((slope((from + to) / 2) > 0) == rises ? from : to) = (from + to) / 2;
                box.add(kernel::point_on(*free, from));
            }
        }
    }
    return box;
}

Box box_of(const Outline &outline) {
    Box box;
    for (const auto &curve : outline)
        box.add(box_of(curve));
    return box;
}

Box box_of(const Shapes &shapes) {
    Box box;
    for (const auto &shape : shapes)
        box.add(box_of(shape.outer));
    return box;
}

std::vector<Point2> points_of(const Outline &outline, int per_curve) {
    std::vector<Point2> points;
    for (const auto &curve : outline) {
        const int count = std::holds_alternative<Line>(curve) ? 1 : std::holds_alternative<Circle>(curve) ? 4 * per_curve : per_curve;
        for (int i = 0; i < count; ++i)
            points.push_back(point_on(curve, double(i) / count));
    }
    return points;
}

double area_of(const Outline &outline) {
    double twice = 0;
    for (const auto &curve : outline)
        twice += swept(curve);
    return twice / 2;
}

double area_of(const Shapes &shapes) {
    double area = 0;
    for (const auto &shape : shapes) {
        area += std::abs(area_of(shape.outer));
        for (const auto &hole : shape.holes)
            area -= std::abs(area_of(hole));
    }
    return area;
}

int turns_round(const std::vector<Point2> &ring, const Point2 &point) {
    int turns = 0;
    for (std::size_t i = 0; i < ring.size(); ++i) {
        const auto &a = ring[i], &b = ring[(i + 1) % ring.size()];
        if ((a.y <= point.y) == (b.y <= point.y))
            continue;
        const double side = (b.x - a.x) * (point.y - a.y) - (point.x - a.x) * (b.y - a.y);
        if (b.y > a.y && side > 0)
            ++turns;
        else if (b.y < a.y && side < 0)
            --turns;
    }
    return turns;
}

Shapes grouped(std::vector<Outline> outlines, Inside inside) {
    struct Ring {
        std::vector<Point2> points;
        Box box;
        double area = 0;
        int direction = 1;
        int around = 0; ///< How often what holds it runs round it.
        std::optional<std::size_t> shape;
    };
    std::vector<Ring> rings(outlines.size());
    for (std::size_t i = 0; i < rings.size(); ++i) {
        auto &ring = rings[i];
        ring.points = points_of(outlines[i], 12);
        ring.box = box_of(outlines[i]);
        const double area = area_of(outlines[i]);
        ring.area = std::abs(area);
        ring.direction = area < 0 ? -1 : 1;
    }
    // From the largest to the smallest: what holds an outline comes before it.
    std::vector<std::size_t> order(rings.size());
    std::iota(order.begin(), order.end(), 0);
    std::ranges::stable_sort(order, std::ranges::greater{}, [&](std::size_t i) { return rings[i].area; });
    const auto filled = [&](int turns) { return inside == Inside::any_direction ? turns != 0 : turns % 2 != 0; };
    Shapes shapes;
    for (std::size_t at = 0; at < order.size(); ++at) {
        const auto i = order[at];
        auto &ring = rings[i];
        if (ring.points.empty())
            continue;
        std::optional<std::size_t> holder; // the smallest outer edge it lies in
        for (std::size_t before = 0; before < at; ++before) {
            const auto &other = rings[order[before]];
            if (ring.box.low.x < other.box.low.x || ring.box.high.x > other.box.high.x || ring.box.low.y < other.box.low.y || ring.box.high.y > other.box.high.y)
                continue;
            if (turns_round(other.points, ring.points.front()) == 0)
                continue;
            ring.around += other.direction;
            if (other.shape)
                holder = other.shape;
        }
        const bool outside = filled(ring.around), within = filled(ring.around + ring.direction);
        if (outside == within)
            continue;
        if (within) {
            ring.shape = shapes.size();
            shapes.push_back({std::move(outlines[i]), {}, {}});
        } else if (holder)
            shapes[*holder].holes.push_back(std::move(outlines[i]));
    }
    return shapes;
}

json::Value outlines_json(const Outline &outline) {
    json::Array pieces;
    const auto numbers = [](std::initializer_list<double> values) {
        json::Array list;
        for (const double value : values)
            list.push_back({value});
        return json::Value{std::move(list)};
    };
    for (const auto &curve : outline)
        pieces.push_back(std::visit(
            Either{[&](const Line &line) { return numbers({line.from.x, line.from.y, line.to.x, line.to.y}); },
                   [&](const Arc &arc) { return numbers({arc.from.x, arc.from.y, arc.through.x, arc.through.y, arc.to.x, arc.to.y}); },
                   [&](const Circle &circle) { return numbers({circle.centre.x, circle.centre.y, circle.radius}); },
                   [&](const Bezier &free) {
                       const auto &p = free.poles;
                       const auto &w = free.weights;
                       if (w == std::array<double, 4>{1, 1, 1, 1})
                           return numbers({p[0].x, p[0].y, p[1].x, p[1].y, p[2].x, p[2].y, p[3].x, p[3].y});
                       return numbers({p[0].x, p[0].y, p[1].x, p[1].y, p[2].x, p[2].y, p[3].x, p[3].y, w[0], w[1], w[2], w[3]});
                   }},
            curve));
    return {std::move(pieces)};
}

json::Value shapes_json(const Shapes &shapes) {
    json::Array list;
    for (const auto &shape : shapes) {
        json::Array outlines{outlines_json(shape.outer)}; // the outer one first, then its holes
        for (const auto &hole : shape.holes)
            outlines.push_back(outlines_json(hole));
        list.push_back({std::move(outlines)});
    }
    return {std::move(list)};
}

std::optional<Outline> outline_from(const json::Value &value) {
    const auto *pieces = value.as<json::Array>();
    if (!pieces || pieces->empty())
        return std::nullopt;
    Outline outline;
    for (const auto &piece : *pieces) {
        const auto *list = piece.as<json::Array>();
        std::array<double, 12> n{};
        if (!list || list->size() > n.size())
            return std::nullopt;
        for (std::size_t i = 0; i < list->size(); ++i) {
            const auto *number = (*list)[i].as<double>();
            if (!number || !std::isfinite(*number))
                return std::nullopt;
            n[i] = *number;
        }
        if (list->size() == 4)
            outline.push_back(Line{{n[0], n[1]}, {n[2], n[3]}});
        else if (list->size() == 6)
            outline.push_back(Arc{{n[0], n[1]}, {n[2], n[3]}, {n[4], n[5]}});
        else if (list->size() == 3)
            outline.push_back(Circle{{n[0], n[1]}, n[2]});
        else if (list->size() == 8 || list->size() == 12) {
            Bezier free{{Point2{n[0], n[1]}, {n[2], n[3]}, {n[4], n[5]}, {n[6], n[7]}}};
            if (list->size() == 12)
                free.weights = {n[8], n[9], n[10], n[11]};
            outline.push_back(free);
        } else
            return std::nullopt;
    }
    return outline;
}

std::optional<Shapes> shapes_from(const json::Value &value) {
    const auto *list = value.as<json::Array>();
    if (!list)
        return std::nullopt;
    Shapes shapes;
    for (const auto &entry : *list) {
        const auto *outlines = entry.as<json::Array>();
        if (!outlines || outlines->empty())
            return std::nullopt;
        auto &shape = shapes.emplace_back();
        for (std::size_t i = 0; i < outlines->size(); ++i) {
            auto outline = outline_from((*outlines)[i]);
            if (!outline)
                return std::nullopt;
            if (i == 0)
                shape.outer = std::move(*outline);
            else
                shape.holes.push_back(std::move(*outline));
        }
    }
    return shapes;
}

std::size_t pieces_of(const Shapes &shapes) {
    std::size_t count = 0;
    for (const auto &shape : shapes) {
        count += shape.outer.size();
        for (const auto &hole : shape.holes)
            count += hole.size();
    }
    return count;
}

} // namespace core::artwork
