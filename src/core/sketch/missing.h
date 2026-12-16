/**
 * @file
 * What is free of the shapes of a sketch, from the motions that its rules allow (R-SKT-020 C2, R-SKT-021 C1). Inside the
 * solver only, beside freedom.h.
 */
#pragma once

#include "core/sketch/gcs_model.h"
#include "core/sketch/solver.h"

#include <Eigen/Core>

#include <vector>

namespace sketch::detail {

/** Fills in the figures and what is missing. `all` is what Model::motions() gave: its columns are orthonormal. */
void describe(Report &report, const gcs::Model &model, const Eigen::MatrixXd &all, const std::vector<Figure> &figures);

} // namespace sketch::detail
