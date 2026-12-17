#include "core/sketch/freedom.h"

#include <Eigen/Dense>

#include <algorithm>
#include <cmath>
#include <vector>

namespace sketch::detail {
namespace {

/** A motion whose share outside the allowed ones is below this is allowed. */
constexpr double negligible = 1e-7;

/** How the numbers of an entity change when it moves by (1, 0) or (0, 1). */
Eigen::VectorXd shift(Kind kind, bool along_y) {
    Eigen::VectorXd v = Eigen::VectorXd::Zero(static_cast<Eigen::Index>(size_of(kind)));
    const Eigen::Index axis = along_y ? 1 : 0;
    v(axis) = 1;
    if (kind == Kind::line || kind == Kind::ellipse)
        v(2 + axis) = 1; // the end of a line, the focus of an ellipse
    return v;
}

/** How the numbers change when the entity turns about the origin, one radian a unit. */
Eigen::VectorXd turn(Kind kind, const std::vector<double> &n) {
    Eigen::VectorXd v = Eigen::VectorXd::Zero(static_cast<Eigen::Index>(size_of(kind)));
    v(0) = -n[1];
    v(1) = n[0];
    if (kind == Kind::line || kind == Kind::ellipse) {
        v(2) = -n[3];
        v(3) = n[2];
    }
    if (kind == Kind::arc)
        v(3) = v(4) = 1;
    return v;
}

/** The point an entity is turned about when it could turn about any: its centre, or the middle of a line. */
Eigen::Vector2d anchor(Kind kind, const std::vector<double> &n) {
    if (kind == Kind::line)
        return {(n[0] + n[2]) / 2, (n[1] + n[3]) / 2};
    return {n[0], n[1]};
}

} // namespace

std::vector<Freedom> rigid(const Outside &outside, const Shifts &shift, const Eigen::VectorXd &about_origin, const Eigen::Vector2d &nearby, Eigen::Index most) {
    std::vector<Freedom> found;
    // Moves: the combinations a x + b y of the two shifts that are allowed.
    Eigen::MatrixXd shifts(shift.x.size(), 2);
    shifts.col(0) = outside(shift.x);
    shifts.col(1) = outside(shift.y);
    const Eigen::JacobiSVD<Eigen::MatrixXd> moves(shifts, Eigen::ComputeFullV);
    const auto &spread = moves.singularValues();
    if (spread(0) <= negligible) {
        found.push_back({Freedom::Kind::move, 1, 0});
        found.push_back({Freedom::Kind::move, 0, 1});
        shifts.setZero(); // what rounding left would send the point of the turn far away
    } else if (spread(1) <= negligible) {
        Eigen::Vector2d way = moves.matrixV().col(1).normalized();
        if (std::abs(way.x()) >= std::abs(way.y()) ? way.x() < 0 : way.y() < 0)
            way = -way;
        found.push_back({Freedom::Kind::move, way.x(), way.y()});
        shifts -= shifts * way * way.transpose();
    }

    // A turn about a point c: turn about the origin plus the shift (c.y, -c.x). The point nearest the anchor that works.
    if (about_origin.size() > 0 && most > static_cast<Eigen::Index>(found.size())) {
        Eigen::MatrixXd a(shift.x.size(), 2); // columns: what c.x and c.y add
        a.col(0) = -shifts.col(1);
        a.col(1) = shifts.col(0);
        const Eigen::VectorXd b = -outside(about_origin);
        const Eigen::Vector2d c = nearby + a.completeOrthogonalDecomposition().solve(b - a * nearby);
        const Eigen::VectorXd whole = about_origin + c.y() * shift.x - c.x() * shift.y;
        if (whole.norm() > 1e-6 && (a * c - b).norm() <= 1e-6 * std::max(1.0, whole.norm())) // a circle does not change when it turns
            found.push_back({Freedom::Kind::rotate, c.x(), c.y()});
    }
    return found;
}

std::vector<Freedom> directions(Kind kind, const std::vector<double> &numbers, const Eigen::MatrixXd &motions) {
    std::vector<Freedom> found;
    if (motions.cols() == 0)
        return found;
    const Eigen::JacobiSVD<Eigen::MatrixXd> svd(motions, Eigen::ComputeThinU);
    const auto &sigma = svd.singularValues();
    Eigen::Index rank = 0;
    while (rank < sigma.size() && sigma(rank) > negligible)
        ++rank;
    if (rank == 0)
        return found;
    const Eigen::MatrixXd basis = svd.matrixU().leftCols(rank);
    const bool turns = kind == Kind::line || kind == Kind::arc || kind == Kind::ellipse;
    found = rigid([&](const Eigen::VectorXd &v) -> Eigen::VectorXd { return v - basis * (basis.transpose() * v); }, {shift(kind, false), shift(kind, true)},
                  turns ? turn(kind, numbers) : Eigen::VectorXd(), anchor(kind, numbers), rank);
    for (auto left = rank - static_cast<Eigen::Index>(found.size()); left > 0; --left)
        found.push_back({Freedom::Kind::resize, 0, 0});
    return found;
}

} // namespace sketch::detail
