#include "core/cam/workpiece.h"

#include "core/cutting/contours.h"
#include "core/cutting/sources.h"
#include "core/kernel/cut_face.h"
#include "core/kernel/project.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <list>
#include <map>
#include <memory>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {

/** A closed line of the material at one height, around it or around a hole in it. */
struct Loop {
    Ring ring;
    std::vector<cutting::Point> points;
    bool outer = false;

    bool holds(cutting::Point p) const { return cutting::inside(points, p); }
};

/** What has been read of a body so far, by height. */
struct Workpiece::Read {
    std::list<std::pair<double, std::vector<Loop>>> heights;
};

namespace {

using cutting::Piece;
using cutting::Point;

/** How far above a floor the room is read, in mm: beside the floor itself, where the kernel would have to tell equal heights apart. */
constexpr double ABOVE = 0.005;
/** How near the lines of the room follow a curve that is no arc, in mm. */
constexpr double WITHIN = 0.002;
/** Heights this close are the same. */
constexpr double LEVEL = 1e-3;
/** How far the bit may run out over the side of the part, in mm beyond its radius. */
constexpr double RUN_OUT = 1;
/** What the walls may lean into the room before something is in the way, in mm. */
constexpr double LEAN = 0.008;
/** Shorter pieces of an outline are left out for the kernel, in mm. */
constexpr double SHORT = 2e-4;
/** More heights than this are not looked at. */
constexpr std::size_t MOST_LEVELS = 60;

const std::string IN_THE_WAY = "Something of the part is above this and in the way of the bit.";
const std::string NOT_READ = "The way of the bit cannot be worked out for this shape.";

double dot(const kernel::Vec3 &a, const kernel::Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Point flat(const kernel::Point2 &p) { return {p.x, p.y}; }

/** The arc through three points. */
Piece arc_through(Point from, Point through, Point to) {
    const Point a = through - from, b = to - from;
    const double twice = 2 * cutting::cross(a, b);
    if (std::abs(twice) < 1e-12)
        return cutting::line(from, to);
    const double aa = cutting::dot(a, a), bb = cutting::dot(b, b);
    const Point centre = from + Point{(b.y * aa - a.y * bb) / twice, (a.x * bb - b.x * aa) / twice};
    const auto angle = [&](Point p) { return std::atan2(p.y - centre.y, p.x - centre.x); };
    const double start = angle(from);
    double sweep = angle(to) - start;
    if (twice > 0 && sweep <= 0)
        sweep += cutting::TURN;
    if (twice < 0 && sweep >= 0)
        sweep -= cutting::TURN;
    auto piece = cutting::arc(centre, cutting::apart(from, centre), start, sweep);
    piece.from = from;
    piece.to = to;
    return piece;
}

Ring ring_of(const kernel::Outline &outline) {
    Ring ring;
    for (const auto &curve : outline) {
        if (const auto *line = std::get_if<kernel::Line>(&curve)) {
            if (cutting::apart(flat(line->from), flat(line->to)) > 1e-7)
                ring.push_back(cutting::line(flat(line->from), flat(line->to)));
        } else if (const auto *arc = std::get_if<kernel::Arc>(&curve)) {
            ring.push_back(arc_through(flat(arc->from), flat(arc->through), flat(arc->to)));
        } else if (const auto *circle = std::get_if<kernel::Circle>(&curve)) {
            ring.push_back(cutting::arc(flat(circle->centre), circle->radius, 0, cutting::TURN));
        }
    }
    return ring;
}

/** An outline as the kernel takes it: without the pieces that are too short for it, whose neighbours meet instead. */
kernel::Outline outline_of(const Ring &ring) {
    const auto point = [](Point p) { return kernel::Point2{p.x, p.y}; };
    if (ring.size() == 1 && cutting::whole(ring.front()))
        return {kernel::Circle{point(ring.front().centre), ring.front().radius}};
    std::vector<Piece> pieces;
    for (const auto &piece : ring) {
        if (length_of(piece) < SHORT)
            continue;
        const bool round = piece.form != cutting::Form::line;
        // An arc whose ends are near each other is told by its halves.
        if (round && std::abs(piece.sweep) > std::numbers::pi) {
            pieces.push_back(cutting::arc(piece.centre, piece.radius, piece.start, piece.sweep / 2));
            pieces.push_back(cutting::arc(piece.centre, piece.radius, piece.start + piece.sweep / 2, piece.sweep / 2));
        } else {
            pieces.push_back(piece);
        }
    }
    kernel::Outline outline;
    for (std::size_t i = 0; i < pieces.size(); ++i) {
        const auto from = pieces[i].from, to = pieces[(i + 1) % pieces.size()].from;
        if (pieces[i].form == cutting::Form::line)
            outline.emplace_back(kernel::Line{point(from), point(to)});
        else
            outline.emplace_back(kernel::Arc{point(from), point(cutting::at(pieces[i], 0.5)), point(to)});
    }
    return outline;
}

Loop loop_of(Ring ring, bool outer) {
    auto points = cutting::trace(ring, WITHIN);
    return {std::move(ring), std::move(points), outer};
}

std::optional<std::vector<Loop>> loops_at(const kernel::Shape &shape, const kernel::Plane &plane) {
    const auto cut = kernel::section(shape, plane, WITHIN);
    if (!cut)
        return std::nullopt;
    std::vector<Loop> loops;
    for (const auto &one : *cut)
        loops.push_back(loop_of(ring_of(one.outline), one.outer));
    std::erase_if(loops, [](const Loop &loop) { return loop.ring.empty(); });
    return loops;
}

/** The material of a body at a height, which is read once; nothing when the kernel cannot. */
const std::vector<Loop> *loops_of(const Workpiece &piece, double z) {
    auto &kept = piece.read->heights;
    auto found = std::ranges::find_if(kept, [&](const auto &one) { return std::abs(one.first - z) < 1e-9; });
    if (found == kept.end()) {
        auto loops = loops_at(piece.body->shape(), piece.level(z));
        if (!loops)
            return nullptr;
        found = kept.insert(kept.end(), {z, *std::move(loops)});
    }
    return &found->second;
}

/** A ring the right way round, with its number as the source; `counter` is counter-clockwise. */
Ring turned(const Loop &loop, bool counter, std::size_t number) {
    auto ring = (cutting::area(loop.points) > 0) == counter ? loop.ring : backwards(loop.ring);
    for (auto &piece : ring)
        piece.source = "ring-" + std::to_string(number);
    return ring;
}

/** Of the loops that hold a point, the innermost; none when it is outside all of them. */
const Loop *innermost(const std::vector<Loop> &loops, Point p, const Loop *but = nullptr) {
    const Loop *found = nullptr;
    for (const auto &loop : loops)
        if (&loop != but && loop.holds(p) && (!found || std::abs(cutting::area(loop.points)) < std::abs(cutting::area(found->points))))
            found = &loop;
    return found;
}

/** The free room inside a hole of the material, or around all of it within a rectangle. */
Space room_in(const std::vector<Loop> &loops, const Loop *hole, const cutting::Box &limits) {
    std::vector<Ring> rings;
    if (hole) {
        rings.push_back(turned(*hole, true, 0));
    } else {
        const Point a = limits.low, b{limits.high.x, limits.low.y}, c = limits.high, d{limits.low.x, limits.high.y};
        rings.push_back({cutting::line(a, b, OPEN), cutting::line(b, c, OPEN), cutting::line(c, d, OPEN), cutting::line(d, a, OPEN)});
    }
    for (const auto &loop : loops)
        if (loop.outer && innermost(loops, loop.points.front(), &loop) == hole)
            rings.push_back(turned(loop, false, rings.size()));
    return Space(std::move(rings));
}

cutting::Box grown(cutting::Box box, double by) {
    box.low = box.low - Point{by, by};
    box.high = box.high + Point{by, by};
    return box;
}

/** What of the loops can be told apart by a bit at a point: a hole that does not hold it counts as material, for the bit does not get into it from here. */
std::vector<Loop> seen_from(Point seed, const std::vector<Loop> &loops) {
    std::vector<Loop> result;
    for (const auto &loop : loops)
        if (loop.outer || loop.holds(seed))
            result.push_back(loop);
    return result;
}

/** Whether two heights show the same material. */
bool alike(const std::vector<Loop> &a, const std::vector<Loop> &b) {
    return std::ranges::equal(a, b, [](const Loop &one, const Loop &other) {
        return one.outer == other.outer && std::ranges::equal(one.points, other.points, [](Point p, Point q) { return cutting::apart(p, q) < 1e-7; });
    });
}

/** What is left of a rectangle beside the material of some heights, by the kernel, as flat solids. */
std::optional<std::vector<Loop>> free_loops(const std::vector<std::vector<Loop>> &heights, const cutting::Box &limits) {
    const kernel::Point2 a{limits.low.x, limits.low.y}, b{limits.high.x, limits.low.y}, c{limits.high.x, limits.high.y}, d{limits.low.x, limits.high.y};
    const kernel::Vec3 up{0, 0, 1};
    const kernel::Plane slab{{0, 0, 0}, {1, 0, 0}, up}, below{{0, 0, -1}, {1, 0, 0}, up}, middle{{0, 0, 0.5}, {1, 0, 0}, up};
    auto left = kernel::extrude({{kernel::Line{a, b}, kernel::Line{b, c}, kernel::Line{c, d}, kernel::Line{d, a}}, {}, slab}, up, 1);
    for (const auto &loops : heights)
        for (const auto &loop : loops) {
            if (!loop.outer)
                continue;
            kernel::Profile profile{outline_of(loop.ring), {}, below};
            for (const auto &hole : loops)
                if (!hole.outer && innermost(loops, hole.points.front(), &hole) == &loop)
                    profile.holes.push_back(outline_of(hole.ring));
            const auto material = kernel::extrude(profile, up, 3);
            if (!left || !material)
                return std::nullopt;
            left = kernel::combine(kernel::Boolean::cut, *left, *material);
            if (!left && left.failure().error == kernel::Error::empty_result)
                return std::vector<Loop>{};
        }
    return left ? loops_at(*left, middle) : std::nullopt;
}

/** The free room around a point, out of loops that go round the free room itself. */
std::optional<Space> free_around(const std::vector<Loop> &free, Point seed, const cutting::Box &limits) {
    const auto *outer = innermost(free, seed);
    if (!outer || !outer->outer)
        return std::nullopt;
    std::vector<Ring> rings{turned(*outer, true, 0)};
    for (const auto &loop : free)
        if (!loop.outer && innermost(free, loop.points.front(), &loop) == outer)
            rings.push_back(turned(loop, false, rings.size()));
    const auto on = [](double value, double side) { return std::abs(value - side) < 1e-6; };
    for (auto &piece : rings.front()) {
        const Point p = piece.from, q = piece.to;
        for (const auto &side : {limits.low, limits.high})
            if ((on(p.x, side.x) && on(q.x, side.x)) || (on(p.y, side.y) && on(q.y, side.y)))
                piece.source = OPEN;
    }
    return Space(std::move(rings));
}

/** A point well inside a flat face, seen on the level of the machine. */
std::optional<Point> middle_of(const Workpiece &piece, std::uint32_t face) {
    const auto edges = kernel::face_edges(piece.body->shape(), face, piece.level(0));
    if (!edges)
        return std::nullopt;
    std::set<std::string> engraved;
    std::vector<Ring> rings;
    for (const auto &contour : cutting::arrange(cutting::face_pieces(*edges, engraved)).contours)
        if (contour.closed)
            rings.push_back(contour.pieces);
    const Space space(std::move(rings));
    cutting::Box box;
    for (const auto &ring : space.rings())
        box.add(box_of(ring));
    std::optional<Point> best;
    double most = 0;
    const auto look = [&](Point p) {
        if (const double free = space.holds(p) ? space.nearest(p).distance : 0; free > most) {
            most = free;
            best = p;
        }
    };
    constexpr int GRID = 16;
    for (int i = 0; i < GRID; ++i)
        for (int j = 0; j < GRID; ++j)
            look(box.low + Point{box.width() * (i + 0.5) / GRID, box.height() * (j + 0.5) / GRID});
    for (const auto &ring : space.rings())
        for (const auto &one : ring) {
            const Point way = cutting::unit(cutting::heading(one, 0.5));
            for (const double in : {0.02, 0.2, 1.0, 3.0})
                for (const double side : {in, -in})
                    look(cutting::at(one, 0.5) + Point{-way.y, way.x} * side);
        }
    return best;
}

/** Whether something of the part lies in a room between two heights. */
std::optional<bool> blocked(const Workpiece &piece, const Space &room, double from, double to) {
    const auto inner = room.inset(LEAN);
    if (!inner)
        return std::nullopt;
    // Each room of it, with its islands: a contour that runs clockwise is one of the outer contour around it.
    std::vector<Loop> loops;
    for (const auto &ring : *inner) {
        loops.push_back(loop_of(ring, false));
        loops.back().outer = cutting::area(loops.back().points) > 0;
    }
    for (const auto &loop : loops) {
        if (!loop.outer)
            continue;
        kernel::Profile profile{outline_of(loop.ring), {}, piece.level(from)};
        for (const auto &island : loops)
            if (!island.outer && innermost(loops, island.points.front(), &island) == &loop)
                profile.holes.push_back(outline_of(island.ring));
        const auto swept = kernel::extrude(profile, piece.frame.z, to - from);
        if (!swept)
            return std::nullopt;
        const auto shared = kernel::combine(kernel::Boolean::intersect, *swept, piece.body->shape());
        if (!shared) {
            if (shared.failure().error == kernel::Error::empty_result)
                continue;
            return std::nullopt;
        }
        if (const auto size = kernel::volume_and_box(*shared); !size || size->volume > 1e-2)
            return size ? std::optional(true) : std::nullopt;
    }
    return false;
}

/** Whether something of the part stands over a room, from its floor to the top. */
std::optional<bool> covered(const Workpiece &piece, const Space &room, double z) {
    const double from = z + 2 * ABOVE;
    return from < piece.top ? blocked(piece, room, from, piece.top + 1) : false;
}

/** The heights at which a part is read to know all that stands over a floor: above each of its corners, and when that is not enough also between them and below them. */
std::vector<double> heights_above(const Workpiece &piece, double z, bool all) {
    std::vector<double> at{z, piece.top};
    for (const double corner : piece.corners)
        if (corner > z + LEVEL && corner < piece.top - LEVEL)
            at.push_back(corner);
    std::ranges::sort(at);
    at.erase(std::unique(at.begin(), at.end(), [](double a, double b) { return b - a < 4 * ABOVE; }), at.end());
    std::vector<double> result;
    for (std::size_t i = 0; i + 1 < at.size(); ++i) {
        result.push_back(at[i] + ABOVE);
        if (all)
            result.insert(result.end(), {(at[i] + at[i + 1]) / 2, at[i + 1] - ABOVE});
    }
    return result;
}

/** What is free from a floor up to the top, around a point of it. */
struct Free {
    std::optional<Space> room = {};
    bool narrowed = false; ///< Something above the floor covers a part of it.
    std::string problem = {};
};

/** What none of the heights above a floor takes; the result is held against the part itself, so that no height was left out in vain. */
Free free_at_all(const Workpiece &piece, double z, Point seed, const cutting::Box &limits, bool all_heights) {
    const auto levels = heights_above(piece, z, all_heights);
    if (levels.size() > MOST_LEVELS)
        return {.problem = IN_THE_WAY};
    std::vector<std::vector<Loop>> all;
    for (const double height : levels) {
        auto loops = loops_of(piece, height);
        if (!loops)
            return {.problem = NOT_READ};
        auto seen = seen_from(seed, *loops);
        if (std::ranges::none_of(all, [&](const auto &other) { return alike(seen, other); }))
            all.push_back(std::move(seen));
    }
    const auto loops = free_loops(all, limits);
    if (!loops)
        return {.problem = NOT_READ};
    auto room = free_around(*loops, seed, limits);
    if (!room)
        return {.problem = IN_THE_WAY};
    const auto over = covered(piece, *room, z);
    if (!over || *over)
        return {.problem = IN_THE_WAY};
    return {.room = std::move(room), .narrowed = true};
}

/** @param around the seed is outside the part, and all of the room around it is wanted */
Free free_at(const Workpiece &piece, double z, Point seed, const cutting::Box &limits, bool around) {
    const auto material = loops_of(piece, z + ABOVE);
    if (!material)
        return {.problem = NOT_READ};
    Free free;
    const auto *in = around ? nullptr : innermost(*material, seed);
    if (in && in->outer) {
        free.narrowed = true; // what is over the seed at this height may be only the round of an edge
    } else if (in || around) {
        free.room = room_in(*material, in, limits);
    } else {
        const auto loops = free_loops({seen_from(seed, *material)}, limits);
        free.room = loops ? free_around(*loops, seed, limits) : std::nullopt;
    }
    if (free.room) {
        const auto over = covered(piece, *free.room, z);
        if (!over)
            return {.problem = NOT_READ};
        if (!*over)
            return free;
    }
    // Something leans over it: what is free is only what no height of the part takes. Between two corners all heights are mostly the same.
    free = free_at_all(piece, z, seed, limits, false);
    return free.problem == IN_THE_WAY ? free_at_all(piece, z, seed, limits, true) : free;
}

/** Whether two rooms are the same one, for floors that lie in the same pocket. */
bool same(const Space &a, const Space &b) {
    return cutting::apart(a.rings().front().front().from, b.rings().front().front().from) < 1e-6 && a.rings().size() == b.rings().size();
}

/** The walls among the faces of the body that a contour is to go along. */
std::set<std::uint32_t> walls_of(const Workpiece &piece, const Chosen &chosen) {
    const auto &anatomy = piece.body->index.anatomy();
    std::set<std::uint32_t> walls;
    const auto add = [&](std::uint32_t face) {
        if (face && !piece.facing(face))
            walls.insert(face);
    };
    const auto beside = [&](std::uint32_t edge) {
        const auto &one = anatomy.edges.at(edge - 1);
        add(one.first);
        add(one.second);
    };
    for (const auto edge : chosen.edges)
        beside(edge);
    for (const auto face : chosen.faces) {
        if (!piece.facing(face)) {
            add(face);
            continue;
        }
        // Of a flat face its outside: the edges of the loop with the largest box.
        const auto edges = kernel::face_edges(piece.body->shape(), face, piece.level(0));
        if (!edges)
            continue;
        std::set<std::string> engraved;
        const auto flat = cutting::arrange(cutting::face_pieces(*edges, engraved));
        const auto outside = std::ranges::max_element(flat.contours, {}, [](const cutting::Contour &one) { return one.closed ? extent(one.pieces) : 0; });
        if (outside != flat.contours.end())
            for (const auto &one : outside->pieces)
                beside(static_cast<std::uint32_t>(std::stoul(one.source.substr(one.source.find('-') + 1))));
    }
    // A bevel or a round at the foot of a wall belongs to it: the bit has to get below that as well.
    std::set<std::uint32_t> above;
    for (std::vector<std::uint32_t> next(walls.begin(), walls.end()); !next.empty();) {
        const auto face = next.back();
        next.pop_back();
        const double low = piece.heights(face).first;
        for (const auto edge : anatomy.faces.at(face - 1)) {
            const auto &one = anatomy.edges.at(edge - 1);
            const auto other = one.first == face ? one.second : one.first;
            if (one.from && std::abs(piece.corners.at(one.from - 1) - low) < LEVEL && std::abs(piece.corners.at(one.to - 1) - low) < LEVEL && other && !piece.facing(other) &&
                piece.heights(other).first < low - LEVEL) {
                above.insert(face);
                if (walls.insert(other).second)
                    next.push_back(other);
            }
        }
    }
    for (const auto face : above)
        walls.erase(face);
    return walls;
}

/** A point of the edge at the foot of a wall. */
std::optional<Point> foot_of(const Workpiece &piece, std::uint32_t wall, double low) {
    const auto &anatomy = piece.body->index.anatomy();
    for (const auto edge : anatomy.faces.at(wall - 1)) {
        const auto &one = anatomy.edges.at(edge - 1);
        if (!one.from || !one.to || std::abs(piece.corners.at(one.from - 1) - low) > LEVEL || std::abs(piece.corners.at(one.to - 1) - low) > LEVEL)
            continue;
        const auto shadow = kernel::project(piece.body->shape(), {edge}, piece.level(0));
        if (!shadow || shadow->front().form == kernel::Shadow::Form::point)
            continue;
        std::set<std::string> engraved;
        const auto pieces = cutting::face_pieces({{.shadow = shadow->front(), .edge = edge}}, engraved);
        if (!pieces.empty())
            return cutting::at(pieces[pieces.size() / 2], 0.5);
    }
    return std::nullopt;
}

/** Whether a wall ends above the underside of the body and the body goes back under it, so that a bit beside it may go on down. */
bool stands_on_air(const Workpiece &piece, std::uint32_t wall) {
    const double low = piece.heights(wall).first;
    if (piece.facing(wall) || low < piece.bottom + LEVEL)
        return false;
    const auto &anatomy = piece.body->index.anatomy();
    return std::ranges::any_of(anatomy.faces.at(wall - 1), [&](std::uint32_t edge) {
        const auto &one = anatomy.edges.at(edge - 1);
        const auto other = one.first == wall ? one.second : one.first;
        return other && piece.facing(other) == -1 && std::abs(piece.heights(other).first - low) < LEVEL;
    });
}

/** The ring of a room that is nearest to a point. */
std::size_t ring_at(const Space &room, Point p) { return room.nearest(p).ring; }

/** Joins two contours that are to be cut at one depth. */
void add_along(Floor &floor, std::size_t ring, Side side) {
    if (std::ranges::none_of(floor.along, [&](const auto &one) { return one.first == ring; }))
        floor.along.emplace_back(ring, side);
}

/** Why a depth that somebody typed cannot be cut; nothing when it can. */
std::string too_deep(double z, double lowest) {
    return z < lowest - LEVEL ? "The depth goes deeper than the part has it here. The bit would cut into the part." : std::string();
}

} // namespace

kernel::Plane Workpiece::level(double z) const {
    const auto &[origin, x, y, up] = frame;
    return {{origin.x + up.x * z, origin.y + up.y * z, origin.z + up.z * z}, x, up};
}

int Workpiece::facing(std::uint32_t face) const {
    const auto &look = faces.at(face - 1);
    if (look.form != kernel::Form::flat || !look.direction)
        return 0;
    const double up = dot(*look.direction, frame.z);
    return up > 1 - 1e-9 ? 1 : up < -1 + 1e-9 ? -1 : 0;
}

std::pair<double, double> Workpiece::heights(std::uint32_t face) const {
    std::pair<double, double> result{1e300, -1e300};
    const auto &anatomy = body->index.anatomy();
    for (const auto edge : anatomy.faces.at(face - 1))
        for (const auto corner : {anatomy.edges.at(edge - 1).from, anatomy.edges.at(edge - 1).to})
            if (corner) {
                result.first = std::min(result.first, corners.at(corner - 1));
                result.second = std::max(result.second, corners.at(corner - 1));
            }
    return result;
}

std::optional<Workpiece> workpiece(std::shared_ptr<const attach::Body> body, const Box &blank, const Frame &frame) {
    const auto size = kernel::bounding_box(body->shape());
    const auto numbers = [&](kernel::Part part) {
        std::vector<std::uint32_t> all(body->index.count(part));
        for (std::uint32_t i = 0; i < all.size(); ++i)
            all[i] = i + 1;
        return all;
    };
    const auto faces = kernel::looks(body->shape(), kernel::Part::face, numbers(kernel::Part::face));
    const auto corners = kernel::looks(body->shape(), kernel::Part::corner, numbers(kernel::Part::corner));
    if (!size || !faces || !corners)
        return std::nullopt;
    Workpiece piece{.body = std::move(body), .frame = frame, .top = 0, .bottom = 0, .blank_top = 0, .blank_bottom = 0, .around = {}, .block = {}, .corners = {}, .faces = *faces, .read = std::make_shared<Workpiece::Read>()};
    for (const auto &corner : *corners)
        piece.corners.push_back(frame.in_machine(corner.centre).z);
    const auto low = frame.in_machine(size->low), high = frame.in_machine(size->high);
    piece.bottom = std::min(low.z, high.z);
    piece.top = std::max(low.z, high.z);
    piece.around.add(Point{low.x, low.y});
    piece.around.add(Point{high.x, high.y});
    const auto a = frame.in_machine(blank.low), b = frame.in_machine(blank.high);
    piece.blank_bottom = std::min(a.z, b.z);
    piece.blank_top = std::max(a.z, b.z);
    piece.block.add(Point{a.x, a.y});
    piece.block.add(Point{b.x, b.y});
    return piece;
}

std::vector<Round> rounds_of(const Workpiece &piece) {
    const auto loops = loops_of(piece, piece.bottom + ABOVE);
    if (!loops)
        return {};
    std::vector<Round> rounds;
    std::vector<Space> spaces;
    for (const auto &loop : *loops) {
        rounds.push_back({.outer = loop.outer, .walls = {}});
        spaces.push_back(Space({turned(loop, true, 0)}));
    }
    for (std::uint32_t face = 1; face <= piece.faces.size(); ++face) {
        const double low = piece.heights(face).first;
        if (piece.facing(face) || std::abs(low - piece.bottom) > LEVEL)
            continue;
        const auto foot = foot_of(piece, face, low);
        for (std::size_t i = 0; foot && i < rounds.size(); ++i)
            if (spaces[i].nearest(*foot).distance < 0.02) {
                rounds[i].walls.push_back(face);
                break;
            }
    }
    std::erase_if(rounds, [](const Round &one) { return one.walls.empty(); });
    for (std::uint32_t face = 1; face <= piece.faces.size(); ++face) {
        if (!stands_on_air(piece, face))
            continue;
        const auto room = contour_room(piece, {.faces = {face}, .edges = {}}, 0, {});
        const auto through = std::ranges::find_if(room.floors, &Floor::through);
        if (through != room.floors.end())
            rounds.push_back({.outer = through->along.front().second == Side::outside, .walls = {face}});
    }
    return rounds;
}

Room pocket_room(const Workpiece &piece, const Chosen &chosen, double radius, std::optional<double> depth) {
    if (chosen.faces.empty())
        return {.problem = "Choose the floor of the pocket."};
    std::map<double, std::vector<std::uint32_t>> levels; // from the lowest
    for (const auto face : chosen.faces) {
        if (piece.facing(face) != 1)
            return {.problem = piece.facing(face) == -1 ? "This face looks away from the bit. Turn the part over in another setup to reach it."
                                                        : "A pocket needs a flat floor that lies level on the machine."};
        const double z = piece.heights(face).first;
        const auto level = std::ranges::find_if(levels, [&](const auto &one) { return std::abs(one.first - z) < LEVEL; });
        (level == levels.end() ? levels[z] : level->second).push_back(face);
    }
    Room result;
    for (const auto &[lowest, faces] : levels) {
        const double z = depth ? piece.top - *depth : lowest;
        if (auto problem = too_deep(z, lowest); !problem.empty())
            return {.problem = std::move(problem)};
        if (z > piece.top - LEVEL && piece.top > piece.blank_top - LEVEL)
            return {.problem = "This is the top of the part. Choose the floor of the pocket."};
        cutting::Box limits;
        std::vector<Point> seeds;
        for (const auto face : faces) {
            const auto seed = middle_of(piece, face);
            const auto edges = kernel::face_edges(piece.body->shape(), face, piece.level(0));
            if (!seed || !edges)
                return {.problem = NOT_READ};
            seeds.push_back(*seed);
            std::set<std::string> engraved;
            for (const auto &one : cutting::face_pieces(*edges, engraved))
                limits.add(cutting::box_of(one));
        }
        limits = grown(limits, radius + RUN_OUT);
        std::vector<Floor> rooms;
        std::string problem;
        for (const auto seed : seeds) {
            const auto known = std::ranges::find_if(rooms, [&](const Floor &floor) { return floor.room.holds(seed); });
            if (known != rooms.end()) {
                known->middles.push_back(seed);
                continue;
            }
            auto free = free_at(piece, z, seed, limits, false);
            if (!free.room) {
                if (free.problem != IN_THE_WAY)
                    return {.problem = std::move(free.problem)};
                problem = std::move(free.problem); // of a floor in several pieces, another one may be reached
            }
            if ((free.narrowed || !free.room) && result.warnings.empty())
                result.warnings.emplace_back("A part of the floor lies under something else. The bit leaves it.");
            if (free.room && std::ranges::none_of(rooms, [&](const Floor &floor) { return same(floor.room, *free.room); }))
                rooms.push_back({.z = z, .room = std::move(*free.room), .middles = {seed}});
        }
        if (rooms.empty())
            return {.problem = std::move(problem)};
        result.floors.insert(result.floors.end(), std::make_move_iterator(rooms.begin()), std::make_move_iterator(rooms.end()));
    }
    std::ranges::stable_sort(result.floors, std::greater{}, &Floor::z);
    return result;
}

Room contour_room(const Workpiece &piece, const Chosen &chosen, double radius, std::optional<double> depth) {
    const auto walls = walls_of(piece, chosen);
    if (walls.empty())
        return {.problem = "Choose the outline to cut around, or the wall of an opening."};
    struct Foot {
        double z = 0;
        Point at;
    };
    std::vector<Foot> feet;
    for (const auto wall : walls) {
        const double low = piece.heights(wall).first;
        if (const auto at = foot_of(piece, wall, low))
            feet.push_back({low, *at});
    }
    if (feet.empty())
        return {.problem = "This has no edge at its foot that a flat bit can follow."};
    const double typed = depth ? piece.top - *depth : piece.bottom;
    const double lowest = std::ranges::min_element(feet, {}, &Foot::z)->z;
    for (auto &foot : feet)
        foot.z = std::max(foot.z, typed);
    std::ranges::stable_sort(feet, std::greater{}, &Foot::z);
    const auto limits = grown(piece.around, 4 * radius + 10);
    Room result;
    std::vector<Floor> floors, open; // `open` go through the blank
    double level = 1e300;
    const auto taken_by = [](std::vector<Floor> &some, Point at) {
        const auto found = std::ranges::find_if(some, [&](const Floor &floor) { return floor.room.nearest(at).distance < 0.02; });
        if (found == some.end())
            return false;
        const auto ring = ring_at(found->room, at);
        add_along(*found, ring, ring == 0 ? Side::inside : Side::outside);
        return true;
    };
    for (auto foot : feet) {
        if (level - foot.z > LEVEL) {
            result.floors.insert(result.floors.end(), std::make_move_iterator(floors.begin()), std::make_move_iterator(floors.end()));
            floors.clear();
            level = foot.z;
        }
        if (taken_by(floors, foot.at) || taken_by(open, foot.at))
            continue;
        const auto material = loops_of(piece, foot.z + ABOVE);
        if (!material || material->empty())
            return {.problem = NOT_READ};
        const Loop *nearest = nullptr;
        double distance = 1e300;
        for (const auto &loop : *material)
            for (const auto &one : loop.ring)
                if (const auto found = nearest_on(one, foot.at); found.distance < distance) {
                    distance = found.distance;
                    nearest = &loop;
                }
        // Beside the wall, on the side where the material is not.
        const auto near_wall = nearest->outer ? innermost(*material, nearest->points.front(), nearest) : nearest;
        std::optional<Point> seed = limits.low + Point{1, 1};
        if (near_wall) {
            const auto way = Space({turned(*nearest, !nearest->outer, 0)});
            seed.reset();
            for (const auto &one : way.rings().front()) {
                const Point along = cutting::unit(cutting::heading(one, 0.5));
                for (const double in : {0.02, 0.5, radius})
                    if (const Point p = cutting::at(one, 0.5) + Point{-along.y, along.x} * in; !seed && innermost(*material, p) == near_wall)
                        seed = p;
            }
            if (!seed)
                return {.problem = NOT_READ};
        }
        auto free = free_at(piece, foot.z, *seed, limits, !near_wall);
        if (!free.room)
            return {.problem = std::move(free.problem)};
        const auto ring = ring_at(*free.room, foot.at);
        if (free.room->rings()[ring].front().source == OPEN)
            return {.problem = NOT_READ};
        const Side side = ring == 0 ? Side::inside : Side::outside;
        // Under this foot there may be more room than beside it, as in an opening above a recess on the underside.
        bool through = foot.z < piece.bottom + LEVEL;
        if (!through && typed < foot.z - LEVEL) {
            const auto below = blocked(piece, *free.room, piece.bottom - 1, foot.z - 2 * ABOVE);
            if (!below)
                return {.problem = NOT_READ};
            through = !*below && typed < piece.bottom + LEVEL;
            if (!*below)
                foot.z = typed;
            else if (depth && foot.z < lowest + LEVEL)
                return {.problem = "The depth goes deeper than the part has it here. The bit would cut into the part."};
        }
        auto &into = through ? open : floors;
        into.push_back({.z = through ? piece.blank_bottom - BELOW : foot.z, .room = std::move(*free.room), .through = through});
        add_along(into.back(), ring, side);
    }
    for (auto *some : {&floors, &open})
        result.floors.insert(result.floors.end(), std::make_move_iterator(some->begin()), std::make_move_iterator(some->end()));
    std::ranges::stable_sort(result.floors, std::greater{}, &Floor::z);
    return result;
}

} // namespace core::cam
