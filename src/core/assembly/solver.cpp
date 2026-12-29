#include "core/assembly/solver.h"

#include <Eigen/Core>
#include <Eigen/Geometry>
#include <Eigen/QR>
#include <Eigen/SparseCholesky>
#include <Eigen/SparseCore>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <limits>
#include <numbers>
#include <numeric>
#include <optional>
#include <queue>
#include <string_view>
#include <utility>
#include <vector>

namespace assembly::solver {
namespace {

using Eigen::Index;
using Eigen::Matrix3d;
using Eigen::Vector3d;
using Eigen::VectorXd;

constexpr double DEGREE = std::numbers::pi / 180;
constexpr std::size_t NONE = std::numeric_limits<std::size_t>::max();

constexpr double CLOSED = 1e-10;     ///< mm: a loop is closed, no more steps.
constexpr double HELD = 2e-4;        ///< mm: a loop that no step brings closer counts as closed; R-ASM-004 C2 asks for 0.001.
constexpr double LARGEST_TURN = 0.1; ///< Radians in one step, so that a mechanism stays on its side.
constexpr int MOST_STEPS = 400;

struct Pose {
    Matrix3d turn = Matrix3d::Identity();
    Vector3d shift = Vector3d::Zero();
    Vector3d operator()(const Vector3d &point) const { return turn * point + shift; }
};
Pose then(const Pose &first, const Pose &second) { return {second.turn * first.turn, second.turn * first.shift + second.shift}; }
Pose back(const Pose &pose) { return {pose.turn.transpose(), -(pose.turn.transpose() * pose.shift)}; }

Vector3d vector(const kernel::Vec3 &v) { return {v.x, v.y, v.z}; }
Pose pose(const kernel::Motion &motion) {
    return {Eigen::Map<const Eigen::Matrix<double, 3, 3, Eigen::RowMajor>>(motion.turn.data()), vector(motion.shift)};
}
kernel::Motion motion(const Pose &pose) {
    kernel::Motion result{.turn = {}, .shift = {pose.shift.x(), pose.shift.y(), pose.shift.z()}};
    Eigen::Map<Eigen::Matrix<double, 3, 3, Eigen::RowMajor>>(result.turn.data()) = pose.turn;
    return result;
}

/** The turn about a vector by its length in radians. */
Matrix3d turn_by(const Vector3d &by) {
    const double angle = by.norm();
    return angle < 1e-300 ? Matrix3d(Matrix3d::Identity()) : Eigen::AngleAxisd(angle, by / angle).toRotationMatrix();
}
/** The vector of a turn: its axis, as long as its angle in radians, which is at most half a turn. */
Vector3d vector_of(const Matrix3d &turn) {
    Eigen::Quaterniond q(turn);
    if (q.w() < 0)
        q.coeffs() = -q.coeffs();
    const double sine = q.vec().norm();
    return sine < 1e-300 ? Vector3d(Vector3d::Zero()) : Vector3d(q.vec() * (2 * std::atan2(sine, q.w()) / sine));
}
/** The shortest turn that takes the z axis to a direction, as a vector in the xy plane. */
Vector3d tilt_to(const Vector3d &direction) {
    const double sine = std::hypot(direction.x(), direction.y());
    const double angle = std::atan2(sine, direction.z());
    if (sine < 1e-300)
        return direction.z() < 0 ? Vector3d(std::numbers::pi, 0, 0) : Vector3d(Vector3d::Zero());
    return Vector3d(-direction.y(), direction.x(), 0) * (angle / sine);
}

std::size_t count_of(Type type) { return freedoms(type).size(); }
bool turns(Type type, std::size_t freedom) { return is_turn(freedoms(type)[freedom]); }

/** Values in mm and radians, as the solver has them inside. */
using Inner = Vector3d;
Inner inner(Type type, const Values &values) {
    Inner result = Inner::Zero();
    for (std::size_t i = 0; i < count_of(type); ++i)
        result[static_cast<Index>(i)] = values[i] * (turns(type, i) ? DEGREE : 1);
    return result;
}
/** Rounded far below what counts, so that another processor gives the same numbers. */
Values outer(Type type, const Inner &values) {
    Values result{};
    for (std::size_t i = 0; i < count_of(type); ++i)
        result[i] = std::round(values[static_cast<Index>(i)] / (turns(type, i) ? DEGREE : 1) * 1e9) / 1e9 + 0.0;
    return result;
}

Pose pose_at(const Link &link, const Inner &v) {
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
double close_to(double angle, double other) { return angle + std::round((other - angle) / (2 * std::numbers::pi)) * 2 * std::numbers::pi; }

Inner inner_at(const Link &link, const Pose &at, const Inner &before) {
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
Holds holds_of(Type type) {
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
Error error_at(const Link &link, const Pose &at) {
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
Twist about(const Vector3d &axis, const Vector3d &through) { return {axis, through.cross(axis)}; }

/** One free movement of the tree. */
struct Freedom {
    std::size_t link = 0, number = 0;
    bool turns = false;
};

struct Row {
    std::vector<std::pair<Index, double>> entries;
    double wanted = 0; ///< What the entries times the step should be.
};

class System {
  public:
    explicit System(const Assembly &assembly) : assembly_(assembly) {
        for (const auto &body : assembly.bodies)
            at_.push_back(pose(body));
        for (const auto &link : assembly.links) {
            still_.push_back(pose(link.on_still));
            moving_.push_back(back(pose(link.on_moving)));
            values_.push_back(inner(link.type, link.values));
            for (const auto *frame : {&link.on_still.shift, &link.on_moving.shift})
                size_ = std::max(size_, vector(*frame).norm());
        }
        size_ = std::min(size_, 1e4);
        grow();
        place();
    }

    const std::vector<std::size_t> &closing() const { return closing_; }
    std::size_t root(std::size_t body) const { return root_[body]; }

    /** Closes the loops within the limits, with the drives held at their values. False, and nothing changed, when that fails. */
    bool close(const std::vector<Drive> &held = {}) {
        const auto before = values_;
        double last = std::numeric_limits<double>::infinity();
        int stuck = 0;
        for (int step = 0; step < 60; ++step) {
            const double off = error(held);
            if (off <= CLOSED)
                return true;
            stuck = off > last * 0.9 ? stuck + 1 : 0;
            if (stuck > 5)
                break;
            last = std::min(last, off);
            const auto change = solve(held, {}, 1);
            if (!change)
                break;
            move(*change);
        }
        if (error(held) <= HELD)
            return true;
        values_ = before;
        place();
        return false;
    }

    /** The same, trying again from a little beside where it stands: a mechanism that is stretched out has no step of its own. */
    bool close_from_beside() {
        if (close())
            return true;
        const auto before = values_;
        for (const double by : {0.05, -0.05, 0.3, -0.3}) {
            VectorXd change(static_cast<Index>(free_.size()));
            for (std::size_t i = 0; i < free_.size(); ++i)
                change[static_cast<Index>(i)] = free_[i].turns ? by * size_ * (i % 2 ? 0.6 : 1.0) : 0;
            move(change);
            if (close())
                return true;
            values_ = before;
            place();
        }
        return false;
    }

    void pull(const std::vector<Pull> &pulls) {
        double damping = 1e-4;
        double off = distance(pulls);
        for (int step = 0; step < MOST_STEPS && off > 1e-18 && damping < 1e9; ++step) {
            const auto change = solve({}, pulls, damping);
            if (!change)
                return;
            const auto before = values_;
            const double length = change->lpNorm<Eigen::Infinity>();
            move(*change);
            const double now = close() ? distance(pulls) : std::numeric_limits<double>::infinity();
            if (!(now < off) || leapt(before)) {
                values_ = before;
                place();
                if (length < 1e-9)
                    return;
                damping *= 10;
                continue;
            }
            const bool done = off - now < 1e-14 * (1 + off) && length < 1e-7;
            off = now;
            damping = std::max(damping / 100, 1e-8);
            if (done)
                return;
        }
    }

    /** False when a drive did not get to its value. */
    bool drive(const std::vector<Drive> &drives) {
        double share = 1;
        for (int step = 0; step < 10 * MOST_STEPS; ++step) {
            double largest = 0; // of the ways to go, in steps
            for (const auto &one : drives)
                largest = std::max(largest, std::abs(target(one) - value(one)) / longest(one));
            if (largest <= 1e-12)
                return true;
            const double part = std::min(1.0, share / largest);
            std::vector<Drive> held;
            for (const auto &one : drives)
                held.push_back({one.link, one.freedom, part == 1.0 ? target(one) : value(one) + (target(one) - value(one)) * part});
            const auto before = values_;
            if (close(held) && !leapt(before)) {
                share = std::min(1.0, share * 2);
                continue;
            }
            values_ = before;
            place();
            share /= 2;
            if (share < 1e-7)
                return false;
        }
        return false;
    }

    Solved result() {
        Solved solved;
        for (std::size_t i = 0; i < values_.size(); ++i) {
            solved.values.push_back(outer(assembly_.links[i].type, values_[i]));
            values_[i] = inner(assembly_.links[i].type, solved.values.back());
        }
        place(false);
        for (std::size_t i = 0; i < at_.size(); ++i)
            solved.bodies.push_back(motion(at_[i]));
        return solved;
    }

    /** The rows of the loops, for each closing link those that it holds, one below the other. */
    Eigen::MatrixXd loops(const std::vector<std::size_t> &links) const {
        std::vector<Row> rows;
        for (const auto link : links)
            add_loop(link, rows);
        Eigen::MatrixXd all = Eigen::MatrixXd::Zero(static_cast<Index>(rows.size()), static_cast<Index>(free_.size()));
        for (std::size_t r = 0; r < rows.size(); ++r)
            for (const auto &[column, entry] : rows[r].entries)
                all(static_cast<Index>(r), column) += entry;
        return all;
    }

    /** How a body moves with each free movement: six rows. */
    Eigen::MatrixXd moves(std::size_t body) const {
        Eigen::MatrixXd all = Eigen::MatrixXd::Zero(6, static_cast<Index>(free_.size()));
        for_each_before(body, [&](Index i, const Twist &twist) {
            all.block<3, 1>(0, i) = twist.of(at_[body].shift);
            all.block<3, 1>(3, i) = twist.turn * size_;
        });
        return all;
    }

  private:
    /** Makes the tree: fastened joints first, so that a joint beside one is what closes a loop, then the others as they are listed. */
    void grow() {
        const auto count = at_.size();
        std::vector<std::size_t> group(count);
        std::iota(group.begin(), group.end(), std::size_t{0});
        const auto top = [&](std::size_t body) {
            while (group[body] != body)
                body = group[body] = group[group[body]];
            return body;
        };
        std::vector<std::vector<std::size_t>> links(count);
        std::vector<bool> in_tree(assembly_.links.size());
        for (const bool fastened : {true, false})
            for (std::size_t i = 0; i < assembly_.links.size(); ++i) {
                const auto &link = assembly_.links[i];
                if ((link.type == Type::fastened) != fastened)
                    continue;
                const auto a = top(link.still), b = top(link.moving);
                if (a == b)
                    continue;
                group[std::max(a, b)] = std::min(a, b);
                in_tree[i] = true;
                links[link.still].push_back(i);
                links[link.moving].push_back(i);
            }
        for (std::size_t i = 0; i < in_tree.size(); ++i)
            if (!in_tree[i])
                closing_.push_back(i);
        before_.assign(count, NONE);
        root_.assign(count, NONE);
        first_free_.assign(assembly_.links.size(), NONE);
        std::vector<bool> moves_on(count); // on another body
        for (const auto &link : assembly_.links)
            moves_on[link.moving] = true;
        const auto spread = [&](std::size_t from) {
            if (from >= count || root_[from] != NONE)
                return;
            root_[from] = from;
            std::queue<std::size_t> open({from});
            while (!open.empty()) {
                const auto body = open.front();
                open.pop();
                order_.push_back(body);
                for (const auto i : links[body]) {
                    const auto &link = assembly_.links[i];
                    const auto next = link.still == body ? link.moving : link.still;
                    if (root_[next] != NONE)
                        continue;
                    root_[next] = from;
                    before_[next] = i;
                    first_free_[i] = free_.size();
                    for (std::size_t n = 0; n < count_of(link.type); ++n)
                        free_.push_back({i, n, turns(link.type, n)});
                    open.push(next);
                }
            }
        };
        spread(assembly_.still);
        for (const bool any : {false, true})
            for (std::size_t body = 0; body < count; ++body)
                if (any || !moves_on[body])
                    spread(body);
    }

    std::size_t other(std::size_t link, std::size_t body) const {
        const auto &its = assembly_.links[link];
        return its.still == body ? its.moving : its.still;
    }

    /** Puts every body where the values have it, and measures the values of the links that close loops. */
    void place(bool measure = true) {
        for (const auto body : order_) {
            const auto i = before_[body];
            if (i == NONE)
                continue;
            const auto &link = assembly_.links[i];
            const auto &from = at_[other(i, body)];
            const auto joint = pose_at(link, values_[i]);
            at_[body] = link.moving == body ? then(then(moving_[i], joint), then(still_[i], from))
                                            : then(then(back(still_[i]), back(joint)), then(back(moving_[i]), from));
        }
        if (measure)
            for (const auto i : closing_)
                values_[i] = inner_at(assembly_.links[i], between(i), values_[i]);
    }

    /** From the frame of the moving body to that of the still one. */
    Pose between(std::size_t i) const {
        const auto &link = assembly_.links[i];
        return then(then(back(moving_[i]), at_[link.moving]), back(then(still_[i], at_[link.still])));
    }

    /** How the moving body of a link moves against the still one with each free movement, in the project. */
    std::array<Twist, 3> twists(std::size_t i) const {
        const auto &link = assembly_.links[i];
        const auto frame = then(still_[i], at_[link.still]);
        const Vector3d x = frame.turn.col(0), y = frame.turn.col(1), z = frame.turn.col(2), &o = frame.shift;
        const Twist along{.way = z};
        switch (link.type) {
        case Type::fastened: break;
        case Type::revolute: return {about(z, o)};
        case Type::slider: return {along};
        case Type::cylindrical: return {along, about(z, o)};
        case Type::planar: return {Twist{.way = x}, Twist{.way = y}, about(z, frame(Vector3d(link.pivot.x + values_[i][0], link.pivot.y + values_[i][1], 0)))};
        case Type::ball: return {about(x, o), about(y, o), about(z, o)};
        }
        return {};
    }

    /** Every free movement between a body and the one that its tree starts with, with what the body does; turns as mm at size_. */
    template <typename Visit> void for_each_before(std::size_t body, const Visit &visit) const {
        for (auto at = body; before_[at] != NONE; at = other(before_[at], at)) {
            const auto i = before_[at];
            const auto all = twists(i);
            const double sign = assembly_.links[i].moving == at ? 1 : -1;
            for (std::size_t n = 0; n < count_of(assembly_.links[i].type); ++n) {
                const auto column = first_free_[i] + n;
                const double scale = sign / (free_[column].turns ? size_ : 1);
                visit(static_cast<Index>(column), Twist{all[n].turn * scale, all[n].way * scale});
            }
        }
    }

    /** How the moving body of a link that closes a loop moves against the still one. What both do with a movement cancels out. */
    std::vector<std::pair<Index, Twist>> against(std::size_t i) const {
        std::vector<std::pair<Index, Twist>> all;
        for_each_before(assembly_.links[i].moving, [&](Index column, const Twist &twist) { all.emplace_back(column, twist); });
        for_each_before(assembly_.links[i].still, [&](Index column, const Twist &twist) {
            const auto same = std::ranges::find(all, column, &std::pair<Index, Twist>::first);
            if (same == all.end())
                all.emplace_back(column, Twist{-twist.turn, -twist.way});
            else
                all.erase(same);
        });
        return all;
    }

    void add_loop(std::size_t i, std::vector<Row> &rows) const {
        const auto &link = assembly_.links[i];
        const auto frame = then(still_[i], at_[link.still]);
        const Vector3d point = then(back(moving_[i]), at_[link.moving]).shift;
        const auto error = error_at(link, between(i));
        const auto holds = holds_of(link.type);
        const auto all = against(i);
        for (Index n = 0; n < 3; ++n) {
            const Vector3d axis = frame.turn.col(n);
            if (holds.way[static_cast<std::size_t>(n)]) {
                Row row{.entries = {}, .wanted = -error.way[n]};
                for (const auto &[column, twist] : all)
                    row.entries.emplace_back(column, axis.dot(twist.of(point)));
                rows.push_back(std::move(row));
            }
            if (holds.turn[static_cast<std::size_t>(n)]) {
                Row row{.entries = {}, .wanted = -error.turn[n] * size_};
                for (const auto &[column, twist] : all)
                    row.entries.emplace_back(column, axis.dot(twist.turn) * size_);
                rows.push_back(std::move(row));
            }
        }
    }

    /** How a value of a link changes, turns as mm at size_. */
    Row row_of(std::size_t i, std::size_t number) const {
        const auto &link = assembly_.links[i];
        const auto n = static_cast<Index>(number);
        const bool turning = turns(link.type, number);
        const auto start = first_free_[i];
        Row row;
        if (start != NONE && link.type != Type::ball) {
            row.entries.emplace_back(static_cast<Index>(start + number), 1.0);
            return row;
        }
        const auto frame = then(still_[i], at_[link.still]);
        // Of a ball joint, a value changes with a turn about each of the axes; measured, for lack of a short formula.
        Eigen::RowVector3d tilting = Eigen::RowVector3d::Zero();
        if (link.type == Type::ball) {
            const auto now = pose_at(link, values_[i]);
            for (Index axis = 0; axis < 3; ++axis) {
                const Vector3d by = Vector3d::Unit(axis) * 1e-6;
                const auto more = inner_at(link, {turn_by(by) * now.turn, now.shift}, values_[i]);
                const auto less = inner_at(link, {turn_by(-by) * now.turn, now.shift}, values_[i]);
                tilting[axis] = (more[n] - less[n]) / 2e-6;
            }
        }
        if (start != NONE) {
            for (Index axis = 0; axis < 3; ++axis)
                row.entries.emplace_back(static_cast<Index>(start) + axis, tilting[axis]);
            return row;
        }
        const Vector3d pivot = then(back(moving_[i]), at_[link.moving])(Vector3d(link.pivot.x, link.pivot.y, 0));
        const Index axis = link.type == Type::planar && !turning ? n : 2;
        for (const auto &[column, twist] : against(i)) {
            const double entry = link.type == Type::ball ? tilting.dot(frame.turn.transpose() * twist.turn) * size_
                                 : turning               ? frame.turn.col(2).dot(twist.turn) * size_
                                                         : frame.turn.col(axis).dot(twist.of(pivot));
            row.entries.emplace_back(column, entry);
        }
        return row;
    }

    double scale(std::size_t link, std::size_t number) const { return turns(assembly_.links[link].type, number) ? size_ : 1; }
    double unit(std::size_t link, std::size_t number) const { return turns(assembly_.links[link].type, number) ? DEGREE : 1; }
    double value(const Drive &drive) const { return values_[drive.link][static_cast<Index>(drive.freedom)] / unit(drive.link, drive.freedom); }
    double target(const Drive &drive) const {
        const auto &range = assembly_.links[drive.link].ranges[drive.freedom];
        return std::clamp(drive.value, range.lowest, range.highest);
    }
    double longest(const Drive &drive) const {
        if (turns(assembly_.links[drive.link].type, drive.freedom))
            return LARGEST_TURN / DEGREE;
        return closing_.empty() ? 1e9 : LARGEST_TURN * size_;
    }

    /** How far the loops are open, values are outside their limits, and drives are from theirs, in mm: the largest. */
    double error(const std::vector<Drive> &held) const {
        double largest = 0;
        for (const auto i : closing_) {
            const auto one = error_at(assembly_.links[i], between(i));
            largest = std::max({largest, one.way.lpNorm<Eigen::Infinity>(), one.turn.lpNorm<Eigen::Infinity>() * size_});
        }
        for (std::size_t i = 0; i < values_.size(); ++i)
            for (std::size_t n = 0; n < count_of(assembly_.links[i].type); ++n)
                largest = std::max(largest, std::abs(outside(i, n, 0)));
        for (const auto &one : held)
            largest = std::max(largest, std::abs(one.value - value(one)) * unit(one.link, one.freedom) * scale(one.link, one.freedom));
        return largest;
    }

    /** What takes a value back into its limits after a change, in mm; 0 when it is within them. */
    double outside(std::size_t i, std::size_t number, double change) const {
        const auto &range = assembly_.links[i].ranges[number];
        const double by = unit(i, number) * scale(i, number);
        const double at = values_[i][static_cast<Index>(number)] * scale(i, number) + change;
        return at < range.lowest * by ? range.lowest * by - at : at > range.highest * by ? range.highest * by - at : 0;
    }

    double distance(const std::vector<Pull> &pulls) const {
        double sum = 0;
        for (const auto &one : pulls)
            sum += (at_[one.body](vector(one.point)) - vector(one.to)).squaredNorm();
        return sum;
    }

    /** Whether a turn went further than a few steps would: then the loops closed on another side. */
    bool leapt(const std::vector<Inner> &before) const {
        for (const auto &one : free_)
            if (one.turns && std::abs(values_[one.link][static_cast<Index>(one.number)] - before[one.link][static_cast<Index>(one.number)]) > 6 * LARGEST_TURN &&
                assembly_.links[one.link].type != Type::ball && !closing_.empty())
                return true;
        return false;
    }

    /** Changes the values of the tree, no turn by more than one step. */
    void move(const VectorXd &change) {
        double largest = 0;
        for (std::size_t i = 0; i < free_.size(); ++i)
            if (free_[i].turns)
                largest = std::max(largest, std::abs(change[static_cast<Index>(i)]) / size_);
        const double share = largest > LARGEST_TURN ? LARGEST_TURN / largest : 1;
        for (std::size_t i = 0; i < free_.size(); ++i) {
            const auto &[link, number, turning] = free_[i];
            const auto &its = assembly_.links[link];
            auto &values = values_[link];
            if (its.type == Type::ball) {
                if (number > 0)
                    continue;
                const Vector3d by = change.segment<3>(static_cast<Index>(i)) * (share / size_);
                values = inner_at(its, {turn_by(by) * pose_at(its, values).turn, Vector3d::Zero()}, values);
            } else {
                values[static_cast<Index>(number)] += change[static_cast<Index>(i)] * share / (turning ? size_ : 1);
            }
        }
        // What went over a limit by a rounding is put on it.
        for (const auto &[link, number, turning] : free_) {
            auto &value = values_[link][static_cast<Index>(number)];
            if (const auto &range = assembly_.links[link].ranges[number]; std::abs(outside(link, number, 0)) < 1e-9)
                value = std::clamp(value, range.lowest * unit(link, number), range.highest * unit(link, number));
        }
        place();
    }

    /**
     * The least change that closes the loops to first order and keeps the limits and the drives, and draws the pulled points as far
     * as it may. A limit that would be passed counts as an equation, until its force would draw instead of hold.
     */
    std::optional<VectorXd> solve(const std::vector<Drive> &held, const std::vector<Pull> &pulls, double damping) const {
        const auto count = static_cast<Index>(free_.size());
        if (count == 0)
            return std::nullopt;
        std::vector<Row> fixed;
        for (const auto i : closing_)
            add_loop(i, fixed);
        for (const auto &one : held) {
            auto row = row_of(one.link, one.freedom);
            row.wanted = (one.value - value(one)) * unit(one.link, one.freedom) * scale(one.link, one.freedom);
            fixed.push_back(std::move(row));
        }
        // How far each pulled point goes is an unknown of its own, so that the equations of a long chain stay sparse.
        const auto unknowns = count + 3 * static_cast<Index>(pulls.size());
        std::vector<Eigen::Triplet<double>> pulling;
        VectorXd force = VectorXd::Zero(unknowns);
        for (Index i = 0; i < count; ++i)
            pulling.emplace_back(i, i, damping);
        for (std::size_t i = 0; i < pulls.size(); ++i)
            add_pull(pulls[i], count + 3 * static_cast<Index>(i), pulling, force, fixed);

        struct Bound {
            std::size_t link, number;
            Row row;
            int state = 0; ///< 1 while it holds, 2 when it was let go.
            double side = 0;
        };
        std::vector<Bound> bounds;
        for (std::size_t i = 0; i < values_.size(); ++i)
            for (std::size_t n = 0; n < count_of(assembly_.links[i].type); ++n)
                if (const auto &range = assembly_.links[i].ranges[n]; std::isfinite(range.lowest) || std::isfinite(range.highest))
                    bounds.push_back({i, n, row_of(i, n)});

        for (int round = 0; round < 50; ++round) {
            auto rows = fixed;
            std::vector<Bound *> holding;
            for (auto &bound : bounds)
                if (bound.state == 1) {
                    rows.push_back(bound.row);
                    holding.push_back(&bound);
                }
            const auto solution = least(pulling, force, rows);
            if (!solution)
                return std::nullopt;
            const VectorXd change = solution->head(count);
            bool again = false;
            for (auto &bound : bounds) {
                if (bound.state != 0)
                    continue;
                double by = 0;
                for (const auto &[column, entry] : bound.row.entries)
                    by += entry * change[column];
                if (const double back = outside(bound.link, bound.number, by); std::abs(back) > 1e-12) {
                    bound.state = 1;
                    bound.side = back;
                    bound.row.wanted = by + back;
                    again = true;
                }
            }
            if (!again)
                for (std::size_t k = 0; k < holding.size(); ++k) {
                    // The multiplier has the sign of what pushes against the limit.
                    const double push = (*solution)[unknowns + static_cast<Index>(fixed.size() + k)];
                    if (push * holding[k]->side > 1e-9) {
                        holding[k]->state = 2;
                        again = true;
                    }
                }
            if (!again)
                return change;
        }
        return std::nullopt;
    }

    void add_pull(const Pull &pull, Index first, std::vector<Eigen::Triplet<double>> &matrix, VectorXd &force, std::vector<Row> &rows) const {
        const Vector3d point = at_[pull.body](vector(pull.point));
        const Vector3d way = vector(pull.to) - point;
        std::array<Row, 3> moved;
        for_each_before(pull.body, [&](Index column, const Twist &twist) {
            const Vector3d moves = twist.of(point);
            for (Index n = 0; n < 3; ++n)
                moved[static_cast<std::size_t>(n)].entries.emplace_back(column, moves[n]);
            // A turn that goes round: without this a step overshoots when the pointer is far outside of the circle.
            matrix.emplace_back(column, column, std::max(0.0, -way.dot(twist.turn.cross(moves))));
        });
        for (Index n = 0; n < 3; ++n) {
            auto &row = moved[static_cast<std::size_t>(n)];
            row.entries.emplace_back(first + n, -1.0);
            rows.push_back(std::move(row));
            matrix.emplace_back(first + n, first + n, 1.0);
            force[first + n] = way[n];
        }
    }

    /** The minimum of half d A d - force d with rows d = wanted, and after d the multipliers of the rows. */
    static std::optional<VectorXd> least(const std::vector<Eigen::Triplet<double>> &matrix, const VectorXd &force, const std::vector<Row> &rows) {
        const auto count = force.size(), all = count + static_cast<Index>(rows.size());
        auto entries = matrix;
        VectorXd right = VectorXd::Zero(all);
        right.head(count) = force;
        for (std::size_t r = 0; r < rows.size(); ++r) {
            const auto at = count + static_cast<Index>(r);
            for (const auto &[column, entry] : rows[r].entries) {
                entries.emplace_back(at, column, entry);
                entries.emplace_back(column, at, entry);
            }
            entries.emplace_back(at, at, -1e-9); // rows that say the same again
            right[at] = rows[r].wanted;
        }
        Eigen::SparseMatrix<double> kkt(all, all);
        kkt.setFromTriplets(entries.begin(), entries.end());
        const Eigen::SimplicialLDLT<Eigen::SparseMatrix<double>> ldlt(kkt);
        if (ldlt.info() != Eigen::Success)
            return std::nullopt;
        VectorXd solution = ldlt.solve(right);
        if (!solution.allFinite())
            return std::nullopt;
        return solution;
    }

    const Assembly &assembly_;
    std::vector<Pose> at_, still_, moving_; ///< moving_ from the body to its frame.
    std::vector<Inner> values_;
    std::vector<std::size_t> order_, before_, root_; ///< Of bodies: from the roots on; the link to the one before; the root.
    std::vector<std::size_t> closing_, first_free_;  ///< Links that close a loop; the first free movement of each link.
    std::vector<Freedom> free_;
    double size_ = 10; ///< mm: how much way a turn of one radian counts as.
};

Solved unchanged(const Assembly &assembly) {
    Solved solved{.holds = false, .arrived = false, .bodies = assembly.bodies, .values = {}};
    for (const auto &link : assembly.links)
        solved.values.push_back(link.values);
    return solved;
}

bool can_hold(const Assembly &assembly, const std::vector<std::size_t> &links) {
    Assembly some{.bodies = assembly.bodies, .links = {}, .still = assembly.still};
    for (const auto i : links)
        some.links.push_back(assembly.links[i]);
    return System(some).close_from_beside();
}

/** The links of the shortest loop through a link, itself first; only itself when it closes none. */
std::vector<std::size_t> shortest_loop(const Assembly &assembly, std::size_t link) {
    std::vector<std::size_t> by(assembly.bodies.size(), NONE);
    std::queue<std::size_t> open({assembly.links[link].still});
    const auto goal = assembly.links[link].moving;
    while (!open.empty() && by[goal] == NONE) {
        const auto body = open.front();
        open.pop();
        for (std::size_t i = 0; i < assembly.links.size(); ++i) {
            const auto &one = assembly.links[i];
            if (i == link || (one.still != body && one.moving != body))
                continue;
            const auto next = one.still == body ? one.moving : one.still;
            if (next == assembly.links[link].still || by[next] != NONE)
                continue;
            by[next] = i;
            open.push(next);
        }
    }
    std::vector<std::size_t> loop{link};
    for (auto at = goal; by[at] != NONE;) {
        loop.push_back(by[at]);
        const auto &one = assembly.links[by[at]];
        at = one.still == at ? one.moving : one.still;
        if (at == assembly.links[link].still)
            break;
    }
    return loop;
}

Index rank(const Eigen::MatrixXd &matrix) {
    if (matrix.size() == 0)
        return 0;
    Eigen::ColPivHouseholderQR<Eigen::MatrixXd> qr(matrix);
    qr.setThreshold(1e-7);
    // Of a matrix that is nothing but roundings, every column would count.
    return matrix.cwiseAbs().maxCoeff() < 1e-7 ? 0 : qr.rank();
}

} // namespace

const std::vector<std::string_view> &freedoms(Type type) {
    static const std::vector<std::string_view> NONE_AT_ALL, TURN{"turn"}, TRAVEL{"travel"}, BOTH{"travel", "turn"}, PLANE{"x", "y", "turn"},
        BALL{"tilt_x", "tilt_y", "turn"};
    switch (type) {
    case Type::fastened: break;
    case Type::revolute: return TURN;
    case Type::slider: return TRAVEL;
    case Type::cylindrical: return BOTH;
    case Type::planar: return PLANE;
    case Type::ball: return BALL;
    }
    return NONE_AT_ALL;
}

bool is_turn(std::string_view freedom) { return freedom == "turn" || freedom.starts_with("tilt"); }

kernel::Motion motion_at(const Link &link, const Values &values) { return motion(pose_at(link, inner(link.type, values))); }

Values values_at(const Link &link, const kernel::Motion &motion, const Values &before) {
    return outer(link.type, inner_at(link, pose(motion), inner(link.type, before)));
}

Miss miss_at(const Link &link, const kernel::Motion &motion) {
    const auto error = error_at(link, pose(motion));
    return {error.way.norm(), error.turn.norm() / DEGREE};
}

Solved settle(const Assembly &assembly) {
    System system(assembly);
    return system.close_from_beside() ? system.result() : unchanged(assembly);
}

Solved pull(const Assembly &assembly, const std::vector<Pull> &pulls) {
    System system(assembly);
    if (!system.close_from_beside())
        return unchanged(assembly);
    system.pull(pulls);
    return system.result();
}

Solved drive(const Assembly &assembly, const std::vector<Drive> &drives) {
    System system(assembly);
    if (!system.close_from_beside())
        return unchanged(assembly);
    const bool arrived = system.drive(drives);
    auto solved = system.result();
    solved.arrived = arrived;
    return solved;
}

std::vector<std::size_t> contradiction(const Assembly &assembly, std::size_t first) {
    std::vector<std::size_t> all(assembly.links.size());
    std::iota(all.begin(), all.end(), std::size_t{0});
    if (first < all.size())
        if (auto loop = shortest_loop(assembly, first); !can_hold(assembly, loop))
            all = std::move(loop);
    if (can_hold(assembly, all))
        return {};
    // What can be left out, is: halves first, then smaller pieces, then one by one. The first link is asked last.
    std::ranges::stable_partition(all, [&](std::size_t i) { return i != first; });
    for (auto size = std::max<std::size_t>(all.size() / 2, 1);; size /= 2) {
        for (std::size_t from = 0; from < all.size();) {
            auto fewer = all;
            const auto start = fewer.begin() + static_cast<std::ptrdiff_t>(from);
            fewer.erase(start, start + static_cast<std::ptrdiff_t>(std::min(size, all.size() - from)));
            if (can_hold(assembly, fewer))
                from += size;
            else
                all = std::move(fewer);
        }
        if (size == 1)
            break;
    }
    std::ranges::sort(all);
    return all;
}

std::vector<std::size_t> free_movements(const Assembly &assembly) {
    const System system(assembly);
    std::vector<std::size_t> counts;
    const auto loops = system.loops(system.closing());
    Eigen::MatrixXd stays; // the movements that keep the loops closed, as columns
    if (loops.rows() > 0 && loops.cols() > 0) {
        Eigen::ColPivHouseholderQR<Eigen::MatrixXd> qr(loops.transpose());
        qr.setThreshold(1e-7);
        const auto used = rank(loops);
        const Eigen::MatrixXd q = qr.householderQ() * Eigen::MatrixXd::Identity(loops.cols(), loops.cols());
        stays = q.rightCols(loops.cols() - used);
    }
    for (std::size_t body = 0; body < assembly.bodies.size(); ++body) {
        if (system.root(body) != system.root(assembly.still)) {
            counts.push_back(6);
            continue;
        }
        const auto moves = system.moves(body);
        counts.push_back(static_cast<std::size_t>(rank(stays.size() > 0 ? Eigen::MatrixXd(moves * stays) : loops.rows() > 0 && loops.cols() > 0 ? Eigen::MatrixXd() : moves)));
    }
    return counts;
}

std::vector<std::size_t> not_needed(const Assembly &assembly) {
    const System system(assembly);
    std::vector<std::size_t> found, needed;
    Index before = 0;
    for (const auto i : system.closing()) {
        needed.push_back(i);
        const auto &link = assembly.links[i];
        const auto now = rank(system.loops(needed));
        const bool limited = std::ranges::any_of(link.ranges, [](const Range &range) { return std::isfinite(range.lowest) || std::isfinite(range.highest); });
        if (now == before) {
            needed.pop_back();
            if (!limited)
                found.push_back(i);
        }
        before = now;
    }
    return found;
}

std::vector<std::size_t> roots(const Assembly &assembly) {
    const System system(assembly);
    std::vector<std::size_t> all;
    for (std::size_t body = 0; body < assembly.bodies.size(); ++body)
        all.push_back(system.root(body));
    return all;
}

std::vector<std::size_t> joined_to(const Assembly &assembly, std::size_t body, bool fastened_only) {
    std::vector<std::vector<std::size_t>> beside(assembly.bodies.size());
    for (const auto &link : assembly.links)
        if (!fastened_only || link.type == Type::fastened) {
            beside[link.still].push_back(link.moving);
            beside[link.moving].push_back(link.still);
        }
    std::vector<bool> seen(assembly.bodies.size());
    seen[body] = true;
    std::vector<std::size_t> all{body};
    for (std::size_t i = 0; i < all.size(); ++i)
        for (const auto next : beside[all[i]])
            if (!seen[next]) {
                seen[next] = true;
                all.push_back(next);
            }
    std::ranges::sort(all);
    return all;
}

} // namespace assembly::solver
