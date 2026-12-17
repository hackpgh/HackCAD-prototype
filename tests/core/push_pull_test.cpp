// The extrude of regions of a sketch, push-pull and matching regions (R-FEAT-002, R-FEAT-003, R-FEAT-004), through the
// commands that a member's clicks become.
#include "core/attach/attachment.h"
#include "core/eval/evaluator.h"
#include "core/eval/plan.h"
#include "core/json.h"
#include "core/queries.h"
#include "core/schema.h"
#include "core/session.h"
#include "core/kernel/kernel.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "sketch_fixtures.h"

namespace {

using fixtures::arc;
using fixtures::line;
using fixtures::rule;
using fixtures::start;
using fixtures::whole;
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
    // The names of the regions of a sketch, the largest first.
    std::vector<std::string> regions(const std::string &id) const {
        const auto read = sketch::from_json(core::attach::feature_of(model(), id)->params);
        auto found = sketch::regions(std::get<sketch::Sketch>(read)).list;
        std::stable_sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.area > b.area; });
        std::vector<std::string> names;
        for (const auto &region : found)
            names.push_back(region.name);
        return names;
    }
    std::string extrude(const std::string &sketch, const std::string &region, const std::string &more) {
        return run(commands::make("add_extrude", R"({"part":"part-1","sketch":")" + sketch + R"(","regions":[")" + region + "\"]," + more + "}"));
    }
    eval::Results results() const { return *eval::evaluate(eval::plan_of(model()), {.cache = cache}); }
    const eval::BodyReport &body(const eval::Results &all, const std::string &id) const {
        const auto *found = all.body(id);
        EXPECT_NE(found, nullptr) << id;
        return *found;
    }
    kernel::Measures measures(const std::string &id) const {
        const auto all = results();
        const auto &made = body(all, id);
        EXPECT_TRUE(made.up_to_date) << id << ": " << made.failed;
        if (!made.solid)
            return {};
        return *kernel::measure(made.solid->shape);
    }
    // The failure of the last step of a body.
    kernel::Failure failure(const std::string &id) const {
        const auto all = results();
        const auto &steps = body(all, id).steps;
        for (const auto &step : steps)
            if (step.failure)
                return *step.failure;
        ADD_FAILURE() << "No step of " << id << " failed";
        return {Error::bad_input, ""};
    }
};

std::string face(const std::string &body, const std::string &path) {
    return R"({"feature":")" + body + R"(","path":")" + path + R"("})";
}

// A rectangle with its four corners rounded by `r`, lower left at (x, y).
sketch::Sketch rounded(double x, double y, double w, double h, double r) {
    sketch::Sketch s;
    s.entities = {line("line-1", x + r, y, x + w - r, y),          arc("arc-1", x + w - r, y + r, r, -PI / 2, 0),
                  line("line-2", x + w, y + r, x + w, y + h - r),  arc("arc-2", x + w - r, y + h - r, r, 0, PI / 2),
                  line("line-3", x + w - r, y + h, x + r, y + h),  arc("arc-3", x + r, y + h - r, r, PI / 2, PI),
                  line("line-4", x, y + h - r, x, y + r),          arc("arc-4", x + r, y + r, r, PI, 3 * PI / 2)};
    return s;
}

void block_on_top(Work &work, double size, double height) {
    work.good(commands::part("Box"));
    EXPECT_EQ(work.sketch(fixtures::rectangle(0, 0, size, size)), "ok");
    EXPECT_EQ(work.extrude("sketch-1", work.regions("sketch-1").front(), R"("distance":)" + std::to_string(height)), "ok");
}

const std::string TOP = "extrude-1/region(line-1,line-2,line-3,line-4)/end";

} // namespace

// R-FEAT-002 TC-1: the distance follows its parameter, and the start and the direction move the solid.
TEST(extrude_sketch, distance_start_and_direction) {
    Work work;
    work.good(commands::part("Body"));
    work.good(commands::make("add_parameter", R"({"name":"body_h","formula":"70 mm"})"));
    ASSERT_EQ(work.sketch(rounded(0, 0, 90, 60, 8)), "ok");
    const auto region = work.regions("sketch-1").front();
    ASSERT_EQ(work.extrude("sketch-1", region, R"("distance":"body_h")"), "ok");
    ASSERT_EQ(work.extrude("sketch-1", region, R"("distance":"body_h","offset":2)"), "ok");
    ASSERT_EQ(work.extrude("sketch-1", region, R"("distance":70,"direction":"symmetric")"), "ok");
    const double volume = (90 * 60 - (4 - PI) * 64) * 70;
    const std::vector<std::pair<double, double>> heights{{0, 70}, {2, 72}, {-35, 35}};
    for (int i = 1; i <= 3; ++i) {
        const auto made = work.measures("extrude-" + std::to_string(i));
        EXPECT_NEAR(made.volume, volume, 0.01) << i;
        EXPECT_NEAR(made.volume, 374154.335, 0.01) << i;
        EXPECT_NEAR(made.low.z, heights[i - 1].first, 1e-6) << i;
        EXPECT_NEAR(made.high.z, heights[i - 1].second, 1e-6) << i;
    }
    work.good(commands::make("edit_parameter", R"({"parameter":"parameter-1","formula":"80 mm"})"));
    EXPECT_NEAR(work.measures("extrude-1").high.z, 80, 1e-6);
}

