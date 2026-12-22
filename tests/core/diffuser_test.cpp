// Diffusers (R-FEAT-033): a thin translucent body that fills an opening of a wall, through the commands that a member's
// clicks become.
#include "core/attach/body.h"
#include "core/eval/evaluator.h"
#include "core/kernel/kernel.h"
#include "core/json.h"
#include "core/kernel/measure.h"
#include "core/naming/names.h"
#include "core/sketch/sketch.h"

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "pattern_work.h"
#include "sketch_fixtures.h"

namespace {

using pattern_work::number;
using pattern_work::Work;

struct Bench : Work {
    // A plate 60 × 40, 2 mm thick, with an oval window 30 × 18 from (15, 11): a rectangle whose corners are rounded to half its
    // height; its width is rule `width` of sketch-2.
    std::string width;
    void plate() {
        block(0, 0, 60, 40, "2");
        auto window = fixtures::rectangle(15, 11, 30, 18);
        fixtures::hold(window, fixtures::start("line-1"));
        fixtures::rule(window, "length", {fixtures::whole("line-1")}, 30);
        width = window.constraints.back().id;
        fixtures::rule(window, "length", {fixtures::whole("line-2")}, 18);
        json::Object args{{"part", {"part-1"}}, {"attachment", *json::parse(R"({"plane":"top","offset":-1})")}};
        for (auto &[name, value] : sketch::to_json(window))
            if (name == "entities" || name == "constraints")
                args.emplace(name, std::move(value));
        good(commands::make("add_sketch", json::write(json::Value{std::move(args)})));
        ++sketches;
        good(commands::make("set_corners", R"({"feature":"sketch-2","entity":"line-1","preset":"all","value":9})"));
        cut("sketch-2", 4);
    }
    // Cuts the first region of a sketch from the first body.
    void cut(const std::string &sketch, double distance) {
        good(commands::make("add_extrude", R"({"part":"part-1","sketch":")" + sketch + R"(","regions":[")" + region(sketch) +
                                               R"("],"distance":)" + number(distance) + R"(,"operation":"cut","body":"extrude-1"})"));
    }
    // The first edge of the first body whose name has all of the words and not the other one, as a pick.
    std::string edge(const std::vector<std::string> &words, const std::string &not_this = "\n") const {
        const auto body = core::attach::bodies_of(model())("extrude-1");
        EXPECT_TRUE(body);
        if (!body)
            return "{}";
        const auto count = kernel::measure(body->shape());
        for (std::uint32_t i = 1; count && i <= static_cast<std::uint32_t>(count->edges); ++i)
            if (const auto name = body->name_of(kernel::Part::edge, i, "extrude-1")) {
                bool all = true;
                for (const auto &word : words)
                    all = all && name->path.find(word) != std::string::npos;
                if (all && name->path.find(not_this) == std::string::npos)
                    return R"({"feature":"extrude-1","path":")" + name->path + "\"}";
            }
        ADD_FAILURE() << "no edge with these words";
        return "{}";
    }
    // The path of the end face of an extrude of the first region of a sketch.
    std::string end_of(const std::string &extrude, const std::string &sketch) const {
        std::vector<std::string> outline;
        std::string rest = region(sketch);
        for (auto plus = rest.find('+'); plus != std::string::npos; plus = rest.find('+')) {
            outline.push_back(rest.substr(0, plus));
            rest.erase(0, plus + 1);
        }
        outline.push_back(rest);
        return extrude + "/" + naming::region(outline) + "/end";
    }
    // Why a step failed, in words.
    std::string why(const std::string &body, const std::string &id) const {
        const auto report = step(body, id);
        return report.failure ? report.failure->reason : "";
    }
    std::string diffuser(const std::string &edge, const std::string &more = "") {
        return command("add_diffuser", R"({"part":"part-1","edge":)" + edge + more + "}");
    }
};

