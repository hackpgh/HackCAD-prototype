// A drawing tool on a face catches the corners, edges, middles and circle centres of the body: R-SKT-010 C13, TC-11 to TC-13.
#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/session.h"
#include "core/sketch/commands.h"
#include "core/sketch/regions.h"
#include "core/sketch/solver.h"
#include "core/sketch/views.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <iterator>
#include <numbers>
#include <ratio>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "timing.h"

using commands::make;
using sketch::Kind;
using sketch::Sketch;

namespace {

/** A box of 40 by 20 by 10 with a sketch on its top: corners at (±20, ±10). */
struct Boxed : commands::Work {
    Boxed() {
        good(commands::part("Box"));
        good(commands::extrude("part-1", 40, 20, 10));
        good(make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[],"attachment":)" + top() + "}"));
    }
    static std::string top() { return R"({"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}})"; }

    Sketch sketch(const std::string &id = "sketch-1") const { return std::get<Sketch>(core::sketch_commands::read(model(), id)); }

    std::string draw(const std::string &shape, const std::string &points, const std::string &more = R"("outline":true,"reach":1)", const std::string &id = "sketch-1") {
        return run(make("draw_shape", R"({"feature":")" + id + R"(","shape":")" + shape + R"(","points":)" + points + "," + more + "}"));
    }
    /** Cuts the one region of a sketch into the box. */
    std::string cut(const std::string &id, double deep) {
        const auto regions = sketch::regions(sketch(id)).list;
        EXPECT_EQ(regions.size(), 1U);
        const auto region = regions.empty() ? std::string() : regions.front().name;
        return run(make("add_extrude", R"({"part":"part-1","sketch":")" + id + R"(","regions":[")" + region +
                                           R"("],"operation":"cut","body":"extrude-1","reverse":true,"distance":)" + std::to_string(deep) + "}"));
    }
    kernel::Shape body() const { return core::attach::bodies_of(model())("extrude-1")->shape(); }
    /** The lowest place that was drawn. */
    double lowest() const {
        double all = 1e9;
        for (const auto &one : sketch().entities)
            if (!one.source && one.kind == Kind::line)
                all = std::min({all, one.numbers[1], one.numbers[3]});
        return all;
    }
    double volume() const { return kernel::measure(body())->volume; }
};

std::vector<sketch::Entity> caught(const Sketch &sketch) {
    std::vector<sketch::Entity> all;
    std::copy_if(sketch.entities.begin(), sketch.entities.end(), std::back_inserter(all), [](const auto &one) { return one.source.has_value(); });
    return all;
}

/** What was drawn, without the edges of the body, by its place in the order it was drawn in. */
std::string drawn(const Sketch &sketch, std::size_t number) {
    for (const auto &one : sketch.entities)
        if (!one.source && number-- == 0)
            return one.id;
    return "none";
}

void expect_at(const Sketch &sketch, const std::string &id, const std::vector<double> &want) {
    const auto *entity = sketch.find(id);
    ASSERT_TRUE(entity) << id;
    ASSERT_EQ(entity->numbers.size(), want.size());
    for (std::size_t i = 0; i < want.size(); ++i)
        EXPECT_NEAR(entity->numbers[i], want[i], 1e-9) << id << " number " << i;
}

} // namespace

