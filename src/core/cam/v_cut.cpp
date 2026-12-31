/**
 * Carving with a pointed bit. For every place of the edge the largest circle is found that touches the edge there and lies inside
 * the shape; the middles of these circles are the way of the bit, and their radii say how deep it goes.
 */
#include "core/cam/v_cut.h"

#include "core/cam/pen.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;

/** The way may be this far beside the true middle, and this much deeper than there is room for, in mm: half of what C4 allows. */
constexpr double OFF = 0.01;
/** Places of the edge closer than this are not told apart any more, in mm. */
constexpr double FINE = 1e-4;
/** The edge is looked at in steps no longer than this, in mm. */
constexpr double STEP = 1;
/** Bends of the edge below this many degrees are taken for a curve that was drawn with short lines: the bit does not go into them. */
constexpr double SMOOTH = 20;
/** A line is drawn only where its two edges face each other; the way into the corners at its ends does not belong to it. */
constexpr double FACING = 150;
/** A loop shorter than this across is no way down for the bit; there it goes round inside its own cone. */
constexpr double SMALL = 0.5;

/** The largest circle at a place of the edge. */
struct Ball {
    Point centre;
    double radius = 0;
    double apart = 180; ///< The angle between the two places that it touches, in degrees, seen from its middle.
};

/** A stretch of the edge: a piece of it, or a corner that points into the shape, where the circle turns around the corner. */
struct Stretch {
    const cutting::Piece *piece = nullptr;
    Point corner = {};
    double start = 0, turn = 0; ///< Of a corner: the angles that the way to the middle has.
    double length = 0;
    double before = 0, after = 0; ///< How far the edge turns at its two ends, in radians; to the left is a corner to cut into.
};

Point pointing(double angle) { return {std::cos(angle), std::sin(angle)}; }

/** Finds the way of the middles. */
class Middles {
  public:
    /**
     * @param widest no circle is larger than this
     * @param least  the smallest angle between the places that a circle touches, in degrees; others are left out
     */
    Middles(const Space &shape, double widest, double least) : shape_(shape), widest_(widest), least_(least) {}

    /** The circles along one ring of the edge, in their order; those that count. */
    std::vector<Ball> along(const Ring &ring) const {
        std::vector<Ball> result;
        for (const auto &stretch : stretches_of(ring)) {
            const int parts = std::max(2, static_cast<int>(std::ceil(stretch.length / STEP)));
            Ball before = at(stretch, 0);
            keep(result, before);
            for (int i = 1; i <= parts; ++i) {
                const double from = static_cast<double>(i - 1) / parts, to = static_cast<double>(i) / parts;
                const Ball next = at(stretch, to);
                between(stretch, from, before, to, next, result);
                keep(result, next);
                before = next;
            }
        }
        return result;
    }

    /** Whether the bit can go straight from one circle to the other and stay between the edges. */
    bool joined(const Ball &a, const Ball &b) const {
        const double length = cutting::apart(a.centre, b.centre);
        const int parts = std::max(2, static_cast<int>(std::ceil(length / 0.1)));
        for (int i = 1; i < parts; ++i) {
            const double t = static_cast<double>(i) / parts;
            const Point p = a.centre + (b.centre - a.centre) * t;
            const double radius = a.radius + (b.radius - a.radius) * t;
            if (shape_.nearest(p).distance < radius - OFF || (radius > OFF && !shape_.holds(p)))
                return false;
        }
        return true;
    }

  private:
    static std::vector<Stretch> stretches_of(const Ring &ring) {
        std::vector<Stretch> result;
        for (std::size_t i = 0; i < ring.size(); ++i) {
            const auto &before = ring[(i + ring.size() - 1) % ring.size()], &piece = ring[i];
            const Point u = cutting::unit(cutting::heading(before, 1)), v = cutting::unit(cutting::heading(piece, 0));
            const double turn = std::atan2(cutting::cross(u, v), cutting::dot(u, v));
            if (turn < -1e-6) {
                const Point inward{-u.y, u.x};
                // As long as a turn with a circle of 1 mm, so that it is looked at in small steps.
                result.push_back({.corner = piece.from, .start = std::atan2(inward.y, inward.x), .turn = turn, .length = std::max(4.0, -turn * 8)});
            }
            result.push_back({.piece = &piece, .length = length_of(piece), .before = turn});
        }
        for (std::size_t i = 0; i < result.size(); ++i)
            result[i].after = result[(i + 1) % result.size()].before;
        return result;
    }

