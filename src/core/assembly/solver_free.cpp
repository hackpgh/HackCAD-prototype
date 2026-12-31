// What is left to move of an assembly (R-ASM-012): how many ways, which ones, and which bodies have to do with each other.
#include "core/assembly/solver_system.h"

#include <Eigen/QR>
#include <Eigen/SVD>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <numeric>
#include <utility>
#include <vector>

namespace assembly::solver {
using namespace detail;

namespace {

using Eigen::MatrixXd;

/** Things that are put into groups two by two. */
class Groups {
  public:
    explicit Groups(std::size_t count) : up_(count) { std::iota(up_.begin(), up_.end(), std::size_t{0}); }
    std::size_t of(std::size_t one) {
        while (up_[one] != one)
            one = up_[one] = up_[up_[one]];
        return one;
    }
    void join(std::size_t one, std::size_t other) { up_[of(one)] = of(other); }

  private:
    std::vector<std::size_t> up_;
};

constexpr double SAME = 1e-7; ///< Below this share of the largest, a movement is a rounding.

/** What spans the columns of a matrix, as columns of length 1. */
MatrixXd span(const MatrixXd &matrix) {
    if (matrix.size() == 0 || matrix.cwiseAbs().maxCoeff() < SAME)
        return MatrixXd(matrix.rows(), 0);
    Eigen::ColPivHouseholderQR<MatrixXd> qr(matrix);
    qr.setThreshold(SAME);
    const MatrixXd q = qr.householderQ() * MatrixXd::Identity(matrix.rows(), std::min(matrix.rows(), matrix.cols()));
    return q.leftCols(qr.rank());
}

/** The movements that change none of the rows, as columns. */
MatrixXd kept_by(const MatrixXd &rows) {
    if (rows.cwiseAbs().maxCoeff() < SAME)
        return MatrixXd::Identity(rows.cols(), rows.cols());
    Eigen::ColPivHouseholderQR<MatrixXd> qr(rows.transpose());
    qr.setThreshold(SAME);
    const MatrixXd q = qr.householderQ() * MatrixXd::Identity(rows.cols(), rows.cols());
    return q.rightCols(rows.cols() - qr.rank());
}

/** The free movements that one row or another ties together, and what is left of them. */
class Left {
  public:
    explicit Left(const System &system) : system_(system), groups_(system.count()) {
        const auto rows = system.held_rows();
        for (const auto &row : rows)
            for (const auto &[column, entry] : row.entries)
                groups_.join(static_cast<std::size_t>(column), static_cast<std::size_t>(row.entries.front().first));
        std::map<std::size_t, std::vector<const Row *>> its_rows;
        for (const auto &row : rows)
            if (!row.entries.empty())
                its_rows[groups_.of(static_cast<std::size_t>(row.entries.front().first))].push_back(&row);
        place_.resize(system.count());
        for (std::size_t column = 0; column < system.count(); ++column) {
            auto &its = columns_[groups_.of(column)];
            place_[column] = static_cast<Index>(its++);
        }
        for (const auto &[group, some] : its_rows) {
            MatrixXd matrix = MatrixXd::Zero(static_cast<Index>(some.size()), static_cast<Index>(columns_[group]));
            for (std::size_t r = 0; r < some.size(); ++r)
                for (const auto &[column, entry] : some[r]->entries)
                    matrix(static_cast<Index>(r), place_[static_cast<std::size_t>(column)]) += entry;
            kept_.emplace(group, kept_by(matrix));
        }
    }

    /** How a body can move, as columns: the way of a point of it, and its turn times the size of the system. */
    MatrixXd of(std::size_t body, const Vector3d &point) {
        std::map<std::size_t, MatrixXd> moves;
        for (const auto &[column, twist] : system_.before(body)) {
            const auto group = groups_.of(static_cast<std::size_t>(column));
            auto &its = moves.try_emplace(group, MatrixXd::Zero(6, static_cast<Index>(columns_[group]))).first->second;
            its.block<3, 1>(0, place_[static_cast<std::size_t>(column)]) += twist.of(point);
            its.block<3, 1>(3, place_[static_cast<std::size_t>(column)]) += twist.turn * system_.size();
        }
        MatrixXd all(6, 0);
        for (const auto &[group, its] : moves) {
            const auto kept = kept_.find(group);
            const MatrixXd more = kept == kept_.end() ? its : MatrixXd(its * kept->second);
            const auto from = all.cols();
            all.conservativeResize(Eigen::NoChange, from + more.cols());
            all.rightCols(more.cols()) = more;
        }
        return span(all);
    }

