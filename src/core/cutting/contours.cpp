#include "core/cutting/contours.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace core::cutting {
namespace {

/** How near two copies of the same lines are, in mm: what sampling them can make different. */
constexpr double SAME_LINES = 0.002;

/** An end of a piece that is not used yet. */
struct Loose {
    std::size_t piece;
    bool at_end; ///< Its `to`; else its `from`.
};

/** The nearest end of an unused piece within JOINED of a point. */
std::optional<Loose> nearest_end(const std::vector<Piece> &pieces, const std::vector<bool> &used, Point p) {
    std::optional<Loose> best;
    double best_distance = JOINED;
    for (std::size_t i = 0; i < pieces.size(); ++i) {
        if (used[i])
            continue;
        for (const bool end : {false, true})
            if (const double distance = apart(end ? pieces[i].to : pieces[i].from, p); distance <= best_distance) {
                best_distance = distance;
                best = Loose{i, end};
            }
    }
    return best;
}

/** Follows pieces from the end of a contour on, as long as one starts where it ends. */
void grow(std::vector<Piece> &line, const std::vector<Piece> &pieces, std::vector<bool> &used) {
    while (apart(line.back().to, line.front().from) > JOINED || line.size() == 1) {
        const auto next = nearest_end(pieces, used, line.back().to);
        if (!next)
            return;
        used[next->piece] = true;
        Piece piece = next->at_end ? reversed(pieces[next->piece]) : pieces[next->piece];
        piece.from = line.back().to;
        line.push_back(std::move(piece));
    }
}

/** Whether `b` goes on along the same circle as `a`, the same way. */
bool same_circle(const Piece &a, const Piece &b) {
    return a.form == Form::arc && b.form == Form::arc && apart(a.centre, b.centre) <= JOINED && std::abs(a.radius - b.radius) <= JOINED &&
           (a.sweep > 0) == (b.sweep > 0);
}

/** Arcs of one circle that follow each other become one, as the halves of a hole that a kernel keeps as two edges. */
void merge_arcs(std::vector<Piece> &line, bool closed) {
    std::vector<Piece> out;
    for (const auto &piece : line) {
        if (!out.empty() && same_circle(out.back(), piece))
            out.back() = arc(out.back().centre, out.back().radius, out.back().start, out.back().sweep + piece.sweep, out.back().source);
        else
            out.push_back(piece);
    }
    if (closed && out.size() > 1 && same_circle(out.back(), out.front())) {
        out.front() = arc(out.back().centre, out.back().radius, out.back().start, out.back().sweep + out.front().sweep, out.front().source);
        out.pop_back();
    }
    if (closed && out.size() == 1 && out.front().form == Form::arc)
        out.front() = arc(out.front().centre, out.front().radius, out.front().start, out.front().sweep > 0 ? TURN : -TURN, out.front().source);
    if (closed && !out.empty())
        out.back().to = out.front().from;
    line = std::move(out);
}

std::vector<Contour> chain(const std::vector<Piece> &pieces) {
    std::vector<Contour> out;
    std::vector<bool> used(pieces.size());
    for (std::size_t i = 0; i < pieces.size(); ++i) {
        if (used[i])
            continue;
        used[i] = true;
        std::vector<Piece> line{pieces[i]};
        if (!whole(pieces[i])) {
            grow(line, pieces, used);
            if (apart(line.back().to, line.front().from) > JOINED) { // open: on at the other end as well
                std::vector<Piece> back;
                for (auto it = line.rbegin(); it != line.rend(); ++it)
                    back.push_back(reversed(*it));
                grow(back, pieces, used);
                line.clear();
                for (auto it = back.rbegin(); it != back.rend(); ++it)
                    line.push_back(reversed(*it));
            }
        }
        const bool closed = whole(line.front()) || (line.size() > 1 && apart(line.back().to, line.front().from) <= JOINED);
        merge_arcs(line, closed);
        out.push_back({.key = {}, .name = {}, .pieces = std::move(line), .closed = closed, .role = Role::line});
    }
    return out;
}

void turn_round(Contour &contour) {
    std::vector<Piece> back;
    for (auto it = contour.pieces.rbegin(); it != contour.pieces.rend(); ++it)
        back.push_back(reversed(*it));
    contour.pieces = std::move(back);
}

/** Roles by how closed contours lie in each other, and their ways round. */
void give_roles(std::vector<Contour> &contours, const std::set<std::string> &engraved) {
    std::vector<std::vector<Point>> rings(contours.size());
    for (std::size_t i = 0; i < contours.size(); ++i)
        if (contours[i].closed)
            rings[i] = ring_of(contours[i], 0.05);
    for (std::size_t i = 0; i < contours.size(); ++i) {
        auto &contour = contours[i];
        if (!contour.closed)
            continue;
        const bool is_engraved = std::any_of(contour.pieces.begin(), contour.pieces.end(),
                                             [&](const Piece &piece) { return engraved.count(piece.source) > 0; });
        int depth = 0;
        for (std::size_t j = 0; j < contours.size(); ++j)
            if (j != i && contours[j].closed && !rings[i].empty() && inside(rings[j], rings[i].front()) &&
                std::abs(area(rings[j])) > std::abs(area(rings[i])))
                ++depth;
        contour.role = is_engraved ? Role::engraving : (depth % 2 == 0 ? Role::outline : Role::hole);
        if ((area(rings[i]) > 0) != (contour.role == Role::outline))
            turn_round(contour);
    }
}

int rank(Role role) { return role == Role::outline ? 0 : role == Role::hole ? 1 : role == Role::engraving ? 2 : 3; }

/** Outlines, holes, engravings and lines; each from the top left. Then names and keys. */
void order_and_name(std::vector<Contour> &contours) {
    std::vector<std::tuple<int, double, double, std::size_t>> order;
    for (std::size_t i = 0; i < contours.size(); ++i) {
        const auto box = box_of(trace(contours[i].pieces, 0.05));
        order.emplace_back(rank(contours[i].role), -box.high.y, box.low.x, i);
    }
    std::sort(order.begin(), order.end());
    std::vector<Contour> sorted;
    for (const auto &entry : order)
        sorted.push_back(std::move(contours[std::get<3>(entry)]));
    contours = std::move(sorted);
    std::map<Role, int> count, numbered;
    for (const auto &contour : contours)
        ++count[contour.role];
    std::map<std::string, int> keys;
    for (auto &contour : contours) {
        static const std::map<Role, std::string> WORDS{
            {Role::outline, "Outline"}, {Role::hole, "Hole"}, {Role::line, "Line"}, {Role::engraving, "Engraving"}};
        const int number = ++numbered[contour.role];
        contour.name = WORDS.at(contour.role) + (contour.role == Role::outline && count[contour.role] == 1 ? "" : " " + std::to_string(number));
        std::set<std::string> sources;
        for (const auto &piece : contour.pieces)
            if (!piece.source.empty())
                sources.insert(piece.source);
        for (const auto &source : sources)
            contour.key += (contour.key.empty() ? "" : "+") + source;
        if (const int seen = ++keys[contour.key]; seen > 1)
            contour.key += "#" + std::to_string(seen);
    }
}

/** Pairs of open ends that are near each other, nearest first, each end in one pair at most. */
std::vector<Gap> find_gaps(const std::vector<Contour> &contours) {
    struct End {
        std::size_t contour;
        Point at;
    };
    std::vector<End> ends;
    for (std::size_t i = 0; i < contours.size(); ++i)
        if (!contours[i].closed) {
            ends.push_back({i, contours[i].pieces.front().from});
            ends.push_back({i, contours[i].pieces.back().to});
        }
    std::vector<std::tuple<double, std::size_t, std::size_t>> pairs;
    for (std::size_t a = 0; a < ends.size(); ++a)
        for (std::size_t b = a + 1; b < ends.size(); ++b) {
            const double distance = apart(ends[a].at, ends[b].at);
            const auto &own = contours[ends[a].contour];
            const bool short_line = ends[a].contour == ends[b].contour && own.pieces.size() == 1 && own.pieces.front().form == Form::line;
            if (distance <= GAP && !short_line)
                pairs.emplace_back(distance, a, b);
        }
    std::sort(pairs.begin(), pairs.end());
    std::vector<bool> taken(ends.size());
    std::vector<Gap> gaps;
    for (const auto &[distance, a, b] : pairs) {
        if (taken[a] || taken[b])
            continue;
        taken[a] = taken[b] = true;
        gaps.push_back({.from = ends[a].at, .to = ends[b].at, .size = distance, .first = ends[a].contour, .second = ends[b].contour});
    }
    return gaps;
}

/** The distance from a point to a polyline. */
double distance_to(const std::vector<Point> &line, Point p, bool closed) {
    double best = 1e300;
    const std::size_t count = closed ? line.size() : line.size() - 1;
    for (std::size_t i = 0; i < count; ++i) {
        const Point a = line[i], b = line[(i + 1) % line.size()], along = b - a;
        const double length = dot(along, along);
        const double t = length > 0 ? std::clamp(dot(p - a, along) / length, 0.0, 1.0) : 0;
        best = std::min(best, apart(a + along * t, p));
    }
    return line.size() == 1 ? apart(line.front(), p) : best;
}

bool same_lines(const std::vector<Point> &a, const std::vector<Point> &b, bool closed) {
    return std::all_of(a.begin(), a.end(), [&](Point p) { return distance_to(b, p, closed) <= SAME_LINES; }) &&
           std::all_of(b.begin(), b.end(), [&](Point p) { return distance_to(a, p, closed) <= SAME_LINES; });
}

bool lines_meet(const std::vector<Point> &a, bool a_closed, const std::vector<Point> &b, bool b_closed) {
    const std::size_t a_count = a_closed ? a.size() : a.size() - 1, b_count = b_closed ? b.size() : b.size() - 1;
    for (std::size_t i = 0; i < a_count; ++i) {
        const Point p = a[i], q = a[(i + 1) % a.size()];
        for (std::size_t j = 0; j < b_count; ++j)
            if (meet(p, q, b[j], b[(j + 1) % b.size()]))
                return true;
    }
    return false;
}

} // namespace

