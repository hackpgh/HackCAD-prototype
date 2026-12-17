#include "core/sketch/steps.h"

#include <Eigen/SparseCholesky>

#include <optional>
#include <vector>

namespace sketch::detail {

std::optional<Eigen::VectorXd> least_change(const Eigen::SparseMatrix<double> &jacobian, const Eigen::VectorXd &residual) {
    return damped_change(jacobian, residual, 1e-12); // rules that say the same thing again make J J^T singular
}

std::optional<Eigen::VectorXd> damped_change(const Eigen::SparseMatrix<double> &jacobian, const Eigen::VectorXd &residual, double damping) {
    Eigen::SparseMatrix<double> normal = jacobian * jacobian.transpose();
    for (Eigen::Index r = 0; r < normal.rows(); ++r)
        normal.coeffRef(r, r) += damping;
    Eigen::SimplicialLDLT<Eigen::SparseMatrix<double>> ldlt(normal);
    if (ldlt.info() != Eigen::Success)
        return std::nullopt;
    Eigen::VectorXd change = jacobian.transpose() * ldlt.solve(-residual);
    return change;
}

std::optional<Eigen::VectorXd> pull_along(const Eigen::SparseMatrix<double> &jacobian, Eigen::Index x, Eigen::Index y,
                                          double dx, double dy) {
    const auto m = jacobian.rows(), n = jacobian.cols();
    std::vector<Eigen::Triplet<double>> entries;
    for (Eigen::Index j = 0; j < n; ++j)
        entries.emplace_back(j, j, 1e-6 + (j == x || j == y ? 1.0 : 0.0));
    for (Eigen::Index k = 0; k < jacobian.outerSize(); ++k)
        for (Eigen::SparseMatrix<double>::InnerIterator it(jacobian, k); it; ++it) {
            entries.emplace_back(n + it.row(), it.col(), it.value());
            entries.emplace_back(it.col(), n + it.row(), it.value());
        }
    for (Eigen::Index r = 0; r < m; ++r)
        entries.emplace_back(n + r, n + r, -1e-10);
    Eigen::SparseMatrix<double> kkt(n + m, n + m);
    kkt.setFromTriplets(entries.begin(), entries.end());
    Eigen::SimplicialLDLT<Eigen::SparseMatrix<double>> ldlt(kkt);
    if (ldlt.info() != Eigen::Success)
        return std::nullopt;
    Eigen::VectorXd right = Eigen::VectorXd::Zero(n + m);
    right(x) = dx;
    right(y) = dy;
    Eigen::VectorXd change = ldlt.solve(right).head(n);
    return change;
}

std::optional<Eigen::VectorXd> out_of_reach(const Eigen::SparseMatrix<double> &jacobian, const Eigen::VectorXd &residual) {
    constexpr double little = 1e-6; // (J J^T + little)^-1 little takes a row that J reaches to almost 0, and leaves the others
    Eigen::SparseMatrix<double> normal = jacobian * jacobian.transpose();
    for (Eigen::Index r = 0; r < normal.rows(); ++r)
        normal.coeffRef(r, r) += little;
    Eigen::SimplicialLDLT<Eigen::SparseMatrix<double>> ldlt(normal);
    if (ldlt.info() != Eigen::Success)
        return std::nullopt;
    Eigen::VectorXd left = ldlt.solve(residual) * little;
    if (!left.allFinite() || left.lpNorm<Eigen::Infinity>() <= 1e-3 * residual.lpNorm<Eigen::Infinity>())
        return std::nullopt;
    return left;
}

} // namespace sketch::detail
