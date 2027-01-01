#include "board_milling_work.h"
#include "core/cam/turn.h"

#include <cmath>
#include <string>
#include <vector>

using namespace board_milling_work;
using board_files::files;
using board_files::Hole;
using board_files::pad;
using board_files::trace;

namespace {

/** As many holes as the night light has: 12 of 0.9 mm for its small parts and 30 of 1 mm for the Nano. */
Layers night_light() {
    Layers board{.width = 70, .height = 50, .bottom = Copper{}};
    for (int i = 0; i < 30; ++i)
        board.holes.push_back({{10 + 2.54 * (i % 15), i < 15 ? 30.0 : 45.24}, 1});
    for (int i = 0; i < 12; ++i)
        board.holes.push_back({{8 + 5.0 * i, i % 2 ? 10.0 : 17.0}, 0.9});
    for (const auto &hole : board.holes)
        board.bottom->push_back(pad(hole.at, 1.8));
    return board;
}

struct Bored {
    std::vector<Spot> at;
    double lowest = 0;
};
/** Where a drill goes down. */
Bored bored(const cam::Planned &operation) {
    Bored result;
    for (const auto &path : operation.path.paths)
        for (const auto &move : path->moves) {
            result.lowest = std::min(result.lowest, move.z);
            if (move.z < 0 && (result.at.empty() || std::hypot(result.at.back().x - move.to.x, result.at.back().y - move.to.y) > 1e-6))
                result.at.push_back(move.to);
        }
    return result;
}

} // namespace

// trace: R-CAM-036.TC-1, C1, C4, C5, C7, V1, C8
TEST(board_drill, one_side_in_the_right_order) {
    BoardMill work;
    ASSERT_EQ(work.import(files(night_light())), "");
    const auto program = work.program();
    ASSERT_EQ(program.setups.size(), 1U);
    const auto &all = program.setups[0].operations;
    ASSERT_EQ(all.size(), 4U);
    EXPECT_EQ(all[0].type, cam::ISOLATE);
    EXPECT_EQ(all[1].name, "Holes 0.9 mm");
    EXPECT_EQ(all[2].name, "Holes 1 mm");
    EXPECT_EQ(all[3].type, "contour");
    EXPECT_EQ(bored(all[1]).at.size(), 12U);
    EXPECT_EQ(bored(all[2]).at.size(), 30U);
    EXPECT_DOUBLE_EQ(all[1].bit.diameter, 0.9);
    EXPECT_DOUBLE_EQ(all[2].bit.diameter, 1);
    EXPECT_NEAR(bored(all[1]).lowest, -2.1, 1e-6);
    EXPECT_NEAR(bored(all[2]).lowest, -2.1, 1e-6);
    // The outline leaves four tabs of 2 x 0.5 mm and goes no deeper into the board below.
    EXPECT_DOUBLE_EQ(all[3].bit.diameter, 1.5875);
    EXPECT_EQ(all[3].path.tabs, 4);
    EXPECT_GE(bored(all[3]).lowest, -2.1 - 1e-6);
    const auto &tabs = work.operation("utline").settings;
    EXPECT_DOUBLE_EQ(*tabs.at("tabs").member("width")->as<double>(), 2);
    EXPECT_DOUBLE_EQ(*tabs.at("tabs").member("height")->as<double>(), 0.5);
    const auto result = cam::simulate(program, {.cell = 0.3});
    EXPECT_TRUE(of_kind(result, Trouble::gouge).empty() && of_kind(result, Trouble::rapid).empty() && of_kind(result, Trouble::too_short).empty()) << all_of(result);
    const auto posting = work.post();
    EXPECT_TRUE(posting.reasons.empty()) << reasons_of(posting);
    EXPECT_FALSE(posting.files.empty());
}