std::vector<Point> ring_of(const Contour &contour, double within) {
    auto points = trace(contour.pieces, within);
    if (contour.closed && points.size() > 1)
        points.pop_back();
    return points;
}

Flat arrange(std::vector<Piece> pieces, std::set<std::string> engraved) {
    Flat flat;
    flat.contours = chain(pieces);
    give_roles(flat.contours, engraved);
    order_and_name(flat.contours);
    flat.gaps = find_gaps(flat.contours);
    flat.engraved = std::move(engraved);
    return flat;
}

Flat close_gaps(const Flat &flat, const std::vector<std::size_t> &gaps) {
    std::vector<Piece> pieces;
    for (const auto &contour : flat.contours)
        pieces.insert(pieces.end(), contour.pieces.begin(), contour.pieces.end());
    for (const auto number : gaps)
        if (number < flat.gaps.size())
            pieces.push_back(line(flat.gaps[number].from, flat.gaps[number].to));
    return arrange(std::move(pieces), flat.engraved);
}

Operation proposed(const Flat &flat, std::size_t contour) {
    switch (flat.contours[contour].role) {
    case Role::outline:
    case Role::hole:
        return Operation::cut;
    case Role::engraving:
        return Operation::engrave;
    case Role::line:
        break;
    }
    // An open contour with a gap was meant to be closed; other lines are drawn on the part.
    const bool gappy = std::any_of(flat.gaps.begin(), flat.gaps.end(), [&](const Gap &gap) { return gap.first == contour || gap.second == contour; });
    return gappy ? Operation::cut : Operation::engrave;
}

Overlaps overlaps(const Flat &flat, const std::vector<Operation> &operations) {
    Overlaps result;
    std::vector<std::vector<Point>> rings(flat.contours.size());
    std::vector<Box> boxes(flat.contours.size());
    const auto used = [&](std::size_t i) { return i >= operations.size() || operations[i] != Operation::leave_out; };
    for (std::size_t i = 0; i < flat.contours.size(); ++i)
        if (used(i)) {
            rings[i] = ring_of(flat.contours[i]);
            boxes[i] = box_of(rings[i]);
        }
    for (std::size_t a = 0; a < rings.size(); ++a)
        for (std::size_t b = a + 1; b < rings.size(); ++b) {
            if (rings[a].empty() || rings[b].empty() || !boxes[a].touches(boxes[b], SAME_LINES))
                continue;
            const bool a_closed = flat.contours[a].closed, b_closed = flat.contours[b].closed;
            if (a_closed == b_closed && same_lines(rings[a], rings[b], a_closed))
                result.duplicates.emplace_back(a, b);
            else if (lines_meet(rings[a], a_closed, rings[b], b_closed))
                result.crossings.emplace_back(a, b);
        }
    return result;
}

} // namespace core::cutting
