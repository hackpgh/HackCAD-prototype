// The air-cut test of a machine (R-CAM-030): its file, read by the interpreter of the tests, and what follows from what somebody measured.
#include "core/cam/air_cut.h"

#include "cam_work.h"
#include "interpreter.h"
#include "post_work.h"
#include "tried_machine.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <sstream>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace {

using namespace cam_work;
using Outcome = cam::AirResult::Outcome;

cam::Machine small_mill() {
    auto machine = shapeoko();
    machine.name = "Desk mill (test)";
    machine.travel = {300, 180, 75};
    machine.feed_xy = machine.feed_z = 1000;
    machine.air_cut = "outstanding";
    return machine;
}

constexpr const char *NUMBER = "4711";

/** As if its test file was written and run. */
void tested(cam::Machine &machine) {
    machine.air_cut_of = cam::air_cut_key(machine);
    machine.air_cut_test = NUMBER;
}

std::string file_of(const cam::Machine &machine) {
    const auto made = cam::air_cut_file(machine, NUMBER, "2026-12-31", "0.1");
    if (const auto *reason = std::get_if<std::string>(&made)) {
        ADD_FAILURE() << *reason;
        return {};
    }
    EXPECT_EQ(std::get<cam::NamedText>(made).name, "desk-mill-test-AIRCUT-4711.nc");
    return std::get<cam::NamedText>(made).text;
}

std::string refusal_of(const cam::Machine &machine) {
    const auto made = cam::air_cut_file(machine, NUMBER, "2026-12-31", "0.1");
    const auto *reason = std::get_if<std::string>(&made);
    return reason ? *reason : std::string();
}

interpreter::Reading read_file(const std::string &text, std::array<double, 3> factors = {1, 1, 1}, double gently = 500) {
    interpreter::Rules rules;
    rules.gently = gently;
    rules.turns = false;
    rules.by_hand = true;
    rules.factors = factors;
    return interpreter::read(text, rules);
}

/** What the test draws, in the coordinates that somebody sees at a machine that is right. */
void expect_the_shapes(const interpreter::Reading &file) {
    EXPECT_EQ(file.all(), "");
    double left = 0, right = 0, front = 0, back = 0, lowest = 1e9, highest = -1e9, round = 0;
    std::vector<interpreter::Motion> sides;
    for (const auto &one : file.motions) {
        if (std::abs(one.from.z - 10) > 0.001 || std::abs(one.to.z - 10) > 0.001) // on the way up or down
            continue;
        lowest = std::min({lowest, one.to.z});
        highest = std::max({highest, one.to.z});
        for (int i = 0; i <= 32; ++i) {
            const auto at = one.at(i / 32.0);
            left = std::min(left, at.x), right = std::max(right, at.x), front = std::min(front, at.y), back = std::max(back, at.y);
        }
        if (one.kind == interpreter::Motion::Kind::arc) {
            EXPECT_NEAR(std::hypot(one.from.x - one.centre_x, one.from.y - one.centre_y), 25, 0.002);
            EXPECT_NEAR(std::hypot(one.centre_x, one.centre_y), 0, 0.002);
            round += one.length();
        } else if (one.length() < 10) { // a circle in short lines, where X and Y have other scales
            EXPECT_NEAR(std::hypot(one.to.x, one.to.y), 25, 0.02);
            round += one.length();
        } else if (one.length() > 49) {
            sides.push_back(one);
        }
    }
    EXPECT_NEAR(right - left, 50, 0.002);
    EXPECT_NEAR(back - front, 50, 0.002);
    EXPECT_NEAR(round, 50 * std::numbers::pi, 0.1);
    EXPECT_GE(sides.size(), 3U);
    EXPECT_NEAR(lowest, 10, 0.001);
    for (const auto &one : file.motions)
        highest = std::max({highest, one.from.z, one.to.z});
    EXPECT_NEAR(highest, 25, 0.001);
}

/** What the lines of a file say to somebody, in one text. */
std::string comments(const std::string &text) {
    std::string all;
    std::istringstream lines(text);
    for (std::string line; std::getline(lines, line);)
        if (line.starts_with("(")) {
            std::istringstream words(line.substr(1, line.find(')') - 1));
            for (std::string word; words >> word;)
                all += word + " ";
        }
    return all;
}

