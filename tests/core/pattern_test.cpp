// Patterns (R-FEAT-018), through the commands that a member's clicks become.
#include "core/kernel/kernel.h"
#include "core/kernel/motion.h"

#include <cmath>
#include <numbers>
#include <set>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "pattern_work.h"

namespace {

using pattern_work::number;
using pattern_work::Work;

constexpr double PI = std::numbers::pi;
const std::string TOP = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";

// A plate in the corner of the origin, as a block of the extrude.
void plate(Work &work, double width, double depth, double height) {
    work.good(commands::extrude("part-1", width, depth, height));
    ++work.extrudes;
}

std::string hole(Work &work, double x, double y, const std::string &diameter = "6") {
    return work.command("add_hole", R"({"part":"part-1","face":)" + TOP + R"(,"kind":"simple","size":"custom","diameter":)" + diameter +
                                        R"(,"through":true,"positions":[{"x":)" + number(x) + R"(,"y":)" + number(y) + "}]}");
}

// Whether there is a hole through the plate at (x, y).
bool hole_at(const Work &work, double x, double y) { return !work.solid_at("extrude-1", x, y); }

} // namespace

// R-FEAT-018 TC-1: a 42 x 42 x 5 cell repeated by the parameters of a baseplate, merged into one body.
TEST(pattern, a_baseplate_from_a_cell) {
    Work work;
    ASSERT_EQ(work.parameter("plate_x", "3"), "ok");
    ASSERT_EQ(work.parameter("plate_y", "2"), "ok");
    ASSERT_EQ(work.parameter("grid", "42 mm"), "ok");
    plate(work, 42, 42, 5);
    ASSERT_EQ(work.command("add_pattern", R"({"part":"part-1","body":"extrude-1","items":"body","kind":"linear",)"
                                          R"("direction1":[1,0,0],"count1":"plate_x","spacing1":"grid",)"
                                          R"("direction2":[0,1,0],"count2":"plate_y","spacing2":"grid","merge":true})"),
              "ok");
    auto measured = work.measures("extrude-1");
    EXPECT_EQ(measured.solids, 1);
    EXPECT_NEAR(measured.high.x - measured.low.x, 126, 1e-6);
    EXPECT_NEAR(measured.high.y - measured.low.y, 84, 1e-6);

    ASSERT_EQ(work.set_parameter("parameter-1", "4"), "ok");
    measured = work.measures("extrude-1");
    EXPECT_EQ(measured.solids, 1);
    EXPECT_NEAR(measured.high.x - measured.low.x, 168, 1e-6);
    EXPECT_NEAR(measured.high.y - measured.low.y, 84, 1e-6);

    ASSERT_EQ(work.command("edit_pattern", R"({"feature":"pattern-1","spacing1":50,"spacing2":50})"), "ok");
    measured = work.measures("extrude-1");
    EXPECT_EQ(measured.solids, 8) << "cells that do not touch stay separate bodies";
    EXPECT_EQ(work.step("extrude-1", "pattern-1").check, "These bodies do not touch, so they stay separate.");
}