// TC-11: a corner, the middle of an edge, a place on an edge, and the centre of a hole.
TEST(sketch_on_body, a_point_goes_exactly_to_the_body) {
    Boxed work;
    ASSERT_EQ(work.draw("line", "[[-19.6,-9.7],[0.4,9.8]]"), "ok");
    expect_at(work.sketch(), drawn(work.sketch(), 0), {-20, -10, 0, 10});
    ASSERT_EQ(work.draw("line", "[[5,3],[19.7,6]]"), "ok");
    expect_at(work.sketch(), drawn(work.sketch(), 1), {5, 3, 20, 6});
    for (const auto &edge : caught(work.sketch())) {
        EXPECT_TRUE(edge.reference && edge.construction) << edge.id;
        EXPECT_FALSE(edge.source->lost);
    }

    Boxed holed;
    ASSERT_EQ(holed.draw("circle", "[[5,2],[8,2]]", R"("automatic":false)"), "ok");
    ASSERT_EQ(holed.cut("sketch-1", 10), "ok");
    holed.good(make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[],"attachment":)" + Boxed::top() + "}"));
    ASSERT_EQ(holed.draw("circle", "[[5.4,1.7],[10,1.7]]", R"("outline":true,"reach":1)", "sketch-2"), "ok");
    const auto sketch = holed.sketch("sketch-2");
    const auto edges = caught(sketch);
    ASSERT_EQ(edges.size(), 1U);
    EXPECT_EQ(edges.front().numbers[2], 3) << "the edge of the hole";
    const double part = std::numbers::pi * 9 / (40 * 20 - std::numbers::pi * 9); // the hole moves the middle of the face, where the sketch starts
    const auto *circle = sketch.find(drawn(sketch, 0));
    ASSERT_TRUE(circle);
    for (const auto *one : {circle, &edges.front()}) {
        EXPECT_NEAR(one->numbers[0], 5 * (1 + part), 1e-6);
        EXPECT_NEAR(one->numbers[1], 2 * (1 + part), 1e-6);
    }
    EXPECT_NEAR(circle->numbers[0], edges.front().numbers[0], 1e-12);
    EXPECT_NEAR(circle->numbers[1], edges.front().numbers[1], 1e-12);
}

// TC-12: what is drawn comes first, and nothing is caught out of reach, with Alt, or by a caller that does not ask for it.
TEST(sketch_on_body, catches_only_what_is_meant) {
    Boxed work;
    ASSERT_EQ(work.draw("line", "[[-19.5,-9.5],[0,3]]", R"("automatic":false)"), "ok");
    EXPECT_TRUE(caught(work.sketch()).empty());
    ASSERT_EQ(work.draw("line", "[[-19.6,-9.6],[-10,5]]"), "ok"); // its own end is as near as the corner
    expect_at(work.sketch(), drawn(work.sketch(), 1), {-19.5, -9.5, -10, 5});
    ASSERT_EQ(work.draw("line", "[[-15,-3],[-12,6]]"), "ok");
    ASSERT_EQ(work.draw("line", "[[19.6,9.7],[12,2]]", R"("reach":1)"), "ok");
    ASSERT_EQ(work.draw("line", "[[19.6,9.7],[12,3]]", R"("outline":true,"automatic":false,"reach":1)"), "ok");
    EXPECT_TRUE(caught(work.sketch()).empty()) << "no edge is left that nothing holds on to";
}

// TC-13: the point stays on the body when the body changes, also after a cut made from the sketch took the corner away.
TEST(sketch_on_body, follows_the_body) {
    Boxed work;
    ASSERT_EQ(work.draw("rectangle", "[[-19.6,-9.7],[-10,-5]]"), "ok");
    expect_at(work.sketch(), drawn(work.sketch(), 0), {-20, -10, -10, -10});
    work.good(make("edit_extrude", R"({"feature":"extrude-1","depth":40})"));
    EXPECT_NEAR(work.lowest(), -20, 1e-9);
    ASSERT_TRUE(work.document.undo());
    EXPECT_NEAR(work.lowest(), -10, 1e-9);

    ASSERT_EQ(work.cut("sketch-1", 3), "ok");
    EXPECT_NEAR(work.volume(), 40 * 20 * 10 - 10 * 5 * 3, 1e-6);
    expect_at(work.sketch(), drawn(work.sketch(), 0), {-20, -10, -10, -10});
    for (const auto &edge : caught(work.sketch()))
        EXPECT_FALSE(edge.source->lost) << "the cut of the sketch itself takes the corner, not the edge it was drawn on";
    work.good(make("edit_extrude", R"({"feature":"extrude-1","depth":40})"));
    EXPECT_NEAR(work.lowest(), -20, 1e-9);
    for (const auto &edge : caught(work.sketch()))
        EXPECT_FALSE(edge.source->lost);

    auto opened = work.model(); // opening the project again looks for the edges anew
    core::attach::mark_lost(opened);
    for (const auto &edge : caught(std::get<Sketch>(core::sketch_commands::read(opened, "sketch-1"))))
        EXPECT_FALSE(edge.source->lost);
}