cam::AirReport good() { return {.number = NUMBER, .right_way = {true, true, true}, .round = true, .width = 50, .depth = 50, .height = 20}; }

} // namespace

// trace: R-CAM-030.TC-1, C1
TEST(air_cut, the_file_draws_a_square_and_a_circle_in_the_air_and_starts_no_spindle) {
    const auto text = file_of(small_mill());
    const auto file = read_file(text);
    expect_the_shapes(file);
    double fastest = 0;
    for (const auto &one : file.motions)
        fastest = std::max(fastest, one.feed);
    EXPECT_DOUBLE_EQ(fastest, 500);
    for (const auto *command : {"M3", "M4", "M6", "M13", "M14"})
        EXPECT_FALSE(file.commands.contains(command)) << command;
    EXPECT_NE(text.find("AIR-CUT TEST"), std::string::npos);
    EXPECT_FALSE(file.turning);

    auto slow = small_mill();
    slow.feed_z = 200;
    EXPECT_EQ(read_file(file_of(slow), {1, 1, 1}, 200).all(), "");
}

// trace: R-CAM-030.C1
TEST(air_cut, the_free_room_is_measured_whatever_is_typed_as_the_travel) {
    auto machine = small_mill();
    const auto text = file_of(machine);
    EXPECT_NE(text.find("with a ruler"), std::string::npos);
    machine.travel[2] = 300; // of a machine that has 75
    EXPECT_EQ(file_of(machine), text);
    // With the least room that the file asks for, a machine that is right stays inside.
    const auto all = tried_machine::run(text, {});
    EXPECT_NE(comments(text).find("less than 30 mm in any direction"), std::string::npos) << comments(text);
    for (const std::size_t axis : {0U, 1U, 2U}) {
        EXPECT_GE(tried_machine::reach(all, axis)[0], -30);
        EXPECT_LE(tried_machine::reach(all, axis)[1], 30);
    }
}

// trace: R-CAM-030.C1
TEST(air_cut, a_controller_that_takes_mm_for_inches_can_be_stopped_before_anything_is_reached) {
    for (const auto *units : {"mm", "in"}) {
        auto machine = small_mill();
        machine.units = units;
        const auto text = file_of(machine);
        const auto all = tried_machine::run(text, {.times = {25.4, 25.4, 25.4}, .feed = 25.4});
        ASSERT_GE(all.size(), 3U);
        EXPECT_NEAR(all[0].to[2], 25.4, 0.1); // up, and not 508 mm
        EXPECT_NEAR(all[0].seconds, 6, 0.1);
        EXPECT_TRUE(all[1].stands());
        EXPECT_GE(all[1].seconds, 5);
        const double until = all[2].begins;
        EXPECT_LE(tried_machine::reach(all, 2, until)[1], 30);
        EXPECT_EQ(tried_machine::reach(all, 0, until), (std::array<double, 2>{0, 0}));
        EXPECT_EQ(tried_machine::reach(all, 1, until), (std::array<double, 2>{0, 0}));
        for (const auto *words : {"Z goes up 1 mm in about 6 seconds", "STOP AT ONCE", "does not stand still after the first millimeter"})
            EXPECT_NE(comments(text).find(words), std::string::npos) << words;
    }
}

// trace: R-CAM-030.TC-6, C1
TEST(air_cut, inches_and_a_z_that_runs_backwards_together_stay_in_the_least_room_until_somebody_can_stop_it) {
    const auto all = tried_machine::run(file_of(small_mill()), {.times = {25.4, 25.4, -25.4}, .feed = 25.4});
    ASSERT_GE(all.size(), 3U);
    EXPECT_NEAR(all[0].to[2], -25.4, 0.1);
    EXPECT_NEAR(all[0].seconds, 6, 0.1);
    EXPECT_TRUE(all[1].stands());
    EXPECT_GE(all[1].seconds, 5);
    EXPECT_GE(tried_machine::reach(all, 2, all[2].begins)[0], -30);
}