    Ball at(const Stretch &stretch, double t) const {
        if (!stretch.piece)
            return largest(stretch.corner, pointing(stretch.start + stretch.turn * t));
        const Point way = cutting::unit(cutting::heading(*stretch.piece, t));
        auto ball = largest(cutting::at(*stretch.piece, t), {-way.y, way.x});
        // In the corner itself there is no circle left; the ones next to it touch both sides as far apart as the edge turns.
        const double turn = t <= 0 ? stretch.before : t >= 1 ? stretch.after : 0;
        if (turn > 1e-6 && ball.radius < 1e-3)
            ball.apart = turn * 180 / std::numbers::pi;
        return ball;
    }

    /** The largest circle that touches the edge at `p`, with its middle in the direction `inward`. */
    Ball largest(Point p, Point inward) const {
        double radius = widest_;
        Point other = p - inward; // where nothing else is touched
        bool touches = false;
        for (int i = 0; i < 80; ++i) {
            const auto found = shape_.nearest(p + inward * radius);
            if (found.distance >= radius - 1e-6)
                break;
            const Point chord = found.at - p;
            const double along = cutting::dot(chord, inward);
            if (along <= 1e-12)
                break;
            const double next = cutting::dot(chord, chord) / (2 * along);
            if (next >= radius - 1e-9)
                break;
            radius = next;
            other = found.at;
            touches = true;
        }
        const Point centre = p + inward * radius;
        double angle = 180;
        if (touches && radius > 1e-9) {
            const Point a = cutting::unit(p - centre), b = cutting::unit(other - centre);
            angle = std::abs(std::atan2(cutting::cross(a, b), cutting::dot(a, b))) * 180 / std::numbers::pi;
        }
        return {centre, radius, angle};
    }

    bool counts(const Ball &ball) const { return ball.apart >= least_; }
    void keep(std::vector<Ball> &result, const Ball &ball) const {
        if (counts(ball) && (result.empty() || cutting::apart(result.back().centre, ball.centre) > FINE || std::abs(result.back().radius - ball.radius) > FINE))
            result.push_back(ball);
    }

    /** Looks closer until the way between two circles is as good as straight. */
    void between(const Stretch &stretch, double from, const Ball &a, double to, const Ball &b, std::vector<Ball> &result) const {
        if ((to - from) * stretch.length < FINE)
            return;
        const double half = (from + to) / 2;
        const Ball middle = at(stretch, half);
        const Point straight = (a.centre + b.centre) * 0.5;
        const bool good = counts(a) == counts(middle) && counts(b) == counts(middle) && cutting::apart(middle.centre, straight) < OFF / 4 && std::abs(middle.radius - (a.radius + b.radius) / 2) < OFF / 4;
        if (!good)
            between(stretch, from, a, half, middle, result);
        keep(result, middle);
        if (!good)
            between(stretch, half, middle, to, b, result);
    }

    const Space &shape_;
    double widest_, least_;
};

/** A place of the way of the tip. */
struct Place {
    Point at;
    double z = 0;
};
/** A way that is cut in one go; a closed one ends where it starts. */
struct Way {
    std::vector<Place> places;
    bool closed = false;
};

