// Shells and shells of two layers (R-FEAT-013, R-FEAT-014), through the commands that a member's clicks become.
#include "core/kernel/kernel.h"
#include "core/naming/words.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "pattern_work.h"

namespace {

using pattern_work::number;
using pattern_work::Work;

// A face of the first block by its role: `end` on top, `start` below.
std::string face(const std::string &role) { return Work::face("extrude-1", role); }

// The lengths between neighbouring crossings of a line with a body: of material, of air, of material and so on.
std::vector<double> lengths(const std::vector<double> &crossings) {
    std::vector<double> between;
    for (std::size_t i = 1; i < crossings.size(); ++i)
        between.push_back(crossings[i] - crossings[i - 1]);
    return between;
}

std::string shell(Work &work, const std::string &faces, const std::string &more) {
    return work.command("add_shell", R"({"part":"part-1","body":"extrude-1","faces":[)" + faces + "]," + more + "}");
}

void about(const std::vector<double> &got, const std::vector<double> &wanted, double tolerance) {
    ASSERT_EQ(got.size(), wanted.size());
    for (std::size_t i = 0; i < got.size(); ++i)
        EXPECT_NEAR(got[i], wanted[i], tolerance) << i;
}

// R-FEAT-013 TC-1: a storage bin.
TEST(shell, storage_bin_has_its_wall_everywhere) {
    Work work;
    work.block(0, 0, 83.5, 41.5, "21");
    const auto edge = [](int a, int b) {
        return R"({"feature":"extrude-1","path":"extrude-1/line-)" + std::to_string(a) + "/side+extrude-1/line-" + std::to_string(b) +
               R"(/side"})";
    };
    ASSERT_EQ(work.command("add_fillet", R"({"part":"part-1","groups":[{"letter":"A","edges":[)" + edge(1, 2) + "," + edge(2, 3) +
                                             "," + edge(3, 4) + "," + edge(1, 4) + R"(]}],"sizeA":4})"),
              "ok");
    ASSERT_EQ(shell(work, face("end"), R"("wall":1.2)"), "ok");
    EXPECT_EQ(work.error("extrude-1", "shell-1"), "");
    EXPECT_NEAR(work.measures("extrude-1").volume, 9829.079, 0.05);
    about(lengths(work.along("extrude-1", {41.75, -10, 10}, {0, 1, 0})), {1.2, 39.1, 1.2}, 0.001);
    about(lengths(work.along("extrude-1", {-10, 20.75, 10}, {1, 0, 0})), {1.2, 81.1, 1.2}, 0.001);
    about(lengths(work.along("extrude-1", {41.75, 20.75, 50}, {0, 0, -1})), {1.2}, 0.001);
}

// R-FEAT-013 TC-2: closed, then outside.
TEST(shell, closed_inside_and_open_outside) {
    Work work;
    work.block(0, 0, 40, 30, "20");
    ASSERT_EQ(shell(work, "", R"("wall":2)"), "ok");
    const auto closed = work.measures("extrude-1");
    EXPECT_NEAR(closed.volume, 24000 - 36 * 26 * 16, 0.01);
    EXPECT_EQ(closed.faces, 12); // two closed surfaces, one inside the other
    about(lengths(work.along("extrude-1", {20, 15, 50}, {0, 0, -1})), {2, 16, 2}, 0.001);

    ASSERT_EQ(work.command("edit_shell", R"({"feature":"shell-1","faces":[)" + face("end") + R"(],"side":"outside"})"), "ok");
    about(work.along("extrude-1", {20, -10, 10}, {0, 1, 0}), {8, 10, 40, 42}, 0.001);
    about(work.along("extrude-1", {-10, 15, 10}, {1, 0, 0}), {8, 10, 50, 52}, 0.001);
}

// R-FEAT-013 TC-3: a wall too thick for a tongue.
TEST(shell, too_thick_names_the_thinnest_place_and_a_wall_that_fits) {
    Work work;
    work.block(0, 0, 40, 30, "5");
    work.block(17.5, 0, 5, 30, "10", "top", 5, "extrude-1");
    ASSERT_EQ(shell(work, face("start"), R"("wall":3)"), "ok");
    const auto report = work.step("extrude-1", "shell-1");
    ASSERT_TRUE(report.failure);
    EXPECT_EQ(kernel::name(report.failure->error), std::string("wall_too_thick"));
    const auto &reason = report.failure->reason;
    EXPECT_TRUE(reason.find(naming::words(kernel::Part::face, "extrude-2/line-2/side")) != std::string::npos ||
                reason.find(naming::words(kernel::Part::face, "extrude-2/line-4/side")) != std::string::npos)
        << reason;
    ASSERT_TRUE(report.failure->value);
    const double fits = *report.failure->value;
    EXPECT_GE(fits, 2.3);
    EXPECT_LE(fits, 2.5);
    EXPECT_NE(reason.find(number(fits) + " mm"), std::string::npos) << reason;

    ASSERT_EQ(work.command("edit_shell", R"({"feature":"shell-1","wall":)" + number(fits) + "}"), "ok");
    EXPECT_EQ(work.error("extrude-1", "shell-1"), "");
    EXPECT_TRUE(work.body("extrude-1").up_to_date);
}

