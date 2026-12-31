#include "core/assembly/solver_system.h"

#include <Eigen/SparseCholesky>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <optional>
#include <queue>
#include <utility>
#include <vector>

namespace assembly::solver::detail {

System::System(const Assembly &assembly) : assembly_(assembly) {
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
    in_loop_.assign(free_.size(), false);
    for (const auto i : closing_)
        for (const auto &[column, twist] : against(i))
            in_loop_[static_cast<std::size_t>(column)] = true;
    for (const auto &rule : assembly.rules)
        for (const auto &equation : rule.equations) {
            for (const auto &term : equation.terms)
                size_ = std::max(size_, std::min(vector(term.at).norm(), 1e4));
            for (const auto &[column, entry] : row_of(equation).entries)
                in_loop_[static_cast<std::size_t>(column)] = true;
        }
    swings_ = in_loop_;
}

bool System::close(const std::vector<Drive> &held) {
    const auto before = values_;
    double last = std::numeric_limits<double>::infinity();
    int stuck = 0;
    bool short_of = false; // the last step was cut short, so a long way takes many of them
    double reach = 0; // so far from 0 that a number has no more digits
    for (std::size_t i = 0; i < values_.size(); ++i)
        for (std::size_t n = 0; n < count_of(assembly_.links[i].type); ++n)
            reach = std::max(reach, std::abs(values_[i][static_cast<Index>(n)]) * scale(i, n));
    const double closed = CLOSED + 2e-15 * reach;
    for (int step = 0; step < 60; ++step) {
        const double off = error(held);
        if (off <= closed)
            return true;
        stuck = off > last * (short_of ? 1 : 0.9) ? stuck + 1 : 0;
        if (stuck > 5)
            break;
        last = std::min(last, off);
        const auto change = solve(held, {}, 1);
        if (!change)
            break;
        // A mechanism that a joint closes is to stay on its side; a part that a rule turns may go all the way round.
        short_of = move(*change) && !assembly_.rules.empty();
    }
    if (error(held) <= HELD)
        return true;
    values_ = before;
    place();
    return false;
}

bool System::close_from_beside() {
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

void System::pull(const std::vector<Pull> &pulls) {
    for (const auto &one : pulls)
        for_each_before(one.body, [&](Index column, const Twist &) { swings_[static_cast<std::size_t>(column)] = true; });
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
            if (length < 1e-7) // as close as it gets: only rounding is left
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

bool System::drive(const std::vector<Drive> &drives) {
    std::vector<double> targets, steps;
    double most = 10 * MOST_STEPS;
    for (const auto &one : drives) {
        targets.push_back(aim(one).value);
        steps.push_back(longest(one));
        most = std::max(most, 2 * std::abs(targets.back() - value(one)) / steps.back());
    }
    double share = 1;
    for (double step = 0; step < most; ++step) {
        double largest = 0; // of the ways to go, in steps
        for (std::size_t i = 0; i < drives.size(); ++i)
            largest = std::max(largest, std::abs(targets[i] - value(drives[i])) / steps[i]);
        if (largest <= 1e-12)
            return true;
        const double part = std::min(1.0, share / largest);
        std::vector<Drive> held;
        for (std::size_t i = 0; i < drives.size(); ++i) {
            const auto &one = drives[i];
            held.push_back({one.link, one.freedom, part == 1.0 ? targets[i] : value(one) + (targets[i] - value(one)) * part});
        }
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

Solved System::result() {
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

Eigen::MatrixXd System::loops(const std::vector<std::size_t> &links) const {
    std::vector<Row> rows;
    for (const auto link : links)
        add_loop(link, rows);
    return matrix(rows);
}

std::vector<Row> System::held_rows() const {
    std::vector<Row> rows;
    for (const auto link : closing_)
        add_loop(link, rows);
    for (const auto &ratio : assembly_.ratios)
        rows.push_back(row_of(ratio));
    for (const auto &rule : assembly_.rules)
        for (const auto &equation : rule.equations)
            rows.push_back(row_of(equation));
    return rows;
}

Eigen::MatrixXd System::matrix(const std::vector<Row> &rows) const {
    Eigen::MatrixXd all = Eigen::MatrixXd::Zero(static_cast<Index>(rows.size()), static_cast<Index>(free_.size()));
    for (std::size_t r = 0; r < rows.size(); ++r)
        for (const auto &[column, entry] : rows[r].entries)
            all(static_cast<Index>(r), column) += entry;
    return all;
}

void System::grow() {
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

std::size_t System::other(std::size_t link, std::size_t body) const {
    const auto &its = assembly_.links[link];
    return its.still == body ? its.moving : its.still;
}

void System::place(bool measure) {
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

Pose System::between(std::size_t i) const {
    const auto &link = assembly_.links[i];
    return then(then(back(moving_[i]), at_[link.moving]), back(then(still_[i], at_[link.still])));
}

std::array<Twist, 3> System::twists(std::size_t i) const {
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

template <typename Visit>
void System::for_each_before(std::size_t body, const Visit &visit) const {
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

std::vector<std::pair<Index, Twist>> System::before(std::size_t body) const {
    std::vector<std::pair<Index, Twist>> all;
    for_each_before(body, [&](Index column, const Twist &twist) { all.emplace_back(column, twist); });
    return all;
}

std::vector<std::pair<Index, Twist>> System::against(std::size_t i) const {
    auto all = before(assembly_.links[i].moving);
    for_each_before(assembly_.links[i].still, [&](Index column, const Twist &twist) {
        const auto same = std::ranges::find(all, column, &std::pair<Index, Twist>::first);
        if (same == all.end())
            all.emplace_back(column, Twist{-twist.turn, -twist.way});
        else
            all.erase(same);
    });
    return all;
}

void System::add_loop(std::size_t i, std::vector<Row> &rows) const {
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

Row System::row_of(std::size_t i, std::size_t number) const {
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

double System::error(const std::vector<Drive> &held) const {
    double largest = 0;
    for (const auto i : closing_) {
        const auto one = error_at(assembly_.links[i], between(i));
        largest = std::max({largest, one.way.lpNorm<Eigen::Infinity>(), one.turn.lpNorm<Eigen::Infinity>() * size_});
    }
    for (std::size_t i = 0; i < values_.size(); ++i)
        for (std::size_t n = 0; n < count_of(assembly_.links[i].type); ++n)
            largest = std::max(largest, std::abs(outside(i, n, 0)));
    for (const auto &ratio : assembly_.ratios)
        largest = std::max(largest, std::abs(off(ratio)));
    for (const auto &rule : assembly_.rules)
        for (const auto &equation : rule.equations)
            largest = std::max(largest, std::abs(off(equation)));
    for (const auto &one : held)
        largest = std::max(largest, std::abs(one.value - value(one)) * unit(one.link, one.freedom) * scale(one.link, one.freedom));
    return largest;
}

double System::outside(std::size_t i, std::size_t number, double change) const {
    const auto &range = assembly_.links[i].ranges[number];
    const double by = unit(i, number) * scale(i, number);
    const double at = values_[i][static_cast<Index>(number)] * scale(i, number) + change;
    return at < range.lowest * by ? range.lowest * by - at : at > range.highest * by ? range.highest * by - at : 0;
}

double System::distance(const std::vector<Pull> &pulls) const {
    double sum = 0;
    for (const auto &one : pulls)
        sum += (at_[one.body](vector(one.point)) - vector(one.to)).squaredNorm();
    return sum;
}

bool System::leapt(const std::vector<Inner> &before) const {
    for (std::size_t i = 0; i < free_.size(); ++i) {
        const auto &[link, number, turning] = free_[i];
        const auto n = static_cast<Index>(number);
        if (turning && in_loop_[i] && assembly_.links[link].type != Type::ball && std::abs(values_[link][n] - before[link][n]) > 6 * LARGEST_TURN)
            return true;
    }
    return false;
}

bool System::move(const VectorXd &change) {
    double largest = 0;
    for (std::size_t i = 0; i < free_.size(); ++i)
        if (free_[i].turns && (swings_[i] || assembly_.links[free_[i].link].type == Type::ball))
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
    return share < 1;
}

std::optional<VectorXd> System::solve(const std::vector<Drive> &held, const std::vector<Pull> &pulls, double damping) const {
    const auto count = static_cast<Index>(free_.size());
    if (count == 0)
        return std::nullopt;
    auto fixed = held_rows();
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

void System::add_pull(const Pull &pull, Index first, std::vector<Eigen::Triplet<double>> &matrix, VectorXd &force, std::vector<Row> &rows) const {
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

std::optional<VectorXd> System::least(const std::vector<Eigen::Triplet<double>> &matrix, const VectorXd &force, const std::vector<Row> &rows) {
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

} // namespace assembly::solver::detail
