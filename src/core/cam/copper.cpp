#include "core/cam/copper.h"

#include "core/cam/crossings.h"
#include "core/groups.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <unordered_map>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using crossings::JOINT;
using cutting::Box;
using cutting::Form;
using cutting::Piece;
using cutting::Point;
using cutting::TURN;

/** What the arithmetic makes of an exact distance. */
constexpr double SLACK = 1e-7;
/** Pieces whose ends and middles are this near are the same piece. */
constexpr double SAME = 1e-5;
/** Contours shorter than this are what a crossing left over. */
constexpr double SPLINTER = 2e-3;
/** Two narrow places of the same nets this near to each other are one, in mm. */
constexpr double ONE_PLACE = 1;

/** A straight piece of the edge or of the middle line of a shape; both ends are the same for a point. */
struct Segment {
    Point from, to;
    double radius = 0;
    std::size_t shape = 0;
};

Point nearest_of(const Segment &segment, Point p) {
    const Point way = segment.to - segment.from;
    const double length = dot(way, way);
    return length > 0 ? segment.from + way * std::clamp(dot(p - segment.from, way) / length, 0.0, 1.0) : segment.from;
}

std::vector<Segment> segments_of(const Copper &copper) {
    std::vector<Segment> result;
    for (std::size_t i = 0; i < copper.size(); ++i)
        for (const auto &line : copper[i].lines) {
            const auto count = line.size();
            if (count == 1)
                result.push_back({line[0], line[0], copper[i].radius, i});
            for (std::size_t k = 0; count > 1 && k + (copper[i].area ? 0 : 1) < count; ++k)
                if (const Point to = line[(k + 1) % count]; apart(line[k], to) > 0)
                    result.push_back({line[k], to, copper[i].radius, i});
        }
    return result;
}

Box box_of(const Segment &one, double more) {
    Box box;
    const Point rim{more, more};
    box.add(one.from - rim);
    box.add(one.from + rim);
    box.add(one.to - rim);
    box.add(one.to + rim);
    return box;
}

/** What lies where: things by their boxes in a net of square cells. */
class Places {
  public:
    explicit Places(double cell) : cell_(cell) {}

    void add(std::size_t thing, const Box &box) {
        each(box, [&](std::int64_t key) { cells_[key].push_back(thing); });
        ++count_;
    }
    /** Calls once for each thing whose cells a box shares. */
    template <typename Each> void beside(const Box &box, const Each &call) const {
        if (seen_.size() < count_)
            seen_.resize(count_, 0);
        ++round_;
        each(box, [&](std::int64_t key) {
            const auto found = cells_.find(key);
            if (found == cells_.end())
                return;
            for (const auto thing : found->second)
                if (seen_[thing] != round_) {
                    seen_[thing] = round_;
                    call(thing);
                }
        });
    }

  private:
    template <typename Each> void each(const Box &box, const Each &call) const {
        const auto cell = [&](double at) { return static_cast<std::int64_t>(std::floor(at / cell_)); };
        for (auto row = cell(box.low.y); row <= cell(box.high.y); ++row)
            for (auto column = cell(box.low.x); column <= cell(box.high.x); ++column)
                call(row * 4000037 + column);
    }

    double cell_;
    std::unordered_map<std::int64_t, std::vector<std::size_t>> cells_;
    std::size_t count_ = 0;
    mutable std::vector<std::size_t> seen_;
    mutable std::size_t round_ = 0;
};

/** Cells so large that most things lie in few of them. */
double cell_for(const std::vector<Segment> &segments, double reach) {
    double sum = 0;
    for (const auto &one : segments)
        sum += apart(one.from, one.to) + 2 * one.radius;
    return std::max({0.25, 2 * reach, segments.empty() ? 1 : sum / static_cast<double>(segments.size())});
}

bool within_area(const CopperShape &shape, Point p) {
    bool in = false;
    for (const auto &ring : shape.lines)
        if (ring.size() > 2 && cutting::inside(ring, p))
            in = !in;
    return in;
}

/** The copper, for asking whether a point keeps its distance from it. */
class Field {
  public:
    Field(const Copper &copper, double reach) : copper_(copper), segments_(segments_of(copper)), places_(cell_for(segments_, reach)) {
        for (std::size_t i = 0; i < segments_.size(); ++i)
            places_.add(i, box_of(segments_[i], segments_[i].radius + reach));
        for (std::size_t i = 0; i < copper.size(); ++i)
            if (copper[i].area) {
                Box box;
                for (const auto &ring : copper[i].lines)
                    box.add(cutting::box_of(ring));
                areas_.emplace_back(i, box);
            }
    }

    const std::vector<Segment> &segments() const { return segments_; }
    const Places &places() const { return places_; }