// trace: R-CAM-030.C1, C5
TEST(air_cut, a_pen_meets_the_paper_only_after_stop_3_and_the_square_is_measured_after_the_end) {
    const auto text = file_of(small_mill());
    const auto all = tried_machine::run(text, {});
    const auto third = std::ranges::find(all, 3, &tried_machine::Going::stop);
    ASSERT_NE(third, all.end());
    double lowest = 1e9;
    for (auto one = third + 1; one != all.end(); ++one) {
        EXPECT_FALSE(one->waits || one->stop > 0) << "there would be a moment to measure";
        lowest = std::min(lowest, one->to[2]);
    }
    EXPECT_NEAR(third->to[2] - lowest, 15, 0.001);
    EXPECT_NEAR(all.back().to[2], third->to[2], 0.001); // it ends over the paper
    EXPECT_EQ(tried_machine::untold(comments(text), {"no bit is fitted", "pen", "measure the free room", "from its tip", "stop 3", "20 mm higher", "paper", "15 mm below its tip", "front-left corner", "only after the end of the file"}), "") << comments(text);
}

// trace: R-CAM-030.C1
TEST(air_cut, an_axis_the_wrong_way_shows_itself_in_one_slow_millimetre) {
    const auto text = file_of(small_mill());
    for (std::size_t wrong = 0; wrong < 3; ++wrong) {
        tried_machine::Wrong turned;
        turned.times[wrong] = -1;
        const auto all = tried_machine::run(text, turned);
        const auto first = std::ranges::find_if(all, [wrong](const auto &one) { return one.to[wrong] != one.from[wrong]; });
        ASSERT_LT(first + 1, all.end());
        EXPECT_NEAR(first->to[wrong], -1, 0.001) << wrong;
        EXPECT_LE(first->speed(), 10.01);
        EXPECT_TRUE((first + 1)->stands());
        EXPECT_GE((first + 1)->seconds, 5);
        // Also when nobody stops it, it stays in the room that was measured.
        EXPECT_GE(tried_machine::reach(all, wrong)[0], wrong == 2 ? -30 : -60);
    }
}

// trace: R-CAM-030.C1, C5
TEST(air_cut, z_is_measured_at_two_stops_twenty_mm_apart) {
    const auto all = tried_machine::run(file_of(small_mill()), {});
    std::vector<double> heights;
    for (const auto &one : all)
        if (one.stop > 0)
            heights.push_back(one.to[2]);
    ASSERT_EQ(heights.size(), 3U);
    EXPECT_DOUBLE_EQ(heights[2] - heights[1], 20);
}

// trace: R-CAM-030.C1
TEST(air_cut, after_the_first_short_waits_it_moves_on_only_when_somebody_presses_resume) {
    const auto text = file_of(small_mill());
    const auto all = tried_machine::run(text, {});
    // A wait that ends by itself is only one after a slow millimeter: where somebody measures, the machine holds.
    int slow = 0;
    for (std::size_t i = 0; i < all.size(); ++i)
        if (all[i].waits) {
            ASSERT_GT(i, 0U);
            EXPECT_LE(all[i - 1].speed(), 10.01) << i;
            ++slow;
        }
    EXPECT_EQ(slow, 3);
    for (const int stop : {1, 2, 3}) {
        const auto at = text.find("M0 (Stop " + std::to_string(stop) + " of 3");
        ASSERT_NE(at, std::string::npos) << stop;
        const auto line = text.substr(at, text.find('\n', at) - at);
        EXPECT_NE(line.find("ands clear"), std::string::npos) << line;
        EXPECT_NE(line.find("resume"), std::string::npos) << line;
        EXPECT_NE(line.find("next"), std::string::npos) << line << ": it says which way it moves";
    }
    EXPECT_NE(comments(text).find("If it moves on by itself at a stop, stop it"), std::string::npos);
}

