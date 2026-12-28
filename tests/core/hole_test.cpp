// Holes and threads (R-FEAT-016, R-FEAT-017), through the commands that a member's clicks become.
#include "core/eval/evaluator.h"
#include "core/eval/plan.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/kernel/measure.h"
#include "core/kernel/thread.h"
#include "hackcad/hc_api.h"

#include <cmath>
#include <cstdint>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"

namespace {

constexpr double PI = std::numbers::pi;
const std::string TOP = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";

double radians(double degrees) { return degrees * PI / 180; }

// A block with its corner in the origin, given commands as a member would, and what its body comes to.
struct Work : commands::Work {
    mutable eval::Cache cache;

    Work(double width, double depth, double height) {
        good(commands::part("Box"));
        good(commands::extrude("part-1", width, depth, height));
    }
    std::string hole(const std::string &settings) {
        return run(commands::make("add_hole", R"({"part":"part-1","face":)" + TOP + "," + settings + "}"));
    }
    eval::BodyReport body() const {
        const auto all = *eval::evaluate(eval::plan_of(model()), {.cache = cache});
        const auto *found = all.body("extrude-1");
        EXPECT_NE(found, nullptr);
        return found ? *found : eval::BodyReport{};
    }
    std::shared_ptr<const eval::Solid> solid() const {
        const auto made = body();
        EXPECT_TRUE(made.up_to_date) << made.failed;
        return made.solid;
    }
    const kernel::Shape &shape() const {
        kept = solid();
        return kept->shape;
    }
    mutable std::shared_ptr<const eval::Solid> kept;
    double volume() const { return kernel::measure(shape())->volume; }
    // How far down from the top (z = height) a line at (x, y) first meets material; nothing when it meets none.
    std::optional<double> material(double x, double y, double height) const {
        const auto along = kernel::crossings(shape(), {x, y, height + 1}, {0, 0, -1});
        EXPECT_TRUE(along);
        if (!along || along->empty())
            return std::nullopt;
        return along->front() - 1;
    }
    // A face of the body by its name.
    std::optional<kernel::Size> face(const std::string &name) const {
        const auto made = body();
        if (!made.solid)
            return std::nullopt;
        for (std::size_t i = 0; i < made.solid->faces.size(); ++i)
            for (const auto &one : made.solid->faces[i])
                if (one == name)
                    return *kernel::size_of(made.solid->shape, kernel::Part::face, static_cast<std::uint32_t>(i + 1));
        ADD_FAILURE() << "no face " << name;
        return std::nullopt;
    }
};

double cone(double radius, double angle) { return radius / std::tan(radians(angle / 2)); }

} // namespace

// R-FEAT-016 TC-1: library sizes on an 80 x 40 x 10 block.
TEST(hole, sizes_from_the_library) {
    {
        Work work(80, 40, 10);
        const double before = work.volume();
        EXPECT_EQ(work.hole(R"("kind":"simple","size":"M3","through":true,"positions":[{"x":40,"y":20}])"), "ok");
        EXPECT_NEAR(before - work.volume(), 90.792, 1e-3) << "an M3 clearance hole is 3.4 across, through 10 mm";
    }
    {
        Work work(80, 40, 10);
        EXPECT_EQ(work.hole(R"("kind":"tapped","size":"M5","depth":8,"positions":[{"x":40,"y":20}])"), "ok");
        const double tip = cone(2.1, 118);
        EXPECT_NEAR(*work.material(40, 20, 10), 8 + tip, 1e-6) << "a 118 degree point below 8 mm";
        EXPECT_NEAR(*work.material(42, 20, 10), 8 + cone(0.1, 118), 1e-6) << "the bore is 4.2 across";
        EXPECT_NEAR(*work.material(42.2, 20, 10), 0, 1e-6);
    }
    {
        Work work(80, 40, 10);
        EXPECT_EQ(work.hole(R"("kind":"insert","size":"M3","positions":[{"x":40,"y":20}])"), "ok");
        EXPECT_NEAR(*work.material(41.9, 20, 10), 5.7, 1e-6) << "the M3 insert's hole, 4 across and 5.7 deep, flat";
        EXPECT_NEAR(*work.material(40, 20, 10), 5.7, 1e-6);
        EXPECT_NEAR(*work.material(42.1, 20, 10), 0, 1e-6);
    }
    {
        Work work(80, 40, 10);
        EXPECT_EQ(work.hole(R"("kind":"counterbore","size":"M3","through":true,"positions":[{"x":40,"y":20}])"), "ok");
        // ISO 4762 M3: a head 5.5 across and 3 high goes in whole.
        EXPECT_GE(*work.material(42.75, 20, 10), 3) << "the head's edge is below the surface";
        EXPECT_FALSE(work.material(41.65, 20, 10)) << "the screw passes through";
        EXPECT_NEAR(*work.material(42.9, 20, 10), 3.2, 1e-6) << "the counterbore is 6 across, 3.2 deep";
    }
}