// R-FEAT-018 TC-2: dividers fitted evenly into the inside of a bin, 81.1 mm wide, each 1.2 mm thick.
TEST(pattern, fit_evenly) {
    Work work;
    ASSERT_EQ(work.parameter("dividers", "1"), "ok");
    plate(work, 81.1, 40, 2);
    const auto divider = work.block(10, 0, 1.2, 40, "20", "top", 2, "extrude-1");
    ASSERT_EQ(work.command("add_pattern", R"({"part":"part-1","body":"extrude-1","items":"steps","steps":[")" + divider +
                                              R"("],"kind":"linear","direction1":[1,0,0],"count1":"dividers","fit1":true,)"
                                              R"("from1":0,"length1":81.1})"),
              "ok");
    // The walls of the dividers along a line through the middle of the bin, from x = -1.
    const auto walls = [&] { return work.along("extrude-1", {-1, 20, 10}, {1, 0, 0}); };
    auto found = walls();
    ASSERT_EQ(found.size(), 2u);
    EXPECT_NEAR(found[0] - 1, 39.95, 1e-6) << "two compartments of 39.95";
    EXPECT_NEAR(found[1] - found[0], 1.2, 1e-6);

    ASSERT_EQ(work.set_parameter("parameter-1", "2"), "ok");
    found = walls();
    ASSERT_EQ(found.size(), 4u);
    EXPECT_NEAR(found[0] - 1, 26.233, 1e-3) << "three compartments of 26.233";
    EXPECT_NEAR(found[2] - found[1], 26.233, 1e-3);
    EXPECT_NEAR(81.1 - (found[3] - 1), 26.233, 1e-3);

    ASSERT_EQ(work.set_parameter("parameter-1", "0"), "ok");
    EXPECT_TRUE(walls().empty()) << "one compartment of 81.1, without the divider that was drawn";
    EXPECT_TRUE(work.body("extrude-1").up_to_date);
    EXPECT_FALSE(work.step("extrude-1", "pattern-1").failure);
}

// R-FEAT-018 TC-3: a hole 69.85 mm from an axis, around it and along a path.
TEST(pattern, around_an_axis_and_along_a_path) {
    const auto around = [](Work &work, const std::string &angle) {
        plate(work, 200, 200, 10);
        EXPECT_EQ(hole(work, 169.85, 100), "ok");
        EXPECT_EQ(work.command("add_pattern", R"({"part":"part-1","items":"steps","steps":["hole-1"],"kind":"circular",)"
                                              R"("axis":{"origin":[100,100,0],"direction":[0,0,1]},"count":4,"angle":)" + angle + "}"),
                  "ok");
    };
    const auto at = [](const Work &work, double degrees) {
        const double a = degrees * PI / 180;
        return hole_at(work, 100 + 69.85 * std::cos(a), 100 + 69.85 * std::sin(a));
    };
    {
        Work work;
        around(work, "360");
        for (const double degrees : {0, 90, 180, 270})
            EXPECT_TRUE(at(work, degrees)) << degrees;
        EXPECT_FALSE(at(work, 45));
    }
    {
        Work work;
        around(work, "90");
        for (const double degrees : {0, 30, 60, 90})
            EXPECT_TRUE(at(work, degrees)) << degrees;
        EXPECT_FALSE(at(work, 180));
    }
    {
        Work work;
        plate(work, 200, 200, 10);
        ASSERT_EQ(hole(work, 30, 50), "ok");
        ASSERT_EQ(work.command("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":10},"entities":[)"
                                             R"({"id":"line-1","kind":"line","start":[20,150],"end":[120,150]}],"constraints":[]})"),
                  "ok");
        ASSERT_EQ(work.command("add_pattern", R"({"part":"part-1","items":"steps","steps":["hole-1"],"kind":"path",)"
                                              R"("path":{"sketch":"sketch-1","curves":["line-1"]},"count":5})"),
                  "ok");
        for (const double x : {30, 55, 80, 105, 130})
            EXPECT_TRUE(hole_at(work, x, 50)) << "25 mm apart: " << x;
        EXPECT_FALSE(hole_at(work, 42.5, 50));
    }
}