// trace: R-CAM-030.C1, R-CAM-030.C15
TEST(air_cut, a_file_without_one_of_its_stops_waits_or_slow_moves_is_not_accepted) {
    const auto machine = small_mill();
    const auto text = file_of(machine);
    EXPECT_FALSE(cam::read_air_cut(machine, text));
    const auto wrong = [&](std::string before, const std::string &after) {
        const auto at = text.find(before);
        if (at == std::string::npos)
            return "there is no " + before;
        const auto fault = cam::read_air_cut(machine, text.substr(0, at) + after + text.substr(at + before.size()));
        return fault ? fault->text : std::string();
    };
    for (const int stop : {1, 2, 3}) {
        const auto at = text.find("M0 (Stop " + std::to_string(stop));
        ASSERT_NE(at, std::string::npos);
        const auto line = text.substr(at, text.find('\n', at) + 1 - at);
        EXPECT_LE(line.size(), 71U) << line;
        EXPECT_EQ(wrong(line, ""), "the air-cut test moves on before somebody pressed resume") << stop;
        EXPECT_EQ(wrong(line, "G4 P20\n"), "the air-cut test moves on before somebody pressed resume") << stop;
        EXPECT_EQ(wrong(line, "M0\n"), "a stop of the air-cut test does not say what comes next") << stop;
        EXPECT_EQ(wrong(line, "G1 Z10.000\n" + line), "the air-cut test moves on before somebody pressed resume") << stop;
        EXPECT_EQ(wrong(line, line + line), "the air-cut test holds where nobody expects it") << stop;
    }
    EXPECT_EQ(wrong("G4 P5\n", ""), "the air-cut test does not wait after a short move, so nobody could stop it");
    EXPECT_EQ(wrong("G4 P5\nM0", "M0"), "the air-cut test does not wait after a short move, so nobody could stop it");
    EXPECT_EQ(wrong("G1 Z5.000 F60", "G1 Z5.000 F500"), "a short move at the beginning of the air-cut test is too fast");
    EXPECT_EQ(wrong("G1 Z5.000", "G1 Z25.000"), "the air-cut test does not begin with its short moves");
}

// trace: R-CAM-030.TC-6, C1
TEST(air_cut, every_length_that_is_too_far_shows_itself_at_a_stop_in_the_least_room) {
    const auto text = file_of(small_mill());
    const auto reaches = [&text](std::size_t axis, double times, int stop) {
        tried_machine::Wrong wrong;
        wrong.times[axis] = times;
        const auto all = tried_machine::run(text, wrong);
        return tried_machine::reach(all, axis, stop > 0 ? tried_machine::at_stop(all, stop) : 1e9);
    };
    for (const std::size_t axis : {0U, 1U, 2U}) {
        // Until somebody has seen each go 1 mm, and until each was measured after 5 mm; on from there only what looked like at most 6 mm.
        for (const auto &[times, stop] : {std::pair{30.0, 1}, std::pair{6.0, 2}, std::pair{1.2, 0}}) {
            EXPECT_LE(reaches(axis, times, stop)[1], 30.001) << axis << " " << times;
            EXPECT_GT(reaches(axis, times, stop)[1], 0) << axis << " " << times;
            EXPECT_GE(reaches(axis, -times, stop)[0], -30.001) << axis << " " << times;
        }
        // In the room that is asked for there is as much again, also for one that nobody stopped.
        EXPECT_LE(reaches(axis, axis == 2 ? 1.8 : 2.4, 0)[1], axis == 2 ? 45.001 : 60.001);
        EXPECT_GE(reaches(axis, axis == 2 ? -1.2 : -2.4, 0)[0], axis == 2 ? -30.001 : -60.001);
    }
    EXPECT_NE(comments(text).find("more than 6 mm"), std::string::npos);
}

// trace: R-CAM-030.C1
TEST(air_cut, the_heading_tells_the_moves_of_the_file_in_their_order) {
    for (const auto *control : {"hand", "gcode"}) {
        auto machine = small_mill();
        machine.control = control;
        const auto text = file_of(machine);
        const auto words = tried_machine::told(tried_machine::run(text, {}));
        ASSERT_GE(words.size(), 14U);
        EXPECT_EQ(tried_machine::untold(comments(text), words), "") << comments(text);
    }
}

