// What the simulation of a job finds (R-CAM-020). Every mistake is made on purpose, and its corrected twin has to be clean.
#include "random_shapes.h"
#include "simulated.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

using namespace cam_work;
using core::cutting::Point;

namespace {

/** The corners of a room with rounded corners, close enough to a circle that the difference is far below what counts. */
std::vector<Point> round_box(double size, double radius) {
    std::vector<Point> result;
    for (int corner = 0; corner < 4; ++corner)
        for (int step = 0; step <= 6; ++step) {
            const double angle = (corner * 90 + step * 15) * std::numbers::pi / 180;
            const Point middle{corner == 0 || corner == 3 ? size - radius : radius, corner < 2 ? size - radius : radius};
            result.push_back({20 + middle.x + radius * std::cos(angle), 20 + middle.y + radius * std::sin(angle)});
        }
    return result;
}

/** 60 x 60 x 12 mm with a pocket of 6 mm. */
struct OnePocket : Simulated {
    OnePocket() : Simulated(shaped(60, 60, 12, {{box(15, 15, 45, 45), -6}}), {.margin = 5}) {}
    /** Its path, so much deeper than the part has it: HackCAD itself has no path for a depth that spoils the part. */
    cam::Program deeper(double by) {
        if (work.setups[0].operations.empty())
            pocket();
        auto result = program();
        change_paths(result.setups[0].operations[0], [&](cam::Path &path) {
            for (auto &move : path.moves)
                if (move.z < piece->top - 5.9)
                    move.z -= by;
        });
        return result;
    }
    cam::Operation &pocket() { return add("pocket", floors(), flat(6)); }
};

/** Two pockets beside each other with 10 mm of the part between them. */
struct TwoPockets : Simulated {
    TwoPockets() : Simulated(shaped(80, 40, 12, {{box(10, 10, 35, 30), -6}, {box(45, 10, 70, 30), -6}}), {.margin = 5}) { add("pocket", floors(), flat(6)); }
};

/** A plate whose outline is cut, 80 x 60 mm. */
struct Outline : Simulated {
    Outline() : Simulated(shaped(80, 60, 10, {}), {.margin = 15}) { add("contour", walls(), flat(6), cutting({{"side", text("outside")}, {"tabs", tabs(4, 6, 3)}})); }
    /** A clamp in front of the plate, so many mm from where the edge of the bit goes. */
    cam::Simulation with_clamp(double away) {
        auto one = program();
        const auto &around = piece->around;
        const double edge = around.low.y - 6 - away;
        one.setups[0].obstacles.push_back({.box = {{piece->block.low.x + 20, edge - 10, piece->blank_bottom}, {piece->block.low.x + 50, edge, piece->blank_top + 12}}, .name = "Clamp 1"});
        return cam::simulate(one);
    }
};

} // namespace

// trace: R-CAM-020/TC-1
TEST(simulation, a_pocket_that_is_cut_too_deep_is_one_gouge) {
    for (const double depth : {7.0, 6.0}) {
        OnePocket mill;
        const auto result = cam::simulate(mill.deeper(depth - 6));
        if (depth == 6.0) {
            expect_clean(result);
            continue;
        }
        ASSERT_EQ(result.outcome, cam::Simulation::Outcome::findings) << result.reason;
        const auto found = of_kind(result, Trouble::gouge);
        ASSERT_EQ(found.size(), 1U) << all_of(result);
        EXPECT_EQ(result.findings.size(), 1U) << all_of(result);
        EXPECT_NEAR(found[0].size, 1, 0.1);
        EXPECT_EQ(found[0].operation, 0U);
        EXPECT_GT(found[0].move, 0);
        const auto at = mill.piece->frame.in_machine(found[0].at);
        EXPECT_NEAR(at.z, mill.piece->top - 7, 0.11);
        const auto low = mill.piece->around.low;
        EXPECT_TRUE(at.x > low.x + 14.9 && at.x < low.x + 45.1 && at.y > low.y + 14.9 && at.y < low.y + 45.1) << at.x << ", " << at.y;
        EXPECT_NE(found[0].text.find("too deep"), std::string::npos);
    }
}