/** Leaves out the circles that lie on a straight way between others. */
std::vector<Ball> fewer(const std::vector<Ball> &all) {
    std::vector<Ball> result;
    for (std::size_t from = 0; from < all.size();) {
        result.push_back(all[from]);
        std::size_t to = from + 1;
        const auto straight = [&](std::size_t end) {
            const Point way = all[end].centre - all[from].centre;
            const double length = cutting::size(way);
            if (length < FINE)
                return false;
            for (std::size_t i = from + 1; i < end; ++i) {
                const double t = cutting::dot(all[i].centre - all[from].centre, way) / (length * length);
                if (t < 0 || t > 1 || cutting::apart(all[from].centre + way * t, all[i].centre) > OFF / 5 || std::abs(all[from].radius + (all[end].radius - all[from].radius) * t - all[i].radius) > OFF / 5)
                    return false;
            }
            return true;
        };
        while (to + 1 < all.size() && to - from < 200 && straight(to + 1))
            ++to;
        from = to;
    }
    return result;
}

/** The ways of a ring: one closed way, or several where the bit has to be lifted between them. */
std::vector<std::pair<std::vector<Ball>, bool>> runs_of(const Middles &middles, const std::vector<Ball> &all) {
    std::vector<std::size_t> breaks; // after these
    for (std::size_t i = 0; i < all.size(); ++i)
        if (!middles.joined(all[i], all[(i + 1) % all.size()]))
            breaks.push_back(i);
    std::vector<std::pair<std::vector<Ball>, bool>> result;
    if (all.empty())
        return result;
    if (breaks.empty()) {
        auto ring = all;
        ring.push_back(all.front());
        result.emplace_back(fewer(ring), true);
        return result;
    }
    for (std::size_t k = 0; k < breaks.size(); ++k) {
        std::vector<Ball> run;
        const std::size_t end = breaks[(k + 1) % breaks.size()];
        for (std::size_t i = (breaks[k] + 1) % all.size();; i = (i + 1) % all.size()) {
            run.push_back(all[i]);
            if (i == end)
                break;
        }
        result.emplace_back(fewer(run), false);
    }
    return result;
}

double long_side(const std::vector<Place> &places) {
    cutting::Box box;
    for (const auto &one : places)
        box.add(one.at);
    return std::max(box.width(), box.height());
}

/** The same way with a place wherever it crosses a height. */
std::vector<Place> split_at(const std::vector<Place> &places, double z) {
    std::vector<Place> result;
    for (std::size_t i = 0; i < places.size(); ++i) {
        if (i > 0) {
            const auto &a = places[i - 1], &b = places[i];
            if ((a.z - z) * (b.z - z) < 0 && std::min(std::abs(a.z - z), std::abs(b.z - z)) > 1e-9)
                result.push_back({a.at + (b.at - a.at) * ((z - a.z) / (b.z - a.z)), z});
        }
        result.push_back(places[i]);
    }
    return result;
}

/** Cuts the ways of a shape, layer by layer. */
class Carver {
  public:
    Carver(Path &path, const Cone &cone, const Carving &carving) : path_(path), cone_(cone), carving_(carving), pen_(path.moves, carving.top) {}

    /** `widest`: the circle with the largest radius on this way, where the bit can go down if the way is no longer than a dot. */
    void cut(Way way, const Ball &widest) {
        double lowest = carving_.top;
        for (const auto &one : way.places)
            lowest = std::min(lowest, one.z);
        if (lowest > carving_.top - 1e-6)
            return;
        const auto all = layers(carving_.top, lowest, carving_.per_pass);
        path_.layers = std::max(path_.layers, static_cast<int>(all.size()));
        double above = carving_.top;
        for (const double z : all) {
            layer(way, above, z, widest);
            above = z;
        }
    }
    void done() { pen_.lift(); }