TEST(air_cut, no_spindle_starts_also_where_the_file_of_a_job_would_start_it) {
    auto machine = small_mill();
    machine.control = "gcode";
    machine.dialect.blocks["bit_change"] = "M5\nM6 T{tool_number}\nM0";
    machine.dialect.commands = {"M6"};
    const auto file = read_file(file_of(machine));
    EXPECT_EQ(file.all(), "");
    EXPECT_FALSE(file.commands.contains("M3"));
    EXPECT_FALSE(file.commands.contains("M6"));
    machine.dialect.blocks["start"] += "\nM3 S1000";
    EXPECT_NE(refusal_of(machine), "");
}

// trace: R-CAM-030.C1
TEST(air_cut, a_start_block_that_moves_fast_is_refused) {
    auto machine = small_mill();
    machine.dialect.blocks["start"] += "\nG0 Z{safe_height}";
    EXPECT_NE(refusal_of(machine), "");
}

// trace: R-CAM-030.TC-2, C2, C3
TEST(air_cut, there_is_no_file_while_a_value_that_it_needs_is_missing) {
    auto machine = small_mill();
    machine.travel[2].reset();
    EXPECT_NE(refusal_of(machine).find("travel Z missing"), std::string::npos) << refusal_of(machine);
    machine = small_mill();
    machine.units.clear();
    EXPECT_NE(refusal_of(machine).find("units missing"), std::string::npos) << refusal_of(machine);
    machine = small_mill();
    machine.feed_z.reset();
    EXPECT_NE(refusal_of(machine), "");
    machine = small_mill();
    machine.travel[0] = 40;
    EXPECT_NE(refusal_of(machine).find("60 mm of travel along X"), std::string::npos) << refusal_of(machine);
    machine.travel = {60, 60, 59.9};
    EXPECT_NE(refusal_of(machine).find("along Z"), std::string::npos) << refusal_of(machine);
    machine.travel = {60, 60, 60};
    EXPECT_EQ(refusal_of(machine), "");

    machine = small_mill();
    machine.dialect.blocks["bit_change"].clear();
    expect_the_shapes(read_file(file_of(machine)));
    EXPECT_EQ(cam::short_text(cam::blockers(machine)), "bit-change block missing and 1 more"); // so no job is posted to it
}

// trace: R-CAM-030.TC-3, C4, C7, V1
TEST(air_cut, an_axis_that_runs_the_wrong_way_is_turned_round_and_tested_again) {
    auto machine = small_mill();
    EXPECT_EQ(cam::report_air_cut(machine, good()).outcome, Outcome::refused); // nothing was run
    const auto first = file_of(machine);
    tested(machine);
    auto report = good();
    report.right_way[0] = false;
    const auto result = cam::report_air_cut(machine, report);
    EXPECT_EQ(result.outcome, Outcome::again);
    EXPECT_EQ(result.sentences.front(), "X has been flipped. Run the test again before using this machine.");
    EXPECT_EQ(machine.axes[0].direction, -1);
    EXPECT_EQ(machine.axes[1].direction, 1);
    EXPECT_FALSE(cam::blockers(machine).empty());
    EXPECT_EQ(cam::report_air_cut(machine, good()).outcome, Outcome::refused); // that was the test of the machine before

    const auto second = file_of(machine);
    expect_the_shapes(read_file(second, {-1, 1, 1}));
    const auto counts = [](const std::string &text, const char *arc) { return text.find(arc) != std::string::npos; };
    EXPECT_NE(counts(first, "G2 "), counts(first, "G3 "));
    EXPECT_EQ(counts(first, "G2 "), counts(second, "G3 "));
    EXPECT_EQ(counts(first, "G3 "), counts(second, "G2 "));
    tested(machine);
    EXPECT_EQ(cam::report_air_cut(machine, good()).outcome, Outcome::confirmed);
    EXPECT_TRUE(cam::blockers(machine).empty());
}

// trace: R-CAM-030.C4
TEST(air_cut, a_test_that_was_stopped_needs_no_sizes) {
    auto machine = small_mill();
    tested(machine);
    auto report = good();
    report.width = report.depth = report.height = 0; // nobody could measure
    EXPECT_EQ(cam::report_air_cut(machine, report).outcome, Outcome::refused); // but every axis went the right way
    report.right_way = {std::nullopt, std::nullopt, false}; // it was stopped before X and Y moved
    report.round.reset();
    const auto result = cam::report_air_cut(machine, report);
    EXPECT_EQ(result.outcome, Outcome::again);
    EXPECT_EQ(result.sentences.front(), "Z has been flipped. Run the test again before using this machine.");
    EXPECT_EQ(machine.axes[2].direction, -1);
    EXPECT_EQ(machine.axes[0].direction, 1);
    EXPECT_FALSE(cam::blockers(machine).empty());
}

