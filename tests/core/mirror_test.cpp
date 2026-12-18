// Mirrors (R-FEAT-019), the idler end of a motor mount (R-FEAT-020) and bodies combined (R-FEAT-035), through the commands
// that a member's clicks become.
#include "core/eval/model_patterns.h"
#include "core/kernel/kernel.h"
#include "core/kernel/motion.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "pattern_work.h"

namespace {

using pattern_work::number;
using pattern_work::Work;

std::string hole(Work &work, const std::string &extrude, double x, double y, double diameter) {
    return work.command("add_hole", R"({"part":"part-1","face":)" + Work::face(extrude) + R"(,"kind":"simple","size":"custom","diameter":)" +
                                        number(diameter) + R"(,"through":true,"positions":[{"x":)" + number(x) + R"(,"y":)" + number(y) +
                                        "}]}");
}

std::vector<kernel::Bore> bores_of(const Work &work, const std::string &id) {
    const auto made = work.body(id);
    if (!made.solid)
        return {};
    const auto found = kernel::bores(made.solid->shape);
    EXPECT_TRUE(found);
    return found ? *found : std::vector<kernel::Bore>{};
}

// A rail along X of `rail_len`, 20 x 20, and an end plate 40 x 40 x 5 at its start, a body of its own, centred where the
// origin is seen on it: a hole at (0, 0) of its face is in its middle and misses the rail.
void rail_and_plate(Work &work) {
    ASSERT_EQ(work.parameter("rail_len", "600 mm"), "ok");
    work.block(10, -20, 10, 10, "\"rail_len\"", "right"); // extrude-1
    work.block(-20, -20, 40, 40, "5", "right", -5);       // extrude-2, from x = -5 to 0
}

double thickness(const kernel::Measures &measured) { return measured.high.x - measured.low.x; }

} // namespace

// R-FEAT-019 TC-1: an end plate mirrored about the middle of the rail sits at the other end, and follows the rail and the
// plate.
TEST(mirror, follows_the_rail_and_the_plate) {
    Work work;
    rail_and_plate(work);
    ASSERT_EQ(work.command("add_mirror", R"({"part":"part-1","body":"extrude-2","midPlane":{"body":"extrude-1","axis":"x"}})"), "ok");
    auto copy = work.measures("mirror-1");
    EXPECT_NEAR(copy.low.x, 600, 1e-6);
    EXPECT_NEAR(copy.high.x, 605, 1e-6);
    EXPECT_NEAR(copy.volume, work.measures("extrude-2").volume, 1e-6);

    ASSERT_EQ(work.set_parameter("parameter-1", "800 mm"), "ok");
    copy = work.measures("mirror-1");
    EXPECT_NEAR(copy.low.x, 800, 1e-6) << "the middle of the rail is found again";

    ASSERT_EQ(hole(work, "extrude-2", 0, 0, 6), "ok");
    const double with_hole = work.measures("extrude-2").volume;
    EXPECT_LT(with_hole, 40 * 40 * 5 - 100);
    EXPECT_NEAR(work.measures("mirror-1").volume, with_hole, 1e-6);
    ASSERT_EQ(work.command("edit_hole", R"({"feature":"hole-1","diameter":10})"), "ok");
    const double larger = work.measures("extrude-2").volume;
    EXPECT_LT(larger, with_hole);
    EXPECT_NEAR(work.measures("mirror-1").volume, larger, 1e-6) << "it follows the larger hole";
}