  private:
    void layer(const Way &way, double above, double z, const Ball &widest) {
        auto places = split_at(split_at(way.places, above), z);
        for (auto &one : places)
            one.z = std::max(one.z, z);
        const auto deeper = [&](std::size_t i) { return places[i].z < above - 1e-6 || places[i + 1].z < above - 1e-6; };
        const std::size_t count = places.size() - 1; // of the ways between two places
        const auto up = std::ranges::find_if(places, [&](const Place &one) { return one.z > above - 1e-6; });
        if (up == places.end())
            return all_deeper(std::move(places), way.closed, above, widest);
        // Begins where the last layer reached down to already, so the bit never goes straight down into material.
        const auto first = way.closed ? static_cast<std::size_t>(up - places.begin()) : 0;
        bool down = false;
        for (std::size_t k = 0; k < count; ++k) {
            const std::size_t i = (first + k) % count;
            if (!deeper(i)) {
                down = false;
                continue;
            }
            if (!down && places[i].z < above - 1e-6) {
                // An open way that starts deep: from the first place that is up it goes back to the start, then on from there.
                std::size_t end = i;
                while (end < count && places[end].z < above - 1e-6)
                    ++end;
                enter(places[end], above);
                for (std::size_t j = end; j-- > i;)
                    pen_.to(places[j].at, places[j].z);
                k += end - i - 1;
                continue;
            }
            if (!down)
                enter(places[i], above);
            pen_.to(places[i + 1].at, places[i + 1].z);
            down = true;
        }
    }

    /** Over a place that is empty down to `above`, and down to it. */
    void enter(const Place &place, double above) {
        pen_.over(place.at);
        pen_.height(Motion::rapid, above + OVER);
        pen_.height(Motion::plunge, place.z);
    }

    /** All of the way is deeper than what was cut before: down in a slope along it, then once along all of it. */
    void all_deeper(std::vector<Place> places, bool closed, double above, const Ball &widest) {
        if (long_side(places) < SMALL) {
            // Hardly longer than a dot: round and round inside the cone, then along the rest.
            double lowest = places.front().z;
            for (const auto &one : places)
                lowest = std::min(lowest, one.z);
            cut_cone(pen_, widest.centre, widest.radius, cone_, {.top = above, .surface = carving_.surface, .deepest = lowest, .per_pass = carving_.per_pass}, lowest);
            const double reached = pen_.z();
            const auto closest = std::ranges::min_element(places, {}, [&](const Place &one) { return cutting::apart(one.at, widest.centre); }) - places.begin();
            for (auto i = closest; i-- > 0;)
                pen_.to(places[static_cast<std::size_t>(i)].at, std::max(places[static_cast<std::size_t>(i)].z, reached));
            for (const auto &one : places)
                pen_.to(one.at, std::max(one.z, reached));
            return;
        }
        if (!closed)
            for (std::size_t i = places.size() - 1; i-- > 0;)
                places.push_back(places[i]); // there and back
        const double slope = std::tan(RAMP * std::numbers::pi / 180) * 0.9999;
        const std::size_t count = places.size() - 1;
        pen_.over(places.front().at);
        pen_.height(Motion::rapid, above + OVER);
        double line = above + OVER; // how far down the slope is
        std::size_t left = count;   // to go once the slope has met the way
        for (std::size_t i = 0; left > 0; i = (i + 1) % count) {
            const auto &a = places[i], &b = places[i + 1];
            const double length = cutting::apart(a.at, b.at);
            if (line <= std::min(a.z, b.z) || line - length * slope <= b.z) {
                const bool on = line <= a.z + 1e-9;
                if (!on && line > a.z && length > 0) {
                    // The slope meets the way on this stretch.
                    const double t = std::clamp((line - a.z) / (length * slope + b.z - a.z), 0.0, 1.0);
                    pen_.to(a.at + (b.at - a.at) * t, a.z + (b.z - a.z) * t);
                }
                pen_.to(b.at, b.z);
                line = -1e300;
                if (on)
                    --left;
                else
                    left = count; // this one is done again from its start
            } else {
                line -= length * slope;
                pen_.to(b.at, line);
            }
        }
    }

    Path &path_;
    const Cone &cone_;
    const Carving &carving_;
    Pen pen_;
};

/** How deep the tip may go, wherever it is: as deep as said, and no wider than the bit itself. */
double lowest_of(const Cone &cone, const Carving &carving) { return std::max(carving.deepest, carving.surface - (cone.radius - cone.tip) / cone.slope()); }