// R-FEAT-014 TC-1: a toaster shell of two layers, with ribs and without.
TEST(shell_layers, toaster_has_wall_gap_and_liner) {
    Work work;
    work.block(0, 0, 90, 60, "70");
    ASSERT_EQ(shell(work, face("start"), R"("wall":2,"layers":2,"gap":1.5,"liner":1.2,"ribs":4)"), "ok");
    EXPECT_EQ(work.error("extrude-1", "shell-1"), "");
    const auto front = [&] {
        const auto crossings = work.along("extrude-1", {45, -10, 20}, {0, 1, 0});
        return std::vector<double>(crossings.begin(), crossings.begin() + std::min<std::ptrdiff_t>(4, std::ssize(crossings)));
    };
    about(lengths(front()), {2, 1.5, 1.2}, 0.001);
    EXPECT_EQ(work.measures("extrude-1").solids, 1);

    ASSERT_EQ(work.command("edit_shell", R"({"feature":"shell-1","ribs":0})"), "ok");
    about(lengths(front()), {2, 1.5, 1.2}, 0.001);
    EXPECT_EQ(work.measures("extrude-1").solids, 2);
}

// R-FEAT-014 TC-2: a slot cut through all layers.
TEST(shell_layers, slot_through_all_layers_opens_both_and_not_the_back) {
    Work work;
    work.block(0, 0, 90, 60, "70");
    ASSERT_EQ(shell(work, face("start"), R"("wall":2,"layers":2,"gap":1.5,"liner":1.2,"ribs":4)"), "ok");
    const auto corner = [](double u, double v) { return "[" + number(u) + "," + number(v) + "]"; };
    const auto line = [&](int n, double u0, double v0, double u1, double v1) {
        return R"({"id":"line-)" + std::to_string(n) + R"(","kind":"line","start":)" + corner(u0, v0) + R"(,"end":)" + corner(u1, v1) + "}";
    };
    work.good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"front","offset":0},"entities":[)" +
                                               line(1, 43, 16, 47, 16) + "," + line(2, 47, 16, 47, 54) + "," + line(3, 47, 54, 43, 54) +
                                               "," + line(4, 43, 54, 43, 16) + R"(],"constraints":[]})"));
    ASSERT_EQ(work.command("add_extrude", R"({"part":"part-1","sketch":"sketch-2","regions":["line-1+line-2+line-3+line-4"],)"
                                          R"("distance":1,"operation":"cut","body":"extrude-1","reverse":true,"extent":"layers"})"),
              "ok");
    EXPECT_EQ(work.error("extrude-1", "extrude-2"), "");
    EXPECT_NEAR(work.step("extrude-1", "extrude-2").values["distance"], 4.7, 1e-9);
    for (const double x : {43.5, 46.5})
        for (const double z : {17.0, 35.0, 53.0}) // through the slot: only the back, both layers of it
            about(work.along("extrude-1", {x, -10, z}, {0, 1, 0}), {65.3, 66.5, 68, 70}, 0.001);
    for (const double x : {42.5, 47.5}) // beside it the front is whole
        about(lengths(work.along("extrude-1", {x, -10, 35}, {0, 1, 0})), {2, 1.5, 1.2, 50.6, 1.2, 1.5, 2}, 0.001);
}

// R-FEAT-014 TC-3: no room for the layers.
TEST(shell_layers, no_room_names_the_sum_and_the_width) {
    Work work;
    work.block(0, 0, 9, 40, "30");
    ASSERT_EQ(shell(work, face("start"), R"("wall":2,"layers":2,"gap":1.5,"liner":1.2)"), "ok");
    const auto report = work.step("extrude-1", "shell-1");
    ASSERT_TRUE(report.failure);
    EXPECT_EQ(kernel::name(report.failure->error), std::string("layers_do_not_fit"));
    EXPECT_NE(report.failure->reason.find("4.7 mm per side"), std::string::npos) << report.failure->reason;
    EXPECT_NE(report.failure->reason.find("9 mm"), std::string::npos) << report.failure->reason;
}

// Settings that cannot be used are refused.
TEST(shell, refuses_settings_it_cannot_use) {
    Work work;
    work.block(0, 0, 40, 30, "20");
    EXPECT_NE(shell(work, face("end"), R"("wall":2,"side":"both")"), "ok");
    EXPECT_NE(shell(work, face("end"), R"("wall":2,"layers":3)"), "ok");
    EXPECT_NE(shell(work, face("end"), R"("wall":2,"layers":2,"gap":1.5)"), "ok");
    EXPECT_NE(shell(work, face("end"), R"("wall":2,"layers":2,"gap":1.5,"liner":1.2,"ribs":13)"), "ok");
    EXPECT_NE(work.command("add_shell", R"({"part":"part-1","wall":2})"), "ok"); // no body
}

} // namespace