// trace: R-CAM-030.C6
TEST(air_cut, a_machine_that_went_much_too_far_is_reported_without_sizes_and_nothing_is_scaled) {
    auto machine = small_mill();
    tested(machine);
    const auto result = cam::report_air_cut(machine, {.number = NUMBER, .too_far = true});
    EXPECT_EQ(result.outcome, Outcome::units);
    ASSERT_GE(result.sentences.size(), 2U);
    EXPECT_NE(result.sentences[1].find("steps per millimeter"), std::string::npos) << result.sentences[1];
    for (const auto &axis : machine.axes) {
        EXPECT_EQ(axis.scale, 1);
        EXPECT_EQ(axis.direction, 1);
    }
    EXPECT_FALSE(cam::blockers(machine).empty());
}

// trace: R-CAM-030.C5, C6, C7
TEST(air_cut, z_is_corrected_only_by_more_than_a_ruler_can_miss) {
    const auto reported = [](cam::Machine &machine, double height) {
        tested(machine);
        auto report = good();
        report.height = height;
        return cam::report_air_cut(machine, report);
    };
    auto machine = small_mill();
    EXPECT_EQ(reported(machine, 0).outcome, Outcome::refused); // nobody measured it
    for (const double read : {19.5, 19.6, 20.4, 20.5}) { // half a millimeter is what a ruler may miss on an axis that is right
        machine = small_mill();
        const auto result = reported(machine, read);
        EXPECT_EQ(result.outcome, Outcome::confirmed) << read;
        EXPECT_EQ(machine.axes[2].scale, 1) << read;
        EXPECT_NE(result.sentences.back().find("0.5 mm in 20 mm"), std::string::npos) << result.sentences.back();
        EXPECT_NE(result.sentences.back().find("A cut 20 mm deep can still be 0.5 mm too deep"), std::string::npos) << result.sentences.back();
    }
    machine = small_mill();
    EXPECT_EQ(reported(machine, 19.2).outcome, Outcome::again);
    EXPECT_NEAR(machine.axes[2].scale, 20 / 19.2, 1e-9);
    expect_the_shapes(read_file(file_of(machine), {1, 1, machine.axes[2].scale}));
    machine = small_mill();
    const auto result = reported(machine, 40);
    EXPECT_EQ(result.outcome, Outcome::units);
    EXPECT_EQ(result.sentences.front(), "Z went 40 mm instead of 20 mm. The units are probably wrong.");
    EXPECT_EQ(machine.axes[2].scale, 1);
}

// trace: R-CAM-030.TC-7, C7, C9
TEST(air_cut, only_the_file_that_was_saved_last_can_be_reported) {
    auto machine = small_mill();
    EXPECT_NE(file_of(machine).find("AIR-CUT TEST 4711"), std::string::npos);
    tested(machine);
    auto report = good();
    report.right_way[0] = false;
    for (const auto *other : {"", "4710"}) {
        report.number = other;
        EXPECT_EQ(cam::report_air_cut(machine, report).outcome, Outcome::refused);
        EXPECT_EQ(machine.axes[0].direction, 1);
    }
    report.number = NUMBER;
    EXPECT_EQ(cam::report_air_cut(machine, report).outcome, Outcome::again);
    EXPECT_EQ(cam::report_air_cut(machine, report).outcome, Outcome::refused); // not twice
    EXPECT_EQ(machine.axes[0].direction, -1);
}