// R-FEAT-002 TC-2: a taper makes the section smaller as it goes; a taper too steep says where the sides meet.
TEST(extrude_sketch, taper) {
    Work work;
    work.good(commands::part("Body"));
    ASSERT_EQ(work.sketch(fixtures::rectangle(0, 0, 40, 40)), "ok");
    ASSERT_EQ(work.extrude("sketch-1", work.regions("sketch-1").front(), R"("distance":20,"taper":3)"), "ok");
    const auto made = work.measures("extrude-1");
    EXPECT_NEAR(made.high.z, 20, 1e-6);
    const double top = 40 - 2 * 20 * std::tan(3 * PI / 180);
    EXPECT_NEAR(top, 37.904, 0.0005);
    EXPECT_NEAR(made.volume, 30352.248, 0.01);
    work.good(commands::make("edit_extrude", R"({"feature":"extrude-1","taper":45})"));
    const auto closes = work.failure("extrude-1");
    EXPECT_EQ(closes.error, Error::taper_closes) << closes.reason;
    ASSERT_TRUE(closes.value);
    EXPECT_NEAR(*closes.value, 20, 1e-6);
}

// R-FEAT-002 TC-3: what an extrude does to the body the sketch lies on.
TEST(extrude_sketch, operations) {
    const auto on_top = [](Work &work, const std::string &more) {
        block_on_top(work, 40, 10);
        // A 20 x 10 region on the top whose long side is in line with a side of the block, wherever the x axis of the face is.
        EXPECT_EQ(work.sketch(fixtures::rectangle(-10, 10, 20, 10), R"({"face":)" + face("extrude-1", TOP) + "}"), "ok");
        EXPECT_EQ(work.extrude("sketch-2", work.regions("sketch-2").front(), more), "ok");
    };
    {
        Work work;
        on_top(work, R"("distance":5,"operation":"join")");
        const auto made = work.measures("extrude-1");
        EXPECT_NEAR(made.volume, 17000, 1e-6);
        EXPECT_EQ(made.faces, 10); // the side of the boss in line with that of the block is one face with it
    }
    {
        Work work;
        on_top(work, R"("distance":5,"operation":"cut","reverse":true)");
        EXPECT_NEAR(work.measures("extrude-1").volume, 15000, 1e-6);
    }
    {
        Work work;
        on_top(work, R"("distance":10,"operation":"intersect","reverse":true)");
        EXPECT_NEAR(work.measures("extrude-1").volume, 2000, 1e-6);
    }
    {
        Work work;
        on_top(work, R"("distance":5)");
        EXPECT_NEAR(work.measures("extrude-1").volume, 16000, 1e-6);
        EXPECT_NEAR(work.measures("extrude-2").volume, 1000, 1e-6);
    }
    Work work;
    on_top(work, R"("distance":5,"operation":"cut")");
    const auto nothing = work.failure("extrude-1");
    EXPECT_EQ(nothing.error, Error::touches_nothing) << nothing.reason;
    EXPECT_EQ(nothing.reason, "Nothing to cut here.");
}

