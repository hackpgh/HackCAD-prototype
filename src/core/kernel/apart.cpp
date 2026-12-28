#include "core/kernel/apart.h"

#include "core/kernel/relief.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <variant>
#include <vector>

namespace kernel {
namespace {

/** A free curve by its poles times their weights, so that it can be halved exactly. */
struct Piece {
    std::array<std::array<double, 3>, 4> poles;
};

Piece piece_of(const Bezier &curve) {
    Piece piece{};
    for (std::size_t i = 0; i < 4; ++i)
        piece.poles[i] = {curve.poles[i].x * curve.weights[i], curve.poles[i].y * curve.weights[i], curve.weights[i]};
    return piece;
}
Point2 flat(const std::array<double, 3> &pole) { return {pole[0] / pole[2], pole[1] / pole[2]}; }

/** The rectangle round the poles, which holds the whole curve. */
Upright around(const Piece &piece) {
    Upright box;
    for (const auto &pole : piece.poles)
        box.add(flat(pole));
    return box;
}

std::array<Piece, 2> halves(const Piece &piece) {
    auto left = piece, right = piece;
    auto row = piece.poles;
    for (std::size_t level = 0; level < 4; ++level) {
        left.poles[level] = row[0];
        right.poles[3 - level] = row[3 - level];
        for (std::size_t i = 0; i + 1 < 4 - level; ++i)
            for (std::size_t k = 0; k < 3; ++k)
                row[i][k] = (row[i][k] + row[i + 1][k]) / 2;
    }
    return {left, right};
}

double size_of(const Upright &box) { return std::max(box.high.x - box.low.x, box.high.y - box.low.y); }

/** Whether two curves come nearer than APART. `left` counts down so that long curves side by side end the search: they touch then. */
bool touch(const Piece &a, const Piece &b, int &left) {
    const auto one = around(a), other = around(b);
    if (!one.meets(other, APART))
        return false;
    if (--left < 0 || std::max(size_of(one), size_of(other)) < APART)
        return true;
    const bool first = size_of(one) >= size_of(other);
    for (const auto &half : halves(first ? a : b))
        if (first ? touch(half, b, left) : touch(a, half, left))
            return true;
    return false;
}

/** Adds the points of a curve after its first one, nowhere further from it than a fifth of APART. */
void flatten(const Piece &piece, Ring &ring, int depth = 0) {
    const auto from = flat(piece.poles[0]), to = flat(piece.poles[3]);
    const double x = to.x - from.x, y = to.y - from.y, length = std::hypot(x, y);
    double off = 0;
    for (const std::size_t i : {1U, 2U}) {
        const auto pole = flat(piece.poles[i]);
        const double px = pole.x - from.x, py = pole.y - from.y;
        off = std::max(off, length > 1e-9 ? std::abs(px * y - py * x) / length : std::hypot(px, py));
    }
    if (off < APART / 5 || depth > 12) {
        ring.push_back(to);
        return;
    }
    for (const auto &half : halves(piece))
        flatten(half, ring, depth + 1);
}

/** How many times a line to the right from the point crosses the ring, odd or even. */
bool crosses(const Ring &ring, const Point2 &at) {
    bool odd = false;
    for (std::size_t i = 0, k = ring.size() - 1; i < ring.size(); k = i++) {
        const auto &a = ring[i], &b = ring[k];
        if ((a.y > at.y) != (b.y > at.y) && at.x < (b.x - a.x) * (at.y - a.y) / (b.y - a.y) + a.x)
            odd = !odd;
    }
    return odd;
}

/** An outline in all the ways it is asked about. */
struct Drawn {
    std::vector<Piece> pieces;
    Ring ring;
    Upright box;
};

Drawn drawn(const Outline &outline) {
    Drawn made;
    for (const auto &curve : outline)
        for (const auto &free : as_beziers(curve)) {
            made.pieces.push_back(piece_of(std::get<Bezier>(free)));
            flatten(made.pieces.back(), made.ring);
        }
    for (const auto &piece : made.pieces) {
        const auto box = around(piece);
        made.box.add(box.low);
        made.box.add(box.high);
    }
    return made;
}

/** Straight lines from point to point, and back to the first one when closed. */
Drawn drawn(const Ring &ring, bool closed) {
    Drawn made{{}, ring, {}};
    for (std::size_t i = closed ? 0 : 1; i < ring.size(); ++i) {
        const auto &a = ring[i == 0 ? ring.size() - 1 : i - 1], &b = ring[i];
        made.pieces.push_back(piece_of({{a, {(2 * a.x + b.x) / 3, (2 * a.y + b.y) / 3}, {(a.x + 2 * b.x) / 3, (a.y + 2 * b.y) / 3}, b}}));
        made.box.add(a);
        made.box.add(b);
    }
    return made;
}

/** The outlines of one shape, the outer one first. */
using Whole = std::vector<Drawn>;

bool holds(const Upright &box, const Point2 &at) { return at.x >= box.low.x && at.x <= box.high.x && at.y >= box.low.y && at.y <= box.high.y; }
bool inside(const Drawn &outline, const Point2 &at) { return holds(outline.box, at) && crosses(outline.ring, at); }

/** The hole of a shape that a point is in, from 1; 0 in the shape itself; nothing outside. */
std::optional<std::size_t> place_in(const Whole &shape, const Point2 &at) {
    if (shape.empty() || !inside(shape.front(), at))
        return std::nullopt;
    for (std::size_t i = 1; i < shape.size(); ++i)
        if (inside(shape[i], at))
            return i;
    return 0;
}

/** A piece of any outline, with its owner. */
struct Owned {
    Upright box;
    const Piece *piece;
    std::size_t owner;
};

} // namespace

void Upright::add(const Point2 &point) {
    low = {std::min(low.x, point.x), std::min(low.y, point.y)};
    high = {std::max(high.x, point.x), std::max(high.y, point.y)};
}

bool Upright::meets(const Upright &other, double within) const {
    return low.x <= other.high.x + within && other.low.x <= high.x + within && low.y <= other.high.y + within && other.low.y <= high.y + within;
}

Upright around(const Outline &outline) { return drawn(outline).box; }

std::vector<Standing> standing(const std::vector<Profile> &shapes, const std::vector<Ring> &face, const std::vector<Ring> &walls,
                               const std::vector<Upright> &taken) {
    const std::size_t count = shapes.size();
    std::vector<Standing> all(count, {true, count, 0});
    std::vector<Whole> wholes;
    for (const auto &shape : shapes) {
        wholes.push_back({drawn(shape.outer)});
        for (const auto &hole : shape.holes)
            wholes.back().push_back(drawn(hole));
    }
    std::vector<Drawn> edges;
    for (const auto &ring : face)
        if (ring.size() >= 2)
            edges.push_back(drawn(ring, true));
    const std::size_t loops = edges.size(); // the walls come after them
    for (const auto &line : walls)
        if (line.size() >= 2)
            edges.push_back(drawn(line, false));

    // Pieces that touch, found from left to right. The face has the number `count`.
    std::vector<Owned> pieces;
    for (std::size_t i = 0; i < count; ++i)
        for (const auto &outline : wholes[i])
            for (const auto &piece : outline.pieces)
                pieces.push_back({around(piece), &piece, i});
    for (const auto &edge : edges)
        for (const auto &piece : edge.pieces)
            pieces.push_back({around(piece), &piece, count});
    std::ranges::sort(pieces, [](const Owned &a, const Owned &b) { return a.box.low.x < b.box.low.x; });
    const auto alone = [&](std::size_t owner) { return owner < count && all[owner].alone; };
    for (std::size_t i = 0; i < pieces.size(); ++i)
        for (std::size_t k = i + 1; k < pieces.size() && pieces[k].box.low.x <= pieces[i].box.high.x + APART; ++k) {
            const auto &a = pieces[i], &b = pieces[k];
            if (a.owner == b.owner || (!alone(a.owner) && !alone(b.owner)) || !a.box.meets(b.box, APART))
                continue;
            int steps = 20000;
            if (touch(*a.piece, *b.piece, steps))
                for (const auto owner : {a.owner, b.owner})
                    if (owner < count)
                        all[owner].alone = false;
        }

    for (std::size_t i = 0; i < count; ++i) {
        const auto &own = wholes[i];
        if (own.front().ring.size() < 2) {
            all[i].alone = false;
            continue;
        }
        const auto start = own.front().ring.front();
        // Something of the face or the body in the way.
        std::size_t around_it = 0;
        for (std::size_t k = 0; k < edges.size(); ++k) {
            around_it += k < loops && inside(edges[k], start) ? 1 : 0;
            if (all[i].alone && place_in(own, edges[k].ring.front()) == std::size_t{0})
                all[i].alone = false;
        }
        if (around_it % 2 == 0 || std::ranges::any_of(taken, [&](const Upright &box) { return box.meets(own.front().box, APART); }))
            all[i].alone = false;
        // Another shape that covers it.
        for (std::size_t k = 0; k < count; ++k)
            if (k != i && place_in(wholes[k], start) == std::size_t{0})
                all[i].alone = all[k].alone = false;
    }
    // Each lies in the smallest hole around it.
    for (std::size_t i = 0; i < count; ++i) {
        double least = 1e300;
        for (std::size_t k = 0; k < count && all[i].alone; ++k) {
            const auto hole = k == i || !all[k].alone ? std::nullopt : place_in(wholes[k], wholes[i].front().ring.front());
            if (!hole || *hole == 0)
                continue;
            const auto &box = wholes[k][*hole].box;
            if (const double area = (box.high.x - box.low.x) * (box.high.y - box.low.y); area < least) {
                least = area;
                all[i].shape = k;
                all[i].hole = *hole - 1;
            }
        }
    }
    return all;
}

} // namespace kernel
