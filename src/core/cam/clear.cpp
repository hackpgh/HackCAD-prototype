/**
 * Clearing a pocket: contours one inside the other, each worked out from the wall, joined by ways that keep the bit in the room.
 */
#include "core/cam/path.h"
#include "core/cam/pen.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <numeric>
#include <optional>
#include <tuple>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;

/** A contour of the bit, and how far it is from the wall. */
struct Lap {
    Ring ring;
    double distance = 0;
};

/** The way from one contour to another. */
struct Link {
    std::size_t from = 0, to = 0;
    Point leave = {}, arrive = {};
};

/** The nearest points of two contours, looked for at the ends and the middles of their pieces. */
std::pair<Point, Point> nearest_pair(const Ring &a, const Ring &b) {
    double best = 1e300;
    std::pair<Point, Point> result;
    const auto look = [&](const Ring &from, const Ring &to, bool swapped) {
        for (const auto &piece : from)
            for (const double t : {0.0, 0.5}) {
                const Point p = at(piece, t);
                for (const auto &other : to)
                    if (const auto one = nearest_on(other, p); one.distance < best - 1e-9) {
                        best = one.distance;
                        result = swapped ? std::pair{one.at, p} : std::pair{p, one.at};
                    }
            }
    };
    look(a, b, false);
    look(b, a, true);
    return result;
}

/** Whether all of a contour is within a distance of others: then nothing stays between them. */
bool covered(const Ring &ring, const std::vector<Ring> &by, double distance) {
    const auto points = [&] {
        std::vector<Point> result;
        for (const auto &piece : ring) {
            const int parts = std::max(1, static_cast<int>(std::ceil(length_of(piece) / 0.5)));
            for (int i = 0; i < parts; ++i)
                result.push_back(at(piece, static_cast<double>(i) / parts));
        }
        return result;
    }();
    return std::ranges::all_of(points, [&](Point p) {
        return std::ranges::any_of(by, [&](const Ring &other) { return std::ranges::any_of(other, [&](const cutting::Piece &piece) { return nearest_on(piece, p).distance <= distance; }); });
    });
}

/** The contours from the wall to the middle, no farther apart than the stepover; nothing when they cannot be worked out or it was stopped. */
std::optional<std::vector<Lap>> laps_of(const Space &room, double radius, double stepover, const std::function<bool()> &stop) {
    std::vector<Lap> result;
    const auto add = [&](const std::vector<Ring> &rings, double distance) {
        for (const auto &ring : rings)
            result.push_back({ring, distance});
    };
    auto rings = room.inset(radius);
    if (!rings)
        return {};
    for (double distance = radius; !rings->empty();) {
        if (stop())
            return {};
        add(*rings, distance);
        auto next = room.inset(distance + stepover);
        if (!next)
            return {};
        // Ways farther apart than half the bit leave peaks in the corners and in the middle: one more way goes over them.
        if (stepover > radius)
            if (const auto between = room.inset(distance + radius * 0.98); between && !std::ranges::all_of(*between, [&](const Ring &ring) { return covered(ring, *next, radius * 0.97); }))
                add(*between, distance + radius * 0.98);
        distance += stepover;
        rings = std::move(next);
    }
    return result;
}

/** Clears one connected room: the order of its contours, the same in every layer. */
struct Room {
    std::size_t entry = 0;
    double begin = 0; ///< Where along the entry it goes down.
    bool ramp = true;
    std::vector<Link> links; ///< After the entry, one for every other contour.
};

class Clearing {
  public:
    Clearing(const Space &room, const Cutter &cutter, std::vector<Lap> laps, const std::function<bool(Point)> &air) : room_(room), cutter_(cutter), laps_(std::move(laps)), air_(air) {}