  private:
    const System &system_;
    Groups groups_;
    std::vector<Index> place_;                  ///< Of each free movement in its group.
    std::map<std::size_t, std::size_t> columns_; ///< How many each group has.
    std::map<std::size_t, MatrixXd> kept_;
};

/** Directions that span the same as the columns, those along the axes first. */
std::vector<Vector3d> along_axes(MatrixXd ways, const std::array<Vector3d, 3> &axes) {
    std::vector<Vector3d> all;
    const auto take = [&](Vector3d way) {
        way.normalize();
        all.push_back(way);
        ways = span(ways - way * (way.transpose() * ways));
    };
    for (const auto &axis : axes)
        if (ways.cols() > 0 && (ways * (ways.transpose() * axis)).norm() > 1 - 1e-6)
            take(axis);
    while (ways.cols() > 0) {
        const auto nearest = std::ranges::max_element(axes, {}, [&](const Vector3d &axis) { return std::round((ways.transpose() * axis).norm() * 1e6); });
        take(ways * (ways.transpose() * *nearest));
    }
    return all;
}

kernel::Vec3 vec(const Vector3d &way) { return {way.x(), way.y(), way.z()}; }

} // namespace

std::vector<std::size_t> free_movements(const Assembly &assembly) {
    const System system(assembly);
    Left left(system);
    std::vector<std::size_t> counts;
    for (std::size_t body = 0; body < assembly.bodies.size(); ++body)
        counts.push_back(system.root(body) == system.root(assembly.still) ? static_cast<std::size_t>(left.of(body, system.at(body).shift).cols()) : 6);
    return counts;
}

std::vector<std::vector<FreeWay>> free_ways(const Assembly &assembly, const std::vector<Seen> &seen) {
    const System system(assembly);
    Left left(system);
    std::vector<std::vector<FreeWay>> all(assembly.bodies.size());
    for (std::size_t body = 0; body < all.size(); ++body) {
        const Vector3d centre = vector(seen[body].centre);
        const auto moves = left.of(body, centre);
        if (moves.cols() == 0)
            continue;
        std::array<Vector3d, 3> axes;
        std::ranges::transform(seen[body].axes, axes.begin(), [](const auto &axis) { return vector(axis); });
        // What turns nothing is a way; the rest are turns, each with the way of the centre that is not one of those already.
        const MatrixXd turning = moves.bottomRows(3);
        const Eigen::JacobiSVD<MatrixXd> svd(turning, Eigen::ComputeFullU | Eigen::ComputeFullV);
        const auto &sizes = svd.singularValues();
        const auto turns = static_cast<Index>(std::ranges::count_if(sizes, [](double size) { return size > 1e-6; }));
        const MatrixXd ways = span(moves.topRows(3) * svd.matrixV().rightCols(moves.cols() - turns));
        for (const auto &way : along_axes(ways, axes))
            all[body].push_back({.way = vec(way), .through = {}});
        for (const auto &axis : along_axes(svd.matrixU().leftCols(turns), axes)) {
            VectorXd share = VectorXd::Zero(moves.cols());
            for (Index i = 0; i < turns; ++i)
                share += svd.matrixV().col(i) * (svd.matrixU().col(i).dot(axis) * system.size() / sizes[i]);
            Vector3d goes = moves.topRows(3) * share;
            goes -= ways * (ways.transpose() * goes);
            all[body].push_back({.turns = true, .way = vec(axis), .through = vec(centre + axis.cross(goes))});
        }
    }
    return all;
}

std::vector<std::size_t> together_with(const Assembly &assembly, const std::vector<std::size_t> &bodies) {
    const auto root = roots(assembly);
    Groups groups(assembly.bodies.size());
    const auto join = [&](std::size_t one, std::size_t other) {
        if (root[one] != one && root[other] != other)
            groups.join(one, other);
    };
    for (const auto &link : assembly.links)
        join(link.still, link.moving);
    for (const auto &rule : assembly.rules) {
        std::vector<std::size_t> its;
        for (const auto &equation : rule.equations) {
            its.push_back(equation.on);
            for (const auto &term : equation.terms)
                its.push_back(term.body);
        }
        std::erase_if(its, [&](std::size_t body) { return root[body] == body; });
        for (const auto body : its)
            join(body, its.front());
    }
    for (const auto &ratio : assembly.ratios)
        for (const auto one : {ratio.driver.link, ratio.driven.link})
            for (const auto body : {assembly.links[one].still, assembly.links[one].moving})
                if (root[body] != body)
                    for (const auto other : {assembly.links[ratio.driver.link].still, assembly.links[ratio.driver.link].moving})
                        join(body, other);
    std::vector<bool> wanted(assembly.bodies.size());
    for (const auto body : bodies)
        wanted[groups.of(body)] = true;
    std::vector<std::size_t> all;
    for (std::size_t body = 0; body < assembly.bodies.size(); ++body)
        if (wanted[groups.of(body)])
            all.push_back(body);
    return all;
}

} // namespace assembly::solver
