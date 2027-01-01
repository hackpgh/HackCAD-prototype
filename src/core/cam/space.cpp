#include "core/cam/space.h"

#include "core/cam/crossings.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Form;
using cutting::Piece;
using cutting::Point;
using cutting::TURN;
using crossings::cross_pieces;
using crossings::JOINT;
using crossings::part_of;
using crossings::share_of;

Point left(Point way) { return {-way.y, way.x}; }

/** A point may be this much nearer to the edge than asked for and still count: what the arithmetic makes of an exact distance. */
constexpr double SLACK = 2e-6;
/** The straight lines between which the inside of the edge is looked for lie this near to it. */
constexpr double TRACED = 1e-5;
/** What is left of a contour below this length, open, is a splinter of an intersection. */
constexpr double SPLINTER = 2e-3;

/** Where two edges are nearly straight on, both run a little past their crossing within the slack: ends that lead nowhere. */
void drop_spurs(std::vector<Piece> &pieces) {
    constexpr double SPUR = 0.05;
    for (bool again = true; again;) {
        again = false;
        for (std::size_t i = 0; i < pieces.size(); ++i) {
            if (length_of(pieces[i]) > SPUR || whole(pieces[i]))
                continue;
            bool before = false, after = false;
            for (std::size_t j = 0; j < pieces.size(); ++j) {
                before = before || (j != i && apart(pieces[j].to, pieces[i].from) <= JOINT);
                after = after || (j != i && apart(pieces[i].to, pieces[j].from) <= JOINT);
            }
            if (before && after)
                continue;
            pieces.erase(pieces.begin() + static_cast<std::ptrdiff_t>(i));
            again = true;
            break;
        }
    }
}

/** Hangs pieces together at their ends into closed contours; nothing when some of them stay open. */
std::optional<std::vector<Ring>> chained(std::vector<Piece> pieces) {
    drop_spurs(pieces);
    std::vector<Ring> rings;
    std::vector<bool> used(pieces.size());
    double lost = 0;
    for (std::size_t first = 0; first < pieces.size(); ++first) {
        if (used[first])
            continue;
        used[first] = true;
        if (whole(pieces[first])) {
            rings.push_back({pieces[first]});
            continue;
        }
        Ring ring{pieces[first]};
        for (;;) {
            const Point end = ring.back().to;
            std::size_t next = pieces.size();
            double best = JOINT;
            for (std::size_t i = 0; i < pieces.size(); ++i)
                if (const double off = used[i] ? 1e300 : apart(end, pieces[i].from); off < best) {
                    best = off;
                    next = i;
                }
            const double home = apart(end, ring.front().from);
            if (home <= std::min(best, JOINT) && (ring.size() > 1 || length_of(ring) > SPLINTER)) {
                rings.push_back(std::move(ring));
                break;
            }
            if (next == pieces.size()) {
                // A splinter that two nearly equal intersections left hangs loose; anything longer is a hole in a contour.
                const double length = length_of(ring);
                if (length > SPLINTER || (lost += length) > 10 * SPLINTER)
                    return {};
                break;
            }
            used[next] = true;
            ring.push_back(pieces[next]);
        }
    }
    std::erase_if(rings, [](const Ring &ring) { return length_of(ring) < 2 * SPLINTER; });
    // The ends meet exactly from here on.
    for (auto &ring : rings)
        for (std::size_t i = 0; ring.size() > 1 && i < ring.size(); ++i) {
            auto &piece = ring[i];
            const auto &next = ring[(i + 1) % ring.size()];
            if (piece.form == Form::line)
                piece.to = next.from;
        }
    return rings;
}

} // namespace

double length_of(const Piece &piece) { return piece.form == Form::arc ? std::abs(piece.sweep) * piece.radius : apart(piece.from, piece.to); }

double length_of(const Ring &ring) {
    double length = 0;
    for (const auto &piece : ring)
        length += length_of(piece);
    return length;
}

cutting::Box box_of(const Ring &ring) {
    cutting::Box box;
    for (const auto &piece : ring)
        box.add(cutting::box_of(piece));
    return box;
}

