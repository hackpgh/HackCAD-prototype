#include "core/assembly/solver.h"

#include "core/assembly/solver_system.h"

#include <Eigen/Core>
#include <Eigen/QR>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <numeric>
#include <queue>
#include <string_view>
#include <utility>
#include <vector>

namespace assembly::solver {
using namespace detail;

namespace {

using Eigen::Index;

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
    const auto ends = system.end(drives);
    const bool arrived = system.drive(drives);
    auto solved = system.result();
    solved.arrived = arrived;
    solved.stop = ends;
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
    const auto loops = system.held();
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
