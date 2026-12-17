/**
 * @file
 * What one entity can still do, from the motions that the constraints allow it (R-SKT-002 C3). Inside the solver only:
 * solver.cpp finds the motions, and this names them.
 */
#pragma once

#include "core/sketch/solver.h"

#include <Eigen/Core>

#include <functional>
#include <vector>

namespace sketch::detail {

/**
 * The independent ways in which an entity can move. `motions` has a row for each of the entity's numbers, and its
 * columns span the changes of those numbers that keep every constraint met, to first order.
 */
std::vector<Freedom> directions(Kind kind, const std::vector<double> &numbers, const Eigen::MatrixXd &motions);

/** The share of a change of some numbers that the rules do not allow. */
using Outside = std::function<Eigen::VectorXd(const Eigen::VectorXd &)>;

/** How numbers change when all that they belong to moves by (1, 0) and by (0, 1). */
struct Shifts {
    Eigen::VectorXd x, y;
};

/**
 * The moves that are allowed, two, one or none, and then the turn about the point nearest to `nearby` that works.
 * `about_origin` is how the numbers change when they turn about the origin, one radian a unit; empty for what has no turn. No
 * more than `most` ways are looked for.
 */
std::vector<Freedom> rigid(const Outside &outside, const Shifts &shift, const Eigen::VectorXd &about_origin, const Eigen::Vector2d &nearby, Eigen::Index most);

} // namespace sketch::detail
