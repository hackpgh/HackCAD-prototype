/**
 * @file
 * The two sparse steps of a drag (R-SKT-003, R-SKT-004), on the Jacobian of the constraints alone: no PlaneGCS types.
 * Inside the solver only.
 */
#pragma once

#include <Eigen/Core>
#include <Eigen/SparseCore>

#include <optional>

namespace sketch::detail {

/**
 * The least change d with J d = -r (d = J^T (J J^T)^-1 (-r)): a Gauss-Newton step of the least norm, which moves what the
 * constraints do not hold as little as it can. Nothing when J J^T cannot be factored.
 */
std::optional<Eigen::VectorXd> least_change(const Eigen::SparseMatrix<double> &jacobian, const Eigen::VectorXd &residual);

/** The same with steps that are the shorter the larger `damping` is (Levenberg and Marquardt). */
std::optional<Eigen::VectorXd> damped_change(const Eigen::SparseMatrix<double> &jacobian, const Eigen::VectorXd &residual, double damping);

/**
 * A change that moves the numbers in columns `x` and `y` by (dx, dy) as far as the constraints allow to first order
 * (J d = 0), everything else as little as it may: min |d_x - dx|^2 + |d_y - dy|^2 + e |d|^2, from its quasi-definite KKT
 * system. Nothing when that cannot be factored.
 */
std::optional<Eigen::VectorXd> pull_along(const Eigen::SparseMatrix<double> &jacobian, Eigen::Index x, Eigen::Index y,
                                          double dx, double dy);

/**
 * How much each row has to do with errors that no step takes away: the part of `residual` that lies outside of what J can reach, whose
 * rows add up to a contradiction. Nothing when the steps reach it all, as far as J tells.
 */
std::optional<Eigen::VectorXd> out_of_reach(const Eigen::SparseMatrix<double> &jacobian, const Eigen::VectorXd &residual);

} // namespace sketch::detail