/** Clears the middle of places that are wider than the deepest cut: the bit keeps far enough from the edges for its cone. */
void flatten(Path &path, const Space &shape, const Cone &cone, const Carving &carving, double floor, const std::function<bool()> &stop) {
    const double keep = cone.width_at(carving.surface - floor) / 2;
    const auto middle = shape.inset(keep);
    if (!middle || middle->empty())
        return;
    path.flat = true;
    const Cutter cutter{.radius = keep, .centre_cutting = false, .across = 0.2};
    const auto take = [&](const Depths &depths, double stepover) {
        auto part = clear(shape, cutter, depths, stepover, stop);
        path.stopped = path.stopped || part.stopped;
        path.layers = std::max(path.layers, part.layers);
        path.moves.insert(path.moves.end(), std::make_move_iterator(part.moves.begin()), std::make_move_iterator(part.moves.end()));
    };
    const double fine = 2 * (cone.tip + RIDGE * cone.slope());
    // First in wide steps, which leave ridges of half a pass; no cut takes more than a pass with them.
    const double half = std::min(carving.per_pass / 2, carving.top - floor), wide = std::min(cone.tip + half * cone.slope(), keep * 0.9);
    if (wide <= fine)
        return take({.top = carving.top, .floor = floor, .per_pass = carving.per_pass}, fine);
    take({.top = carving.top, .floor = floor, .per_pass = half}, wide);
    if (!path.stopped)
        take({.top = carving.top, .floor = floor, .per_pass = carving.per_pass, .from = floor + half}, std::min(fine, keep * 0.9));
}

/** Notes a place that is narrower than the tip, once for each stretch of them. */
void note_thin(Path &path, const std::vector<Ball> &balls, double tip) {
    const Ball *narrowest = nullptr;
    const auto close = [&] {
        if (narrowest && std::ranges::none_of(path.thin, [&](const Unreached &one) { return cutting::apart(one.at, narrowest->centre) < 2 * tip; }))
            path.thin.push_back({.at = narrowest->centre, .width = 2 * narrowest->radius});
        narrowest = nullptr;
    };
    for (const auto &one : balls) {
        if (one.radius >= tip - 1e-3 || one.apart < FACING)
            close();
        else if (!narrowest || one.radius < narrowest->radius - FINE)
            narrowest = &one;
    }
    close();
}

/** The height of the tip for a circle. */
using Height = std::function<double(const Ball &)>;

void carve(Path &path, const Space &shape, const Middles &middles, const Cone &cone, const Carving &carving, const Height &height, const std::function<bool()> &stop) {
    Carver carver(path, cone, carving);
    for (const auto &ring : shape.rings()) {
        if (stop()) {
            path.stopped = true;
            return;
        }
        const auto balls = middles.along(ring);
        note_thin(path, balls, cone.tip);
        for (const auto &[run, closed] : runs_of(middles, balls)) {
            Way way{.places = {}, .closed = closed};
            for (std::size_t i = 0; i < run.size(); ++i) {
                if (i > 0 && (run[i - 1].radius - cone.tip) * (run[i].radius - cone.tip) < 0) {
                    // Just as wide as the tip here: this is where the bit comes up to the surface.
                    const double t = (cone.tip - run[i - 1].radius) / (run[i].radius - run[i - 1].radius);
                    way.places.push_back({run[i - 1].centre + (run[i].centre - run[i - 1].centre) * t, std::max(height(run[i - 1]), height(run[i]))});
                    way.places.back().z = std::min(way.places.back().z, carving.surface);
                }
                way.places.push_back({run[i].centre, height(run[i])});
            }
            if (way.places.size() == 1)
                way.places.push_back(way.places.front());
            carver.cut(std::move(way), *std::ranges::max_element(run, {}, &Ball::radius));
        }
    }
    carver.done();
}

} // namespace

