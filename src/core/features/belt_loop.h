/**
 * @file
 * The way of a toothed belt round its pulleys, seen along their axes (R-MOT-006): straight runs and the arcs between them. The belt
 * is as long as its pitch line, which runs on the pitch circles of the pulleys. Lengths in mm, angles in radians.
 */
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace features::belt {

struct Point {
    double x = 0, y = 0;
};

/** The radius of the pitch circle: a tooth takes one pitch of it. */
double pitch_radius(double teeth, double pitch);

struct Wheel {
    Point at;
    double radius = 0; ///< Of the pitch circle.
};

/** The belt on one wheel, counter-clockwise from `from` for `wrap`. */
struct Arc {
    std::size_t wheel = 0; ///< Its place in what was given.
    double from = 0, wrap = 0;
};
struct Run {
    Point start, end;
    double length() const;
};

/** Counter-clockwise from the first wheel: arc, run, arc, run and so on. */
struct Loop {
    std::vector<Arc> arcs;
    std::vector<Run> runs; ///< runs[i] leaves arcs[i].
    double length = 0;
};

/** What is wrong with the wheels: the places of those it is about. */
struct Fault {
    enum class Kind { few, overlap, inside } kind = Kind::few; ///< `inside`: the belt does not reach that wheel.
    std::size_t first = 0, second = 0;
};

/** The belt round the outside of all wheels, whatever their order. */
std::variant<Loop, Fault> loop_round(const std::vector<Wheel> &wheels);

/** How many teeth of a wheel the belt holds on to. */
double teeth_in_contact(const Arc &arc, double teeth);

/**
 * How far a wheel has to go straight away from the first one for a loop of this length; below 0 towards it. Nothing when no place
 * within `most` does it.
 */
std::optional<double> move_for(const std::vector<Wheel> &wheels, std::size_t moved, double length, double most);

/** The stock length that needs the shortest move of a wheel, and that move. */
struct Stock {
    double length = 0, move = 0;
};
std::optional<Stock> nearest(const std::vector<Wheel> &wheels, std::size_t moved, const std::vector<double> &stock);

} // namespace features::belt