// R-FEAT-002 TC-4: To face follows the face, and says so when the shape no longer reaches it.
TEST(extrude_sketch, to_face) {
    Work work;
    work.good(commands::part("Body"));
    work.good(commands::make("add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})"));
    auto high = fixtures::rectangle(0, 0, 20, 20);
    // Sided sizes, so that the solver moves the square without turning it over.
    rule(high, "horizontal_distance", {start("line-1"), fixtures::end("line-1")}, 20);
    rule(high, "vertical_distance", {start("line-2"), fixtures::end("line-2")}, 20);
    rule(high, "horizontal_distance", {start("line-1")}, 0); // c-11
    rule(high, "vertical_distance", {start("line-1")}, 0);
    ASSERT_EQ(work.sketch(high, R"({"plane":"top","offset":20})"), "ok");
    ASSERT_EQ(work.extrude("sketch-1", work.regions("sketch-1").front(), R"("distance":10)"), "ok"); // extrude-2, Z 20 to 30
    ASSERT_EQ(work.sketch(fixtures::rectangle(5, 5, 10, 10)), "ok");
    ASSERT_EQ(work.extrude("sketch-2", work.regions("sketch-2").front(),
                           R"("distance":1,"toFace":)" + face("extrude-2", "extrude-2/region(line-1,line-2,line-3,line-4)/end")),
              "ok");
    EXPECT_NEAR(work.measures("extrude-3").high.z, 30, 1e-6);
    EXPECT_NEAR(work.measures("extrude-3").low.z, 0, 1e-6);
    work.good(commands::make("edit_extrude", R"({"feature":"extrude-2","distance":20})"));
    EXPECT_NEAR(work.measures("extrude-3").high.z, 40, 1e-6);
    work.good(commands::make("change_rule", R"({"feature":"sketch-1","rule":"c-11","value":100})"));
    const auto missed = work.failure("extrude-3");
    EXPECT_EQ(missed.error, Error::end_not_met) << missed.reason;
}

// R-FEAT-003 TC-1: faces move along their normals; a hole grows when its face is pushed into the material.
TEST(push_pull, moves_flat_and_round_faces) {
    Work work;
    work.good(commands::part("Box"));
    auto drawn = fixtures::rectangle(0, 0, 40, 30);
    drawn.entities.push_back(fixtures::circle("circle-1", 20, 15, 5));
    ASSERT_EQ(work.sketch(drawn), "ok");
    ASSERT_EQ(work.extrude("sketch-1", work.regions("sketch-1").front(), R"("distance":20)"), "ok");
    ASSERT_EQ(work.run(commands::make("add_push_pull", R"({"faces":[)" + face("extrude-1", TOP) + R"(],"distance":5})")), "ok");
    EXPECT_NEAR(work.measures("extrude-1").high.z, 25, 1e-6);
    ASSERT_EQ(work.run(commands::make("add_push_pull", R"({"faces":[)" + face("extrude-1", "extrude-1/circle-1/side") +
                                                           R"(],"distance":-1})")),
              "ok");
    const auto made = work.measures("extrude-1");
    EXPECT_NEAR(made.volume, (1200 - PI * 36) * 25, 1e-6);
    EXPECT_NEAR(made.volume, 27172.567, 0.001);
}

// R-FEAT-003 TC-2: the sides of a tapered block go on in their own planes.
TEST(push_pull, a_tapered_side_goes_on) {
    Work work;
    work.good(commands::part("Box"));
    ASSERT_EQ(work.sketch(fixtures::rectangle(0, 0, 40, 40)), "ok");
    ASSERT_EQ(work.extrude("sketch-1", work.regions("sketch-1").front(), R"("distance":20,"taper":3)"), "ok");
    ASSERT_EQ(work.run(commands::make("add_push_pull", R"({"faces":[)" + face("extrude-1", TOP) + R"(],"distance":5})")), "ok");
    const auto made = work.measures("extrude-1");
    EXPECT_NEAR(made.high.z, 25, 1e-6);
    // The top is a square; its side, from the volume of the frustum: V = h/3 (A + sqrt(A a) + a).
    const double bottom = 40 * 40, h = 25, v = made.volume;
    // a + sqrt(A a) + A = 3V/h, a square in s = sqrt(a): s^2 + 40 s + (A - 3V/h) = 0
    const double s = (-40 + std::sqrt(1600 - 4 * (bottom - 3 * v / h))) / 2;
    EXPECT_NEAR(s, 40 - 2 * 25 * std::tan(3 * PI / 180), 1e-6);
    EXPECT_NEAR(s, 37.380, 0.001);
}

// R-FEAT-003 TC-3: push-pulls are steps of their own, kept when the sketch changes.
TEST(push_pull, steps_stay_when_the_sketch_changes) {
    Work work;
    work.good(commands::part("Box"));
    auto drawn = fixtures::rectangle(0, 0, 40, 30);
    rule(drawn, "length", {whole("line-1")}, 40); // c-9
    ASSERT_EQ(work.sketch(drawn), "ok");
    ASSERT_EQ(work.extrude("sketch-1", work.regions("sketch-1").front(), R"("distance":20)"), "ok");
    const auto right = R"({"faces":[)" + face("extrude-1", "extrude-1/line-2/side");
    ASSERT_EQ(work.run(commands::make("add_push_pull", right + R"(],"distance":5})")), "ok");
    ASSERT_EQ(work.run(commands::make("add_push_pull", right + R"(],"distance":3})")), "ok");
    work.good(commands::make("change_rule", R"({"feature":"sketch-1","rule":"c-9","value":50})"));
    const auto all = work.results();
    const auto &body = work.body(all, "extrude-1");
    ASSERT_EQ(body.steps.size(), 3u);
    EXPECT_EQ(body.steps[1].name, "Push-pull 1");
    EXPECT_EQ(body.steps[2].name, "Push-pull 2");
    const auto made = work.measures("extrude-1");
    EXPECT_NEAR(made.high.x - made.low.x, 58, 1e-6);
    EXPECT_NEAR(made.high.z - made.low.z, 20, 1e-6);
}