// trace: R-CAM-014.C3, R-CAM-014.C4, R-CAM-014.C5, R-CAM-014.C6, R-CAM-014.C7
Path v_carve(const Space &shape, const Cone &cone, const Carving &carving, const std::function<bool()> &stop) {
    Path path;
    const double floor = lowest_of(cone, carving), widest = cone.width_at(carving.surface - floor) / 2;
    flatten(path, shape, cone, carving, floor, stop);
    if (path.stopped)
        return path;
    // Where the shape is narrower than the tip the bit stays above it: any cut would be too wide.
    const auto height = [&](const Ball &ball) { return ball.radius <= cone.tip ? carving.top : std::max(floor, carving.surface - (ball.radius - cone.tip) / cone.slope()); };
    carve(path, shape, Middles(shape, widest, SMOOTH), cone, carving, height, stop);
    if (path.moves.empty() && !path.stopped)
        path.problem = "All of this is narrower than the tip of the bit.";
    return path;
}

// trace: R-CAM-014.C2, R-CAM-014.C8
Path engrave(const Space &shape, const Cone &cone, const Carving &carving, double line, const std::function<bool()> &stop) {
    Path path;
    const double floor = std::max(lowest_of(cone, carving), carving.surface - cone.depth_for(line));
    const auto height = [&](const Ball &ball) { return std::max(floor, carving.surface - std::max(SCRATCH, cone.depth_for(2 * ball.radius))); };
    // A line narrower than the tip has its bit at the least depth everywhere.
    const double shallow = std::min(floor, carving.surface - SCRATCH);
    const auto at = [&](const Ball &ball) { return ball.radius <= cone.tip ? std::max(shallow, carving.deepest) : height(ball); };
    carve(path, shape, Middles(shape, line / 2, FACING), cone, carving, at, stop);
    if (path.moves.empty() && !path.stopped)
        path.problem = "There is no line here to draw along.";
    return path;
}

std::optional<double> line_width(const Space &shape) {
    cutting::Box box;
    for (const auto &ring : shape.rings())
        box.add(box_of(ring));
    const Middles middles(shape, std::max(box.width(), box.height()), FACING);
    std::vector<std::pair<double, double>> widths; // with the length that has it
    double all = 0;
    for (const auto &ring : shape.rings()) {
        const auto balls = middles.along(ring);
        for (std::size_t i = 1; i < balls.size(); ++i) {
            const double length = cutting::apart(balls[i - 1].centre, balls[i].centre);
            widths.emplace_back(balls[i - 1].radius + balls[i].radius, length);
            all += length;
        }
        if (balls.size() == 1)
            widths.emplace_back(2 * balls.front().radius, 0);
    }
    if (widths.empty())
        return {};
    std::ranges::sort(widths);
    double done = 0;
    for (const auto &[width, length] : widths)
        if ((done += length) >= all / 2)
            return width;
    return widths.back().first;
}

// trace: R-CAM-014.C1
void cut_cone(Pen &pen, Point centre, double radius, const Cone &cone, const Carving &carving, double to) {
    // How far beside the middle the tip can be at a height, so that the cone just touches the circle at the surface.
    const auto room = [&](double z) { return std::max(0.0, radius - cone.tip - std::max(0.0, carving.surface - z) * cone.slope()); };
    if (cone.centre_cutting) {
        pen.over(centre);
        pen.height(Motion::rapid, carving.top + OVER);
        pen.height(Motion::plunge, to);
        return;
    }
    constexpr double TURN_BY = std::numbers::pi / 18; // a step of the way round
    /** Nearer to the middle than this the bit goes no deeper. */
    constexpr double LAST = 0.05;
    const double down = std::tan(RAMP * std::numbers::pi / 180) * 2 * std::sin(TURN_BY / 2) * 0.999;
    double angle = 0, z = carving.top + OVER, off = room(z);
    pen.over(centre + Point{off, 0});
    pen.height(Motion::rapid, z);
    const auto step = [&] {
        angle += TURN_BY;
        pen.to(centre + pointing(angle) * off, z);
    };
    while (z > to && off > LAST) {
        const double before = off;
        // As steep as the shorter of the two circles allows.
        off = std::min(before, room(z - down * before));
        z = std::max(to, z - down * off);
        off = std::min(before, room(z));
        step();
    }
    for (int i = 0; i < 36; ++i)
        step();
    pen.to(centre, z);
}

} // namespace core::cam