// R-FEAT-019 TC-2: unlinked, the copy keeps its shape; two undos link it again.
TEST(mirror, unlinked_keeps_its_shape) {
    Work work;
    rail_and_plate(work);
    ASSERT_EQ(work.command("add_mirror", R"({"part":"part-1","body":"extrude-2","midPlane":{"body":"extrude-1","axis":"x"}})"), "ok");
    ASSERT_EQ(work.command("edit_mirror", R"({"feature":"mirror-1","keepLinked":false})"), "ok");
    ASSERT_EQ(work.command("edit_extrude", R"({"feature":"extrude-2","distance":7})"), "ok");
    EXPECT_NEAR(thickness(work.measures("extrude-2")), 7, 1e-6);
    EXPECT_NEAR(thickness(work.measures("mirror-1")), 5, 1e-6) << "the copy is a body of its own";

    ASSERT_TRUE(work.document.undo());
    ASSERT_TRUE(work.document.undo());
    ASSERT_EQ(work.command("edit_extrude", R"({"feature":"extrude-2","distance":7})"), "ok");
    EXPECT_NEAR(thickness(work.measures("mirror-1")), 7, 1e-6) << "linked again, it follows";
}

// R-FEAT-019 C1: a mirror of what steps did, about a plane of the project, onto their body.
TEST(mirror, of_steps_about_a_plane) {
    Work work;
    work.good(commands::extrude("part-1", 100, 30, 5));
    ++work.extrudes;
    ASSERT_EQ(hole(work, "extrude-1", 20, 15, 6), "ok");
    ASSERT_EQ(work.command("add_mirror", R"({"part":"part-1","items":"steps","steps":["hole-1"],"plane":{"plane":"right","offset":50}})"),
              "ok");
    EXPECT_FALSE(work.solid_at("extrude-1", 80, 15)) << "the copy of the hole is at x = 80";
    EXPECT_TRUE(work.solid_at("extrude-1", 50, 15));
    EXPECT_EQ(bores_of(work, "extrude-1").size(), 2u);
}

// R-FEAT-020 TC-1: a NEMA 17 plate mirrored about the middle of the rail and made an idler end; then the plate is made thicker.
TEST(idler_end, from_a_mirrored_motor_mount) {
    Work work;
    work.block(0, -10, 600, 20, "20");          // extrude-1, the rail
    work.block(-50, -21, 42, 42, "5");          // extrude-2, the motor plate, centred at (-29, 0)
    ASSERT_EQ(hole(work, "extrude-2", -29, 0, 22), "ok");
    for (const double x : {-29 - 15.5, -29 + 15.5})
        for (const double y : {-15.5, 15.5})
            ASSERT_EQ(hole(work, "extrude-2", x, y, 3.4), "ok");
    ASSERT_EQ(bores_of(work, "extrude-2").size(), 5u);
    ASSERT_EQ(work.command("add_mirror", R"({"part":"part-1","body":"extrude-2","midPlane":{"body":"extrude-1","axis":"x"}})"), "ok");
    ASSERT_EQ(work.command("add_idler_end", R"({"part":"part-1","mirror":"mirror-1"})"), "ok");
    ASSERT_EQ(work.command("edit_extrude", R"({"feature":"extrude-2","distance":6})"), "ok");

    const auto copy = work.measures("mirror-1");
    EXPECT_NEAR(copy.high.z - copy.low.z, 6, 1e-6) << "the copy follows the plate";
    EXPECT_NEAR(work.measures("extrude-2").high.z, 6, 1e-6);
    EXPECT_EQ(bores_of(work, "extrude-2").size(), 5u) << "the original keeps its holes";
    const auto made = work.body("mirror-1");
    ASSERT_TRUE(made.solid);
    EXPECT_FALSE(*eval::model_patterns::motor_footprint(made.solid->shape)) << "no motor holes on the copy";
    for (const auto &bore : bores_of(work, "mirror-1"))
        EXPECT_FALSE(std::abs(bore.diameter - 22) < 1 || std::abs(bore.diameter - 3.4) < 0.5) << bore.diameter;

    // The slot: 10 mm between the centres of its ends and 5.5 wide, along X, where the bore was (x = 629).
    const auto along = work.along("mirror-1", {600, 0, 3}, {1, 0, 0});
    ASSERT_EQ(along.size(), 4u);
    EXPECT_NEAR(along[2] - along[1], 15.5, 1e-6);
    EXPECT_NEAR((along[1] + along[2]) / 2, 29, 1e-6);
    const auto across = work.along("mirror-1", {629, -30, 3}, {0, 1, 0});
    ASSERT_EQ(across.size(), 4u);
    EXPECT_NEAR(across[2] - across[1], 5.5, 1e-6);
}

