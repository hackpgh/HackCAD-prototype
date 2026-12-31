// What holds parts beside joints (R-ASM-011, R-ASM-012), in the solver alone. The places that it finds and the free movements that
// it counts are held against a reckoning on paper: flat parts with two shifts and one turn, whose equations are written out here a
// second time and whose free movements come from differences and an elimination of its own.
#include "core/assembly/solver.h"

#include "core/kernel/motion.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <numbers>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "timing.h"

namespace {

using assembly::solver::Asks;
using assembly::solver::Assembly;
using assembly::solver::Equation;
using assembly::solver::Link;
using assembly::solver::Rule;
using assembly::solver::Type;
using kernel::Motion;
using kernel::Vec3;

constexpr double DEGREE = std::numbers::pi / 180;

/** A part on paper: where its origin is and how it is turned, in degrees. */
struct Flat {
    double x = 0, y = 0, turn = 0;
};
struct Spot {
    double x = 0, y = 0;
};
Spot spot(const Flat &part, const Spot &own) {
    const double c = std::cos(part.turn * DEGREE), s = std::sin(part.turn * DEGREE);
    return {part.x + c * own.x - s * own.y, part.y + s * own.x + c * own.y};
}
double nearest(double angle, double again) { return angle - std::round(angle / again) * again; }

Motion in_space(const Flat &part, double z = 0) {
    const double c = std::cos(part.turn * DEGREE), s = std::sin(part.turn * DEGREE);
    return {.turn = {c, -s, 0, s, c, 0, 0, 0, 1}, .shift = {part.x, part.y, z}};
}
Flat on_paper(const Motion &motion) { return {motion.shift.x, motion.shift.y, std::atan2(motion.turn[3], motion.turn[0]) / DEGREE}; }

Link link_of(std::size_t still, std::size_t moving, Type type, const Motion &on_still = {}, const Motion &on_moving = {}) {
    Link link;
    link.still = still;
    link.moving = moving;
    link.type = type;
    link.on_still = on_still;
    link.on_moving = on_moving;
    return link;
}

/** What is asked of the parts, once for the solver and once on paper: each function gives what should be 0. */
struct Task {
    std::vector<Flat> parts;
    Assembly assembly;
    using Off = std::function<double(const std::vector<Flat> &)>;
    std::vector<Off> paper;

    std::size_t add(const Flat &part, double z = 0) {
        parts.push_back(part);
        assembly.bodies.push_back(in_space(part, z));
        return parts.size() - 1;
    }
    /** A part that can only slide and turn on the plane. */
    std::size_t add_on_plane(const Flat &part, double z = 0) {
        const auto body = add(part, z);
        auto link = link_of(0, body, Type::planar, {.turn = {1, 0, 0, 0, 1, 0, 0, 0, 1}, .shift = {0, 0, z}});
        link.values = {part.x, part.y, part.turn};
        assembly.links.push_back(link);
        return body;
    }
    void rule(std::vector<Equation> equations) { assembly.rules.push_back({std::move(equations)}); }

    /** A point of one part from one of another, along a way of that other: the value is `apart`. */
    Equation along(std::size_t one, Spot p, std::size_t other, Spot q, double way, double apart) {
        const double c = std::cos(way * DEGREE), s = std::sin(way * DEGREE);
        paper.push_back([=](const std::vector<Flat> &at) {
            const auto a = spot(at[one], p), b = spot(at[other], q);
            const double turned = (at[other].turn + way) * DEGREE;
            return std::cos(turned) * (a.x - b.x) + std::sin(turned) * (a.y - b.y) - apart;
        });
        return {.asks = Asks::along, .terms = {{one, {p.x, p.y, 0}, 1}, {other, {q.x, q.y, 0}, -1}}, .on = other, .x = {c, s, 0}, .z = {0, 0, 1}, .value = apart};
    }
    Equation apart(std::size_t one, Spot p, std::size_t other, Spot q, double apart) {
        paper.push_back([=](const std::vector<Flat> &at) {
            const auto a = spot(at[one], p), b = spot(at[other], q);
            return std::hypot(a.x - b.x, a.y - b.y) - apart;
        });
        return {.asks = Asks::apart, .terms = {{one, {p.x, p.y, 0}, 1}, {other, {q.x, q.y, 0}, -1}}, .on = other, .value = apart};
    }
    Equation turned(std::size_t one, std::size_t other, double angle, double again) {
        paper.push_back([=](const std::vector<Flat> &at) { return nearest(at[one].turn - at[other].turn - angle, again) * DEGREE * 50; });
        return {.asks = Asks::turned, .terms = {{one, {1, 0, 0}, 1}, {other, {1, 0, 0}, -1}}, .on = other, .value = angle, .again = again};
    }
    /** Three points in a row with the same way between them. */
    Equation even(std::array<std::size_t, 3> row) {
        paper.push_back([=](const std::vector<Flat> &at) {
            const double turned = at[0].turn * DEGREE;
            const double x = at[row[0]].x - 2 * at[row[1]].x + at[row[2]].x, y = at[row[0]].y - 2 * at[row[1]].y + at[row[2]].y;
            return std::cos(turned) * x + std::sin(turned) * y;
        });
        return {.asks = Asks::along, .terms = {{row[0], {}, 1}, {row[1], {}, -2}, {row[2], {}, 1}}, .on = 0};
    }