    /** Whether a point is at least so far from all copper; the distance is no more than the reach. */
    bool free(Point p, double distance) const {
        bool clear = true;
        places_.beside({p, p}, [&](std::size_t i) { clear = clear && apart(p, nearest_of(segments_[i], p)) - segments_[i].radius >= distance; });
        return clear && std::ranges::none_of(areas_, [&](const auto &one) {
            const auto &[shape, box] = one;
            return p.x > box.low.x && p.x < box.high.x && p.y > box.low.y && p.y < box.high.y && within_area(copper_[shape], p);
        });
    }

  private:
    const Copper &copper_;
    std::vector<Segment> segments_;
    Places places_;
    std::vector<std::pair<std::size_t, Box>> areas_;
};

/** How near two pieces are, and where: along two parallel ones in the middle of where they face each other. */
CopperGap between(const Segment &a, const Segment &b) {
    if (cutting::meet(a.from, a.to, b.from, b.to))
        return {.at = nearest_of(a, b.from), .width = -(a.radius + b.radius), .one = a.shape, .other = b.shape};
    const std::array<std::pair<Point, Point>, 4> pairs{{{nearest_of(a, b.from), b.from}, {nearest_of(a, b.to), b.to}, {a.from, nearest_of(b, a.from)}, {a.to, nearest_of(b, a.to)}}};
    double least = 1e300;
    for (const auto &[on_a, on_b] : pairs)
        least = std::min(least, apart(on_a, on_b));
    Point sum_a, sum_b;
    int count = 0;
    for (const auto &[on_a, on_b] : pairs)
        if (apart(on_a, on_b) <= least + 1e-6) {
            sum_a = sum_a + on_a;
            sum_b = sum_b + on_b;
            ++count;
        }
    const Point on_a = sum_a * (1.0 / count), way = cutting::unit(sum_b * (1.0 / count) - on_a);
    return {.at = on_a + way * ((a.radius + least - b.radius) / 2), .width = least - a.radius - b.radius, .one = a.shape, .other = b.shape};
}

/** Every line and arc that a contour at the distance can consist of, with the copper on its right. */
std::vector<Piece> candidates(const std::vector<Segment> &segments, double distance) {
    std::vector<Piece> result;
    std::set<std::array<std::int64_t, 3>> circles;
    const auto number = [](double value) { return static_cast<std::int64_t>(std::llround(value / SLACK)); };
    for (const auto &one : segments) {
        const double radius = one.radius + distance;
        for (const Point end : {one.from, one.to})
            if (circles.insert({number(end.x), number(end.y), number(radius)}).second)
                result.push_back(cutting::arc(end, radius, 0, -TURN));
        if (apart(one.from, one.to) <= 0)
            continue;
        const Point by = cutting::right(cutting::unit(one.to - one.from)) * radius;
        result.push_back(cutting::line(one.from - by, one.to - by));
        result.push_back(cutting::line(one.to + by, one.from + by));
    }
    return result;
}

/** Adds where the ends of one line lie on another one: lines on one line do not cross, but one can end along the other. */
void split_at_ends(const Piece &line, const Piece &other, std::vector<double> &shares) {
    const Point way = line.to - line.from;
    const double length = size(way);
    for (const Point end : {other.from, other.to})
        if (const double t = dot(end - line.from, way) / (length * length); t > 0 && t < 1 && apart(cutting::at(line, t), end) < SAME)
            shares.push_back(t);
}

/** Finds things by a point that is known to within a little. */
class ByPoint {
  public:
    explicit ByPoint(double within) : within_(within) {}
    void add(Point p, std::size_t thing) { cells_[key(cell(p.x), cell(p.y))].push_back(thing); }
    template <typename Each> void beside(Point p, const Each &call) const {
        for (int dx = -1; dx <= 1; ++dx)
            for (int dy = -1; dy <= 1; ++dy)
                if (const auto found = cells_.find(key(cell(p.x) + dx, cell(p.y) + dy)); found != cells_.end())
                    std::ranges::for_each(found->second, call);
    }

  private:
    std::int64_t cell(double at) const { return static_cast<std::int64_t>(std::floor(at / within_)); }
    static std::int64_t key(std::int64_t x, std::int64_t y) { return y * 1000000007 + x; }

    double within_;
    std::unordered_map<std::int64_t, std::vector<std::size_t>> cells_;
};

/** Each piece once: two traces on one line give the same edge twice. The same way back is another piece. */
std::vector<Piece> once(const std::vector<Piece> &pieces) {
    std::vector<Piece> result;
    ByPoint middles(SAME);
    for (const auto &piece : pieces) {
        const Point middle = cutting::at(piece, 0.5);
        bool known = false;
        middles.beside(middle, [&](std::size_t i) {
            known = known || (apart(cutting::at(result[i], 0.5), middle) < SAME && apart(result[i].from, piece.from) < SAME && apart(result[i].to, piece.to) < SAME);
        });
        if (known)
            continue;
        middles.add(middle, result.size());
        result.push_back(piece);
    }
    return result;
}