// R-FEAT-003 TC-4: a push past the opposite side says how far it can go, and the body stays as it was.
TEST(push_pull, says_how_far_a_face_can_go) {
    Work work;
    work.good(commands::part("Box"));
    ASSERT_EQ(work.sketch(fixtures::rectangle(0, 0, 40, 30)), "ok");
    ASSERT_EQ(work.extrude("sketch-1", work.regions("sketch-1").front(), R"("distance":20)"), "ok");
    const auto before = work.measures("extrude-1");
    const auto good = work.results();
    ASSERT_EQ(work.run(commands::make("add_push_pull", R"({"faces":[)" + face("extrude-1", TOP) + R"(],"distance":-20})")), "ok");
    eval::How how{.cache = work.cache};
    how.last_good = &good;
    const auto now = *eval::evaluate(eval::plan_of(work.model()), how);
    const auto *body = now.body("extrude-1");
    ASSERT_NE(body, nullptr);
    ASSERT_EQ(body->steps.size(), 2u);
    ASSERT_TRUE(body->steps[1].failure);
    const auto &failed = *body->steps[1].failure;
    EXPECT_EQ(failed.error, Error::face_vanishes) << failed.reason;
    ASSERT_TRUE(failed.value);
    EXPECT_NEAR(*failed.value, 20, 1e-6);
    EXPECT_FALSE(body->up_to_date);
    ASSERT_TRUE(body->solid); // the body as it was before the push
    EXPECT_NEAR(kernel::measure(body->solid->shape)->volume, before.volume, 1e-6);
}

// R-FEAT-004 TC-1: a region matches the same outline turned and mirrored, and nothing 0.01 mm off.
TEST(matching_regions, same_outline_turned_or_mirrored) {
    // An L of 30 by 20 with legs 10 wide, drawn from (x, y) by turning (a, b) = (cos, sin) and mirroring when m is -1.
    sketch::Sketch drawn;
    int n = 0;
    const auto el = [&](double x, double y, double a, double b, double m, double longer) {
        const std::vector<std::pair<double, double>> corners{{0, 0}, {30 + longer, 0}, {30 + longer, 10}, {10, 10}, {10, 20}, {0, 20}};
        std::vector<std::pair<double, double>> at;
        for (const auto &[u, v0] : corners) {
            const double v = m * v0;
            at.push_back({x + a * u - b * v, y + b * u + a * v});
        }
        for (std::size_t i = 0; i < at.size(); ++i) {
            const auto &p = at[i], &q = at[(i + 1) % at.size()];
            drawn.entities.push_back(line("line-" + std::to_string(++n), p.first, p.second, q.first, q.second));
        }
    };
    el(0, 0, 1, 0, 1, 0);       // the L
    el(100, 50, 1, 0, -1, 0);   // its mirror
    el(200, 0, 0, 1, 1, 0);     // turned by 90 degrees
    el(300, 0, 1, 0, 1, 0.01);  // 0.01 mm longer
    const auto found = sketch::regions(drawn);
    ASSERT_EQ(found.list.size(), 4u);
    const auto named = [&](int first) {
        for (const auto &region : found.list)
            if (std::ranges::find(region.entities, "line-" + std::to_string(first)) != region.entities.end())
                return region.name;
        return std::string();
    };
    auto matches = sketch::matching(found, named(1));
    std::sort(matches.begin(), matches.end());
    std::vector<std::string> wanted{named(7), named(13)};
    std::sort(wanted.begin(), wanted.end());
    EXPECT_EQ(matches, wanted);
}

