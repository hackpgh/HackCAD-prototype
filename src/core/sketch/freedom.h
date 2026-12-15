/**
 * @file
 * What one entity can still do, from the motions that the constraints allow it (R-SKT-002 C3). Inside the solver only:
 * solver.cpp finds the motions, and this names them.
 */
#pragma once

#include "core/sketch/solver.h"

#include <Eigen/Core>

#include <vector>

namespace sketch::detail {

/**
 * The independent ways in which an entity can move. `motions` has a row for each of the entity's numbers, and its
 * columns span the changes of those numbers that keep every constraint met, to first order.
 */
std::vector<Freedom> directions(Kind kind, const std::vector<double> &numbers, const Eigen::MatrixXd &motions);

} // namespace sketch::detail