// trace: R-CAM-020/TC-2
TEST(simulation, a_strip_that_a_path_leaves_out_is_found_and_round_corners_are_a_note) {
    Simulated mill(shaped(90, 90, 12, {{round_box(50, 3.175), -6}}), {.margin = 5});
    mill.add("pocket", mill.floors(), flat(12.7));
    const auto whole = cam::simulate(mill.program());
    expect_clean(whole);
    EXPECT_NE(texts_of(whole.notes).find("corners stay round"), std::string::npos) << texts_of(whole.notes);

    // The same path, but the bit never gets nearer to the right wall than 5 mm.
    auto lacking = mill.program();
    const double wall = mill.piece->around.low.x + 70, most = wall - 5 - 6.35;
    change_paths(lacking.setups[0].operations[0], [&](cam::Path &path) {
        for (auto &move : path.moves) {
            move.to.x = std::min(move.to.x, most);
            move.sweep = 0; // the ways of a pocket with small corners are straight but for these
        }
    });
    const auto result = cam::simulate(lacking);
    const auto found = of_kind(result, Trouble::uncut);
    ASSERT_EQ(found.size(), 1U) << all_of(result);
    EXPECT_EQ(result.findings.size(), 1U) << all_of(result);
    const auto low = mill.piece->frame.in_machine(found[0].around.low), high = mill.piece->frame.in_machine(found[0].around.high);
    // Where the way turns the bit leaves its round corners too; 0.15 mm from the side wall these begin so far beyond its middle.
    EXPECT_NEAR(std::min(low.x, high.x), most + std::sqrt(6.35 * 6.35 - 6.2 * 6.2), 0.2);
    EXPECT_NEAR(std::max(low.x, high.x), wall, 0.3);
    EXPECT_GT(std::abs(high.y - low.y), 35);
    EXPECT_NEAR(found[0].size, 6, 0.1);
}

// trace: R-CAM-020/TC-3
TEST(simulation, a_rapid_move_through_stock_is_found_with_its_number) {
    TwoPockets mill;
    for (const double height : {-2.0, 5.0}) {
        auto program = mill.program();
        // From one pocket to the next at a height that somebody chose.
        const double z = mill.piece->blank_top + height;
        auto &paths = program.setups[0].operations[0].path.paths;
        ASSERT_EQ(paths.size(), 2U);
        auto both = *paths[0];
        both.moves.back().z = z;
        both.moves.push_back({.motion = cam::Motion::rapid, .to = paths[1]->moves.front().to, .z = z});
        both.moves.insert(both.moves.end(), paths[1]->moves.begin(), paths[1]->moves.end());
        paths = {std::make_shared<const cam::Path>(std::move(both))};
        const auto result = cam::simulate(program);
        if (height > 0) {
            expect_clean(result);
            continue;
        }
        const auto found = of_kind(result, Trouble::rapid);
        ASSERT_EQ(found.size(), 1U) << all_of(result);
        EXPECT_NEAR(found[0].size, 2, 0.05);
        const auto step = std::ranges::find_if(result.steps, [&](const cam::Step &one) { return one.number == found[0].move; });
        ASSERT_NE(step, result.steps.end());
        EXPECT_EQ(step->move.motion, cam::Motion::rapid);
        EXPECT_NEAR(step->move.z, z, 1e-9);
        EXPECT_GT(std::abs(step->move.to.x - step->from.x), 15);
    }
}

