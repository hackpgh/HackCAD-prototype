// Any moment of a job, and how long it takes (R-CAM-021).
#include "one_cut.h"
#include "simulated.h"
#include "table_program.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

using namespace cam_work;

namespace {

/** Whether two states of a blank are the same in every cell. */
bool equal(const cam::Stock &one, const cam::Stock &two) {
    const auto &grid = one.top.grid();
    if (grid.columns != two.top.grid().columns || grid.rows != two.top.grid().rows)
        return false;
    for (int row = 0; row < grid.rows; ++row)
        for (int column = 0; column < grid.columns; ++column)
            if (one.top.at(column, row) != two.top.at(column, row) || one.underside.at(column, row) != two.underside.at(column, row))
                return false;
    return true;
}

/**
 * Another machine than that of HackCAD: it goes along the same way in small pieces, and in each of them it is as fast as the feed, the way
 * still to go and the next corner let it. Corners are taken as fast as a jump of the speed of 8 mm/s allows, the rule of other controllers.
 */
double reference(const std::vector<cam::Step> &steps, std::size_t setup, double acceleration) {
    struct Bit {
        double length, most, x, y, z;
    };
    std::vector<Bit> bits;
    for (const auto &step : steps) {
        if (step.setup != setup)
            continue;
        const double radius = core::cutting::apart(step.from, step.move.centre), from = std::atan2(step.from.y - step.move.centre.y, step.from.x - step.move.centre.x);
        const double across = step.move.sweep != 0 ? radius * std::abs(step.move.sweep) : core::cutting::apart(step.from, step.move.to);
        const int pieces = std::max(1, static_cast<int>(std::ceil(std::hypot(across, step.move.z - step.from_z) / 0.05)));
        double x = step.from.x, y = step.from.y, z = step.from_z;
        for (int i = 1; i <= pieces; ++i) {
            const double part = static_cast<double>(i) / pieces, angle = from + step.move.sweep * part;
            const double to_x = step.move.sweep != 0 ? step.move.centre.x + radius * std::cos(angle) : step.from.x + (step.move.to.x - step.from.x) * part;
            const double to_y = step.move.sweep != 0 ? step.move.centre.y + radius * std::sin(angle) : step.from.y + (step.move.to.y - step.from.y) * part;
            const double to_z = step.from_z + (step.move.z - step.from_z) * part, length = std::hypot(to_x - x, to_y - y, to_z - z);
            if (length > 1e-12) {
                const double most = step.move.sweep != 0 ? std::min(step.speed, std::sqrt(acceleration * radius)) : step.speed;
                bits.push_back({length, most, (to_x - x) / length, (to_y - y) / length, (to_z - z) / length});
            }
            x = to_x, y = to_y, z = to_z;
        }
    }
    std::vector<double> speed(bits.size() + 1, 0);
    for (std::size_t i = 1; i < bits.size(); ++i) {
        const auto &in = bits[i - 1], &out = bits[i];
        const double jump = std::max({std::abs(in.x - out.x), std::abs(in.y - out.y), std::abs(in.z - out.z)});
        speed[i] = std::min({in.most, out.most, jump > 0.02 ? 8 / jump : 1e9});
    }
    for (std::size_t i = 1; i <= bits.size(); ++i)
        speed[i] = std::min(speed[i], std::sqrt(speed[i - 1] * speed[i - 1] + 2 * acceleration * bits[i - 1].length));
    for (std::size_t i = bits.size(); i-- > 0;)
        speed[i] = std::min(speed[i], std::sqrt(speed[i + 1] * speed[i + 1] + 2 * acceleration * bits[i].length));
    double time = 0;
    for (std::size_t i = 0; i < bits.size(); ++i) {
        // Within a piece it may get faster than at both of its ends.
        const double peak = std::min(bits[i].most, std::sqrt((speed[i] * speed[i] + speed[i + 1] * speed[i + 1]) / 2 + acceleration * bits[i].length));
        time += bits[i].length / std::max(1e-6, (speed[i] + speed[i + 1] + 2 * peak) / 4);
    }
    return time;
}

} // namespace