    /** The rooms that are not connected at this depth; those that the bit cannot get down into go to `no_way`. */
    std::vector<Room> rooms(std::vector<Point> &no_way) {
        connect();
        std::vector<bool> seen(laps_.size());
        std::vector<Room> result;
        for (std::size_t first = 0; first < laps_.size(); ++first) {
            if (seen[first])
                continue;
            std::vector<std::size_t> members{first};
            seen[first] = true;
            for (std::size_t i = 0; i < members.size(); ++i)
                for (const auto &link : links_)
                    for (const auto [a, b] : {std::pair{link.from, link.to}, std::pair{link.to, link.from}})
                        if (a == members[i] && !seen[b]) {
                            seen[b] = true;
                            members.push_back(b);
                        }
            if (auto room = ordered(members))
                result.push_back(*std::move(room));
            else
                no_way.push_back(laps_[first].ring.front().from);
        }
        return result;
    }

    void cut(const Room &room, Pen &pen, double above, double z) const {
        const auto &entry = laps_[room.entry].ring;
        const double round = length_of(entry);
        double place = room.begin;
        pen.over(point_at(entry, place));
        pen.height(Motion::rapid, above + OVER);
        if (room.ramp) {
            place = ramp_length(above + OVER - z);
            pen.down_along(stretch(entry, 0, place), z);
        } else {
            pen.height(Motion::plunge, z);
        }
        pen.along(stretch(entry, place, place + round));
        std::size_t current = room.entry;
        for (const auto &link : room.links) {
            const auto &from = laps_[link.from].ring, &to = laps_[link.to].ring;
            if (link.from == current) {
                travel(pen, from, link.leave);
            } else {
                // Down where the bit has been in this layer already.
                pen.over(link.leave);
                pen.height(Motion::rapid, above + OVER);
                pen.height(Motion::plunge, z);
            }
            pen.to(link.arrive);
            const double start = place_on(to, link.arrive);
            pen.along(stretch(to, start, start + length_of(to)));
            current = link.to;
        }
    }

  private:
    /** Along a contour that is cut, the shorter way round. */
    static void travel(Pen &pen, const Ring &ring, Point to) {
        const double round = length_of(ring), from = place_on(ring, pen.at());
        double way = place_on(ring, to) - from;
        way -= std::floor(way / round) * round;
        if (way <= round / 2)
            pen.along(stretch(ring, from, from + way));
        else
            pen.along(backwards(stretch(ring, from + way, from + round)));
    }

    /** Every pair of neighbours with a straight way between them that keeps the bit off the wall. */
    void connect() {
        std::vector<double> distances;
        for (const auto &lap : laps_)
            distances.push_back(lap.distance);
        std::ranges::sort(distances);
        distances.erase(std::ranges::unique(distances).begin(), distances.end());
        const auto level = [&](std::size_t i) { return std::ranges::lower_bound(distances, laps_[i].distance) - distances.begin(); };
        for (std::size_t a = 0; a < laps_.size(); ++a)
            for (std::size_t b = a + 1; b < laps_.size(); ++b) {
                if (std::abs(level(a) - level(b)) > 1 || !box_of(laps_[a].ring).touches(box_of(laps_[b].ring), 2 * cutter_.radius))
                    continue;
                const auto [leave, arrive] = nearest_pair(laps_[a].ring, laps_[b].ring);
                if (apart(leave, arrive) <= 2 * cutter_.radius && room_.clearance(leave, arrive) >= laps_.front().distance - GRAZE)
                    links_.push_back({a, b, leave, arrive});
            }
    }

    // trace: R-CAM-015.C4
    /** Down beside the blank, on the outermost way that gets there. */
    std::optional<Room> from_outside(const std::vector<std::size_t> &members) const {
        std::optional<Room> room;
        for (const auto i : members) {
            if (!air_ || (room && laps_[i].distance >= laps_[room->entry].distance))
                continue;
            const auto &ring = laps_[i].ring;
            const double round = length_of(ring);
            const int parts = std::max(1, static_cast<int>(std::ceil(round / cutter_.radius)));
            for (int part = 0; part < parts; ++part)
                if (const double place = round * part / parts; air_(point_at(ring, place))) {
                    room = Room{.entry = i, .begin = place, .ramp = false, .links = {}};
                    break;
                }
        }
        return room;
    }