Nearest nearest_on(const Piece &piece, Point p) {
    Nearest result;
    if (piece.form == Form::line) {
        const Point way = piece.to - piece.from;
        const double square = dot(way, way);
        result.at = piece.from + way * (square > 0 ? std::clamp(dot(p - piece.from, way) / square, 0.0, 1.0) : 0.0);
    } else {
        const Point way = p - piece.centre;
        const double t = size(way) > 1e-12 ? share_of(piece, way) : 0;
        result.at = t >= 0 && t <= 1 ? piece.centre + unit(way) * piece.radius : apart(p, piece.from) < apart(p, piece.to) ? piece.from : piece.to;
    }
    result.distance = apart(p, result.at);
    return result;
}

double place_on(const Ring &ring, Point p) {
    Nearest best;
    double before = 0, place = 0;
    for (const auto &piece : ring) {
        const double length = length_of(piece);
        if (const auto one = nearest_on(piece, p); one.distance < best.distance) {
            best = one;
            const double along = piece.form == Form::line ? apart(piece.from, one.at) : std::clamp(share_of(piece, one.at - piece.centre), 0.0, 1.0) * length;
            place = before + along;
        }
        before += length;
    }
    return place;
}

Ring stretch(const Ring &ring, double from, double to) {
    constexpr double NOTHING = 1e-7;
    Ring result;
    const double round = length_of(ring);
    if (!(round > NOTHING) || to - from < NOTHING)
        return result;
    const double turns = std::floor(from / round) * round;
    from -= turns;
    to -= turns;
    for (double before = 0; before < to - NOTHING;)
        for (const auto &piece : ring) {
            const double length = length_of(piece), start = std::max(from - before, 0.0), end = std::min(to - before, length);
            before += length;
            if (end - start > NOTHING)
                result.push_back(part_of(piece, start < NOTHING ? 0 : start / length, length - end < NOTHING ? 1 : end / length));
        }
    return result;
}

Ring backwards(const Ring &way) {
    Ring result;
    result.reserve(way.size());
    for (auto piece = way.rbegin(); piece != way.rend(); ++piece)
        result.push_back(reversed(*piece));
    return result;
}

Point point_at(const Ring &ring, double place) {
    const double round = length_of(ring);
    place -= std::floor(place / round) * round;
    for (const auto &piece : ring) {
        const double length = length_of(piece);
        if (place <= length)
            return cutting::at(piece, length > 0 ? place / length : 0);
        place -= length;
    }
    return ring.back().to;
}

Space::Space(std::vector<Ring> rings) : rings_(std::move(rings)) {
    for (std::size_t r = 0; r < rings_.size(); ++r) {
        for (std::size_t i = 0; i < rings_[r].size(); ++i) {
            const auto &piece = rings_[r][i];
            edges_.push_back({.piece = piece, .box = cutting::box_of(piece), .ring = r, .place = i});
            box_.add(edges_.back().box);
        }
        traced_.push_back(cutting::trace(rings_[r], TRACED));
        if (!traced_.back().empty())
            traced_.back().pop_back();
    }
}

Nearest Space::nearest(Point p) const {
    Nearest best;
    for (const auto &edge : edges_) {
        const double dx = std::max({edge.box.low.x - p.x, p.x - edge.box.high.x, 0.0}), dy = std::max({edge.box.low.y - p.y, p.y - edge.box.high.y, 0.0});
        if (dx * dx + dy * dy >= best.distance * best.distance)
            continue;
        if (auto one = nearest_on(edge.piece, p); one.distance < best.distance) {
            best = one;
            best.ring = edge.ring;
            best.piece = edge.place;
        }
    }
    return best;
}

bool Space::holds(Point p) const {
    bool in = false;
    for (const auto &ring : traced_)
        if (cutting::inside(ring, p))
            in = !in;
    return in;
}