// trace: R-CAM-020/V1, R-CAM-021/TC-2, F-CAM-4/AC1
TEST(playback, any_moment_of_the_router_table_is_what_playing_up_to_it_gives) {
    RouterTable table;
    const auto program = router_table(table);
    ASSERT_EQ(program.setups.size(), 2U);
    const auto start = std::chrono::steady_clock::now();
    const auto result = cam::simulate(program);
    RecordProperty("simulate_ms", static_cast<int>(seconds_since(start) * 1000));
    expect_clean(result);
    ASSERT_TRUE(result.playback);
    auto &playback = *result.playback;
    const double length = playback.length(), wanted = length * 0.7;
    const auto second = cam::simulate(program);
    auto scrub = std::chrono::steady_clock::now();
    const auto there = playback.at(wanted);
    RecordProperty("scrub_ms", static_cast<int>(seconds_since(scrub) * 1000));
    EXPECT_LT(seconds_since(scrub), 0.1);
    double slowest = 0;
    for (double at = 0; at < wanted; at += 5) {
        scrub = std::chrono::steady_clock::now();
        second.playback->at(at);
        slowest = std::max(slowest, seconds_since(scrub));
    }
    const auto played = second.playback->at(wanted);
    RecordProperty("slowest_us", static_cast<int>(slowest * 1e6));
    EXPECT_LT(slowest, 0.1);
    EXPECT_TRUE(equal(there.stock, played.stock));
    EXPECT_EQ(there.step, played.step);
    // Back and forth across the whole job.
    for (const double part : {0.99, 0.01, 0.5, 0.31, 0.97, 0.0, 1.0}) {
        scrub = std::chrono::steady_clock::now();
        playback.at(length * part);
        EXPECT_LT(seconds_since(scrub), 0.1) << part;
    }

    // What setup A took is on the other side when setup B begins, and nothing of B is there yet.
    const auto first = std::ranges::find_if(result.steps, [](const cam::Step &one) { return one.setup == 1; });
    ASSERT_NE(first, result.steps.end());
    const auto turned = playback.at(first->begin - 0.01);
    const auto &grid = turned.stock.top.grid();
    int above = 0, below = 0;
    for (int row = 0; row < grid.rows; ++row)
        for (int column = 0; column < grid.columns; ++column) {
            above += turned.stock.top.at(column, row) < program.blank.high.z - 1;
            below += turned.stock.underside.at(column, row) < -program.blank.low.z - 1;
        }
    const bool a_from_above = program.setups[0].frame.z.z > 0;
    EXPECT_GT(a_from_above ? above : below, 1000);
    EXPECT_EQ(a_from_above ? below : above, 0);
    EXPECT_LT(program.setups[0].frame.z.z * program.setups[1].frame.z.z, 0);

    for (std::size_t setup = 0; setup < 2; ++setup) {
        double begin = 1e300, end = 0;
        for (const auto &one : result.steps)
            if (one.setup == setup) {
                begin = std::min(begin, one.begin);
                end = std::max(end, one.end);
            }
        EXPECT_GT(end, begin);
        RecordProperty(setup ? "seconds_b" : "seconds_a", static_cast<int>(end - begin));
    }
}

// trace: R-CAM-021/TC-3
TEST(playback, the_run_time_is_that_of_a_reference_with_the_change_of_the_bit) {
    cam::Program program{.blank = {{0, 0, -10}, {200, 700, 0}}, .part = {}, .setups = {}, .limits = {.feed_xy = 5000, .feed_z = 1000}, .machine = "Table"};
    program.acceleration = 400;
    const auto operation = [&](const std::string &id, double y) {
        cam::Planned one{.id = id, .name = id, .type = "contour", .bit = flat(6), .path = {}};
        one.bit.id = id;
        one.path.numbers.feed = 1000;
        one.path.numbers.plunge = 300;
        std::vector<cam::Move> all{{.motion = cam::Motion::rapid, .to = {0, y}, .z = 5}};
        for (const auto &to : {core::cutting::Point{200, y}, {200, y + 50}, {0, y + 50}, {0, y + 100}})
            all.push_back({.motion = cam::Motion::cut, .to = to, .z = 5});
        one.path.paths = {moves(std::move(all))};
        return one;
    };
    program.setups = {{.id = "setup-1", .name = "A", .frame = {.origin = {0, 0, 0}, .x = {1, 0, 0}, .y = {0, 1, 0}, .z = {0, 0, 1}}, .operations = {operation("one", 0), operation("two", 600)}}};
    const auto steps = cam::steps_of(program);
    double cut = 0, rapid = 0;
    for (const auto &one : steps)
        (one.move.motion == cam::Motion::rapid ? rapid : cut) += core::cutting::apart(one.from, one.move.to);
    ASSERT_NEAR(cut, 1000, 1e-6);
    ASSERT_NEAR(rapid, 500, 1e-6);
    const double wanted = reference(steps, 0, 400) + cam::BIT_CHANGE + 2 * cam::SPINDLE_START;
    EXPECT_NEAR(steps.back().end, wanted, wanted * 0.1);
    EXPECT_NEAR(steps.back().end, 96 + 2 * cam::SPINDLE_START, 6);
    // The same with one bit.
    program.setups[0].operations[1].bit = program.setups[0].operations[0].bit;
    const auto one_bit = cam::steps_of(program);
    EXPECT_NEAR(steps.back().end - one_bit.back().end, cam::BIT_CHANGE + cam::SPINDLE_START, 0.5);
}

// trace: R-CAM-021.C3
TEST(playback, the_run_time_of_the_router_table_is_near_that_of_a_reference) {
    RouterTable table;
    const auto program = router_table(table);
    const auto steps = cam::steps_of(program);
    ASSERT_FALSE(steps.empty());
    double wanted = 0;
    for (std::size_t setup = 0; setup < 2; ++setup)
        wanted += reference(steps, setup, *program.acceleration);
    double still = 0;
    for (std::size_t i = 0; i < steps.size(); ++i)
        still += steps[i].begin - (i ? steps[i - 1].end : 0);
    RecordProperty("moving", static_cast<int>(steps.back().end - still));
    RecordProperty("reference", static_cast<int>(wanted));
    EXPECT_NEAR(steps.back().end - still, wanted, wanted * 0.1);
}

// trace: R-CAM-020/V1
TEST(playback, words_that_are_only_half_engraved_are_uncut) {
    RouterTable table;
    auto program = router_table(table);
    ASSERT_FALSE(program.setups.empty());
    program.setups.resize(1);
    const auto words = std::ranges::find(program.setups[0].operations, "engrave", &cam::Planned::type);
    ASSERT_NE(words, program.setups[0].operations.end());
    change_paths(*words, [](cam::Path &path) { path.moves.resize(path.moves.size() / 2); });
    const auto result = cam::simulate(program);
    ASSERT_EQ(result.outcome, cam::Simulation::Outcome::findings);
    for (const auto &one : of_kind(result, cam::Trouble::uncut))
        EXPECT_EQ(one.operation, static_cast<std::size_t>(words - program.setups[0].operations.begin()));
    EXPECT_FALSE(of_kind(result, cam::Trouble::uncut).empty()) << all_of(result);
}