/** Hangs pieces together at their ends; nothing when a contour stays open. */
std::optional<std::vector<Ring>> closed(const std::vector<Piece> &pieces) {
    ByPoint starts(JOINT);
    for (std::size_t i = 0; i < pieces.size(); ++i)
        starts.add(pieces[i].from, i);
    std::vector<bool> used(pieces.size());
    std::vector<Ring> rings;
    double lost = 0;
    for (std::size_t first = 0; first < pieces.size(); ++first) {
        if (used[first])
            continue;
        used[first] = true;
        Ring ring{pieces[first]};
        while (!cutting::whole(ring.front())) {
            const Point end = ring.back().to;
            std::size_t next = pieces.size();
            double best = JOINT;
            starts.beside(end, [&](std::size_t i) {
                if (const double off = used[i] ? 1e300 : apart(end, pieces[i].from); off < best) {
                    best = off;
                    next = i;
                }
            });
            if (apart(end, ring.front().from) <= best && (ring.size() > 1 || length_of(ring) > SPLINTER))
                break;
            if (next == pieces.size()) {
                const double length = length_of(ring);
                if (length > SPLINTER || (lost += length) > 5 * SPLINTER)
                    return {};
                ring.clear();
                break;
            }
            used[next] = true;
            ring.push_back(pieces[next]);
        }
        if (length_of(ring) >= 2 * SPLINTER)
            rings.push_back(std::move(ring));
    }
    // The ends meet exactly from here on.
    for (auto &ring : rings)
        for (std::size_t i = 0; ring.size() > 1 && i < ring.size(); ++i)
            if (ring[i].form == Form::line)
                ring[i].to = ring[(i + 1) % ring.size()].from;
    return rings;
}

/** How often contours go round a point, clockwise. */
int turns_around(const std::vector<std::vector<Point>> &traced, const std::vector<Box> &boxes, Point p) {
    int turns = 0;
    for (std::size_t i = 0; i < traced.size(); ++i)
        if (p.x > boxes[i].low.x && p.x < boxes[i].high.x && p.y > boxes[i].low.y && p.y < boxes[i].high.y && cutting::inside(traced[i], p))
            turns += cutting::area(traced[i]) < 0 ? 1 : -1;
    return turns;
}

/** Whether the contours go once round every piece of copper: the proof that none of them is missing. */
bool goes_round(const std::vector<Ring> &rings, const std::vector<Segment> &segments) {
    std::vector<std::vector<Point>> traced;
    std::vector<Box> boxes;
    for (const auto &ring : rings) {
        traced.push_back(cutting::trace(ring, 1e-3));
        boxes.push_back(cutting::box_of(traced.back()));
    }
    return std::ranges::all_of(segments, [&](const Segment &one) { return turns_around(traced, boxes, one.from) == 1; });
}

std::optional<std::vector<Ring>> exactly_around(const Copper &copper, double distance) {
    const Field field(copper, distance);
    const auto all = candidates(field.segments(), distance);
    std::vector<Box> boxes;
    Places places(cell_for(field.segments(), distance));
    for (std::size_t i = 0; i < all.size(); ++i) {
        boxes.push_back(cutting::box_of(all[i]));
        places.add(i, boxes.back());
    }
    std::vector<Piece> kept;
    std::vector<double> unused;
    for (std::size_t i = 0; i < all.size(); ++i) {
        std::vector<double> shares{1};
        Box wider = boxes[i];
        wider.add(wider.low - Point{JOINT, JOINT});
        wider.add(wider.high + Point{JOINT, JOINT});
        places.beside(wider, [&](std::size_t j) {
            if (j == i || !boxes[i].touches(boxes[j], JOINT))
                return;
            crossings::cross_pieces(all[i], all[j], shares, unused);
            if (all[i].form == Form::line && all[j].form == Form::line)
                split_at_ends(all[i], all[j], shares);
            unused.clear();
        });
        std::ranges::sort(shares);
        const double length = length_of(all[i]);
        double from = 0;
        for (const double share : shares) {
            if ((share - from) * length < 1e-7 && share < 1)
                continue;
            if ((share - from) * length > 1e-9 && field.free(cutting::at(all[i], (from + share) / 2), distance - SLACK))
                kept.push_back(crossings::part_of(all[i], from, share));
            from = share;
        }
    }
    auto rings = closed(once(kept));
    if (rings && !goes_round(*rings, field.segments()))
        return {};
    return rings;
}