// TC-13: a step between the body and the sketch that moves the corner moves the point.
TEST(sketch_on_body, follows_an_earlier_cut) {
    Boxed work;
    ASSERT_EQ(work.draw("rectangle", "[[10,-10],[20,10]]", R"("automatic":false)"), "ok");
    work.good(make("add_rule", R"({"feature":"sketch-1","type":"length","items":[{"entity":"line-1"}],"value":10})"));
    ASSERT_EQ(work.cut("sketch-1", 3), "ok");
    work.good(make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[],"attachment":)" + Boxed::top() + "}"));
    // The rest of the top is 30 mm long and has the start of the sketch in its middle.
    ASSERT_EQ(work.draw("line", "[[14.7,-9.6],[2,3]]", R"("outline":true,"reach":1)", "sketch-2"), "ok");
    expect_at(work.sketch("sketch-2"), drawn(work.sketch("sketch-2"), 0), {15, -10, 2, 3});
    const auto size = work.sketch().constraints.back().id;
    ASSERT_EQ(work.run(make("change_rule", R"({"feature":"sketch-1","rule":")" + size + R"(","value":6})")), "ok");
    double left = 1e9;
    for (const auto &entity : work.sketch().entities)
        if (entity.kind == Kind::line)
            left = std::min({left, entity.numbers[0], entity.numbers[2]});
    ASSERT_GT(left, 10.5) << "the cut starts farther to the right";
    const auto after = work.sketch("sketch-2");
    EXPECT_NEAR(after.find(drawn(after, 0))->numbers[0], (left + 20) / 2, 1e-9);
}

// TC-13: slightly off the corner a cut leaves a ledge that is too thin; caught, it leaves none and the body can be meshed.
TEST(sketch_on_body, leaves_no_ledge) {
    const auto notched = [](const std::string &how) {
        Boxed work;
        EXPECT_EQ(work.draw("rectangle", "[[-19.999999,-9.999999],[-10,-5]]", how), "ok");
        EXPECT_EQ(work.cut("sketch-1", 3), "ok");
        return work.body();
    };
    const auto off = notched(R"("automatic":false)"), on = notched(R"("outline":true,"reach":1)");
    EXPECT_GT(kernel::face_count(off), kernel::face_count(on)) << "the ledge, so that this test means something";
    EXPECT_EQ(kernel::face_count(on), 9U);
    const auto mesh = kernel::tessellate(on, 0.1, 15);
    EXPECT_TRUE(mesh) << mesh.failure().reason;
}

// Every move of the pointer asks for the shape, so a face with many edges must not make drawing slow (R-SKT-010 C13).
TEST(sketch_on_body, a_face_with_many_holes_stays_quick) {
    std::string holes;
    for (int i = 0; i < 100; ++i)
        holes += std::string(i ? "," : "") + R"({"kind":"circle","id":"circle-)" + std::to_string(i + 1) + R"(","center":[)" + std::to_string(-18 + i % 20 * 1.9) + "," +
                 std::to_string(-8 + i / 20 * 4) + R"(],"radius":0.6})";
    Boxed work;
    work.good(make("add_sketch", R"({"part":"part-1","entities":[)" + holes + R"(],"constraints":[],"attachment":)" + Boxed::top() + "}"));
    std::string regions;
    for (const auto &region : sketch::regions(work.sketch("sketch-2")).list)
        regions += (regions.empty() ? "\"" : ",\"") + region.name + "\"";
    work.good(make("add_extrude", R"({"part":"part-1","sketch":"sketch-2","regions":[)" + regions + R"(],"operation":"cut","body":"extrude-1","reverse":true,"distance":10})"));
    work.good(make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[],"attachment":)" + Boxed::top() + "}"));
    const core::Session open(core::Project{work.model(), nullptr});
    const auto asked = [&open](double x) {
        const auto from = std::chrono::steady_clock::now();
        const auto asks = json::parse(R"({"feature":"sketch-3","shape":"line","outline":true,"reach":1,"points":[[-19.6,-9.7],[)" + std::to_string(x) + ",3]]}").value();
        for (const auto &view : core::sketch_views::views())
            if (std::string_view(view.name) == "sketch_shape") {
                EXPECT_FALSE(view.read(open, asks).member("problem"));
            }
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count();
    };
    double x = 0;
    const double first = asked(x), then = timing::best_within(16, [&] { return asked(x += 0.1); });
    std::cout << "a point beside a face with 104 edges: first " << first << " ms, then " << then << " ms\n";
    if (timing::SLOW_BUILD.empty() && !timing::SIMULATOR)
        EXPECT_LT(then, 16);
}
