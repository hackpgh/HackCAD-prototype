/**
 * @file
 * The arithmetic of poses and errors of the joint solver: how frames follow one another, how a turn is written as a vector,
 * how the values of a joint give a pose and the other way round, and how far a pose is from what a joint allows. Only the
 * files of the solver use it.
 */
#pragma once

#include "core/assembly/solver.h"

#include <Eigen/Core>
#include <Eigen/Geometry>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <string_view>

namespace assembly::solver::detail {

using Eigen::Index;
using Eigen::Matrix3d;
using Eigen::Vector3d;
using Eigen::VectorXd;

inline constexpr double DEGREE = std::numbers::pi / 180;
inline constexpr std::size_t NONE = std::numeric_limits<std::size_t>::max();

struct Pose {
    Matrix3d turn = Matrix3d::Identity();
    Vector3d shift = Vector3d::Zero();
    Vector3d operator()(const Vector3d &point) const { return turn * point + shift; }
};
inline Pose then(const Pose &first, const Pose &second) { return {second.turn * first.turn, second.turn * first.shift + second.shift}; }
inline Pose back(const Pose &pose) { return {pose.turn.transpose(), -(pose.turn.transpose() * pose.shift)}; }

inline Vector3d vector(const kernel::Vec3 &v) { return {v.x, v.y, v.z}; }
inline Pose pose(const kernel::Motion &motion) {
    return {Eigen::Map<const Eigen::Matrix<double, 3, 3, Eigen::RowMajor>>(motion.turn.data()), vector(motion.shift)};
}
inline kernel::Motion motion(const Pose &pose) {
    kernel::Motion result{.turn = {}, .shift = {pose.shift.x(), pose.shift.y(), pose.shift.z()}};
    Eigen::Map<Eigen::Matrix<double, 3, 3, Eigen::RowMajor>>(result.turn.data()) = pose.turn;
    return result;
}

/** The turn about a vector by its length in radians. */
inline Matrix3d turn_by(const Vector3d &by) {
    const double angle = by.norm();
    return angle < 1e-300 ? Matrix3d(Matrix3d::Identity()) : Eigen::AngleAxisd(angle, by / angle).toRotationMatrix();
}
/** The vector of a turn: its axis, as long as its angle in radians, which is at most half a turn. */
inline Vector3d vector_of(const Matrix3d &turn) {
    Eigen::Quaterniond q(turn);
    if (q.w() < 0)
        q.coeffs() = -q.coeffs();
    const double sine = q.vec().norm();
    return sine < 1e-300 ? Vector3d(Vector3d::Zero()) : Vector3d(q.vec() * (2 * std::atan2(sine, q.w()) / sine));
}
/** The shortest turn that takes the z axis to a direction, as a vector in the xy plane. */
inline Vector3d tilt_to(const Vector3d &direction) {
    const double sine = std::hypot(direction.x(), direction.y());
    const double angle = std::atan2(sine, direction.z());
    if (sine < 1e-300)
        return direction.z() < 0 ? Vector3d(std::numbers::pi, 0, 0) : Vector3d(Vector3d::Zero());
    return Vector3d(-direction.y(), direction.x(), 0) * (angle / sine);
}

inline std::size_t count_of(Type type) { return freedoms(type).size(); }
inline bool turns(Type type, std::size_t freedom) { return is_turn(freedoms(type)[freedom]); }

/** Values in mm and radians, as the solver has them inside. */
using Inner = Vector3d;
inline Inner inner(Type type, const Values &values) {
    Inner result = Inner::Zero();
    for (std::size_t i = 0; i < count_of(type); ++i)
        result[static_cast<Index>(i)] = values[i] * (turns(type, i) ? DEGREE : 1);
    return result;
}
/** Rounded far below what counts, so that another processor gives the same numbers. */
inline Values outer(Type type, const Inner &values) {
    Values result{};
    for (std::size_t i = 0; i < count_of(type); ++i)
        result[i] = std::round(values[static_cast<Index>(i)] / (turns(type, i) ? DEGREE : 1) * 1e9) / 1e9 + 0.0;
    return result;
}

inline Pose pose_at(const Link &link, const Inner &v) {
    const auto about_z = [](double angle) { return Matrix3d(Eigen::AngleAxisd(angle, Vector3d::UnitZ())); };
    switch (link.type) {
    case Type::fastened: break;
    case Type::revolute: return {about_z(v[0]), Vector3d::Zero()};
    case Type::slider: return {Matrix3d::Identity(), {0, 0, v[0]}};
    case Type::cylindrical: return {about_z(v[1]), {0, 0, v[0]}};
    case Type::planar: {
        const Vector3d pivot(link.pivot.x, link.pivot.y, 0);
        const auto turn = about_z(v[2]);
        return {turn, pivot - turn * pivot + Vector3d(v[0], v[1], 0)};
    }
    case Type::ball: return {turn_by({v[0], v[1], 0}) * about_z(v[2]), Vector3d::Zero()};
    }
    return {};
}

/** The same angle, some whole turns on, as close to another as it can be. */
inline double close_to(double angle, double other) { return angle + std::round((other - angle) / (2 * std::numbers::pi)) * 2 * std::numbers::pi; }

inline Inner inner_at(const Link &link, const Pose &at, const Inner &before) {
    const double turn = std::atan2(at.turn(1, 0) - at.turn(0, 1), at.turn(0, 0) + at.turn(1, 1));
    switch (link.type) {
    case Type::fastened: break;
    case Type::revolute: return {close_to(turn, before[0]), 0, 0};
    case Type::slider: return {at.shift.z(), 0, 0};
    case Type::cylindrical: return {at.shift.z(), close_to(turn, before[1]), 0};
    case Type::planar: {
        const Vector3d pivot(link.pivot.x, link.pivot.y, 0);
        const Vector3d moved = at(pivot) - pivot;
        return {moved.x(), moved.y(), close_to(turn, before[2])};
    }
    case Type::ball: {
        const auto tilt = tilt_to(at.turn.col(2));
        const Matrix3d rest = turn_by(-tilt) * at.turn;
        return {tilt.x(), tilt.y(), close_to(std::atan2(rest(1, 0), rest(0, 0)), before[2])};
    }
    }
    return Inner::Zero();
}

/** What a joint does not allow of the motion between its frames: six numbers, a way and a turn, 0 where it is free. */
struct Error {
    Vector3d way = Vector3d::Zero(), turn = Vector3d::Zero();
};
/** Which of the six a type holds. */
struct Holds {
    std::array<bool, 3> way{}, turn{};
};
inline Holds holds_of(Type type) {
    switch (type) {
    case Type::fastened: return {{true, true, true}, {true, true, true}};
    case Type::revolute: return {{true, true, true}, {true, true, false}};
    case Type::slider: return {{true, true, false}, {true, true, true}};
    case Type::cylindrical: return {{true, true, false}, {true, true, false}};
    case Type::planar: return {{false, false, true}, {true, true, false}};
    case Type::ball: return {{true, true, true}, {false, false, false}};
    }
    return {};
}
inline Error error_at(const Link &link, const Pose &at) {
    const auto holds = holds_of(link.type);
    Error error{at.shift, holds.turn[2] ? vector_of(at.turn) : tilt_to(at.turn.col(2))};
    for (std::size_t i = 0; i < 3; ++i) {
        if (!holds.way[i])
            error.way[static_cast<Index>(i)] = 0;
        if (!holds.turn[i])
            error.turn[static_cast<Index>(i)] = 0;
    }
    return error;
}

/** How a body moves with one free movement: a turn about an axis through the origin of the project, and a way. */
struct Twist {
    Vector3d turn = Vector3d::Zero(), way = Vector3d::Zero();
    Vector3d of(const Vector3d &point) const { return turn.cross(point) + way; }
};
inline Twist about(const Vector3d &axis, const Vector3d &through) { return {axis, through.cross(axis)}; }

} // namespace assembly::solver::detail
