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

/** Six free movements between two bodies, over two more bodies: what is between them when a link is left out of the question. */
void add_nothing(Assembly &assembly, const Link &left_out) {
    const auto through = assembly.bodies.size();
    const auto here = back(pose(assembly.bodies[left_out.still]));
    const auto place = assembly.bodies[left_out.moving];
    assembly.bodies.insert(assembly.bodies.end(), 2, place);
    const auto add = [&](std::size_t still, std::size_t moving, Type type, const kernel::Motion &on_still) {
        Link link;
        link.still = still;
        link.moving = moving;
        link.type = type;
        link.on_still = on_still;
        assembly.links.push_back(link);
    };
    add(left_out.still, through, Type::planar, motion(then(pose(place), here)));
    add(through, through + 1, Type::slider, {});
    add(through + 1, left_out.moving, Type::ball, {});
}

/** Whether some links and rules, those numbered on from the links, hold together. */
bool can_hold(const Assembly &assembly, const std::vector<std::size_t> &some) {
    Assembly only{.bodies = assembly.bodies, .links = {}, .still = assembly.still};
    std::vector<bool> among(assembly.links.size());
    for (const auto i : some)
        if (i < assembly.links.size()) {
            among[i] = true;
            only.links.push_back(assembly.links[i]);
        } else {
            only.rules.push_back(assembly.rules[i - assembly.links.size()]);
        }
    if (!only.rules.empty()) // without a link a part could not come to where a rule wants it
        for (std::size_t i = 0; i < among.size(); ++i)
            if (!among[i])
                add_nothing(only, assembly.links[i]);
    return System(only).close_from_beside();
}

Index rank(const Eigen::MatrixXd &matrix) {
    if (matrix.size() == 0)
        return 0;
    Eigen::ColPivHouseholderQR<Eigen::MatrixXd> qr(matrix);
    qr.setThreshold(1e-7);
    // Of a matrix that is nothing but roundings, every column would count.
    return matrix.cwiseAbs().maxCoeff() < 1e-7 ? 0 : qr.rank();
}

/** The bodies that a link or a rule is about. */
std::vector<std::size_t> bodies_of(const Assembly &assembly, std::size_t item) {
    if (item < assembly.links.size())
        return {assembly.links[item].still, assembly.links[item].moving};
    std::vector<std::size_t> all;
    for (const auto &equation : assembly.rules[item - assembly.links.size()].equations) {
        all.push_back(equation.on);
        for (const auto &term : equation.terms)
            all.push_back(term.body);
    }
    return all;
}

/** The links and rules that have to do with one: all of them while nothing is held beside joints. */
std::vector<std::size_t> around(const Assembly &assembly, std::size_t first) {
    std::vector<std::size_t> all(assembly.links.size() + assembly.rules.size());
    std::iota(all.begin(), all.end(), std::size_t{0});
    if (assembly.rules.empty() || first >= all.size())
        return all;
    std::vector<bool> beside(assembly.bodies.size());
    for (const auto body : together_with(assembly, bodies_of(assembly, first)))
        beside[body] = true;
    std::erase_if(all, [&](std::size_t item) { return std::ranges::none_of(bodies_of(assembly, item), [&](std::size_t body) { return beside[body]; }); });
    return all;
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
    auto all = around(assembly, first);
    if (first < assembly.links.size())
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