double Space::clearance(Point from, Point to) const {
    // The distance changes no faster than the point moves, so a stretch whose middle is far enough away needs no closer look.
    double least = std::min(nearest(from).distance, nearest(to).distance);
    std::vector<std::pair<Point, Point>> open{{from, to}};
    while (!open.empty()) {
        const auto [a, b] = open.back();
        open.pop_back();
        const Point middle = (a + b) * 0.5;
        const double half = apart(a, b) / 2, here = nearest(middle).distance;
        least = std::min(least, here);
        if (here - half < least - 1e-3) {
            open.emplace_back(a, middle);
            open.emplace_back(middle, b);
        }
    }
    return least;
}

/** Every line and arc that a contour at the distance can consist of: each edge moved, and an arc around each corner that points into the room. */
std::vector<Piece> Space::shifted(double distance) const {
    std::vector<Piece> result;
    for (const auto &ring : rings_)
        for (std::size_t i = 0; i < ring.size(); ++i) {
            const auto &piece = ring[i];
            if (piece.form == Form::line) {
                const Point by = left(unit(piece.to - piece.from)) * distance;
                result.push_back(cutting::line(piece.from + by, piece.to + by, piece.source));
            } else if (const double radius = piece.sweep > 0 ? piece.radius - distance : piece.radius + distance; radius > 1e-6) {
                result.push_back(cutting::arc(piece.centre, radius, piece.start, piece.sweep, piece.source));
            }
            const auto &next = ring[(i + 1) % ring.size()];
            if (whole(piece))
                continue;
            const Point in = unit(heading(piece, 1)), out = unit(heading(next, 0));
            const double turn = std::atan2(cross(in, out), dot(in, out));
            // Straight back is a corner of the edge of a thin tongue, which the room goes round.
            if (const double sweep = turn > 3.14159 ? -TURN / 2 : turn; sweep < -1e-7) {
                const Point start = left(in);
                result.push_back(cutting::arc(piece.to, distance, std::atan2(start.y, start.x), sweep, piece.source));
            }
        }
    return result;
}

std::optional<std::vector<Ring>> Space::inset_exactly(double distance) const {
    const auto all = shifted(distance);
    std::vector<cutting::Box> boxes;
    boxes.reserve(all.size());
    for (const auto &piece : all)
        boxes.push_back(cutting::box_of(piece));
    std::vector<std::vector<double>> cuts(all.size());
    for (std::size_t i = 0; i < all.size(); ++i)
        for (std::size_t j = i + 1; j < all.size(); ++j)
            if (boxes[i].touches(boxes[j], JOINT))
                cross_pieces(all[i], all[j], cuts[i], cuts[j]);
    std::vector<Piece> kept;
    for (std::size_t i = 0; i < all.size(); ++i) {
        const double length = length_of(all[i]);
        if (length < 1e-9)
            continue;
        auto &shares = cuts[i];
        shares.push_back(1);
        std::ranges::sort(shares);
        double from = 0;
        for (const double share : shares) {
            // Two crossings at one point leave nothing between them.
            if ((share - from) * length < 1e-7 && share < 1)
                continue;
            const Point middle = at(all[i], (from + share) / 2);
            if ((share - from) * length > 1e-9 && nearest(middle).distance >= distance - SLACK && holds(middle))
                kept.push_back(part_of(all[i], from, share));
            from = share;
        }
    }
    return chained(std::move(kept));
}

std::optional<std::vector<Ring>> Space::inset(double distance) const {
    // Contours that just touch themselves have no clear way round; a hair farther in they are apart.
    for (const double more : {0.0, 1.3e-4, 3.1e-4, 7.7e-4, 1.9e-3, 4.3e-3})
        if (auto rings = inset_exactly(distance + more))
            return rings;
    return {};
}

double Space::widest() const {
    double fits = 0, no = std::max(0.0, std::min(box_.width(), box_.height())) / 2 + 0.001;
    while (no - fits > 0.0025) {
        const double middle = (fits + no) / 2;
        const auto rings = inset(middle);
        (rings && !rings->empty() ? fits : no) = middle;
    }
    return 2 * fits;
}

} // namespace core::cam