// R-FEAT-033 TC-1: the oval window of a flat wall, then made wider.
TEST(diffuser, fills_the_window_and_follows_it) {
    Bench bench;
    bench.plate();
    ASSERT_EQ(bench.diffuser(bench.edge({"extrude-2", "/end"})), "ok");
    const auto made = bench.body("diffuser-1");
    ASSERT_TRUE(made.up_to_date) << bench.why("diffuser-1", "diffuser-1");
    EXPECT_EQ(made.name, "Diffuser");
    EXPECT_EQ(made.material, "Translucent white");
    // 1.2 mm thick, from the top of the plate down.
    const auto down = bench.along("diffuser-1", {30, 20, 10}, {0, 0, -1});
    ASSERT_EQ(down.size(), 2u);
    EXPECT_NEAR(down[0], 8, 1e-6); // the top of the plate is at z 2
    EXPECT_NEAR(down[1] - down[0], 1.2, 1e-6);
    // 0.2 mm from the wall across the middle both ways, half-way down.
    for (const kernel::Vec3 &way : {kernel::Vec3{1, 0, 0}, kernel::Vec3{0, 1, 0}}) {
        const kernel::Vec3 from{30 - 50 * way.x, 20 - 50 * way.y, 1.4};
        const auto wall = bench.along("extrude-1", from, way);
        const auto fill = bench.along("diffuser-1", from, way);
        ASSERT_EQ(wall.size(), 4u);
        ASSERT_EQ(fill.size(), 2u);
        EXPECT_NEAR(fill[0] - wall[1], 0.2, 0.005);
        EXPECT_NEAR(wall[2] - fill[1], 0.2, 0.005);
    }
    // The window becomes 36 mm wide: the diffuser follows.
    ASSERT_EQ(bench.command("change_rule", R"({"feature":"sketch-2","rule":")" + bench.width + R"(","value":36})"), "ok");
    const auto wall = bench.along("extrude-1", {-20, 20, 1.4}, {1, 0, 0});
    const auto fill = bench.along("diffuser-1", {-20, 20, 1.4}, {1, 0, 0});
    ASSERT_EQ(wall.size(), 4u);
    ASSERT_EQ(fill.size(), 2u);
    EXPECT_NEAR(wall[2] - wall[1], 36, 1e-4);
    EXPECT_NEAR(fill[0] - wall[1], 0.2, 0.005);
    EXPECT_NEAR(wall[2] - fill[1], 0.2, 0.005);
}

// R-FEAT-033 TC-1, on the curve: a round opening through the rounded corner of a box.
TEST(diffuser, lies_on_a_curved_corner) {
    Bench bench;
    const auto box = bench.rounded(60, 40, 30, 10);
    ASSERT_EQ(bench.command("add_shell", R"({"part":"part-1","body":")" + box + R"(","faces":[{"feature":")" + box + R"(","path":")" +
                                             bench.end_of(box, "sketch-1") + R"("}],"wall":2})"),
              "ok");
    // An opening of 3 mm across through the corner round the axis at x 10, y 10, with its middle at y 4, z 15.
    bench.good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"right","offset":-1},"entities":[)"
                                            R"({"id":"circle-1","kind":"circle","center":[4,15],"radius":1.5}],"constraints":[]})"));
    ++bench.sketches;
    bench.cut("sketch-2", 12);
    ASSERT_EQ(bench.diffuser(bench.edge({"circle-1"})), "ok");
    const auto made = bench.body("diffuser-1");
    ASSERT_TRUE(made.up_to_date) << bench.why("diffuser-1", "diffuser-1");
    // Along the normal of the corner at y 4: the outer face on the surface 10 mm from the axis, 1.2 mm thick.
    for (const double z : {15.0, 15.8, 14.2}) {
        const auto across = bench.along("diffuser-1", {10 - 0.8 * 20, 10 - 0.6 * 20, z}, {0.8, 0.6, 0});
        ASSERT_EQ(across.size(), 2u) << z;
        EXPECT_NEAR(across[0], 10, 0.01) << z;
        EXPECT_NEAR(across[1] - across[0], 1.2, 0.01) << z;
    }
    // 0.2 mm from the side of the opening, up through it half-way between the outer and the inner surface.
    const auto x = 10 - std::sqrt(100 - 36.0) + 0.6;
    const auto wall = bench.along("extrude-1", {x, 4, 0}, {0, 0, 1});
    const auto fill = bench.along("diffuser-1", {x, 4, 0}, {0, 0, 1});
    ASSERT_GE(wall.size(), 4u);
    ASSERT_EQ(fill.size(), 2u);
    EXPECT_NEAR(fill[0] - wall[1], 0.2, 0.01);
    EXPECT_NEAR(wall[2] - fill[1], 0.2, 0.01);
}

// R-FEAT-033 TC-2: an outer edge, and a slot narrower than twice the inset.
TEST(diffuser, refuses_what_is_no_opening) {
    Bench bench;
    bench.plate();
    ASSERT_EQ(bench.diffuser(bench.edge({"extrude-1", "line-1", "/end"}, "extrude-2")), "ok");
    EXPECT_EQ(bench.error("diffuser-1", "diffuser-1"), "not_closed_opening");
    bench.good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":-1},"entities":[)"
                                            R"({"id":"line-11","kind":"line","start":[50,5],"end":[55,5]},)"
                                            R"({"id":"line-12","kind":"line","start":[55,5],"end":[55,5.3]},)"
                                            R"({"id":"line-13","kind":"line","start":[55,5.3],"end":[50,5.3]},)"
                                            R"({"id":"line-14","kind":"line","start":[50,5.3],"end":[50,5]}],"constraints":[]})"));
    ++bench.sketches;
    bench.cut("sketch-3", 4);
    ASSERT_EQ(bench.diffuser(bench.edge({"extrude-3", "/end"})), "ok");
    EXPECT_EQ(bench.error("diffuser-2", "diffuser-2"), "nothing_left") << bench.why("diffuser-2", "diffuser-2");
}

} // namespace
