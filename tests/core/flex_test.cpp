// Snap fits, living hinges and zigzag springs (R-FEAT-030 to R-FEAT-032), through the commands that a member's clicks become.
#include "core/eval/evaluator.h"
#include "core/features/fits.h"
#include "core/kernel/kernel.h"
#include "core/kernel/measure.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "pattern_work.h"

namespace {

using pattern_work::number;
using pattern_work::Work;

// A printer with a slip fit of 0.2 mm, a print-in-place gap of 0.4 mm and a nozzle of 0.4 mm.
void printer(Work &work) {
    ASSERT_EQ(work.command("set_printer", R"({"printer":{"id":"P1","name":"P1","values":{"slip":0.2,"hinge":0.4,"nozzle":0.4}}})"), "ok");
}

// The number, from 1, of the face of a body that has this name; 0 when none has.
std::uint32_t face_named(const eval::BodyReport &body, const std::string &name) {
    if (!body.solid)
        return 0;
    for (std::size_t i = 0; i < body.solid->faces.size(); ++i)
        if (std::find(body.solid->faces[i].begin(), body.solid->faces[i].end(), name) != body.solid->faces[i].end())
            return static_cast<std::uint32_t>(i + 1);
    return 0;
}

// The size of a named face of a body.
std::optional<kernel::Size> size_of(const eval::BodyReport &body, const std::string &name) {
    const auto face = face_named(body, name);
    if (face == 0)
        return std::nullopt;
    const auto size = kernel::size_of(body.solid->shape, kernel::Part::face, face);
    return size ? std::optional<kernel::Size>(*size) : std::nullopt;
}

// Where a line is in material, as pieces [in, out] of distances from its start.
std::vector<std::pair<double, double>> pieces(const std::vector<double> &crossings) {
    std::vector<std::pair<double, double>> all;
    for (std::size_t i = 0; i + 1 < crossings.size(); i += 2)
        all.emplace_back(crossings[i], crossings[i + 1]);
    return all;
}

// The smallest space along one line between the material of two bodies; infinite when one has none on it.
double smallest_space(const Work &work, const std::string &a, const std::string &b, const kernel::Vec3 &from, const kernel::Vec3 &way) {
    double smallest = std::numeric_limits<double>::infinity();
    const auto of_b = pieces(work.along(b, from, way));
    for (const auto &[in_a, out_a] : pieces(work.along(a, from, way)))
        for (const auto &[in_b, out_b] : of_b)
            smallest = std::min({smallest, std::abs(in_b - out_a), std::abs(in_a - out_b)});
    return smallest;
}

// No step of a body failed.
void built(const Work &work, const std::string &body) {
    for (const auto &step : work.body(body).steps)
        ASSERT_FALSE(step.failure) << body << " " << step.id << " " << step.failure->reason;
}

// A box open at the top, `length` along y (a parameter), 40 wide along x and `height` high, with walls of 2 mm, and a lid
// of 2 mm on it: the box is extrude-1, the lid extrude-2.
void box_and_lid(Work &work, double height) {
    ASSERT_EQ(work.parameter("length", "60"), "ok");
    work.block(0, 0, 40, height, "\"length\"", "front");
    ASSERT_EQ(work.command("add_shell", R"({"part":"part-1","body":"extrude-1","faces":[{"feature":"extrude-1","path":"extrude-1/line-3/side"}],"wall":2})"),
              "ok");
    work.block(0, height, 40, 2, "\"length\"", "front");
}

// Hooks and catches are opposite each other: their holding faces at the same place along the edge and at the same height,
// on the same wall. Gives how many there are.
int opposite(const Work &work, double clearance) {
    const auto lid = work.body("extrude-2"), box = work.body("extrude-1");
    int count = 0;
    for (int k = 1; k <= 12; ++k) {
        const auto hook = size_of(lid, "snap_fit-1/(hook" + std::to_string(k) + ")/hold");
        const auto catch_ = size_of(box, "snap_fit-1/(catch" + std::to_string(k) + ")/hold");
        if (!hook) {
            EXPECT_FALSE(catch_) << k;
            break;
        }
        ++count;
        EXPECT_TRUE(catch_) << k;
        if (!catch_)
            continue;
        EXPECT_NEAR(hook->at.y, catch_->at.y, 0.01) << k; // along the edge
        EXPECT_NEAR(hook->at.z, catch_->at.z, 0.01) << k; // the holding faces touch
        EXPECT_LE(std::abs(hook->at.x - catch_->at.x), clearance + 0.01) << k; // on the same wall
    }
    return count;
}

// Lid and box do not overlap, and the gaps beside each hook are the clearance (C2).
void gaps_of_hooks(const Work &work, double clearance) {
    const auto lid = work.body("extrude-2"), box = work.body("extrude-1");
    ASSERT_TRUE(lid.solid && box.solid);
    const auto apart = kernel::measure(lid.solid->shape), alone = kernel::measure(box.solid->shape);
    const auto both = kernel::combine(kernel::Boolean::join, lid.solid->shape, box.solid->shape);
    ASSERT_TRUE(apart && alone && both);
    const auto joined = kernel::measure(*both);
    ASSERT_TRUE(joined);
    EXPECT_NEAR(joined->volume, apart->volume + alone->volume, 1e-3); // nothing of one is inside the other
    for (int k = 1; k <= 12; ++k) {
        const auto hold = size_of(lid, "snap_fit-1/(hook" + std::to_string(k) + ")/hold");
        if (!hold)
            break;
        const double x = hold->at.x, y = hold->at.y, z = hold->at.z, inward = x < 20 ? 1 : -1;
        // Across the arm, above the barb: arm to wall.
        EXPECT_NEAR(smallest_space(work, "extrude-1", "extrude-2", {x - inward * 30, y, z + 2}, {inward, 0, 0}), clearance, 0.005) << k;
        // Across the barb: barb to the back of the catch.
        EXPECT_NEAR(smallest_space(work, "extrude-1", "extrude-2", {x - inward * 30, y, z - 0.2}, {inward, 0, 0}), clearance, 0.005) << k;
        // Along the edge through the barb: its sides to those of the catch.
        EXPECT_NEAR(smallest_space(work, "extrude-1", "extrude-2", {x - inward * 0.3, y - 100, z - 0.2}, {0, 1, 0}), clearance, 0.005) << k;
    }
}

// R-FEAT-030 TC-1: a box and lid get snap fits; more of them, and a longer box, keep hooks and catches opposite.
TEST(snap_fit, box_and_lid_keep_hooks_opposite_their_catches) {
    Work work;
    printer(work);
    box_and_lid(work, 20);
    ASSERT_EQ(work.command("add_snap_fit", R"({"part":"part-1","hook":"extrude-2","catch":"extrude-1"})"), "ok");
    built(work, "extrude-1");
    built(work, "extrude-2");
    EXPECT_EQ(opposite(work, 0.2), 2);
    gaps_of_hooks(work, 0.2);

    ASSERT_EQ(work.command("edit_snap_fit", R"({"feature":"snap_fit-1","number":4})"), "ok");
    built(work, "extrude-2");
    EXPECT_EQ(opposite(work, 0.2), 4);
    gaps_of_hooks(work, 0.2);

    ASSERT_EQ(work.set_parameter("parameter-1", "80"), "ok"); // the box, and its lid with it
    built(work, "extrude-1");
    built(work, "extrude-2");
    EXPECT_NEAR(work.measures("extrude-1").high.y - work.measures("extrude-1").low.y, 80, 1e-6);
    EXPECT_EQ(opposite(work, 0.2), 4);
    gaps_of_hooks(work, 0.2);
}

// The length of the hook: from the lid down to its holding face.
double hook_length(const Work &work, double top) {
    const auto hold = size_of(work.body("extrude-2"), "snap_fit-1/(hook1)/hold");
    EXPECT_TRUE(hold);
    return hold ? top - hold->at.z : 0;
}

// R-FEAT-030 TC-2: the length keeps the strain at 2%; a box too low is refused with an overlap that builds there.
TEST(snap_fit, length_keeps_the_strain_and_a_low_box_names_an_overlap_that_fits) {
    const std::string thick = R"({"part":"part-1","hook":"extrude-2","catch":"extrude-1","thickness":1.6,"overlap":0.8})";
    {
        Work work;
        printer(work);
        box_and_lid(work, 30);
        ASSERT_EQ(work.command("add_snap_fit", thick), "ok");
        built(work, "extrude-2");
        const double length = hook_length(work, 30);
        EXPECT_GE(length, 9.80 - 1e-9);
        EXPECT_LE(1.5 * 1.6 * 0.8 / (length * length), 0.02 + 1e-9);
    }
    Work work;
    printer(work);
    box_and_lid(work, 8);
    ASSERT_EQ(work.command("add_snap_fit", thick), "ok");
    // The catches fail on the box, and the hooks on the lid wait for them.
    const auto refused = work.step("extrude-1", "snap_fit-1");
    EXPECT_FALSE(work.step("extrude-2", "snap_fit-1").waits_for.empty());
    ASSERT_TRUE(refused.failure);
    ASSERT_TRUE(refused.failure->value);
    const double fits = *refused.failure->value;
    EXPECT_GT(fits, 0);
    EXPECT_LT(fits, 0.8);
    EXPECT_NE(refused.failure->reason.find(features::number_text(fits)), std::string::npos) << refused.failure->reason;
    ASSERT_EQ(work.command("edit_snap_fit", R"({"feature":"snap_fit-1","overlap":)" + number(fits) + "}"), "ok");
    built(work, "extrude-1");
    built(work, "extrude-2");
    EXPECT_EQ(opposite(work, 0.2), 2);
}

// Two shells 60 x 40 x 20 on the bed with walls of 2 mm, 2 mm apart along y: extrude-1 and extrude-2.
void two_shells(Work &work) {
    work.block(0, 0, 60, 40, "20");
    work.block(0, 42, 60, 40, "20");
    for (const std::string body : {"extrude-1", "extrude-2"})
        ASSERT_EQ(work.command("add_shell", R"({"part":"part-1","body":")" + body + R"(","faces":[)" + Work::face(body, "end") + R"(],"wall":2})"),
                  "ok");
}

// R-FEAT-031 TC-1: two shells joined by a hinge of 0.5 mm.
TEST(living_hinge, joins_two_shells_by_a_strip_on_the_bed) {
    Work work;
    printer(work);
    two_shells(work);
    ASSERT_EQ(work.command("add_living_hinge", R"({"part":"part-1","first":"extrude-1","second":"extrude-2","thickness":0.5})"), "ok");
    built(work, "extrude-1");
    const auto measured = work.measures("extrude-1");
    EXPECT_EQ(measured.solids, 1);
    EXPECT_NEAR(measured.high.y - measured.low.y, 82, 1e-6);
    EXPECT_EQ(work.body("extrude-2").merged_into, "extrude-1"); // it became part of the first
    // Down through the middle of the gap: the strip, 0.5 mm thick, on the bed.
    const auto down = work.along("extrude-1", {30, 41, 100}, {0, 0, -1});
    ASSERT_EQ(down.size(), 2u);
    EXPECT_NEAR(100 - down[0], 0.5, 1e-6);
    EXPECT_NEAR(100 - down[1], 0, 1e-6);
    // Along the gap: 60 mm long.
    const auto along = work.along("extrude-1", {-10, 41, 0.25}, {1, 0, 0});
    ASSERT_EQ(along.size(), 2u);
    EXPECT_NEAR(along[1] - along[0], 60, 1e-6);
    // Rounded into both walls with the thickness as radius.
    for (const char *root : {"living_hinge-1/(strip)/root1", "living_hinge-1/(strip)/root2"}) {
        const auto round = size_of(work.body("extrude-1"), root);
        ASSERT_TRUE(round) << root;
        ASSERT_TRUE(round->radius) << root;
        EXPECT_NEAR(*round->radius, 0.5, 1e-6) << root;
    }
}

// R-FEAT-031 TC-2: too thin for the nozzle; too narrow a gap to fold.
TEST(living_hinge, refuses_a_strip_too_thin_and_a_gap_too_narrow) {
    Work work;
    printer(work);
    two_shells(work);
    ASSERT_EQ(work.command("add_living_hinge", R"({"part":"part-1","first":"extrude-1","second":"extrude-2","thickness":0.3})"), "ok");
    auto refused = work.step("extrude-1", "living_hinge-1");
    ASSERT_TRUE(refused.failure);
    EXPECT_EQ(refused.failure->reason, "Thinnest this printer can make is 0.4 mm.");
    ASSERT_TRUE(refused.failure->value);
    EXPECT_NEAR(*refused.failure->value, 0.4, 1e-9);

    ASSERT_EQ(work.command("edit_living_hinge", R"({"feature":"living_hinge-1","thickness":0.8})"), "ok");
    refused = work.step("extrude-1", "living_hinge-1");
    ASSERT_TRUE(refused.failure);
    EXPECT_NE(refused.failure->reason.find("2.56 mm"), std::string::npos) << refused.failure->reason;
    ASSERT_TRUE(refused.failure->value);
    EXPECT_NEAR(*refused.failure->value, 2.56, 1e-9);
}

// The toaster's liner: a floor of 40 x 20 x 5 with walls of 5 mm at both ends, 60 high (extrude-1), and a lever 0.4 mm
// from the walls whose bottom is `room` above the floor (extrude-4).
void liner_and_lever(Work &work, double room) {
    work.block(0, 0, 40, 20, "5");
    work.block(0, 0, 5, 20, "60", "top", 5, "extrude-1");
    work.block(35, 0, 5, 20, "60", "top", 5, "extrude-1");
    work.block(5.4, 0, 29.2, 20, "5", "top", 5 + room);
}

const std::string SPRING = R"({"part":"part-1","moving":"extrude-4","fixed":"extrude-1","turns":4,"travel":30,"clearance":0.4,"thickness":0.8})";

// R-FEAT-032 TC-1: a lever spring of 4 turns for 30 mm of travel.
TEST(spring, joins_lever_and_liner_with_room_for_the_travel) {
    Work work;
    printer(work);
    liner_and_lever(work, 45);
    ASSERT_EQ(work.command("add_spring", SPRING), "ok");
    built(work, "extrude-1");
    EXPECT_EQ(work.measures("extrude-1").solids, 1);
    EXPECT_EQ(work.body("extrude-4").merged_into, "extrude-1");
    // Down through the middle: lever with the first bar, six bars, the last bar with the floor.
    const auto down = pieces(work.along("extrude-1", {20, 10, 100}, {0, 0, -1}));
    ASSERT_EQ(down.size(), 8u); // 2 x 4 turns
    const double top = 100 - down.front().second + 0.8, bottom = 100 - down.back().first - 0.8;
    EXPECT_GE(top - bottom, 39.2 - 1e-9); // free length
    for (std::size_t i = 1; i + 1 < down.size(); ++i)
        EXPECT_NEAR(down[i].second - down[i].first, 0.8, 1e-6) << i;
    // Across the third bar: 0.4 mm to each wall.
    const double bar = 100 - (down[2].first + down[2].second) / 2;
    const auto across = work.along("extrude-1", {-10, 10, bar}, {1, 0, 0});
    ASSERT_EQ(across.size(), 6u);
    EXPECT_NEAR(across[2] - across[1], 0.4, 0.01);
    EXPECT_NEAR(across[4] - across[3], 0.4, 0.01);
}

// R-FEAT-032 TC-2: 27.2 mm of room is 12 mm too little.
TEST(spring, names_the_missing_room) {
    Work work;
    printer(work);
    liner_and_lever(work, 27.2);
    ASSERT_EQ(work.command("add_spring", SPRING), "ok");
    const auto refused = work.step("extrude-1", "spring-1");
    ASSERT_TRUE(refused.failure);
    EXPECT_EQ(refused.failure->reason, "The spring needs 12 mm more room for this travel.");
    ASSERT_TRUE(refused.failure->value);
    EXPECT_NEAR(*refused.failure->value, 12, 1e-6);
}

// Shown compressed, the lever is the travel further and the gaps between bars stay open (R-FEAT-032 C6).
TEST(spring, compressed_moves_the_lever_by_the_travel) {
    Work work;
    printer(work);
    liner_and_lever(work, 45);
    ASSERT_EQ(work.command("add_spring", SPRING), "ok");
    const auto top = [&] {
        const auto down = work.along("extrude-1", {20, 10, 100}, {0, 0, -1});
        return down.empty() ? 0.0 : 100 - down.front();
    };
    const double released = top();
    ASSERT_EQ(work.command("edit_spring", R"({"feature":"spring-1","shown":"compressed"})"), "ok");
    built(work, "extrude-1");
    EXPECT_NEAR(released - top(), 30, 1e-6);
    const auto down = pieces(work.along("extrude-1", {20, 10, 100}, {0, 0, -1}));
    ASSERT_EQ(down.size(), 8u);
    for (std::size_t i = 1; i < down.size(); ++i)
        EXPECT_GE(down[i].first - down[i - 1].second, 0.4 - 1e-6) << i;
}

} // namespace
