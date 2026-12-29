// Part + mount: what holds a part is one step of the part it sits on (R-ASM-007).
#include <string>

#include <gtest/gtest.h>

#include "core/eval/evaluator.h"
#include "core/eval/plan.h"
#include "core/history/history.h"
#include "core/json.h"
#include "core/kernel/measure.h"
#include "core/kernel/thread.h"
#include "core/library/insert_commands.h"
#include "core/schema.h"
#include "core/session.h"
#include "insert_work.h"

namespace {

using namespace insert_work;

// A stand-in for an N20 gear motor on a wall: a shaft hole of 4 mm through the wall, and a clip of two cheeks, 2 x 10 x 8 mm
// each, 12 mm apart, that stand on the wall.
std::string n20() {
    return changed(builtin("disc-magnet"), [](Value &file) {
        at(file, "id") = text("n20");
        at(file, "name") = text("N20 motor");
        at(file, "sizes") = Value{Array{Value{Object{{"name", text("N20")}, {"values", Value{Object{{"outside", text("12 mm")}, {"h", text("25 mm")}}}}}}}};
        const auto cheek = [](const std::string &x) {
            return Value{Object{{"shape", text("slot")}, {"diameter", text("2 mm")}, {"length", text("10 mm")}, {"top", text("8 mm")}, {"depth", text("8 mm")},
                                {"x", text(x)}, {"y", text("0 mm")}}};
        };
        at(file, "footprint") = Value{Array{cut("4 mm", "10 mm")}};
        at(file, "mount") = Value{Object{{"name", text("Motor mount")}, {"add", Value{Array{cheek("7 mm"), cheek("-7 mm")}}}}};
        auto &metadata = at(file, "metadata");
        at(metadata, "bom") = text("N20 gear motor");
        at(metadata, "bought") = Value{true};
    });
}

const double WALL = 80.0 * 80 * 6, HOLE = PI * 4 * 6, CLIP = 2 * 2.0 * 10 * 8;

std::string on_wall(double x, double y) { return R"("as":"mount",)" + place(x, y, 6) + R"(,"joint":)" + TOP; }

double volume(const Work &work, const std::string &body) { return work.measures(body).volume; }

// The view `history`, as a window reads it.
Value read_history(const Work &work) {
    const core::Session session(core::Project{work.model(), nullptr});
    for (const auto &view : core::history::views())
        if (view.name == std::string_view("history")) {
            auto result = view.read(session, Value{Object{}});
            EXPECT_EQ(schema::check(result, *schema::definition("view:history")).value_or(""), "");
            return result;
        }
    return {};
}

const Value *step(const Value &history, const std::string &id) {
    for (const auto &part : *history.member("parts")->as<Array>())
        for (const auto &one : *part.member("steps")->as<Array>())
            if (*one.member("id")->as<std::string>() == id)
                return &one;
    return nullptr;
}

} // namespace

// R-ASM-007 TC-1
TEST(mount, is_one_step_with_its_hole_and_its_clip) {
    Work work;
    bracket(work);
    EXPECT_EQ(work.insert(n20(), on_wall(40, 40)), "ok");
    ASSERT_EQ(work.footprints().size(), 1U);
    const auto mount = work.footprints().front();
    EXPECT_EQ(core::attach::feature_of(work.model(), mount)->name, "Motor mount");
    EXPECT_NEAR(volume(work, "extrude-1"), WALL - HOLE + CLIP, 0.5);
    const auto count = work.model().parts.size();

    work.good(commands::make("suppress_steps", R"({"features":[")" + mount + R"("],"suppressed":true})"));
    EXPECT_NEAR(volume(work, "extrude-1"), WALL, 1e-6);
    EXPECT_EQ(work.model().parts.size(), count);
    work.good(commands::make("suppress_steps", R"({"features":[")" + mount + R"("],"suppressed":false})"));
    EXPECT_NEAR(volume(work, "extrude-1"), WALL - HOLE + CLIP, 0.5);
}