// trace: R-CAM-020/TC-4
TEST(simulation, a_bit_that_is_too_short_is_found_with_what_is_missing) {
    Simulated deep(shaped(80, 80, 30, {{box(20, 20, 60, 60), -20}}), {.margin = 5});
    deep.add("pocket", deep.floors(), flat(6, 25));
    expect_clean(cam::simulate(deep.program()));
    auto short_bit = deep.program();
    short_bit.setups[0].operations[0].bit.cutting_length = 15;
    const auto cuts = cam::simulate(short_bit);
    const auto found = of_kind(cuts, Trouble::too_short);
    ASSERT_EQ(found.size(), 1U) << all_of(cuts);
    EXPECT_NEAR(found[0].size, 5, 0.11);

    Simulated wall(shaped(80, 80, 40, {{box(20, 20, 60, 60), -30}}), {.margin = 5});
    wall.add("pocket", wall.floors(), flat(6, 35));
    expect_clean(cam::simulate(wall.program()));
    auto low_holder = wall.program();
    low_holder.setups[0].operations[0].bit.reach = low_holder.setups[0].operations[0].bit.cutting_length = 18;
    const auto touches = cam::simulate(low_holder);
    const auto holder = of_kind(touches, Trouble::too_short);
    ASSERT_FALSE(holder.empty()) << all_of(touches);
    EXPECT_TRUE(std::ranges::any_of(holder, [](const cam::Finding &one) { return one.section == cam::Section::holder && std::abs(one.size - 12) < 0.11; })) << all_of(touches);
}

// trace: R-CAM-020/TC-5
TEST(simulation, a_clamp_within_two_millimetres_of_the_bit_is_found) {
    Outline mill;
    const auto close = mill.with_clamp(1.5);
    const auto found = of_kind(close, Trouble::clamp);
    ASSERT_EQ(found.size(), 1U) << all_of(close);
    EXPECT_EQ(close.findings.size(), 1U) << all_of(close);
    EXPECT_NEAR(found[0].size, 1.5, 0.02);
    EXPECT_EQ(found[0].what, "Clamp 1");
    expect_clean(mill.with_clamp(5));
}

// trace: R-CAM-020/TC-6
TEST(simulation, a_job_that_needs_more_travel_than_the_machine_has_is_found) {
    OnePocket mill;
    mill.pocket();
    auto program = mill.program();
    program.setups[0].operations[0].path.paths.push_back(moves({{.motion = cam::Motion::rapid, .to = mill.middle(), .z = mill.piece->blank_top + 5}, {.motion = cam::Motion::rapid, .to = {838.5, 5}, .z = mill.piece->blank_top + 5}}));
    const auto wide_job = cam::simulate(program);
    auto found = of_kind(wide_job, Trouble::travel);
    ASSERT_EQ(found.size(), 1U) << all_of(wide_job);
    EXPECT_EQ(found[0].what, "X");
    EXPECT_NEAR(found[0].size, 0.5, 1e-6);
    EXPECT_NE(found[0].text.find("838.5"), std::string::npos) << found[0].text;
    EXPECT_NE(found[0].text.find("838 mm"), std::string::npos) << found[0].text;

    auto high = mill.program();
    double lowest = 0;
    for (const auto &one : high.setups[0].operations[0].path.paths)
        for (const auto &move : one->moves)
            lowest = std::min(lowest, move.z);
    high.setups[0].operations[0].path.paths.push_back(moves({{.motion = cam::Motion::rapid, .to = mill.middle(), .z = lowest + 80}, {.motion = cam::Motion::rapid, .to = mill.middle() + Point{1, 0}, .z = lowest + 80}}));
    const auto tall = cam::simulate(high);
    found = of_kind(tall, Trouble::travel);
    ASSERT_EQ(found.size(), 1U) << all_of(tall);
    EXPECT_EQ(found[0].what, "Z");
    EXPECT_NE(found[0].text.find("80 mm"), std::string::npos) << found[0].text;
    EXPECT_NE(found[0].text.find("76 mm"), std::string::npos) << found[0].text;
}

