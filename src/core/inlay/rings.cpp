#include "core/inlay/rings.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <numbers>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace inlay {
namespace {

namespace art = core::artwork;
using art::Turn;
constexpr double PI = std::numbers::pi;

/** Pieces shorter than this are left out, and gaps up to JOINS closed again. */
constexpr double SHORTEST = 2e-4, JOINS = 5e-3;

Point2 operator+(const Point2 &a, const Point2 &b) { return {a.x + b.x, a.y + b.y}; }
Point2 operator-(const Point2 &a, const Point2 &b) { return {a.x - b.x, a.y - b.y}; }
Point2 operator*(const Point2 &a, double by) { return {a.x * by, a.y * by}; }
double dot(const Point2 &a, const Point2 &b) { return a.x * b.x + a.y * b.y; }
double cross(const Point2 &a, const Point2 &b) { return a.x * b.y - a.y * b.x; }
double size(const Point2 &a) { return std::hypot(a.x, a.y); }
Point2 left_of(const Point2 &way) { return {-way.y, way.x}; }

Piece straight(const Point2 &from, const Point2 &to) { return {from, to, std::nullopt}; }
Piece round_piece(const Turn &turn) { return {turn.at(0), turn.at(1), turn}; }

/** The round piece that leaves a point in a direction and ends at another one; straight when it is nearly so. */
Piece leaving(const Point2 &from, const Point2 &way, const Point2 &to) {
    const auto chord = to - from;
    const double aside = dot(chord, left_of(way)), square = dot(chord, chord);
    if (std::abs(aside) < 1e-9 || square / std::abs(2 * aside) > 1e5)
        return straight(from, to);
    const double radius = square / (2 * aside);
    const auto centre = from + left_of(way) * radius;
    const double turned = 2 * std::atan2(cross(way, chord), dot(way, chord));
    return {from, to, Turn{centre, std::abs(radius), std::atan2(from.y - centre.y, from.x - centre.x), turned}};
}

/** The part of a round piece at a direction from its centre, from 0 to 1; outside of that when it is beside it. */
double along_turn(const Turn &turn, const Point2 &point) {
    double ahead = std::atan2(point.y - turn.centre.y, point.x - turn.centre.x) - turn.from;
    ahead = std::remainder(ahead - turn.by / 2, 2 * PI) + turn.by / 2;
    return ahead / turn.by;
}

double along_piece(const Piece &piece, const Point2 &point) {
    if (piece.turn)
        return along_turn(*piece.turn, point);
    const auto way = piece.to - piece.from;
    return dot(point - piece.from, way) / dot(way, way);
}

Foot foot_on(const Piece &piece, const Point2 &point) {
    const double along = along_piece(piece, point);
    if (along > 0 && along < 1) {
        if (!piece.turn) {
            const auto there = piece.at(along);
            return {there, size(point - there)};
        }
        const auto out = point - piece.turn->centre;
        const double away = size(out);
        if (away > 1e-12)
            return {piece.turn->centre + out * (piece.turn->radius / away), std::abs(away - piece.turn->radius)};
        return {piece.from, piece.turn->radius};
    }
    const double to_from = size(point - piece.from), to_to = size(point - piece.to);
    return to_from < to_to ? Foot{piece.from, to_from} : Foot{piece.to, to_to};
}

art::Box box_of(const Piece &piece) {
    art::Box box;
    box.add(piece.from);
    box.add(piece.to);
    if (piece.turn)
        for (const auto &way : {Point2{1, 0}, Point2{0, 1}, Point2{-1, 0}, Point2{0, -1}}) {
            const auto there = piece.turn->centre + way * piece.turn->radius;
            if (const double along = along_turn(*piece.turn, there); along > 0 && along < 1)
                box.add(there);
        }
    return box;
}

/** How far a point is from a box; 0 inside. */
double away_from(const art::Box &box, const Point2 &point) {
    return std::hypot(std::max({box.low.x - point.x, 0.0, point.x - box.high.x}), std::max({box.low.y - point.y, 0.0, point.y - box.high.y}));
}

/** A free curve with weights, in halves. */
std::array<kernel::Bezier, 2> halves(const kernel::Bezier &curve) {
    using Weighted = std::array<double, 3>;
    std::array<Weighted, 4> row{};
    for (std::size_t i = 0; i < 4; ++i)
        row[i] = {curve.poles[i].x * curve.weights[i], curve.poles[i].y * curve.weights[i], curve.weights[i]};
    std::array<kernel::Bezier, 2> both;
    const auto put = [](kernel::Bezier &to, std::size_t i, const Weighted &from) {
        to.poles[i] = {from[0] / from[2], from[1] / from[2]};
        to.weights[i] = from[2];
    };
    for (std::size_t i = 0; i < 4; ++i) {
        put(both[0], i, row[0]);
        put(both[1], 3 - i, row[3 - i]);
        for (std::size_t j = 0; j + i + 1 < 4; ++j)
            for (std::size_t k = 0; k < 3; ++k)
                row[j][k] = (row[j][k] + row[j + 1][k]) / 2;
    }
    return both;
}

/** The direction at the start of a free curve, or at its end; 0,0 for a curve that is a point. */
Point2 end_direction(const kernel::Bezier &curve, bool at_end) {
    for (std::size_t i = 1; i < 4; ++i) {
        const auto way = at_end ? curve.poles[3] - curve.poles[3 - i] : curve.poles[i] - curve.poles[0];
        if (const double length = size(way); length > 1e-7)
            return way * (1 / length);
    }
    return {};
}

/** Two round pieces that leave and arrive as the curve does; nothing when there are none. */
std::optional<std::array<Piece, 2>> two_arcs(const kernel::Bezier &curve) {
    const auto &from = curve.poles[0], &to = curve.poles[3];
    const auto leave = end_direction(curve, false), arrive = end_direction(curve, true);
    const auto chord = to - from;
    const auto both = leave + arrive;
    const double square = dot(chord, chord), bend = 2 * (1 - dot(leave, arrive)), along = dot(chord, both);
    double reach = 0;
    if (bend < 1e-9) {
        if (along < 1e-9)
            return std::nullopt;
        reach = square / (2 * along);
    } else {
        reach = (-along + std::sqrt(along * along + bend * square)) / bend;
    }
    if (!(reach > 0))
        return std::nullopt;
    const auto middle = (from + leave * reach + to - arrive * reach) * 0.5;
    const auto first = leaving(from, leave, middle);
    auto second = leaving(to, arrive * -1, middle);
    std::swap(second.from, second.to);
    if (second.turn)
        second.turn = Turn{second.turn->centre, second.turn->radius, second.turn->from + second.turn->by, -second.turn->by};
    return std::array{first, second};
}

/** Follows a free curve with round pieces (CLOSE). */
void follow(Ring &ring, const kernel::Bezier &curve, int depth) {
    if (size(curve.poles[0] - curve.poles[3]) < SHORTEST && size(curve.poles[1] - curve.poles[0]) < SHORTEST && size(curve.poles[2] - curve.poles[0]) < SHORTEST)
        return;
    if (const auto arcs = two_arcs(curve)) {
        double worst = 0;
        for (int i = 1; i < 12; ++i) {
            const auto point = kernel::point_on(curve, i / 12.0);
            worst = std::max(worst, std::min(foot_on((*arcs)[0], point).away, foot_on((*arcs)[1], point).away));
        }
        const auto calm = [](const Piece &piece) { return !piece.turn || std::abs(piece.turn->by) < PI * 0.6; };
        if ((worst < CLOSE && calm((*arcs)[0]) && calm((*arcs)[1])) || depth > 12) {
            ring.insert(ring.end(), arcs->begin(), arcs->end());
            return;
        }
    } else if (depth > 12) {
        ring.push_back(straight(curve.poles[0], curve.poles[3]));
        return;
    }
    for (const auto &half : halves(curve))
        follow(ring, half, depth + 1);
}

Ring ring_of(const kernel::Outline &outline) {
    Ring ring;
    for (const auto &curve : outline) {
        if (const auto *line = std::get_if<kernel::Line>(&curve)) {
            ring.push_back(straight(line->from, line->to));
        } else if (const auto *arc = std::get_if<kernel::Arc>(&curve)) {
            const auto turn = art::turn_of(*arc);
            ring.push_back(turn ? Piece{arc->from, arc->to, turn} : straight(arc->from, arc->to));
        } else if (const auto *circle = std::get_if<kernel::Circle>(&curve)) {
            for (const double from : {0.0, PI})
                ring.push_back(round_piece({circle->centre, circle->radius, from, PI}));
        } else {
            follow(ring, std::get<kernel::Bezier>(curve), 0);
        }
    }
    std::erase_if(ring, [](const Piece &piece) { return piece.length() < SHORTEST; });
    return ring;
}

/** Where two pieces cross, as points. */
std::vector<Point2> crossings(const Piece &a, const Piece &b) {
    if (!a.turn && !b.turn) {
        const auto u = a.to - a.from, v = b.to - b.from;
        const double turn = cross(u, v);
        if (std::abs(turn) < 1e-12 * size(u) * size(v))
            return {};
        return {a.from + u * (cross(b.from - a.from, v) / turn)};
    }
    if (!a.turn || !b.turn) {
        const auto &line = a.turn ? b : a;
        const auto &turn = a.turn ? *a.turn : *b.turn;
        const auto way = line.direction(0);
        const auto foot = line.from + way * dot(turn.centre - line.from, way);
        const double away = size(foot - turn.centre), half = turn.radius * turn.radius - away * away;
        if (half < -1e-9 * turn.radius)
            return {};
        const double side = std::sqrt(std::max(half, 0.0));
        return {foot + way * side, foot - way * side};
    }
    const auto between = b.turn->centre - a.turn->centre;
    const double away = size(between), ra = a.turn->radius, rb = b.turn->radius;
    if (away < 1e-9 || away > ra + rb + 1e-9 || away < std::abs(ra - rb) - 1e-9)
        return {};
    const double along = (away * away + ra * ra - rb * rb) / (2 * away), side = std::sqrt(std::max(ra * ra - along * along, 0.0));
    const auto way = between * (1 / away);
    const auto foot = a.turn->centre + way * along;
    return {foot + left_of(way) * side, foot - left_of(way) * side};
}

/** Every piece of a ring moved to its left, and arcs round the corners that open there. */
Ring moved_left(const Rings &rings, double by) {
    Ring all;
    for (const auto &ring : rings)
        for (std::size_t i = 0; i < ring.size(); ++i) {
            const auto &piece = ring[i], &next = ring[(i + 1) % ring.size()];
            if (!piece.turn) {
                const auto aside = left_of(piece.direction(0)) * by;
                all.push_back(straight(piece.from + aside, piece.to + aside));
            } else {
                auto turn = *piece.turn;
                turn.radius += turn.by > 0 ? -by : by;
                if (turn.radius > 1e-6)
                    all.push_back(round_piece(turn));
            }
            const auto before = piece.direction(1), after = next.direction(0);
            const double turned = std::atan2(cross(before, after), dot(before, after));
            if (turned < -1e-9 || turned > PI - 1e-9) {
                const auto out = left_of(before);
                all.push_back(round_piece({next.from, by, std::atan2(out.y, out.x), turned > 0 ? turned - 2 * PI : turned}));
            }
        }
    std::erase_if(all, [](const Piece &piece) { return piece.length() < 1e-9; });
    return all;
}

Piece part_of(const Piece &piece, double from, double to) {
    if (!piece.turn)
        return straight(piece.at(from), piece.at(to));
    return round_piece({piece.turn->centre, piece.turn->radius, piece.turn->from + piece.turn->by * from, piece.turn->by * (to - from)});
}

/** The pieces cut wherever two of them meet. */
std::vector<Piece> cut_up(const Ring &pieces) {
    std::vector<art::Box> boxes;
    std::vector<std::size_t> order;
    for (const auto &piece : pieces) {
        order.push_back(boxes.size());
        boxes.push_back(box_of(piece));
    }
    std::ranges::sort(order, {}, [&](std::size_t i) { return boxes[i].low.x; });
    std::vector<std::vector<double>> cuts(pieces.size());
    const auto cut = [&](std::size_t i, const Point2 &point) {
        if (foot_on(pieces[i], point).away < 1e-7)
            cuts[i].push_back(along_piece(pieces[i], point));
    };
    for (std::size_t a = 0; a < order.size(); ++a)
        for (std::size_t b = a + 1; b < order.size() && boxes[order[b]].low.x <= boxes[order[a]].high.x + 1e-6; ++b) {
            const auto i = order[a], j = order[b];
            if (boxes[i].low.y > boxes[j].high.y + 1e-6 || boxes[j].low.y > boxes[i].high.y + 1e-6)
                continue;
            for (const auto &point : crossings(pieces[i], pieces[j]))
                if (foot_on(pieces[i], point).away < 1e-7 && foot_on(pieces[j], point).away < 1e-7) {
                    cut(i, point);
                    cut(j, point);
                }
            for (const auto &end : {pieces[j].from, pieces[j].to})
                cut(i, end);
            for (const auto &end : {pieces[i].from, pieces[i].to})
                cut(j, end);
        }
    std::vector<Piece> all;
    for (std::size_t i = 0; i < pieces.size(); ++i) {
        auto &at = cuts[i];
        at.push_back(0);
        at.push_back(1);
        for (auto &one : at)
            one = std::clamp(one, 0.0, 1.0);
        std::ranges::sort(at);
        const double length = pieces[i].length();
        double from = 0;
        for (const double to : at)
            if ((to - from) * length >= SHORTEST) {
                all.push_back(part_of(pieces[i], from, to));
                from = to;
            }
    }
    return all;
}

/** Whether a piece goes on where the one before it ended, along the same line or circle; then it is added to it. */
bool goes_on(Piece &piece, const Piece &next) {
    if (piece.turn.has_value() != next.turn.has_value())
        return false;
    if (!piece.turn) {
        if (std::abs(cross(piece.direction(0), next.direction(0))) > 1e-7 || dot(piece.direction(0), next.direction(0)) < 0)
            return false;
    } else {
        if (size(piece.turn->centre - next.turn->centre) > 1e-5 || std::abs(piece.turn->radius - next.turn->radius) > 1e-5 ||
            piece.turn->by > 0 != next.turn->by > 0 || std::abs(piece.turn->by + next.turn->by) > 2 * PI - 1e-6)
            return false;
        piece.turn->by += next.turn->by;
    }
    piece.to = next.to;
    return true;
}

Ring joined(const Ring &ring) {
    Ring all;
    for (const auto &piece : ring)
        if (all.empty() || !goes_on(all.back(), piece))
            all.push_back(piece);
    if (all.size() > 1)
        if (auto last = all.back(); goes_on(last, all.front())) {
            all.front() = last;
            all.pop_back();
        }
    return all;
}

/** Pieces put together to rings; nothing when one does not close. */
std::optional<Rings> chained(const std::vector<Piece> &pieces) {
    std::vector<std::size_t> order(pieces.size());
    for (std::size_t i = 0; i < order.size(); ++i)
        order[i] = i;
    std::ranges::sort(order, {}, [&](std::size_t i) { return pieces[i].from.x; });
    std::vector<char> used(pieces.size(), 0);
    const auto next_to = [&](const Point2 &point) {
        std::size_t best = pieces.size();
        double least = JOINS;
        for (auto at = std::ranges::lower_bound(order, point.x - JOINS, {}, [&](std::size_t i) { return pieces[i].from.x; });
             at != order.end() && pieces[*at].from.x <= point.x + JOINS; ++at)
            if (const double away = size(pieces[*at].from - point); !used[*at] && away < least) {
                least = away;
                best = *at;
            }
        return std::pair{best, least};
    };
    Rings rings;
    for (std::size_t first = 0; first < pieces.size(); ++first) {
        if (used[first])
            continue;
        Ring ring;
        double length = 0;
        bool closed = false;
        for (std::size_t at = first; at < pieces.size() && !closed;) {
            used[at] = 1;
            ring.push_back(pieces[at]);
            length += pieces[at].length();
            const auto [next, away] = next_to(pieces[at].to);
            closed = size(pieces[at].to - pieces[first].from) <= std::min(away, JOINS);
            at = next;
        }
        if (!closed && length > 0.02)
            return std::nullopt;
        if (closed && length > 0.02)
            rings.push_back(joined(ring));
    }
    return rings;
}

std::optional<Rings> tried(const Rings &rings, double by) {
    auto pieces = cut_up(moved_left(rings, by));
    std::vector<std::pair<art::Box, const Piece *>> edge;
    for (const auto &ring : rings)
        for (const auto &piece : ring)
            edge.emplace_back(box_of(piece), &piece);
    std::erase_if(pieces, [&](const Piece &piece) {
        const auto middle = piece.at(0.5);
        return std::ranges::any_of(edge, [&](const auto &one) {
            return away_from(one.first, middle) < by - 1e-7 && foot_on(*one.second, middle).away < by - 1e-7;
        });
    });
    // Two pieces of the edge that moved onto each other count once.
    std::vector<Piece> once;
    for (const auto &piece : pieces)
        if (std::ranges::none_of(once, [&](const Piece &one) {
                return size(one.from - piece.from) < 1e-6 && size(one.to - piece.to) < 1e-6 && size(one.at(0.5) - piece.at(0.5)) < 1e-6;
            }))
            once.push_back(piece);
    return chained(once);
}

} // namespace