// What the commands refuse, with the reason, before anything is built.
TEST(push_pull, commands_say_what_is_missing) {
    Work work;
    work.good(commands::part("Box"));
    ASSERT_EQ(work.sketch(fixtures::rectangle(0, 0, 40, 30)), "ok");
    EXPECT_EQ(work.run(commands::make("add_extrude", R"({"part":"part-1","distance":5})")),
              "An extrude takes either `sketch` and `regions`, or `width` and `depth`.");
    EXPECT_EQ(work.run(commands::make("add_extrude", R"({"part":"part-1","width":5,"distance":5})")), "A block takes both `width` and `depth`.");
    EXPECT_EQ(work.run(commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","distance":5})")),
              "An extrude of a sketch takes `regions`.");
    EXPECT_EQ(work.extrude("sketch-1", work.regions("sketch-1").front(), R"("distance":5,"direction":"two_distances")"),
              "Two distances take `distance2`.");
    ASSERT_EQ(work.extrude("sketch-1", work.regions("sketch-1").front(), R"("distance":5)"), "ok");
    ASSERT_EQ(work.extrude("sketch-1", work.regions("sketch-1").front(), R"("distance":5,"offset":10)"), "ok");
    EXPECT_EQ(work.run(commands::make("add_push_pull", R"({"faces":[)" + face("extrude-1", TOP) + "," + face("extrude-2", TOP) +
                                                           R"(],"distance":1})")),
              "The faces of one push-pull are on one body: extrude-1 and extrude-2");
    // A push takes a negative distance; an extrude's offset may be below the sketch too, its distance not.
    EXPECT_EQ(work.run(commands::make("add_push_pull", R"({"faces":[)" + face("extrude-1", TOP) + R"(],"distance":-1})")), "ok");
    EXPECT_EQ(work.run(commands::make("edit_extrude", R"({"feature":"extrude-2","offset":-3})")), "ok");
    EXPECT_NE(work.run(commands::make("edit_extrude", R"({"feature":"extrude-2","distance":-3})")), "ok");
    EXPECT_EQ(work.run(commands::make("edit_push_pull", R"({"feature":"extrude-1","distance":2})")), "`args.feature` is not a push-pull: extrude-1");
}

// The views the tool reads: the name of a clicked face, and the regions that match one (R-FEAT-003 C1, R-FEAT-004 C1).
TEST(extrude_views, name_a_face_and_find_matching_regions) {
    core::Session session;
    const auto run = [&](const std::string &command) {
        const auto done = session.execute(command);
        ASSERT_FALSE(std::holds_alternative<core::Refusal>(done)) << std::get<core::Refusal>(done).reason;
    };
    const auto read = [&](const std::string &view, const std::string &args) {
        auto value = core::views().at(view).read(session, *json::parse(args));
        EXPECT_EQ(schema::check(value, *schema::definition("view:" + view)).value_or(""), "") << json::write(value);
        EXPECT_EQ(schema::check(*json::parse(args), *schema::definition("query:" + view)).value_or(""), "") << args;
        return value;
    };
    run(commands::part("Box"));
    run(commands::extrude("part-1", 40, 20, 10));
    std::set<std::string> names;
    for (int face = 1; face <= 6; ++face) {
        const auto found = read("face_name", R"({"body":"extrude-1","face":)" + std::to_string(face) + "}");
        ASSERT_TRUE(found.member("face")) << json::write(found);
        EXPECT_TRUE(*found.member("flat")->as<bool>());
        EXPECT_EQ(*found.member("face")->member("feature")->as<std::string>(), "extrude-1");
        names.insert(*found.member("face")->member("path")->as<std::string>());
    }
    EXPECT_EQ(names.size(), 6u);
    EXPECT_TRUE(names.contains(TOP));
    EXPECT_EQ(*read("face_name", R"({"body":"extrude-1","face":7})").member("problem")->as<std::string>(), "The body has no such face.");
    EXPECT_EQ(*read("face_name", R"({"body":"extrude-9","face":1})").member("problem")->as<std::string>(), "There is no body extrude-9.");

    sketch::Sketch drawn;
    drawn.entities = {fixtures::circle("circle-1", 0, 0, 5), fixtures::circle("circle-2", 20, 0, 5), fixtures::circle("circle-3", 40, 0, 6)};
    const json::Value shapes{sketch::to_json(drawn)};
    run(commands::make("add_sketch", R"({"part":"part-1","entities":)" + json::write(*shapes.member("entities")) +
                       R"(,"constraints":[]})"));
    const auto matching = read("matching_regions", R"({"sketch":"sketch-1","region":"circle-1"})");
    const auto *list = matching.member("regions")->as<json::Array>();
    ASSERT_EQ(list->size(), 1u) << json::write(matching);
    EXPECT_EQ(*(*list)[0].as<std::string>(), "circle-2");
    EXPECT_EQ(*read("matching_regions", R"({"sketch":"sketch-9","region":"circle-1"})").member("problem")->as<std::string>(),
              "There is no sketch sketch-9.");
}
