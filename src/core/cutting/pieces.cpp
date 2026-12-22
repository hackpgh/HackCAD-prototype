#include "core/cutting/pieces.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace core::cutting {
namespace {

/** The ellipse's way across: its long axis turned a quarter counter-clockwise, as long as the short axis. */
Point minor_of(const Piece &piece) { return Point{-piece.major.y, piece.major.x} * piece.ratio; }

Point on_ellipse(const Piece &piece, double angle) {
    return piece.centre + piece.major * std::cos(angle) + minor_of(piece) * std::sin(angle);
}

/** How far the middle of a part of a piece is from the line between its ends. */
double bulge(const Piece &piece, double a, double b) {
    const Point from = at(piece, a), to = at(piece, b);
    double most = 0;
    for (const double t : {0.25, 0.5, 0.75}) {
        const Point p = at(piece, a + (b - a) * t), along = to - from;
        const double length = size(along);
        most = std::max(most, length > 0 ? std::abs(cross(along, p - from)) / length : apart(from, p));
    }
    return most;
}

void split(const Piece &piece, double a, double b, double within, int depth, std::vector<Point> &out) {
    if (depth < 24 && (depth < 2 || bulge(piece, a, b) > within)) {
        const double middle = (a + b) / 2;
        split(piece, a, middle, within, depth + 1, out);
        split(piece, middle, b, within, depth + 1, out);
        return;
    }
    out.push_back(at(piece, b));
}

/** The largest distance of a cubic curve from an ellipse, sampled. */
double off_ellipse(const Piece &curve, const Piece &ellipse, double a, double b) {
    double most = 0;
    for (int i = 1; i < 8; ++i) {
        const double t = i / 8.0;
        most = std::max(most, apart(at(curve, t), on_ellipse(ellipse, a + (b - a) * t)));
    }
    return most;
}

} // namespace

Piece line(Point from, Point to, std::string source) {
    return {.form = Form::line, .from = from, .to = to, .source = std::move(source)};
}

Piece arc(Point centre, double radius, double start, double sweep, std::string source) {
    Piece result{.form = Form::arc, .centre = centre, .radius = radius, .start = start, .sweep = sweep, .source = std::move(source)};
    result.from = at(result, 0);
    result.to = whole(result) ? result.from : at(result, 1);
    return result;
}

Piece ellipse(Point centre, Point major, double ratio, double start, double sweep, std::string source) {
    Piece result{.form = Form::ellipse,
                 .centre = centre,
                 .start = start,
                 .sweep = sweep,
                 .major = major,
                 .ratio = ratio,
                 .source = std::move(source)};
    result.from = at(result, 0);
    result.to = whole(result) ? result.from : at(result, 1);
    return result;
}

Piece cubic(Point from, Point c1, Point c2, Point to, std::string source) {
    return {.form = Form::cubic, .from = from, .to = to, .c1 = c1, .c2 = c2, .source = std::move(source)};
}

bool whole(const Piece &piece) {
    return (piece.form == Form::arc || piece.form == Form::ellipse) && std::abs(piece.sweep) >= TURN - 1e-9;
}

Point at(const Piece &piece, double t) {
    switch (piece.form) {
    case Form::line:
        return piece.from + (piece.to - piece.from) * t;
    case Form::arc: {
        const double angle = piece.start + piece.sweep * t;
        return piece.centre + Point{std::cos(angle), std::sin(angle)} * piece.radius;
    }
    case Form::ellipse:
        return on_ellipse(piece, piece.start + piece.sweep * t);
    case Form::cubic: {
        const double s = 1 - t;
        return piece.from * (s * s * s) + piece.c1 * (3 * s * s * t) + piece.c2 * (3 * s * t * t) + piece.to * (t * t * t);
    }
    }
    return piece.from;
}

Point heading(const Piece &piece, double t) {
    switch (piece.form) {
    case Form::line:
        return piece.to - piece.from;
    case Form::arc: {
        const double angle = piece.start + piece.sweep * t;
        return Point{-std::sin(angle), std::cos(angle)} * (piece.radius * piece.sweep);
    }
    case Form::ellipse: {
        const double angle = piece.start + piece.sweep * t;
        return (piece.major * -std::sin(angle) + minor_of(piece) * std::cos(angle)) * piece.sweep;
    }
    case Form::cubic: {
        const double s = 1 - t;
        return (piece.c1 - piece.from) * (3 * s * s) + (piece.c2 - piece.c1) * (6 * s * t) + (piece.to - piece.c2) * (3 * t * t);
    }
    }
    return {};
}

Piece reversed(const Piece &piece) {
    Piece result = piece;
    std::swap(result.from, result.to);
    if (piece.form == Form::arc || piece.form == Form::ellipse) {
        result.start = piece.start + piece.sweep;
        result.sweep = -piece.sweep;
    }
    if (piece.form == Form::cubic)
        std::swap(result.c1, result.c2);
    return result;
}

std::vector<Point> points(const Piece &piece, double within) {
    std::vector<Point> out{piece.from};
    if (piece.form == Form::line)
        out.push_back(piece.to);
    else
        split(piece, 0, 1, within, 0, out);
    out.back() = piece.to; // the ends exactly as they are, so that pieces meet
    return out;
}