// R-FEAT-020 C3: offered only on a mirrored copy with a motor footprint.
TEST(idler_end, refused_without_a_motor_footprint) {
    Work work;
    rail_and_plate(work);
    ASSERT_EQ(work.command("add_mirror", R"({"part":"part-1","body":"extrude-2","midPlane":{"body":"extrude-1","axis":"x"}})"), "ok");
    ASSERT_EQ(work.command("add_idler_end", R"({"part":"part-1","mirror":"mirror-1"})"), "ok");
    EXPECT_EQ(work.error("mirror-1", "idler_end-1"), "lost_reference");
    EXPECT_NE(work.command("add_idler_end", R"({"part":"part-1","mirror":"extrude-2"})"), "ok") << "not a mirror";
}

// R-FEAT-035 TC-1: two 20 mm blocks, B 10 mm along X, joined, cut and intersected.
TEST(combine, join_cut_and_intersect) {
    for (const auto &[operation, volume] : {std::pair{"join", 12000.0}, std::pair{"cut", 4000.0}, std::pair{"intersect", 4000.0}}) {
        Work work;
        work.block(0, 0, 20, 20, "20");
        work.block(10, 0, 20, 20, "20");
        ASSERT_EQ(work.command("add_combine", R"({"part":"part-1","body":"extrude-1","others":["extrude-2"],"operation":")" +
                                                  std::string(operation) + "\"}"),
                  "ok");
        EXPECT_NEAR(work.measures("extrude-1").volume, volume, 1e-6) << operation;
        const auto all = work.all();
        const auto *other = all.body("extrude-2");
        ASSERT_NE(other, nullptr);
        EXPECT_EQ(other->merged_into, "extrude-1") << "B is taken in, unless kept (C3)";
    }
    Work kept;
    kept.block(0, 0, 20, 20, "20");
    kept.block(10, 0, 20, 20, "20");
    ASSERT_EQ(kept.command("add_combine", R"({"part":"part-1","body":"extrude-1","others":["extrude-2"],"keep":true})"), "ok");
    EXPECT_EQ(kept.all().body("extrude-2")->merged_into, "");
}

// R-FEAT-035 TC-2, with blocks: a part standing on a table, joined on the face where they touch, is one body of both volumes.
TEST(combine, touching_on_a_face_joins) {
    Work work;
    work.block(-30, -30, 60, 60, "5");
    work.block(-10, -10, 20, 20, "10", "top", 5);
    ASSERT_EQ(work.command("add_combine", R"({"part":"part-1","body":"extrude-1","others":["extrude-2"]})"), "ok");
    const auto measured = work.measures("extrude-1");
    EXPECT_EQ(measured.solids, 1);
    EXPECT_NEAR(measured.volume, 60 * 60 * 5 + 20 * 20 * 10, 1e-6);
}

// R-FEAT-035 TC-3: bodies apart, touching on an edge only, and nothing left.
TEST(combine, the_three_errors) {
    const auto tried = [](double bx, double by, const std::string &operation, double size = 20) {
        Work work;
        work.block(0, 0, 20, 20, "20");
        work.block(bx, by, size, size, number(size));
        EXPECT_EQ(work.command("add_combine", R"({"part":"part-1","body":"extrude-1","others":["extrude-2"],"operation":")" + operation +
                                                  "\"}"),
                  "ok");
        return work.error("extrude-1", "combine-1");
    };
    EXPECT_EQ(tried(30, 0, "join"), "bodies_do_not_touch");
    EXPECT_EQ(tried(20, 20, "join"), "touches_on_edge_only");
    EXPECT_EQ(tried(-5, -5, "cut", 30), "nothing_left");
    EXPECT_EQ(tried(30, 0, "intersect"), "nothing_left");
    EXPECT_EQ(tried(20, 0, "join"), "") << "touching on a face joins (C5)";
}
