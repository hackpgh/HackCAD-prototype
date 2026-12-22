// A lip and its groove on two bodies that are already split (R-FEAT-034), through the commands that a member's clicks become.
#include "core/eval/evaluator.h"
#include "core/kernel/kernel.h"

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "pattern_work.h"

namespace {

using pattern_work::number;
using pattern_work::Work;

struct Bench : Work {
    Bench() { EXPECT_EQ(command("set_printer", R"({"printer":{"id":"P1","name":"P1","values":{"slip":0.2,"nozzle":0.4}}})"), "ok"); }

    // Hollows a body with a wall, open on a face of its block (`end` or `start`), or closed when none is given.
    void shell(const std::string &body, double wall, const std::string &open = "") {
        EXPECT_EQ(command("add_shell", R"({"part":"part-1","body":")" + body + R"(","wall":)" + number(wall) +
                                           (open.empty() ? "" : R"(,"faces":[)" + face(body, open) + "]") + "}"),
                  "ok");
    }
    // A port 10 mm wide from z 8 to z 14, through the front walls of the bodies.
    void port(const std::vector<std::string> &bodies) {
        good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"front","offset":-5},"entities":[)"
                                          R"({"id":"line-1","kind":"line","start":[45,8],"end":[55,8]},)"
                                          R"({"id":"line-2","kind":"line","start":[55,8],"end":[55,14]},)"
                                          R"({"id":"line-3","kind":"line","start":[55,14],"end":[45,14]},)"
                                          R"({"id":"line-4","kind":"line","start":[45,14],"end":[45,8]}],"constraints":[]})"));
        const auto sketch = "sketch-" + std::to_string(++sketches);
        for (const auto &body : bodies) {
            good(commands::make("add_extrude", R"({"part":"part-1","sketch":")" + sketch +
                                                   R"(","regions":["line-1+line-2+line-3+line-4"],"distance":10,"operation":"cut","body":")" +
                                                   body + "\"}"));
            ++extrudes;
        }
    }
    std::string lip(const std::string &on, const std::string &groove) {
        return command("add_lip", R"({"part":"part-1","lip":")" + on + R"(","groove":")" + groove + R"("})");
    }
    // Whether no step of a body failed.
    void built(const std::string &id) const {
        for (const auto &step : body(id).steps)
            EXPECT_FALSE(step.failure) << id << " " << step.id << " " << step.failure->reason;
    }
};

// R-FEAT-034 TC-1: the solid of R-FEAT-022 TC-1, shelled and split by hand at Z 11, gets the same lip and groove as the enclosure.
TEST(lip, on_split_halves_is_the_enclosure) {
    Bench enclosure;
    enclosure.block(0, 0, 100, 60, "26");
    ASSERT_EQ(enclosure.command("add_enclosure", R"({"part":"part-1","body":"extrude-1","wall":2,"at":11})"), "ok");
    Bench bench;
    bench.block(0, 0, 100, 60, "26");
    bench.shell("extrude-1", 2);
    ASSERT_EQ(bench.command("add_split", R"({"part":"part-1","body":"extrude-1","plane":"top","offset":11})"), "ok");
    ASSERT_EQ(bench.lip("extrude-1", "split-1"), "ok"); // the lip on the back half, below the split
    bench.built("extrude-1");
    bench.built("split-1");
    for (const auto *id : {"extrude-1", "split-1"})
        EXPECT_NEAR(bench.measures(id).volume, enclosure.measures(id).volume, 0.01) << id;
    // The lip as in R-FEAT-022 TC-1: 0.9 mm thick, its top 2 mm above the split.
    const auto lip = bench.along("extrude-1", {-10, 30, 12}, {1, 0, 0});
    ASSERT_GE(lip.size(), 2u);
    EXPECT_NEAR(lip[1] - lip[0], 0.9, 0.001);
    const auto top = bench.along("extrude-1", {1.5, 30, 100}, {0, 0, -1});
    ASSERT_FALSE(top.empty());
    EXPECT_NEAR(100 - top[0], 13, 0.001);
}

// R-FEAT-034 TC-2: a lower half with a wall of 2 mm, an upper one of 3 mm, a port across the seam: the lip is sized from
// the thinner wall and stops on both sides of the port.
TEST(lip, uneven_wall_and_port) {
    Bench bench;
    bench.block(0, 0, 100, 60, "11");
    bench.block(0, 0, 100, 60, "15", "top", 11);
    bench.shell("extrude-1", 2, "end");
    bench.shell("extrude-2", 3, "start");
    bench.port({"extrude-1", "extrude-2"});
    ASSERT_EQ(bench.lip("extrude-1", "extrude-2"), "ok");
    bench.built("extrude-1");
    bench.built("extrude-2");
    // 0.9 mm thick on the left, the back and the front, 1 mm above the seam.
    const auto left = bench.along("extrude-1", {-10, 30, 12}, {1, 0, 0});
    const auto back = bench.along("extrude-1", {30, 70, 12}, {0, -1, 0});
    const auto front = bench.along("extrude-1", {30, -10, 12}, {0, 1, 0});
    for (const auto *across : {&left, &back, &front}) {
        ASSERT_GE(across->size(), 2u);
        EXPECT_NEAR((*across)[1] - (*across)[0], 0.9, 0.001);
    }
    // The upper wall keeps 0.2 mm beside the lip on both sides of it.
    const auto upper = bench.along("extrude-2", {-10, 30, 12}, {1, 0, 0});
    ASSERT_GE(upper.size(), 4u);
    EXPECT_NEAR(left[0] - upper[1], 0.2, 0.001);
    EXPECT_NEAR(upper[2] - left[1], 0.2, 0.001);
    // Along the front lip: it stops at the sides of the port, from x 45 to x 55.
    const auto along = bench.along("extrude-1", {-10, 1.5, 12}, {1, 0, 0});
    ASSERT_EQ(along.size(), 4u);
    EXPECT_NEAR(along[1], 55, 0.001);
    EXPECT_NEAR(along[2], 65, 0.001);
}

// R-FEAT-034 TC-3: bodies 1 mm apart, and two solid blocks on one plane.
TEST(lip, refused_without_a_seam_or_a_wall) {
    Bench apart;
    apart.block(0, 0, 100, 60, "11");
    apart.block(0, 0, 100, 60, "14", "top", 12);
    apart.shell("extrude-1", 2, "end");
    apart.shell("extrude-2", 2, "start");
    ASSERT_EQ(apart.lip("extrude-1", "extrude-2"), "ok");
    EXPECT_EQ(apart.error("extrude-1", "lip-1"), "no_common_plane");
    EXPECT_EQ(apart.error("extrude-2", "lip-1"), "no_common_plane");
    Bench solid;
    solid.block(0, 0, 100, 60, "11");
    solid.block(0, 0, 100, 60, "15", "top", 11);
    ASSERT_EQ(solid.lip("extrude-1", "extrude-2"), "ok");
    EXPECT_EQ(solid.error("extrude-1", "lip-1"), "no_wall_on_seam");
    EXPECT_EQ(solid.error("extrude-2", "lip-1"), "no_wall_on_seam");
}

} // namespace