std::vector<Piece> cubics(const Piece &ellipse, double within) {
    // Hermite pieces: ends and directions from the ellipse, halved until they are near enough.
    std::vector<Piece> out;
    int parts = std::max(4, static_cast<int>(std::ceil(std::abs(ellipse.sweep) / (TURN / 4)) * 2));
    for (int tries = 0; tries < 10; ++tries, parts *= 2) {
        out.clear();
        bool close_enough = true;
        for (int i = 0; i < parts && close_enough; ++i) {
            const double a = static_cast<double>(i) / parts, b = static_cast<double>(i + 1) / parts;
            const Point from = at(ellipse, a), to = at(ellipse, b);
            const Point c1 = from + heading(ellipse, a) * ((b - a) / 3), c2 = to - heading(ellipse, b) * ((b - a) / 3);
            out.push_back(cubic(from, c1, c2, to, ellipse.source));
            close_enough = off_ellipse(out.back(), ellipse, ellipse.start + ellipse.sweep * a, ellipse.start + ellipse.sweep * b) <= within;
        }
        if (close_enough)
            break;
    }
    out.front().from = ellipse.from;
    out.back().to = ellipse.to;
    return out;
}

Piece moved(Piece piece, Point by) {
    for (Point *p : {&piece.from, &piece.to, &piece.centre, &piece.c1, &piece.c2})
        *p = *p + by;
    return piece;
}

std::vector<Point> trace(const std::vector<Piece> &pieces, double within) {
    std::vector<Point> out;
    for (const auto &piece : pieces) {
        auto more = points(piece, within);
        out.insert(out.end(), out.empty() ? more.begin() : more.begin() + 1, more.end());
    }
    return out;
}

void Box::add(Point p) {
    low = {std::min(low.x, p.x), std::min(low.y, p.y)};
    high = {std::max(high.x, p.x), std::max(high.y, p.y)};
}

void Box::add(const Box &other) {
    if (!other.empty()) {
        add(other.low);
        add(other.high);
    }
}

bool Box::touches(const Box &other, double by) const {
    return !empty() && !other.empty() && low.x <= other.high.x + by && other.low.x <= high.x + by && low.y <= other.high.y + by &&
           other.low.y <= high.y + by;
}

Box box_of(const std::vector<Point> &points) {
    Box result;
    for (const Point p : points)
        result.add(p);
    return result;
}

Box box_of(const Piece &piece) {
    if (piece.form != Form::arc && piece.form != Form::ellipse)
        return box_of(points(piece));
    // An arc is an ellipse whose axes are x and y; x and y are largest or smallest where the axes' parts cancel.
    const bool round = piece.form == Form::arc;
    const Point major = round ? Point{piece.radius, 0} : piece.major, minor = round ? Point{0, piece.radius} : minor_of(piece);
    Box result;
    result.add(piece.from);
    result.add(piece.to);
    const double low = std::min(piece.start, piece.start + piece.sweep), high = std::max(piece.start, piece.start + piece.sweep);
    for (const double first : {std::atan2(minor.x, major.x), std::atan2(minor.y, major.y)})
        for (double angle = first + std::ceil((low - first) / (TURN / 2)) * (TURN / 2); angle <= high; angle += TURN / 2)
            result.add(piece.centre + major * std::cos(angle) + minor * std::sin(angle));
    return result;
}

double area(const std::vector<Point> &ring) {
    double twice = 0;
    for (std::size_t i = 0; i < ring.size(); ++i)
        twice += cross(ring[i], ring[(i + 1) % ring.size()]);
    return twice / 2;
}

bool inside(const std::vector<Point> &ring, Point p) {
    bool in = false;
    for (std::size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++)
        if ((ring[i].y > p.y) != (ring[j].y > p.y) &&
            p.x < (ring[j].x - ring[i].x) * (p.y - ring[i].y) / (ring[j].y - ring[i].y) + ring[i].x)
            in = !in;
    return in;
}

bool meet(Point a, Point b, Point c, Point d) {
    const auto side = [](Point from, Point to, Point p) {
        const double turn = cross(to - from, p - from);
        return turn > 1e-12 ? 1 : (turn < -1e-12 ? -1 : 0);
    };
    const auto within = [](Point from, Point to, Point p) {
        return std::min(from.x, to.x) - 1e-12 <= p.x && p.x <= std::max(from.x, to.x) + 1e-12 && std::min(from.y, to.y) - 1e-12 <= p.y &&
               p.y <= std::max(from.y, to.y) + 1e-12;
    };
    const int s1 = side(a, b, c), s2 = side(a, b, d), s3 = side(c, d, a), s4 = side(c, d, b);
    if (s1 != s2 && s3 != s4)
        return true;
    return (s1 == 0 && within(a, b, c)) || (s2 == 0 && within(a, b, d)) || (s3 == 0 && within(c, d, a)) || (s4 == 0 && within(c, d, b));
}

} // namespace core::cutting