// R-FEAT-016 TC-2: a #10 countersink is as wide as the flat head at the surface, at 82 degrees.
TEST(hole, countersink) {
    Work work(80, 40, 10);
    EXPECT_EQ(work.hole(R"("kind":"countersink","size":"#10","through":true,"positions":[{"x":40,"y":20}])"), "ok");
    const double at3 = *work.material(43, 20, 10), at4 = *work.material(44, 20, 10);
    const double half = std::atan(1 / (at3 - at4));
    EXPECT_NEAR(2 * half * 180 / PI, 82, 0.01);
    EXPECT_NEAR(2 * (4 + at4 * std::tan(half)), 0.385 * 25.4, 0.01);
}

// R-FEAT-016 TC-3: four holes on a bolt circle centred on a large hole's edge follow it when it moves.
TEST(hole, positions_follow_a_round_edge) {
    Work work(600, 500, 19);
    EXPECT_EQ(work.hole(R"("kind":"simple","size":"custom","diameter":38.1,"through":true,"positions":[{"x":300,"y":250}])"), "ok");
    const std::string rim =
        R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end+hole-1/point-1/bore"})";
    std::string around;
    for (const double angle : {45, 135, 225, 315})
        around += std::string(around.empty() ? "" : ",") + R"({"edge":)" + rim + R"(,"radius":69.85,"angle":)" + std::to_string(angle) + "}";
    EXPECT_EQ(work.hole(R"("kind":"simple","size":"custom","diameter":8,"through":true,"positions":[)" + around + "]"), "ok");
    const auto holes_around = [&](double x) {
        for (const double angle : {45, 135, 225, 315}) {
            const double hx = x + 69.85 * std::cos(radians(angle)), hy = 250 + 69.85 * std::sin(radians(angle));
            EXPECT_FALSE(work.material(hx, hy, 19)) << "a hole at " << angle << " degrees around x = " << x;
            EXPECT_FALSE(work.material(hx + 3.9 * std::cos(radians(angle)), hy + 3.9 * std::sin(radians(angle)), 19));
            EXPECT_TRUE(work.material(hx + 4.1 * std::cos(radians(angle)), hy + 4.1 * std::sin(radians(angle)), 19));
        }
    };
    holes_around(300);
    EXPECT_EQ(work.run(commands::make("edit_hole", R"({"feature":"hole-1","positions":[{"x":320,"y":250}]})")), "ok");
    holes_around(320);
    for (const double angle : {45, 135, 225, 315})
        EXPECT_TRUE(work.material(300 + 69.85 * std::cos(radians(angle)), 250 + 69.85 * std::sin(radians(angle)), 19))
            << "no hole left at the old place at " << angle << " degrees";
}

// R-FEAT-016 TC-4: an M3 slot of plus or minus 1.5 at 30 degrees.
TEST(hole, slot) {
    Work work(80, 40, 10);
    EXPECT_EQ(work.hole(R"("kind":"slot","size":"M3","through":true,"length":1.5,"angle":30,"positions":[{"x":40,"y":20}])"), "ok");
    const auto one = work.face("hole-1/point-1/side-2/bore"), other = work.face("hole-1/point-1/side-4/bore");
    ASSERT_TRUE(one && other && one->centre && other->centre);
    EXPECT_NEAR(*one->radius * 2, 3.4, 1e-6) << "as wide as an M3 clearance hole";
    const double dx = one->centre->x - other->centre->x, dy = one->centre->y - other->centre->y;
    EXPECT_NEAR(std::hypot(dx, dy), 3, 1e-6) << "the centres are 3 apart";
    EXPECT_NEAR(std::atan2(dy, dx) * 180 / PI, 30, 0.01);
}

// R-FEAT-016 C8: a blind hole that comes out on the other side is built and marked; one beside the part is not built.
TEST(hole, breaks_through_or_misses) {
    Work work(80, 40, 10);
    EXPECT_EQ(work.hole(R"("kind":"simple","size":"M3","depth":12,"positions":[{"x":40,"y":20}])"), "ok");
    const auto made = work.body();
    ASSERT_TRUE(made.up_to_date) << made.failed;
    EXPECT_EQ(made.steps.back().state, eval::State::check);
    EXPECT_EQ(made.steps.back().check, "Breaks through the other side.");

    EXPECT_EQ(work.run(commands::make("edit_hole", R"({"feature":"hole-1","positions":[{"x":100,"y":20}]})")), "ok");
    const auto missed = work.body();
    EXPECT_FALSE(missed.up_to_date);
    ASSERT_TRUE(missed.steps.back().failure);
    EXPECT_EQ(missed.steps.back().failure->reason, "This hole misses the part.");
}

// R-FEAT-016 C9, TC-7: settings that do not go together are refused.
TEST(hole, refuses_what_does_not_go_together) {
    Work work(80, 40, 10);
    EXPECT_EQ(work.hole(R"("kind":"simple","size":"M99","through":true,"positions":[{"x":40,"y":20}])"), "The library has no size M99.");
    EXPECT_EQ(work.hole(R"("kind":"simple","size":"custom","through":true,"positions":[{"x":40,"y":20}])"),
              "A hole of custom size takes a `diameter`.");
    EXPECT_EQ(work.hole(R"("kind":"simple","size":"M3","positions":[{"x":40,"y":20}])"), "A hole goes `through` or to a `depth`.");
    EXPECT_EQ(work.hole(R"("kind":"simple","size":"M3","through":true,"thread":"modelled","positions":[{"x":40,"y":20}])"),
              "Only a tapped hole for a screw of the library can have a modelled thread.");
}

// R-FEAT-017 TC-1: a thread that is only shown leaves the bore as it is and is recorded for drawings and toolpaths.
TEST(hole, thread_shown_only) {
    std::unique_ptr<hc_context, decltype(&hc_destroy)> context(hc_create(), &hc_destroy);
    ASSERT_EQ(hc_new(context.get()), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_execute(context.get(), commands::part("Box").c_str(), nullptr), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_execute(context.get(), commands::extrude("part-1", 80, 40, 20).c_str(), nullptr), HC_OK) << hc_last_error();
    // The hole names a face of the block: wait for its rebuild, or the command is refused as busy (A-API-1 K5).
    ASSERT_EQ(hc_wait_rebuild(context.get(), 60000), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_execute(context.get(),
                         commands::make("add_hole", R"({"part":"part-1","face":)" + TOP +
                                                        R"(,"kind":"tapped","size":"M5","depth":10,"positions":[{"x":40,"y":20}]})")
                             .c_str(),
                         nullptr),
              HC_OK)
        << hc_last_error();
    ASSERT_EQ(hc_wait_rebuild(context.get(), 30000), HC_OK) << hc_last_error();
    const char *text = nullptr;
    ASSERT_EQ(hc_query(context.get(), "threads", R"({"part":"part-1"})", &text), HC_OK) << hc_last_error();
    const auto read = json::parse(text ? text : "").value_or(json::Value{});
    const auto *threads = read.member("threads");
    ASSERT_TRUE(threads && threads->as<json::Array>()->size() == 1) << (text ? text : "");
    const auto &thread = threads->as<json::Array>()->front();
    EXPECT_EQ(*thread.member("size")->as<std::string>(), "M5");
    EXPECT_DOUBLE_EQ(*thread.member("pitch")->as<double>(), 0.8);
    EXPECT_DOUBLE_EQ(*thread.member("depth")->as<double>(), 10);
    EXPECT_EQ(*thread.member("hand")->as<std::string>(), "right");
    EXPECT_FALSE(*thread.member("modelled")->as<bool>());

    Work work(80, 40, 20);
    const double before = work.volume();
    EXPECT_EQ(work.hole(R"("kind":"tapped","size":"M5","depth":10,"positions":[{"x":40,"y":20}])"), "ok");
    EXPECT_NEAR(before - work.volume(), PI * 2.1 * 2.1 * 10 + PI * 2.1 * 2.1 * cone(2.1, 118) / 3, 1e-3) << "only the 4.2 bore";
}

// R-FEAT-017 C3: a modelled thread cuts its flanks into the tapped hole.
TEST(hole, thread_modelled) {
    Work work(80, 40, 20);
    EXPECT_EQ(work.hole(R"("kind":"tapped","size":"M5","depth":10,"positions":[{"x":40,"y":20}])"), "ok");
    const double plain = work.volume();
    EXPECT_EQ(work.run(commands::make("edit_hole", R"({"feature":"hole-1","thread":"modelled"})")), "ok");
    const double cut = plain - work.volume();
    EXPECT_GT(cut, 10) << "the thread takes material from the wall";
    EXPECT_LT(cut, PI * (2.5 * 2.5 - 2.1 * 2.1) * 10) << "but not more than the ring to its major diameter";
    EXPECT_TRUE(work.face("hole-1/point-1/flank"));
}

// R-FEAT-017 C5, TC-3: with a 0.4 mm nozzle a modelled M3 thread (pitch 0.5) is marked; M8 (pitch 1.25) is not.
TEST(hole, thread_finer_than_the_nozzle) {
    Work work(80, 40, 20);
    EXPECT_EQ(work.run(commands::make("set_printer", R"({"printer":{"id":"P1","name":"P1","values":{"nozzle":0.4}}})")), "ok");
    EXPECT_EQ(work.hole(R"("kind":"tapped","size":"M3","depth":10,"thread":"modelled","positions":[{"x":40,"y":20}])"), "ok");
    const auto fine = work.body();
    ASSERT_TRUE(fine.up_to_date) << fine.failed;
    EXPECT_EQ(fine.steps.back().state, eval::State::check);
    EXPECT_EQ(fine.steps.back().check, "This thread may not print: use a heat-set insert.");

    EXPECT_EQ(work.run(commands::make("edit_hole", R"({"feature":"hole-1","size":"M8"})")), "ok");
    const auto coarse = work.body();
    ASSERT_TRUE(coarse.up_to_date) << coarse.failed;
    EXPECT_NE(coarse.steps.back().state, eval::State::check) << coarse.steps.back().check;
}

// R-FEAT-016 C5: a click on the top face of the block puts a hole where it was clicked, in the face's x and y; a round face takes none.
TEST(hole, place_of_a_click) {
    std::unique_ptr<hc_context, decltype(&hc_destroy)> context(hc_create(), &hc_destroy);
    ASSERT_EQ(hc_new(context.get()), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_execute(context.get(), commands::part("Box").c_str(), nullptr), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_execute(context.get(), commands::extrude("part-1", 80, 40, 20).c_str(), nullptr), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_wait_rebuild(context.get(), 30000), HC_OK) << hc_last_error();
    const auto query = [&](const std::string &view, const std::string &args) {
        const char *text = nullptr;
        EXPECT_EQ(hc_query(context.get(), view.c_str(), args.c_str(), &text), HC_OK) << hc_last_error();
        return json::parse(text ? text : "").value_or(json::Value{});
    };
    int top = 0;
    for (int face = 1; face <= 6 && top == 0; ++face) {
        const auto name = query("face_name", R"({"body":"extrude-1","face":)" + std::to_string(face) + "}");
        const auto *path = name.member("face") ? name.member("face")->member("path") : nullptr;
        if (path && path->as<std::string>()->ends_with("/end"))
            top = face;
    }
    ASSERT_NE(top, 0);
    const auto place = query("hole_place", R"({"body":"extrude-1","face":)" + std::to_string(top) + R"(,"at":[30,12,20]})");
    ASSERT_TRUE(place.member("x")) << json::write(place);
    EXPECT_NEAR(*place.member("x")->as<double>(), 30, 1e-9);
    EXPECT_NEAR(*place.member("y")->as<double>(), 12, 1e-9);
    EXPECT_EQ(*place.member("face")->member("path")->as<std::string>(), "extrude-1/region(line-1,line-2,line-3,line-4)/end");
}

// R-FEAT-016 C5, R-LIB-016 C2: a round edge gives its centre, its face and its name, so that holes around it can follow it.
TEST(hole, place_of_a_round_edge) {
    Work work(80, 40, 20);
    ASSERT_EQ(work.hole(R"("kind":"simple","size":"custom","diameter":16,"through":true,"positions":[{"x":30,"y":22}])"), "ok");
    std::unique_ptr<hc_context, decltype(&hc_destroy)> context(hc_create(), &hc_destroy);
    ASSERT_EQ(hc_new(context.get()), HC_OK) << hc_last_error();
    for (const auto &command : {commands::part("Box"), commands::extrude("part-1", 80, 40, 20),
                                commands::make("add_hole", R"({"part":"part-1","face":)" + TOP +
                                                               R"(,"kind":"simple","size":"custom","diameter":16,"through":true,"positions":[{"x":30,"y":22}]})")})
        ASSERT_EQ(hc_execute(context.get(), command.c_str(), nullptr), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_wait_rebuild(context.get(), 30000), HC_OK) << hc_last_error();
    int round = 0, straight = 0;
    const auto &shape = work.shape();
    for (std::uint32_t edge = 1; const auto size = kernel::size_of(shape, kernel::Part::edge, edge); ++edge) {
        const char *text = nullptr;
        ASSERT_EQ(hc_query(context.get(), "hole_place", (R"({"body":"extrude-1","edge":)" + std::to_string(edge) + "}").c_str(), &text), HC_OK) << hc_last_error();
        const auto place = json::parse(text).value_or(json::Value{});
        if (place.member("problem")) {
            ++straight;
            continue;
        }
        ++round;
        ASSERT_TRUE(place.member("edge")) << text;
        ASSERT_TRUE(place.member("face")) << text;
        // on the underside x or y runs the other way
        EXPECT_NEAR(std::abs(*place.member("x")->as<double>()), 30, 1e-9) << text;
        EXPECT_NEAR(std::abs(*place.member("y")->as<double>()), 22, 1e-9) << text;
    }
    EXPECT_EQ(round, 2) << "the hole's edges above and below";
    EXPECT_GE(straight, 12);
    const char *text = nullptr;
    ASSERT_EQ(hc_query(context.get(), "hole_place", R"({"body":"extrude-1","edge":999})", &text), HC_OK);
    EXPECT_NE(std::string(text).find("The body has no such edge."), std::string::npos);
    EXPECT_NE(hc_query(context.get(), "hole_place", R"({"body":"extrude-1"})", &text), HC_OK) << "neither an edge nor a face";
}
