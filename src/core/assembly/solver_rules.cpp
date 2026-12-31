// What holds parts beside joints (R-ASM-011): the equations of a rule, and the rows that bring the bodies there.
#include "core/assembly/solver_system.h"

#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

namespace assembly::solver {
using namespace detail;

namespace {

constexpr double SHORT = 1e-9; ///< A way that is too short to have a direction.

/** The plane of an equation in the project. */
struct Sheet {
    Vector3d x, z;
};
template <typename Bodies> Sheet sheet_of(const Bodies &at, const Equation &equation) {
    const Matrix3d turn = at(equation.on).turn;
    return {turn * vector(equation.x), turn * vector(equation.z)};
}

/** The part of a way that lies in the plane. */
Vector3d flat(const Sheet &sheet, const Vector3d &way) { return way - sheet.z.dot(way) * sheet.z; }

/** The sum of the points, each as often as its weight says. */
template <typename Bodies> Vector3d sum(const Bodies &at, const Equation &equation) {
    Vector3d all = Vector3d::Zero();
    for (const auto &term : equation.terms)
        all += term.weight * at(term.body)(vector(term.at));
    return all;
}

/** In mm or radians. */
template <typename Bodies> double value_of(const Bodies &at, const Equation &equation) {
    const auto sheet = sheet_of(at, equation);
    if (equation.asks == Asks::along)
        return sheet.x.dot(sum(at, equation));
    if (equation.asks == Asks::apart)
        return flat(sheet, sum(at, equation)).norm();
    double turned = 0;
    for (const auto &term : equation.terms) {
        const Vector3d way = at(term.body).turn * vector(term.at);
        turned += term.weight * std::atan2(sheet.z.cross(sheet.x).dot(way), sheet.x.dot(way));
    }
    return turned;
}

/** The angle within half of `again` of 0 that is as good as this one. */
double nearest(double angle, double again) { return angle - std::round(angle / again) * again; }

} // namespace

double measured(const std::vector<kernel::Motion> &bodies, const Equation &equation) {
    const double value = value_of([&](std::size_t body) { return pose(bodies[body]); }, equation);
    return equation.asks == Asks::turned ? value / DEGREE : value;
}

namespace detail {

double System::off(const Equation &equation) const {
    const double value = value_of([this](std::size_t body) -> const Pose & { return at_[body]; }, equation);
    return equation.asks == Asks::turned ? nearest(value - equation.value * DEGREE, equation.again * DEGREE) * size_ : value - equation.value;
}

Row System::row_of(const Equation &equation) const {
    const auto at = [this](std::size_t body) -> const Pose & { return at_[body]; };
    const auto sheet = sheet_of(at, equation);
    const Vector3d all = sum(at, equation);
    Row row{.entries = {}, .wanted = -off(equation)};
    std::vector<double> entries(free_.size());
    std::vector<bool> named(free_.size());
    const auto add = [&](std::size_t body, const auto &entry_of) {
        for (const auto &[column, twist] : before(body)) {
            entries[static_cast<std::size_t>(column)] += entry_of(twist);
            named[static_cast<std::size_t>(column)] = true;
        }
    };
    if (equation.asks == Asks::turned) {
        for (const auto &term : equation.terms) {
            const Vector3d way = flat(sheet, at_[term.body].turn * vector(term.at));
            const double length = way.squaredNorm();
            if (length < SHORT)
                continue; // it stands on the plane, so no turn of it can be told
            const Vector3d per = way.cross(sheet.z.cross(way)) * (term.weight * size_ / length);
            add(term.body, [&](const Twist &twist) { return per.dot(twist.turn); });
            add(equation.on, [&](const Twist &twist) { return -per.dot(twist.turn); });
        }
    } else {
        const Vector3d way = flat(sheet, all);
        const Vector3d along = equation.asks == Asks::apart && way.norm() > SHORT ? Vector3d(way.normalized()) : sheet.x;
        for (const auto &term : equation.terms)
            add(term.body, [&](const Twist &twist) { return term.weight * along.dot(twist.of(at_[term.body](vector(term.at)))); });
        add(equation.on, [&](const Twist &twist) { return twist.turn.cross(along).dot(all); }); // the plane goes along
    }
    for (std::size_t i = 0; i < entries.size(); ++i)
        if (named[i])
            row.entries.emplace_back(static_cast<Index>(i), entries[i]);
    return row;
}

} // namespace detail
} // namespace assembly::solver