/** Which of the gaps between two nets are one place: those that are near each other, and all along the same two traces. */
Groups places_of(const Copper &copper, const std::vector<CopperGap> &gaps) {
    // Two round pads have thousands of gaps, so they go by squares: whatever is in one square is nearer than ONE_PLACE.
    constexpr double SQUARE = ONE_PLACE * 0.7;
    Groups places(gaps.size());
    std::map<std::pair<long, long>, std::vector<std::size_t>> squares;
    std::map<std::pair<std::size_t, std::size_t>, std::size_t> traces;
    for (std::size_t i = 0; i < gaps.size(); ++i) {
        const auto &gap = gaps[i];
        auto &square = squares[{std::lround(std::floor(gap.at.x / SQUARE)), std::lround(std::floor(gap.at.y / SQUARE))}];
        square.push_back(i);
        places.join(square.front(), i);
        if (!copper[gap.one].area && !copper[gap.other].area)
            places.join(traces.emplace(std::pair{gap.one, gap.other}, i).first->second, i);
    }
    const auto is_near = [&](const std::vector<std::size_t> &some, const std::vector<std::size_t> &others) {
        return std::ranges::any_of(some, [&](std::size_t i) { return std::ranges::any_of(others, [&](std::size_t j) { return apart(gaps[i].at, gaps[j].at) < ONE_PLACE; }); });
    };
    for (const auto &[at, some] : squares)
        for (long x = at.first; x <= at.first + 2; ++x)
            for (long y = at.second - 2; y <= at.second + 2; ++y)
                if (const auto other = squares.find({x, y}); other != squares.end() && places.of(some.front()) != places.of(other->second.front()) && is_near(some, other->second))
                    places.join(some.front(), other->second.front());
    return places;
}

} // namespace

double distance_to(const CopperShape &shape, Point p) {
    if (shape.area && within_area(shape, p))
        return 0;
    double least = 1e300;
    for (const auto &one : segments_of({shape}))
        least = std::min(least, apart(p, nearest_of(one, p)) - one.radius);
    return least;
}

std::vector<std::size_t> nets_of(const Copper &copper) {
    Groups groups(copper.size());
    const Field field(copper, TOUCHING);
    const auto &segments = field.segments();
    for (std::size_t i = 0; i < segments.size(); ++i)
        field.places().beside(box_of(segments[i], segments[i].radius), [&](std::size_t j) {
            if (j > i && groups.of(segments[i].shape) != groups.of(segments[j].shape) && between(segments[i], segments[j]).width <= TOUCHING)
                groups.join(segments[i].shape, segments[j].shape);
        });
    // Copper that lies within an area touches none of its edges.
    for (std::size_t i = 0; i < copper.size(); ++i)
        for (std::size_t j = 0; copper[i].area && j < copper.size(); ++j)
            if (j != i && !copper[j].lines.empty() && !copper[j].lines[0].empty() && groups.of(i) != groups.of(j) && within_area(copper[i], copper[j].lines[0][0]))
                groups.join(i, j);
    std::vector<std::size_t> result;
    for (std::size_t i = 0; i < copper.size(); ++i)
        result.push_back(groups.of(i));
    return result;
}

// trace: R-CAM-035.C6
std::vector<CopperGap> narrow_gaps(const Copper &copper, double width) {
    const auto nets = nets_of(copper);
    const Field field(copper, width);
    const auto &segments = field.segments();
    std::map<std::pair<std::size_t, std::size_t>, std::vector<CopperGap>> found;
    for (std::size_t i = 0; i < segments.size(); ++i)
        field.places().beside(box_of(segments[i], segments[i].radius), [&](std::size_t j) {
            const auto one = nets[segments[i].shape], other = nets[segments[j].shape];
            if (j <= i || one == other)
                return;
            if (const auto gap = between(segments[i], segments[j]); gap.width < width)
                found[std::minmax(one, other)].push_back(gap);
        });
    std::vector<CopperGap> result;
    for (auto &[pair, gaps] : found) {
        auto places = places_of(copper, gaps);
        std::map<std::size_t, CopperGap> narrowest;
        for (std::size_t i = 0; i < gaps.size(); ++i)
            if (const auto [at, fresh] = narrowest.emplace(places.of(i), gaps[i]); !fresh && gaps[i].width < at->second.width)
                at->second = gaps[i];
        for (const auto &[group, gap] : narrowest)
            result.push_back(gap);
    }
    std::ranges::stable_sort(result, {}, &CopperGap::width);
    return result;
}

std::optional<Around> around(const Copper &copper, double distance) {
    // Contours that just touch themselves have no clear way round; a hair nearer to the copper they are apart.
    for (const double less : {0.0, 1.3e-5, 1.3e-4, 3.1e-4, 7.7e-4, 1.9e-3})
        if (auto rings = exactly_around(copper, distance - less))
            return Around{*std::move(rings), distance - less};
    return {};
}

} // namespace core::cam