// trace: R-CAM-030.TC-7, C7, C10
TEST(air_cut, a_bad_test_takes_a_ready_machine_back_also_the_one_that_comes_with_hackcad) {
    auto machine = shapeoko();
    EXPECT_TRUE(cam::blockers(machine).empty());
    EXPECT_TRUE(cam::untested(machine));
    tested(machine);
    auto report = good();
    report.right_way[1] = false;
    EXPECT_EQ(cam::report_air_cut(machine, report).outcome, Outcome::again);
    EXPECT_FALSE(cam::blockers(machine).empty());
    tested(machine);
    EXPECT_EQ(cam::report_air_cut(machine, good()).outcome, Outcome::confirmed);
    EXPECT_FALSE(cam::untested(machine));
    tested(machine);
    EXPECT_TRUE(cam::blockers(machine).empty()); // a file that nobody ran yet says nothing
    EXPECT_EQ(cam::report_air_cut(machine, {.number = NUMBER, .too_far = true}).outcome, Outcome::units);
    EXPECT_FALSE(cam::blockers(machine).empty());
    EXPECT_TRUE(cam::untested(machine));
}

// trace: R-CAM-030.TC-4, C5, C6, C7
TEST(air_cut, a_small_error_is_scaled_and_a_large_one_goes_back_to_the_units) {
    auto machine = small_mill();
    const auto reported = [&machine](double width, double depth) {
        tested(machine);
        auto report = good();
        report.width = width, report.depth = depth;
        return cam::report_air_cut(machine, report);
    };
    EXPECT_EQ(reported(49, 50).outcome, Outcome::again);
    EXPECT_NEAR(machine.axes[0].scale, 1.0204, 0.00005);
    EXPECT_EQ(machine.axes[1].scale, 1);
    EXPECT_FALSE(cam::blockers(machine).empty());
    expect_the_shapes(read_file(file_of(machine), {machine.axes[0].scale, 1, 1}));

    machine = small_mill();
    for (const double wrong : {1.97, 1270.0}) {
        const auto result = reported(wrong, wrong);
        EXPECT_EQ(result.outcome, Outcome::units) << wrong;
        EXPECT_EQ(machine.axes[0].scale, 1) << wrong;
        EXPECT_FALSE(cam::blockers(machine).empty());
    }
    EXPECT_EQ(reported(1.97, 50).sentences.front(), "The square is 1.97 mm instead of 50 mm. The units are probably wrong.");
    EXPECT_EQ(reported(52.5, 50).outcome, Outcome::again);
    machine = small_mill();
    EXPECT_EQ(reported(52.6, 50).outcome, Outcome::units);
    EXPECT_EQ(reported(49.5, 50.5).outcome, Outcome::confirmed);
    EXPECT_EQ(machine.axes[0].scale, 1);

    machine = small_mill();
    tested(machine);
    auto report = good();
    report.round = false;
    EXPECT_EQ(cam::report_air_cut(machine, report).outcome, Outcome::again);
    EXPECT_EQ(cam::report_air_cut(machine, good()).outcome, Outcome::refused); // all of it has to be right in one test
    for (const double nothing : {0.0, -50.0, std::nan("")})
        EXPECT_EQ(reported(nothing, 50).outcome, Outcome::refused);
}

// trace: R-CAM-030.TC-5, C8
TEST(air_cut, a_change_of_what_it_proves_makes_it_due_again) {
    const auto ready = [] {
        auto machine = small_mill();
        tested(machine);
        EXPECT_EQ(cam::report_air_cut(machine, good()).outcome, Outcome::confirmed);
        EXPECT_TRUE(cam::blockers(machine).empty());
        return machine;
    };
    const auto due = [](const cam::Machine &machine) {
        const auto blocking = cam::blockers(machine);
        return blocking.size() == 1 && blocking.front().name == "air cut";
    };
    auto machine = ready();
    machine.axes[1].direction = -1;
    EXPECT_TRUE(due(machine));
    machine = ready();
    machine.dialect.blocks["start"] = "G90 G94 G17\nG55";
    EXPECT_TRUE(due(machine));
    machine = ready();
    machine.travel[0] = 310;
    EXPECT_TRUE(due(machine));
    machine = ready();
    machine.units = "in";
    EXPECT_TRUE(due(machine));
    machine = ready();
    machine.axes[2].scale = 1.01;
    EXPECT_TRUE(due(machine));
    machine = ready();
    machine.feed_xy = 900;
    machine.file_mode = "bit";
    EXPECT_TRUE(cam::blockers(machine).empty());
}