    // trace: R-CAM-010.C4, R-CAM-010.C5
    std::optional<Room> ordered(const std::vector<std::size_t> &members) const {
        Room room;
        const auto better = [&](std::size_t a, std::size_t b) { return std::pair(laps_[a].distance, length_of(laps_[a].ring)) < std::pair(laps_[b].distance, length_of(laps_[b].ring)); };
        std::vector<std::size_t> wide;
        std::ranges::copy_if(members, std::back_inserter(wide), [&](std::size_t i) { return extent(laps_[i].ring) >= needed_across(cutter_); });
        if (const auto outside = from_outside(members)) {
            room = *outside;
        } else if (!wide.empty()) {
            room.entry = *std::ranges::max_element(wide, better);
        } else if (cutter_.centre_cutting) {
            room.ramp = false;
            room.entry = *std::ranges::max_element(members, better);
        } else {
            return {};
        }
        std::vector<bool> cut(laps_.size());
        cut[room.entry] = true;
        for (std::size_t current = room.entry, left = members.size() - 1; left > 0; --left) {
            // First on from here, first the inner ones, first the near ones.
            std::optional<Link> best;
            const auto rank = [&](const Link &link) { return std::tuple(link.from != current, -laps_[link.to].distance, apart(link.leave, link.arrive)); };
            for (const auto &link : links_)
                for (const auto &way : {link, Link{link.to, link.from, link.arrive, link.leave}})
                    if (cut[way.from] && !cut[way.to] && (!best || rank(way) < rank(*best)))
                        best = way;
            room.links.push_back(*best);
            cut[best->to] = true;
            current = best->to;
        }
        return room;
    }

    const Space &room_;
    Cutter cutter_;
    std::vector<Lap> laps_;
    const std::function<bool(Point)> &air_;
    std::vector<Link> links_ = {};
};

} // namespace

// trace: R-CAM-010.C3
std::vector<double> layers(double top, double floor, double per_pass) {
    const int count = std::max(1, static_cast<int>(std::ceil((top - floor) / per_pass - 1e-6)));
    std::vector<double> result;
    for (int i = 1; i <= count; ++i)
        result.push_back(i == count ? floor : top - (top - floor) * i / count);
    return result;
}

// trace: R-CAM-010.C1, R-CAM-010.C2, R-CAM-010.C6, R-CAM-010.C8
Path clear(const Space &room, const Cutter &cutter, const Depths &depths, double stepover, const std::function<bool()> &stop, const std::function<bool(cutting::Point)> &air) {
    Path path;
    auto laps = laps_of(room, cutter.radius - GRAZE, stepover, stop);
    path.stopped = stop();
    if (path.stopped)
        return path;
    if (!laps) {
        path.problem = "The way of the bit cannot be worked out for this shape.";
        return path;
    }
    if (laps->empty()) {
        path.problem = "The bit does not fit.";
        return path;
    }
    Clearing clearing(room, cutter, *std::move(laps), air);
    const auto rooms = clearing.rooms(path.no_way_down);
    if (rooms.empty()) {
        path.problem = "The bit cannot get down here.";
        return path;
    }
    const double start = depths.from.value_or(depths.top);
    const auto all = layers(start, depths.floor, depths.per_pass);
    path.layers = static_cast<int>(all.size());
    Pen pen(path.moves, depths.top);
    // One room after the other, all the way down, so that the bit crosses the part less often.
    for (const auto &one : rooms) {
        double above = start;
        for (const double z : all) {
            clearing.cut(one, pen, above, z);
            above = z;
        }
    }
    pen.lift();
    return path;
}

} // namespace core::cam
