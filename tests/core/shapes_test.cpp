// Revolve, sweep and loft through the commands that a member's clicks become (R-FEAT-005, R-FEAT-006, R-FEAT-007): what the
// steps read from the sketches, and that their solids are those of the kernel (tests/core/revolve_test.cpp, sweep_test.cpp and
// loft_test.cpp test the shapes themselves).
#include "core/attach/attachment.h"
#include "core/eval/evaluator.h"
#include "core/eval/plan.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <algorithm>
#include <numbers>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "sketch_fixtures.h"

namespace {

using fixtures::arc;
using fixtures::circle;
using fixtures::line;
using kernel::Error;

constexpr double PI = std::numbers::pi;

// A document that commands are given to as a member would, and what its bodies come to.
struct Work : commands::Work {
    mutable eval::Cache cache;

    std::string sketch(const sketch::Sketch &drawn, const std::string &attachment = "") {
        const json::Value shapes{sketch::to_json(drawn)};
        return run(commands::make("add_sketch", R"({"part":"part-1","entities":)" + json::write(*shapes.member("entities")) +
                                                    R"(,"constraints":)" + json::write(*shapes.member("constraints")) +
                                                    (attachment.empty() ? "" : R"(,"attachment":)" + attachment) + "}"));
    }
    // The name of the largest region of a sketch, in quotes.
    std::string region(const std::string &id) const {
        const auto read = sketch::from_json(core::attach::feature_of(model(), id)->params);
        auto found = sketch::regions(std::get<sketch::Sketch>(read)).list;
        EXPECT_FALSE(found.empty()) << id;
        std::stable_sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.area > b.area; });
        return found.empty() ? "\"\"" : "\"" + found.front().name + "\"";
    }
    eval::Results results() const { return *eval::evaluate(eval::plan_of(model()), {.cache = cache}); }
    kernel::Measures measures(const std::string &id) const {
        const auto all = results();
        const auto *made = all.body(id);
        if (!made || !made->solid) {
            ADD_FAILURE() << id << " has no solid" << (made ? ": " + made->failed : "");
            return {};
        }
        return *kernel::measure(made->solid->shape);
    }
    // The failure of the first step of a body that failed.
    kernel::Failure failure(const std::string &id) const {
        const auto all = results();
        if (const auto *made = all.body(id))
            for (const auto &step : made->steps)
                if (step.failure)
                    return *step.failure;
        ADD_FAILURE() << "No step of " << id << " failed";
        return {Error::bad_input, ""};
    }
};

std::string add(const char *type, const std::string &args) { return commands::make(type, R"({"part":"part-1",)" + args + "}"); }

} // namespace

// R-FEAT-005 TC-1 through the commands: the Y axis of the sketch, a quarter turn, and the only construction line found by itself.
TEST(revolve_command, turns_regions_about_an_axis_of_the_sketch) {
    Work work;
    work.good(commands::part("Turned"));
    ASSERT_EQ(work.sketch(fixtures::rectangle(0, 0, 10, 20)), "ok");
    ASSERT_EQ(work.run(add("add_revolve", R"("sketch":"sketch-1","regions":[)" + work.region("sketch-1") + R"(],"axis":"y")")), "ok");
    const auto cylinder = work.measures("revolve-1");
    EXPECT_NEAR(cylinder.volume, 6283.185, 0.01);
    EXPECT_EQ(cylinder.solids, 1);

    work.good(commands::make("edit_revolve", R"({"feature":"revolve-1","angle":90})"));
    EXPECT_NEAR(work.measures("revolve-1").volume, 1570.796, 0.01);

    sketch::Sketch ring;
    ring.entities = {circle("circle-1", 10, 5, 2), line("line-1", 0, -10, 0, 30)};
    ring.entities.back().construction = true;
    ASSERT_EQ(work.sketch(ring), "ok");
    ASSERT_EQ(work.run(add("add_revolve", R"("sketch":"sketch-2","regions":[)" + work.region("sketch-2") + "]")), "ok");
    const auto turned = work.measures("revolve-2");
    EXPECT_NEAR(turned.volume, 789.568, 0.01);
    EXPECT_EQ(turned.solids, 1);
}