Point2 Piece::at(double along) const { return turn ? turn->at(along) : from + (to - from) * along; }

Point2 Piece::direction(double along) const {
    if (!turn)
        return (to - from) * (1 / size(to - from));
    const double angle = turn->from + turn->by * along, side = turn->by > 0 ? 1 : -1;
    return {-std::sin(angle) * side, std::cos(angle) * side};
}

double Piece::length() const { return turn ? turn->radius * std::abs(turn->by) : size(to - from); }

Rings rings_of(const kernel::Profile &shape) {
    Rings rings;
    const auto add = [&](const kernel::Outline &outline, bool hole) {
        auto ring = ring_of(outline);
        if (ring.empty())
            return;
        // Turned round as pieces: a circle of an outline has no direction.
        if ((art::area_of(outline) < 0) != hole)
            ring = inside_out({ring}).front();
        rings.push_back(joined(ring));
    };
    add(shape.outer, false);
    for (const auto &hole : shape.holes)
        add(hole, true);
    return rings;
}

art::Shapes shapes_of(const Rings &rings) {
    std::vector<kernel::Outline> outlines;
    for (const auto &ring : rings) {
        kernel::Outline outline;
        if (ring.size() == 1) {
            outline.emplace_back(kernel::Circle{ring.front().turn ? ring.front().turn->centre : ring.front().from, ring.front().turn ? ring.front().turn->radius : 0});
        } else {
            for (std::size_t i = 0; i < ring.size(); ++i) {
                const auto &to = ring[(i + 1) % ring.size()].from;
                if (ring[i].turn)
                    outline.emplace_back(kernel::Arc{ring[i].from, ring[i].at(0.5), to});
                else
                    outline.emplace_back(kernel::Line{ring[i].from, to});
            }
        }
        outlines.push_back(std::move(outline));
    }
    return art::grouped(std::move(outlines), art::Inside::every_second);
}

Rings inside_out(const Rings &rings) {
    Rings all;
    for (const auto &ring : rings) {
        Ring other;
        for (auto piece = ring.rbegin(); piece != ring.rend(); ++piece) {
            auto turn = piece->turn;
            if (turn)
                turn = Turn{turn->centre, turn->radius, turn->from + turn->by, -turn->by};
            other.push_back({piece->to, piece->from, turn});
        }
        all.push_back(std::move(other));
    }
    return all;
}

Foot nearest(const Rings &rings, const Point2 &point) {
    Foot best;
    for (const auto &ring : rings)
        for (const auto &piece : ring)
            if (const auto foot = foot_on(piece, point); foot.away < best.away)
                best = foot;
    return best;
}

std::optional<Rings> shrunk(const Rings &rings, double by) {
    // Where edges only just meet, a hundredth of a thousandth of a mm more or less makes it plain.
    for (const double more : {0.0, 1e-5, -1e-5, 3e-5, -3e-5})
        if (auto made = tried(rings, by + more))
            return made;
    return std::nullopt;
}

std::optional<Rings> grown(const Rings &rings, double by) {
    auto made = shrunk(inside_out(rings), by);
    return made ? std::optional(inside_out(*made)) : std::nullopt;
}

} // namespace inlay
