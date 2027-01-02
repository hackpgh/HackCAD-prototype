/**
 * @file
 * The corners of a closed shape, set in groups (R-SKT-034 to R-SKT-036): finding the shape and its corners, the presets, the
 * names of the corners, how much room each side leaves, and the shape with other corners. A corner is where two lines meet;
 * an arc or a cut between them is its round or chamfer. Arcs that go on from line to line otherwise, such as the ends of a slot,
 * are not corners.
 */
#pragma once

#include "core/sketch/curves.h"
#include "core/sketch/edit.h"
#include "core/sketch/sketch.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace sketch {

/** Whether what a member picked is part of a shape whose corners can be set. */
enum class Outline { none, open, closed };

/** The shape that an entity is part of. */
struct FoundCorners {
    Outline outline = Outline::none;
    Corners shape = {};                 ///< Of a closed one: its corners and groups, as set or as they are drawn.
    std::optional<std::size_t> kept = {}; ///< Its place in Sketch::corners, when it was set before.
};

/** The closed shape of drawn lines and arcs that an entity is part of, with at least three corners. */
FoundCorners find_corners(const Sketch &sketch, const std::string &entity);

/** `all`, `top_bottom`, `left_right`, `diagonals` and `each` for four corners; `all` and `each` for others (R-SKT-034 C3). */
std::vector<std::string> presets(const Sketch &sketch, const Corners &shape);

/** "top left", "top right", "bottom right" and "bottom left" of four corners; otherwise "corner 1" and so on. */
std::vector<std::string> corner_names(const Sketch &sketch, const Corners &shape);

/** Which corners a group has, in words: "top", "left", "all", "diagonal", or their names. */
std::string where(const Sketch &sketch, const Corners &shape, const std::string &letter);

/** Where a corner is: its construction point, or the end of its lines while it has none. */
Vec corner_place(const Sketch &sketch, const Corner &corner);

/** The group of a letter; null when there is none. */
const CornerGroup *group_of(const Corners &shape, const std::string &letter);

/** The size that the corners of a group have now: the size asked for, or the largest that fits when that was too large. */
double applied(const CornerGroup &group);

/** A side with too little room for its two corners. */
struct Misfit {
    double largest = 0;               ///< The largest size of the group that fits every side, rounded down to the step.
    std::vector<std::size_t> corners; ///< The corners of the group at those sides, by their place in the shape.
    std::vector<std::string> sides;   ///< The lines that have too little room.
};

/**
 * Whether a group with a size and finish fits while the other groups keep theirs (R-SKT-036 C1, C2); `step` rounds the largest
 * down to what the project shows. Nothing when it fits.
 */
std::optional<Misfit> misfit(const Sketch &sketch, const Corners &shape, const std::string &letter, Finish finish, double size,
                             const std::function<double(double)> &step);

/**
 * The shape with the corners and groups of `wanted`, built afresh from the corner points: rounds, chamfers and sharp corners,
 * and one dimension and equal rules per group. `kept` is its place in Sketch::corners, if it has one. The groups' sizes are
 * what applied() says. Refused when the rules of the sketch do not allow it.
 */
Edit build_corners(const Sketch &sketch, Corners wanted, std::optional<std::size_t> kept);

/** Whether every shape of Sketch::corners has room for its corners as they are now, and they cut off its corners from inside. */
bool corners_fit(const Sketch &sketch);

/** Whether a group of corners is smaller than asked for, as no more fits. */
bool corners_limited(const Sketch &sketch);

/** The sketch with every corner sharp, while the shapes keep their groups: for a change that the corners would get in the way of. */
std::variant<Sketch, std::string> flatten_corners(const Sketch &sketch);

/**
 * The corners built again, each group with its size where it fits and the largest that does where it does not (R-SKT-036 C5).
 * `was` is the sketch before flatten_corners(), or the same one: a corner gets the arc, line and construction arc that it had
 * there, by their IDs, so that what was made from the shape finds it again (R-SKT-034 C10). `step` as with misfit().
 */
std::variant<Sketch, std::string> refit_corners(const Sketch &sketch, const Sketch &was, const std::function<double(double)> &step);

} // namespace sketch