// R-SKT-056 TC-5: the axes of a sketch go through the 0,0 of its plane, wherever the member has set its origin.
TEST(revolve_command, turns_about_the_axis_of_the_plane_with_another_origin) {
    Work work;
    work.good(commands::part("Turned"));
    ASSERT_EQ(work.sketch(fixtures::rectangle(10, 5, 10, 20)), "ok");
    work.good(commands::make("set_origin", R"({"feature":"sketch-1","x":10,"y":5})"));
    ASSERT_EQ(work.run(add("add_revolve", R"("sketch":"sketch-1","regions":[)" + work.region("sketch-1") + R"(],"axis":"y")")), "ok");
    EXPECT_NEAR(work.measures("revolve-1").volume, PI * (20 * 20 - 10 * 10) * 20, 0.01);
}

// R-FEAT-005 TC-3 through the commands, and C5: with two construction lines and no axis named, the step asks for one.
TEST(revolve_command, refuses_a_profile_across_the_axis_and_a_missing_axis) {
    Work work;
    work.good(commands::part("Turned"));
    ASSERT_EQ(work.sketch(fixtures::rectangle(-5, 0, 10, 20)), "ok");
    ASSERT_EQ(work.run(add("add_revolve", R"("sketch":"sketch-1","regions":[)" + work.region("sketch-1") + R"(],"axis":"y")")), "ok");
    EXPECT_EQ(work.failure("revolve-1").error, Error::profile_crosses_axis);

    auto two = fixtures::rectangle(0, 0, 10, 20);
    two.entities.push_back(line("line-5", -2, 0, -2, 10));
    two.entities.push_back(line("line-6", -4, 0, -4, 10));
    two.entities[4].construction = true;
    two.entities[5].construction = true;
    ASSERT_EQ(work.sketch(two), "ok");
    ASSERT_EQ(work.run(add("add_revolve", R"("sketch":"sketch-2","regions":[)" + work.region("sketch-2") + "]")), "ok");
    EXPECT_EQ(work.failure("revolve-2").error, Error::bad_input);
}

// R-FEAT-005 C1 and C3 through the commands (#254): an axis of the origin that lies in the plane of the profile turns it; one that does
// not, or a sketch beside the origin, is refused as not in the plane.
TEST(revolve_command, turns_regions_about_an_axis_of_the_origin) {
    Work work;
    work.good(commands::part("Turned"));
    ASSERT_EQ(work.sketch(fixtures::rectangle(0, 0, 10, 20)), "ok"); // on the Top plane: x 0 to 10, y 0 to 20
    ASSERT_EQ(work.run(add("add_revolve", R"("sketch":"sketch-1","regions":[)" + work.region("sketch-1") + R"(],"axis":"origin-x")")), "ok");
    EXPECT_NEAR(work.measures("revolve-1").volume, PI * 20 * 20 * 10, 0.01);
    ASSERT_EQ(work.run(add("add_revolve", R"("sketch":"sketch-1","regions":[)" + work.region("sketch-1") + R"(],"axis":"origin-y")")), "ok");
    EXPECT_NEAR(work.measures("revolve-2").volume, PI * 10 * 10 * 20, 0.01);
    ASSERT_EQ(work.run(add("add_revolve", R"("sketch":"sketch-1","regions":[)" + work.region("sketch-1") + R"(],"axis":"origin-z")")), "ok");
    EXPECT_EQ(work.failure("revolve-3").error, Error::axis_not_in_plane);

    ASSERT_EQ(work.sketch(fixtures::rectangle(0, 0, 5, 10), R"({"plane":"front"})"), "ok"); // X and Z lie in it
    ASSERT_EQ(work.run(add("add_revolve", R"("sketch":"sketch-2","regions":[)" + work.region("sketch-2") + R"(],"axis":"origin-z")")), "ok");
    EXPECT_NEAR(work.measures("revolve-4").volume, PI * 5 * 5 * 10, 0.01);
    ASSERT_EQ(work.run(add("add_revolve", R"("sketch":"sketch-2","regions":[)" + work.region("sketch-2") + R"(],"axis":"origin-y")")), "ok");
    EXPECT_EQ(work.failure("revolve-5").error, Error::axis_not_in_plane);

    ASSERT_EQ(work.sketch(fixtures::rectangle(0, 0, 10, 20), R"({"plane":"top","offset":5})"), "ok");
    ASSERT_EQ(work.run(add("add_revolve", R"("sketch":"sketch-3","regions":[)" + work.region("sketch-3") + R"(],"axis":"origin-x")")), "ok");
    EXPECT_EQ(work.failure("revolve-6").error, Error::axis_not_in_plane);
}