// trace: R-CAM-036.TC-2, C2, C3
TEST(board_drill, both_sides_fit_each_other) {
    BoardMill work;
    // 40 mm deep; the pad is not in the middle, and the trace shows whether the file is mirrored.
    const Layers board{.width = 60, .height = 40, .top = Copper{pad({10, 8}, 2), trace({{10, 8}, {30, 8}}, 1)}, .bottom = Copper{pad({10, 8}, 2), trace({{10, 8}, {10, 30}}, 1)}, .holes = {{{10, 8}, 1}}};
    ASSERT_EQ(work.import(files(board)), "");
    const auto program = work.program();
    ASSERT_EQ(program.setups.size(), 2U);
    ASSERT_EQ(program.setups[0].operations.size(), 2U);
    EXPECT_EQ(program.setups[0].operations[0].type, "pin_holes");
    EXPECT_EQ(program.setups[0].operations[1].type, cam::ISOLATE);
    ASSERT_EQ(program.setups[1].operations.size(), 3U);
    EXPECT_EQ(program.setups[1].operations[0].type, cam::ISOLATE);
    EXPECT_EQ(program.setups[1].operations[1].type, "drill");
    EXPECT_EQ(program.setups[1].operations[2].type, "contour");
    EXPECT_EQ(work.job().setups[1].flip, "x");
    EXPECT_EQ(work.job().setups[1].pins.size(), 2U);

    // The blank has the same margin on all sides, so in it the pad is at (10, 8) from above and at (10, 32) after the turn.
    const double margin = work.job().blank.margin, depth = 40 + 2 * margin;
    const auto hole = bored(program.setups[1].operations[1]).at.at(0);
    const auto corner = program.setups[1].frame.in_machine({program.blank.low.x, program.blank.high.y, program.blank.low.z});
    EXPECT_NEAR(hole.x - corner.x, margin + 10, 0.001);
    EXPECT_NEAR(hole.y - corner.y, depth - margin - 8, 0.001);
    // The groove around the pad has its middle in the hole: of all points that are as near as the first pass, away from the trace.
    double left = 1e300, right = -1e300, behind = -1e300;
    along_cuts(program.setups[1].operations[0], 0.01, [&](Spot at, double) {
        const double away = std::hypot(at.x - hole.x, at.y - hole.y);
        if (away < 1.09 && std::abs(at.y - hole.y) < 0.02) {
            left = std::min(left, at.x);
            right = std::max(right, at.x);
        }
        // The trace runs to the back in the file, so to the front after the turn: only behind the pad the groove goes all around.
        if (away < 1.09)
            behind = std::max(behind, at.y - hole.y);
    });
    EXPECT_NEAR((left + right) / 2, hole.x, 0.05);
    EXPECT_NEAR(right - left, 2 + 0.1536, 0.01);
    EXPECT_NEAR(behind, 1 + 0.0768, 0.01);
    const auto posting = work.post();
    EXPECT_FALSE(has(posting, "finding")) << reasons_of(posting);
    EXPECT_FALSE(has(posting, "copper")) << reasons_of(posting);
}

// trace: R-CAM-036.TC-3, C4, C5, C6
TEST(board_drill, a_missing_drill_and_copper_at_the_edge_are_named) {
    BoardMill work;
    work.bits = {tipped("v30", 30, 0.1), drill(1.5), mill(1.5875), mill(3.175)};
    ASSERT_EQ(work.import(files({.top = Copper{trace({{5, 0.6}, {35, 0.6}}, 1), pad({20, 15}, 3)}, .holes = {{{20, 15}, 1.3}}})), "");
    EXPECT_TRUE(work.operation("Holes").tool.empty());
    const auto drills = list(work.milling(), "drills");
    ASSERT_EQ(drills.size(), 1U);
    EXPECT_NE(word(drills[0], "text").find("1.5 mm"), std::string::npos) << word(drills[0], "text");
    EXPECT_EQ(work.operation("utline").tool, mill(1.5875).id);
    std::string said;
    const auto shown = work.read("toolpaths", {json::Object{}});
    for (const auto &setup : list(list(shown, "jobs").at(0), "setups"))
        for (const auto &one : list(setup, "operations"))
            for (const auto &warning : list(one, "warnings"))
                said += *warning.as<std::string>() + "\n";
    EXPECT_NE(said.find("0.1 mm"), std::string::npos) << said;
}

// trace: R-CAM-036.TC-3, C4, C9
TEST(board_drill, a_drill_that_is_a_little_off_and_a_hole_through_a_trace) {
    BoardMill work;
    work.bits = {tipped("v30", 30, 0.1), drill(1.04), mill(1.5875)};
    // The second hole is wider than its pad and cuts 0.05 mm into a trace that passes it by.
    const board_files::Layers board{.top = Copper{pad({10, 15}, 2), pad({25, 15}, 1.2), trace({{25.85, 5}, {25.85, 25}}, 0.3)}, .holes = {{{10, 15}, 1}, {{25, 15}, 1.5}}};
    ASSERT_EQ(work.import(files(board)), "");
    EXPECT_EQ(work.operation("Holes 1 mm").tool, drill(1.04).id);
    EXPECT_TRUE(work.operation("Holes 1.5 mm").tool.empty());
    // With the drill for it, the hole is named and keeps the G-code back; the hole in its own pad is fine.
    BoardMill other;
    other.bits = {tipped("v30", 30, 0.1), drill(1.04), drill(1.5), mill(1.5875)};
    ASSERT_EQ(other.import(files(board)), "");
    const auto posting = other.post();
    expect_refused(posting, "copper", "The hole of 1.5 mm");
    EXPECT_EQ(reasons_of(posting).find("The hole of 1.04 mm"), std::string::npos) << reasons_of(posting);
}