// R-FEAT-018 TC-4: a copy that misses the body, one switched off, and counts that are not whole numbers from 0 to 1000.
TEST(pattern, copies_that_miss_or_are_skipped) {
    Work work;
    plate(work, 100, 30, 5);
    ASSERT_EQ(hole(work, 10, 15), "ok");
    ASSERT_EQ(work.command("add_pattern", R"({"part":"part-1","items":"steps","steps":["hole-1"],"kind":"linear",)"
                                          R"("direction1":[1,0,0],"count1":6,"spacing1":20})"),
              "ok");
    for (const double x : {10, 30, 50, 70, 90})
        EXPECT_TRUE(hole_at(work, x, 15)) << x;
    const auto report = work.step("extrude-1", "pattern-1");
    EXPECT_EQ(report.state, eval::State::check) << "built, with something to look at";
    EXPECT_EQ(report.check, "1 copy does not touch the part.");

    ASSERT_EQ(work.command("edit_pattern", R"({"feature":"pattern-1","skip":["3"]})"), "ok");
    for (const double x : {10, 30, 70, 90})
        EXPECT_TRUE(hole_at(work, x, 15)) << "the others stay in place: " << x;
    EXPECT_FALSE(hole_at(work, 50, 15)) << "copy 3 is switched off";

    for (const char *count : {"2.5", "-1", "1001"}) {
        ASSERT_EQ(work.command("edit_pattern", std::string(R"({"feature":"pattern-1","count1":)") + count + "}"), "ok");
        EXPECT_EQ(work.error("extrude-1", "pattern-1"), "bad_count") << count;
    }
}

// R-FEAT-018 TC-5: the copies follow a change of the original.
TEST(pattern, copies_follow_the_original) {
    Work work;
    plate(work, 200, 200, 10);
    ASSERT_EQ(hole(work, 169.85, 100), "ok");
    ASSERT_EQ(work.command("add_pattern", R"({"part":"part-1","items":"steps","steps":["hole-1"],"kind":"circular",)"
                                          R"("axis":{"origin":[100,100,0],"direction":[0,0,1]},"count":4})"),
              "ok");
    const double before = work.measures("extrude-1").volume;
    ASSERT_EQ(work.command("edit_hole", R"({"feature":"hole-1","diameter":7})"), "ok");
    const double area = PI * (3.5 * 3.5 - 3 * 3);
    EXPECT_NEAR(before - work.measures("extrude-1").volume, 4 * area * 10, 1e-6) << "all four are 7 across";
    EXPECT_TRUE(hole_at(work, 100, 100 + 69.85 + 3.2)) << "the copy at 90 degrees too";
}

// C1, C3: a count of 1 is only the original; of a body, 0 leaves nothing but is no error.
TEST(pattern, counts_of_one_and_zero) {
    Work work;
    plate(work, 42, 42, 5);
    ASSERT_EQ(work.command("add_pattern", R"({"part":"part-1","items":"body","kind":"linear","direction1":[1,0,0],)"
                                          R"("count1":1,"spacing1":50})"),
              "ok");
    EXPECT_NEAR(work.measures("extrude-1").volume, 42 * 42 * 5, 1e-6);
    ASSERT_EQ(work.command("edit_pattern", R"({"feature":"pattern-1","count1":0})"), "ok");
    const auto made = work.body("extrude-1");
    EXPECT_TRUE(made.up_to_date) << made.failed;
    ASSERT_TRUE(made.solid);
    EXPECT_EQ(kernel::solid_count(made.solid->shape), 0u);
}

// The faces of the copies are named by the step, the copy and their name before (naming.md).
TEST(pattern, names_of_the_copies) {
    Work work;
    plate(work, 100, 30, 5);
    ASSERT_EQ(hole(work, 10, 15), "ok");
    ASSERT_EQ(work.command("add_pattern", R"({"part":"part-1","items":"steps","steps":["hole-1"],"kind":"linear",)"
                                          R"("direction1":[1,0,0],"count1":3,"spacing1":20})"),
              "ok");
    const auto made = work.body("extrude-1");
    ASSERT_TRUE(made.solid);
    std::set<std::string> copies;
    for (const auto &names : made.solid->faces)
        for (const auto &name : names)
            if (name.starts_with("pattern-1/") && name.ends_with("/bore"))
                copies.insert(name.substr(0, name.find("/hole-1/")));
    EXPECT_EQ(copies, (std::set<std::string>{"pattern-1/2", "pattern-1/3"})) << "the original keeps its own names";
    EXPECT_FALSE(made.solid->faces.empty());
}