// R-FEAT-005 C4 through the commands: joined to the block it stands on, one solid.
TEST(revolve_command, joins_a_body) {
    Work work;
    work.good(commands::part("Box"));
    ASSERT_EQ(work.sketch(fixtures::rectangle(0, 0, 40, 40)), "ok");
    ASSERT_EQ(work.run(add("add_extrude", R"("sketch":"sketch-1","regions":[)" + work.region("sketch-1") + R"(],"distance":10)")), "ok");
    ASSERT_EQ(work.sketch(fixtures::rectangle(0, 0, 5, 10), R"({"plane":"front"})"), "ok");
    ASSERT_EQ(work.run(add("add_revolve", R"("sketch":"sketch-2","regions":[)" + work.region("sketch-2") +
                                              R"(],"axis":"y","operation":"join","body":"extrude-1")")),
              "ok");
    const auto joined = work.measures("extrude-1");
    EXPECT_EQ(joined.solids, 1);
    EXPECT_GT(joined.volume, 40.0 * 40 * 10);
}

// R-FEAT-006 TC-1 and C5 through the commands: Ø2 along a 50 mm line and a smooth quarter arc of 10 mm radius.
TEST(sweep_command, a_circle_along_a_line_and_an_arc) {
    Work work;
    work.good(commands::part("Rail"));
    sketch::Sketch path;
    path.entities = {line("line-1", 0, 0, 50, 0), arc("arc-1", 50, 10, 10, -PI / 2, 0)};
    ASSERT_EQ(work.sketch(path), "ok");
    ASSERT_EQ(work.run(add("add_sweep", R"("diameter":2,"path":{"sketch":"sketch-1","curves":["line-1","arc-1"]})")), "ok");
    const auto rail = work.measures("sweep-1");
    EXPECT_NEAR(rail.volume, PI * (50 + 5 * PI), 0.02);
    EXPECT_EQ(rail.solids, 1);
}

// R-FEAT-006 TC-2 through the commands: a 4 x 2 mm rectangle on the right plane along an L of two 30 mm lines on the top plane.
TEST(sweep_command, a_sketch_profile_along_a_corner) {
    Work work;
    work.good(commands::part("Frame"));
    ASSERT_EQ(work.sketch(fixtures::rectangle(-2, -1, 4, 2), R"({"plane":"right"})"), "ok");
    sketch::Sketch path;
    path.entities = {line("line-1", 0, 0, 30, 0), line("line-2", 30, 0, 30, 30)};
    ASSERT_EQ(work.sketch(path), "ok");
    ASSERT_EQ(work.run(add("add_sweep", R"("sketch":"sketch-1","regions":[)" + work.region("sketch-1") +
                                            R"(],"path":{"sketch":"sketch-2","curves":["line-1","line-2"]})")),
              "ok");
    const auto frame = work.measures("sweep-1");
    EXPECT_NEAR(frame.volume, 480, 0.5);
    EXPECT_EQ(frame.solids, 1);
}

// R-FEAT-007 TC-1 and C4 through the commands: a square at Z 0 to a circle at Z 30, and two profiles of one sketch refused.
TEST(loft_command, from_a_square_to_a_circle_and_not_in_one_plane) {
    Work work;
    work.good(commands::part("Spout"));
    ASSERT_EQ(work.sketch(fixtures::rectangle(-10, -10, 20, 20)), "ok");
    sketch::Sketch round;
    round.entities = {circle("circle-1", 0, 0, 10)};
    ASSERT_EQ(work.sketch(round, R"({"plane":"top","offset":30})"), "ok");
    const auto square = R"({"sketch":"sketch-1","region":)" + work.region("sketch-1") + "}";
    ASSERT_EQ(work.run(add("add_loft", R"("profiles":[)" + square + R"(,{"sketch":"sketch-2","region":)" + work.region("sketch-2") + "}]")), "ok");
    const auto spout = work.measures("loft-1");
    EXPECT_GT(spout.volume, 9424.8);
    EXPECT_LT(spout.volume, 12000);
    EXPECT_EQ(spout.solids, 1);

    work.good(commands::make("edit_loft", R"({"feature":"loft-1","profiles":[)" + square + "," + square + "]}"));
    EXPECT_EQ(work.failure("loft-1").error, Error::same_plane);
}