// trace: R-CAM-020/TC-7
TEST(simulation, the_findings_do_not_depend_on_the_picture_or_its_speed) {
    // The cells of the picture are others than those that are checked, and no graphics processor takes part at all.
    OnePocket mill;
    const auto program = mill.deeper(1);
    const auto first = cam::simulate(program);
    for (const double speed : {1.0, 50.0}) {
        const auto again = cam::simulate(program);
        for (double at = 0; at < std::min(again.playback->length(), speed * 2); at += speed / 60)
            again.playback->at(at);
        EXPECT_EQ(all_of(again), all_of(first));
    }
}

// trace: R-CAM-020/TC-8
TEST(simulation, one_that_was_stopped_or_ran_out_of_memory_is_no_simulation) {
    OnePocket mill;
    mill.pocket();
    const auto program = mill.program();
    double done = 0;
    const auto stopped = cam::simulate(program, {.progress = [&](double part) { done = part; }, .stop = [&] { return done >= 0.9; }});
    EXPECT_GE(done, 0.9);
    EXPECT_EQ(stopped.outcome, cam::Simulation::Outcome::not_simulated);
    EXPECT_FALSE(stopped.reason.empty());
    const auto full = cam::simulate(program, {.most = 1000});
    EXPECT_EQ(full.outcome, cam::Simulation::Outcome::not_simulated);
    EXPECT_NE(full.reason.find("memory"), std::string::npos) << full.reason;
    EXPECT_TRUE(full.findings.empty());
    expect_clean(cam::simulate(program));
}

/** The result against a blank that is cut by the tests' own code, which shares nothing with the simulation. */
TEST(simulation, what_is_left_is_what_a_sweep_of_the_bit_leaves) {
    for (const std::string flip : {"none", "x", "y"}) {
        Simulated mill(shaped(60, 40, 12, {{box(10, 10, 40, 30), -5}, {box(45, 5, 55, 35), -3}}), {.margin = 6, .above = 1, .under = 2, .flip = flip});
        if (flip == "none")
            mill.add("pocket", mill.floors(), flat(6));
        mill.add("contour", mill.walls(), flat(6), cutting({{"side", text("outside")}, {"tabs", tabs(4, 6, 3)}}));
        const auto program = mill.program();
        const auto result = cam::simulate(program);
        ASSERT_NE(result.outcome, cam::Simulation::Outcome::not_simulated) << result.reason;
        Sheet sheet(program.blank);
        auto lying = sheet.lying(program.setups[0].frame);
        for (const auto &operation : program.setups[0].operations)
            sweep(lying, operation.path, end_of(operation.bit));
        sheet.take(program.setups[0].frame, lying);
        const auto last = result.playback->at(result.playback->length());
        const auto &grid = last.stock.top.grid();
        int compared = 0, off = 0;
        for (int y = 2; y + 2 < sheet.high; ++y)
            for (int x = 2; x + 2 < sheet.wide; ++x) {
                const auto here = sheet.place(x, y);
                // At a wall both are right to within a cell; only level places can be compared.
                bool level = true;
                for (int dy = -2; dy <= 2; ++dy)
                    for (int dx = -2; dx <= 2; ++dx)
                        level = level && std::abs(sheet.up[sheet.place(x + dx, y + dy)] - sheet.up[here]) < 1e-6 && std::abs(sheet.down[sheet.place(x + dx, y + dy)] - sheet.down[here]) < 1e-6;
                if (!level)
                    continue;
                const Point at{sheet.box.low.x + (x + 0.5) * Sheet::CELL, sheet.box.low.y + (y + 0.5) * Sheet::CELL};
                const int column = static_cast<int>((at.x - grid.low.x) / grid.cell), row = static_cast<int>((at.y - grid.low.y) / grid.cell);
                ++compared;
                const double left = std::max(0.0, last.stock.thickness(column, row)), wanted = sheet.is_gone(here) ? 0 : sheet.up[here] - sheet.down[here];
                off += std::abs(left - wanted) > 0.02;
            }
        EXPECT_GT(compared, 5000);
        EXPECT_EQ(off, 0) << flip;
    }
}