// R-ASM-007 TC-2
TEST(mount, moves_with_its_part_and_is_switched_off_when_the_part_goes) {
    Work work;
    bracket(work);
    EXPECT_EQ(work.insert(n20(), on_wall(40, 40)), "ok");
    const auto mount = work.footprints().front();
    EXPECT_FALSE(work.first_material("extrude-1", 40, 40, 20));
    work.edit("library_part-1", place(40, 45, 6));
    EXPECT_EQ(work.footprints(), std::vector<std::string>{mount});
    EXPECT_FALSE(work.first_material("extrude-1", 40, 45, 20));
    EXPECT_NEAR(work.first_material("extrude-1", 47, 49.5, 20).value_or(0), 6, 1e-6); // the clip, 8 high on z = 6
    EXPECT_NEAR(work.first_material("extrude-1", 47, 35.5, 20).value_or(0), 14, 1e-6);

    work.good(commands::make("delete_feature", R"({"feature":"library_part-1"})"));
    const auto left = core::attach::feature_of(work.model(), mount);
    ASSERT_TRUE(left);
    EXPECT_TRUE(left->suppressed);
    EXPECT_NEAR(volume(work, "extrude-1"), WALL, 1e-6);
    const auto history = read_history(work);
    const auto *said = step(history, mount)->member("gone");
    ASSERT_NE(said, nullptr);
    EXPECT_EQ(*said->as<std::string>(), "The part that Motor mount belongs to was deleted.");
    work.good(commands::make("delete_feature", R"({"feature":")" + mount + R"("})"));
    EXPECT_TRUE(work.footprints().empty());
}

// R-ASM-007 TC-3
TEST(mount, fails_with_its_reason_when_it_no_longer_fits) {
    Work work;
    bracket(work);
    EXPECT_EQ(work.insert(n20(), on_wall(40, 40)), "ok");
    const auto good = *eval::evaluate(eval::plan_of(work.model()), {.cache = work.cache});
    work.edit("library_part-1", place(73.5, 40, 6)); // a cheek from 79.5 to 81.5, the wall ends at 80
    const auto after = *eval::evaluate(eval::plan_of(work.model()), {.cache = work.cache, .last_good = &good});
    const auto *wall = after.body("extrude-1");
    ASSERT_TRUE(wall && wall->solid);
    EXPECT_FALSE(wall->up_to_date);
    EXPECT_NEAR(kernel::measure(wall->solid->shape)->volume, WALL - HOLE + CLIP, 0.5); // as it was, with no hole at the new place
    EXPECT_NEAR(kernel::crossings(wall->solid->shape, {73.5, 40, 20}, {0, 0, -1})->front(), 14, 1e-6);
    std::string why;
    for (const auto &one : wall->steps)
        if (one.failure)
            why = one.failure->reason;
    EXPECT_EQ(why, "What holds N20 motor does not stand on the body with all of its foot any longer.");
}

TEST(mount, only_a_part_with_a_mount_has_the_mode) {
    Work work;
    bracket(work);
    EXPECT_NE(work.run(commands::make("insert_part", R"({"file":)" + json::write(text(nema17())) + "," + on_wall(40, 40) + "}")).find("has no mount"),
              std::string::npos);
}

// The one of HackCAD's own library: a shaft hole of 4.4 mm and two of 2 mm for its screws, and two walls beside it, 2 x 10 x 8 mm each.
TEST(mount, the_gear_motor_brings_its_own) {
    Work work;
    bracket(work);
    ASSERT_EQ(work.insert(builtin("gear-motor-n20").text, R"("size":"Up to 380:1",)" + on_wall(40, 40)), "ok");
    const double holes = PI * 2.2 * 2.2 * 6 + 2 * PI * 6;
    EXPECT_NEAR(volume(work, "extrude-1"), WALL - holes + CLIP, 0.5);
    const auto view = core::library_commands::inserted_parts(work.model()); // the panel offers the mount for a part that says it has one
    const auto &parts = *view.member("parts")->as<json::Array>();
    ASSERT_EQ(parts.size(), 1u);
    EXPECT_TRUE(parts.front().member("mount"));
}