    double worst(const std::vector<Flat> &at) const {
        double largest = 0;
        for (const auto &off : paper)
            largest = std::max(largest, std::abs(off(at)));
        return largest;
    }
};

using Rows = std::vector<std::vector<double>>;
std::size_t rank_of(Rows rows) {
    std::size_t rank = 0;
    for (std::size_t column = 0; !rows.empty() && column < rows.front().size() && rank < rows.size(); ++column) {
        const auto from = rows.begin() + static_cast<std::ptrdiff_t>(rank);
        const auto best = std::ranges::max_element(from, rows.end(), {}, [&](const auto &row) { return std::abs(row[column]); });
        if (std::abs((*best)[column]) < 1e-5)
            continue;
        std::iter_swap(from, best);
        for (auto next = from + 1; next != rows.end(); ++next) {
            const double times = (*next)[column] / (*from)[column];
            for (std::size_t i = column; i < next->size(); ++i)
                (*next)[i] -= times * (*from)[i];
        }
        ++rank;
    }
    return rank;
}

/** How each equation changes with the two shifts and the turn, counted as mm at 50 mm, of each part but the first. */
Rows changes(const Task &task, const std::vector<Flat> &at) {
    Rows rows;
    for (const auto &off : task.paper) {
        auto &row = rows.emplace_back();
        for (std::size_t part = 1; part < at.size(); ++part)
            for (const auto &[of, step] : {std::pair{&Flat::x, 1e-3}, std::pair{&Flat::y, 1e-3}, std::pair{&Flat::turn, 1e-3 / DEGREE / 50}}) {
                auto more = at, less = at;
                more[part].*of += step;
                less[part].*of -= step;
                row.push_back((off(more) - off(less)) / 2e-3);
            }
    }
    return rows;
}
std::vector<double> only(std::size_t part, std::size_t which, std::size_t count) {
    std::vector<double> row(3 * (count - 1));
    row[3 * (part - 1) + which] = 1;
    return row;
}
std::size_t free_on_paper(const Task &task, const std::vector<Flat> &at, std::size_t part) {
    auto rows = changes(task, at);
    const auto held = rank_of(rows);
    for (std::size_t i = 0; i < 3; ++i)
        rows.push_back(only(part, i, at.size()));
    return rank_of(rows) - held;
}
/** Whether a part can start to move this way with all equations kept. */
bool can_go(const Task &task, const std::vector<Flat> &at, std::size_t part, const std::array<double, 3> &way) {
    auto rows = changes(task, at);
    for (std::size_t i = 0; i < 3; ++i)
        rows.push_back(only(part, i, at.size()));
    const auto before = rank_of(rows);
    for (std::size_t i = 0; i < rows.size(); ++i)
        rows[i].push_back(i + 3 < rows.size() ? 0 : way[i + 3 - rows.size()]);
    return rank_of(rows) == before;
}

/** Solves, and holds the places against the equations on paper. */
std::vector<Flat> solved(Task &task, const std::string &what) {
    const auto result = settle(task.assembly);
    EXPECT_TRUE(result.holds) << what;
    std::vector<Flat> at;
    for (const auto &body : result.bodies)
        at.push_back(on_paper(body));
    EXPECT_LT(task.worst(at), 1e-3) << what;
    task.assembly.bodies = result.bodies;
    for (std::size_t i = 0; i < task.assembly.links.size(); ++i)
        task.assembly.links[i].values = result.values[i];
    return at;
}
/** Holds the count of the free movements and each of them against the paper. */
void check_free(const Task &task, const std::vector<Flat> &at, const std::string &what) {
    std::vector<assembly::solver::Seen> seen;
    for (const auto &part : at)
        seen.push_back({.centre = {part.x, part.y, 0}});
    const auto counts = free_movements(task.assembly);
    const auto ways = free_ways(task.assembly, seen);
    for (std::size_t part = 1; part < at.size(); ++part) {
        const auto expected = free_on_paper(task, at, part);
        EXPECT_EQ(counts[part], expected) << what << ", part " << part;
        EXPECT_EQ(ways[part].size(), expected) << what << ", part " << part;
        for (const auto &way : ways[part]) {
            const auto &w = way.way;
            EXPECT_NEAR(std::hypot(w.x, w.y, w.z), 1, 1e-9);
            // A turn of one radian about a point beside the origin takes the origin round it.
            const auto goes = way.turns ? std::array{w.z * (way.through.y - at[part].y), -w.z * (way.through.x - at[part].x), w.z * 50} : std::array{w.x, w.y, 0.0};
            EXPECT_TRUE(can_go(task, at, part, goes)) << what << ", part " << part << (way.turns ? " turns" : " goes");
        }
    }
}

TEST(rule_solver, a_part_comes_to_its_place_and_turns_all_the_way_round) {
    for (const double angle : {0.0, 30.0, 90.0, 179.0, -135.0}) {
        Task task;
        const auto base = task.add({});
        const auto part = task.add_on_plane({400, -250, 0}, 7);
        task.rule({task.along(part, {5, 3}, base, {60, 30}, 0, 0), task.along(part, {5, 3}, base, {60, 30}, 90, 0)});
        task.rule({task.turned(part, base, angle, 360)});
        const auto at = solved(task, std::to_string(angle));
        EXPECT_NEAR(nearest(at[part].turn - angle, 360), 0, 1e-3);
        EXPECT_NEAR(spot(at[part], {5, 3}).x, 60, 1e-3);
        EXPECT_NEAR(task.assembly.bodies[part].shift.z, 7, 1e-9);
        check_free(task, at, std::to_string(angle));
    }
}

TEST(rule_solver, a_line_turns_the_short_way) {
    Task task;
    task.add({});
    const auto part = task.add_on_plane({10, 10, 170});
    task.rule({task.turned(part, 0, 0, 180)});
    EXPECT_NEAR(nearest(solved(task, "line")[part].turn - 180, 360), 0, 1e-3);
}

TEST(rule_solver, the_paper_agrees_at_random) {
    std::mt19937 random(105); // NOLINT(cert-msc32-c,cert-msc51-cpp): the same every time
    const auto number = [&](double from, double to) { return std::uniform_real_distribution<double>(from, to)(random); };
    const auto one_of = [&](std::size_t count) { return std::uniform_int_distribution<std::size_t>(0, count - 1)(random); };
    int with_turns = 0, held = 0;
    for (int round = 0; round < 300; ++round) {
        const auto what = "round " + std::to_string(round);
        // First where the parts should come to be, from which every value is read; then they start from beside it.
        const std::size_t count = 2 + one_of(6);
        std::vector<Flat> goal{{}};
        for (std::size_t i = 1; i < count; ++i)
            goal.push_back({number(-200, 200), number(-200, 200), number(-180, 180)});
        Task task;
        task.add({});
        const auto beside = [&](const Flat &there) { return Flat{there.x + number(-20, 20), there.y + number(-20, 20), there.turn + number(-25, 25)}; };
        for (std::size_t i = 1; i < count; ++i)
            task.add_on_plane(beside(goal[i]), number(-50, 50));
        for (std::size_t i = 0, rules = 1 + one_of(2 * count); i < rules; ++i) {
            const auto one = 1 + one_of(count - 1);
            auto other = one_of(count);
            if (other == one)
                other = 0;
            const Spot p{number(-30, 30), number(-30, 30)}, q{number(-30, 30), number(-30, 30)};
            const auto a = spot(goal[one], p), b = spot(goal[other], q);
            const auto toward = [&](double way) {
                const double turned = (goal[other].turn + way) * DEGREE;
                return std::cos(turned) * (a.x - b.x) + std::sin(turned) * (a.y - b.y);
            };
            switch (one_of(4)) {
            case 0: task.rule({task.along(one, p, other, q, 0, toward(0)), task.along(one, p, other, q, 90, toward(90))}); break;
            case 1: {
                const double way = number(0, 180);
                task.rule({task.along(one, p, other, q, way, toward(way))});
                break;
            }
            case 2: task.rule({task.turned(one, other, goal[one].turn - goal[other].turn, one_of(2) ? 360 : 180)}); break;
            default: task.rule({task.apart(one, p, other, q, std::hypot(a.x - b.x, a.y - b.y))}); break;
            }
        }
        ASSERT_LT(task.worst(goal), 1e-9) << what;
        const auto at = solved(task, what);
        if (testing::Test::HasFailure())
            return;
        check_free(task, at, what);
        for (const auto &ways : free_ways(task.assembly, std::vector<assembly::solver::Seen>(count)))
            with_turns += std::ranges::any_of(ways, &assembly::solver::FreeWay::turns);
        for (std::size_t part = 1; part < count; ++part)
            held += free_on_paper(task, at, part) == 0;
        if (testing::Test::HasFailure())
            return;
    }
    EXPECT_GT(with_turns, 100);
    EXPECT_GT(held, 50);
}

TEST(rule_solver, joints_and_rules_hold_together) {
    // A crank on the base, a rod on the crank and a slide: rules hold the rod to the slide and the slide to a line.
    Task task;
    const auto base = task.add({});
    const auto crank = task.add({0, 0, 60});
    task.assembly.links.push_back(link_of(base, crank, Type::revolute));
    task.assembly.links.back().values = {60, 0, 0};
    task.paper.push_back([=](const auto &at) { return at[crank].x; });
    task.paper.push_back([=](const auto &at) { return at[crank].y; });
    const auto tip = spot(task.parts[crank], {30, 0});
    const auto rod = task.add({tip.x, tip.y, -15});
    task.assembly.links.push_back(link_of(crank, rod, Type::revolute, {.turn = {1, 0, 0, 0, 1, 0, 0, 0, 1}, .shift = {30, 0, 0}}));
    task.assembly.links.back().values = {-75, 0, 0};
    for (const bool x : {true, false})
        task.paper.push_back([=](const auto &at) { return x ? spot(at[crank], {30, 0}).x - at[rod].x : spot(at[crank], {30, 0}).y - at[rod].y; });
    const auto slide = task.add_on_plane({90, 12, 5});
    task.rule({task.along(rod, {80, 0}, slide, {}, 0, 0), task.along(rod, {80, 0}, slide, {}, 90, 0)});
    task.rule({task.along(slide, {}, base, {}, 90, 0)});
    task.rule({task.turned(slide, base, 0, 180)});
    const auto at = solved(task, "crank");
    check_free(task, at, "crank");
    EXPECT_EQ(free_movements(task.assembly), (std::vector<std::size_t>{0, 1, 1, 1}));
    // Drawn round, the crank takes the rest along, and all stays held on paper.
    for (int step = 0; step < 24; ++step) {
        const double angle = (60 + 15.0 * step) * DEGREE;
        const auto result = pull(task.assembly, {{.body = crank, .point = {30, 0, 0}, .to = {30 * std::cos(angle), 30 * std::sin(angle), 0}}});
        ASSERT_TRUE(result.holds);
        std::vector<Flat> now;
        for (const auto &body : result.bodies)
            now.push_back(on_paper(body));
        EXPECT_LT(task.worst(now), 1e-3);
        EXPECT_NEAR(nearest(now[crank].turn - angle / DEGREE, 360), 0, 1e-3) << step;
        EXPECT_NEAR(now[slide].x, 30 * std::cos(angle) + std::sqrt(6400 - 900 * std::sin(angle) * std::sin(angle)), 2e-3) << step;
        task.assembly.bodies = result.bodies;
        for (std::size_t i = 0; i < task.assembly.links.size(); ++i)
            task.assembly.links[i].values = result.values[i];
    }
}

TEST(rule_solver, more_rules_than_needed_hold_when_they_agree) {
    Task task;
    const auto base = task.add({});
    const auto part = task.add_on_plane({3, 4, 10});
    task.rule({task.along(part, {}, base, {}, 0, 22)});
    task.rule({task.along(part, {}, base, {-8, 0}, 0, 30)});
    task.rule({task.turned(part, base, 0, 360)});
    task.rule({task.along(part, {10, 0}, base, {}, 0, 32)});
    check_free(task, solved(task, "agree"), "agree");
    EXPECT_TRUE(contradiction(task.assembly, 3).empty());
}

TEST(rule_solver, a_contradiction_names_what_is_in_the_way_and_nothing_else) {
    Task task;
    const auto base = task.add({});
    const auto pad = task.add_on_plane({3, 4, 10}), other = task.add_on_plane({80, 4, 10});
    task.rule({task.along(pad, {}, base, {}, 0, 22)});
    task.rule({task.along(pad, {}, base, {}, 90, 5)});
    task.rule({task.along(other, {}, pad, {}, 0, 40)});
    solved(task, "before");
    task.rule({task.along(pad, {}, base, {}, 0, 30)});
    const auto places = task.assembly.bodies;
    const auto result = settle(task.assembly);
    EXPECT_FALSE(result.holds);
    for (std::size_t i = 0; i < places.size(); ++i)
        EXPECT_EQ(result.bodies[i].shift.x, places[i].shift.x);
    const auto links = task.assembly.links.size();
    EXPECT_EQ(contradiction(task.assembly, links + 3), (std::vector<std::size_t>{links, links + 3}));
}

TEST(rule_solver, a_joint_is_named_when_a_rule_goes_against_it) {
    Task task;
    const auto base = task.add({});
    const auto arm = task.add({0, 0, 20});
    task.assembly.links.push_back(link_of(base, arm, Type::revolute));
    task.assembly.links.back().values = {20, 0, 0};
    task.rule({task.apart(arm, {40, 0}, base, {}, 50)}); // the end of the arm is 40 mm from its hinge, whatever it does
    EXPECT_FALSE(settle(task.assembly).holds);
    EXPECT_EQ(contradiction(task.assembly, 1), (std::vector<std::size_t>{0, 1}));
}

TEST(rule_solver, only_what_hangs_together_is_together) {
    Task task;
    const auto base = task.add({});
    std::vector<std::size_t> parts;
    for (int i = 0; i < 6; ++i)
        parts.push_back(task.add_on_plane({20.0 * i, 0, 0}));
    task.rule({task.along(parts[0], {}, base, {}, 0, 5)});
    task.rule({task.along(parts[1], {}, base, {}, 0, 5)});
    task.rule({task.along(parts[1], {}, parts[2], {}, 0, 5)});
    task.rule({task.even({parts[3], parts[4], parts[5]})});
    EXPECT_EQ(together_with(task.assembly, {parts[0]}), (std::vector<std::size_t>{parts[0]}));
    EXPECT_EQ(together_with(task.assembly, {parts[2]}), (std::vector<std::size_t>{parts[1], parts[2]}));
    EXPECT_EQ(together_with(task.assembly, {parts[4]}), (std::vector<std::size_t>{parts[3], parts[4], parts[5]}));
}

// R-ASM-011 TC-6, the solver's share: 50 parts under 100 rules, one of them drawn along for two seconds of 60 steps each.
TEST(rule_solver, tc6_fifty_parts_under_a_hundred_rules_follow_the_pointer) {
    Task task;
    task.add({});
    std::vector<std::size_t> parts;
    for (int i = 0; i < 50; ++i) {
        parts.push_back(task.add_on_plane({12.0 * i, 3.0 * (i % 3), 2.0 * (i % 5)}));
        const auto before = i ? parts[parts.size() - 2] : 0;
        task.rule({task.turned(parts.back(), before, 0, 360)});
        task.rule({task.along(parts.back(), {}, before, {}, 90, 0)});
    }
    solved(task, "fifty");
    std::vector<double> took;
    for (int step = 1; step <= 120; ++step) {
        const auto from = std::chrono::steady_clock::now();
        const auto result = pull(task.assembly, {{.body = parts[25], .point = {}, .to = {300 + step * 0.5, 10.0, 0}}});
        took.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count());
        ASSERT_TRUE(result.holds);
        EXPECT_NEAR(result.bodies[parts[25]].shift.x, 300 + step * 0.5, 1e-3);
        EXPECT_NEAR(result.bodies[parts[25]].shift.y, 0, 1e-3);
        task.assembly.bodies = result.bodies;
        for (std::size_t i = 0; i < task.assembly.links.size(); ++i)
            task.assembly.links[i].values = result.values[i];
    }
    if (!timing::SLOW_BUILD.empty())
        GTEST_SKIP() << "built " << timing::SLOW_BUILD;
    // The median, since work of other programs only ever adds to a time.
    std::ranges::nth_element(took, took.begin() + 60);
    std::cout << "one solve: " << took[60] << " ms, the longest " << std::ranges::max(took) << " ms\n";
    EXPECT_LT(took[60], 16 * timing::slower());
}

} // namespace
