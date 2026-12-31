// A battery in its pocket: its room, the edges and screws near it, and what a member confirms (R-ELEC-036, TC-1 and the rules behind TC-2).
#include <algorithm>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "core/assembly/placed_parts.h"
#include "core/electronics/battery_check.h"
#include "core/electronics/design_check.h"
#include "core/kernel/sharp.h"
#include "core/schema.h"
#include "insert_work.h"

namespace {

using namespace insert_work;
using core::electronics::BatteryFinding;
using Kind = BatteryFinding::Kind;

constexpr double FLOOR = 6, BATTERY = 8; // the thickness of each

std::string battery_file() { return builtin("lipo-battery").text; }

struct BatteryWork : Work {
    std::string battery = "library_part-1";
    /** The battery of 60 × 40 × 8 mm on a flat floor of 80 × 80 mm, away from its edges. */
    BatteryWork() {
        bracket(*this, FLOOR);
        EXPECT_EQ("ok", insert(battery_file(), R"("as":"mount",)" + place(10, 40, FLOOR) + R"(,"joint":)" + TOP));
        for (const auto &part : model().parts)
            for (const auto &feature : part->features)
                if (feature->type == "library_part")
                    battery = feature->id;
    }
    std::vector<BatteryFinding> look() const {
        const auto never = [] { return false; };
        return core::electronics::check_batteries(model(), assembly::placed_parts(model(), never).value(), never).value();
    }
    std::vector<BatteryFinding> look(Kind kind) const {
        auto all = look();
        std::erase_if(all, [&](const auto &one) { return one.kind != kind; });
        return all;
    }
    /** A board whose lower face is this far above the battery. */
    void board_above(double way) { good(commands::make("add_reference_board", R"({"length":50,"width":30,"below":0,)" + place(40, 40, FLOOR + BATTERY + way) + "}")); }
    /** The rows of the view, which must fit its schema. */
    Array rows() const {
        const auto answer = core::electronics::read_design_check(model(), Value{Object{}}, [] { return false; });
        EXPECT_EQ(schema::check(answer, *schema::definition("view:design_check")).value_or(""), "");
        return *answer.member("rows")->as<Array>();
    }
    std::string level_of(const std::string &state) const {
        for (const auto &row : rows())
            if (const auto *kind = row.member("state"); *row.member("kind")->as<std::string>() == "battery" && *kind->as<std::string>() == state)
                return *row.member("level")->as<std::string>();
        return "none";
    }
    std::string confirm(const std::string &points) { return run(commands::make("confirm_battery", R"({"feature":")" + battery + R"(","points":[)" + points + "]}")); }
};

kernel::Shape moved_by(const kernel::Shape &shape, double x, double y, double z) { return kernel::placed(shape, kernel::shifted({x, y, z}))->shape; }

} // namespace

TEST(BatteryCheck, TC1_the_pocket_has_ribs_with_room_and_two_slots_for_a_strap) {
    const BatteryWork work;
    // 62 × 42 mm between ribs of 2 mm that are 4 mm high, and two slots of 22 × 3 mm through the floor.
    const double ribs = (66.0 * 46 - 62.0 * 42) * 4, slots = 2 * 22.0 * 3 * FLOOR;
    EXPECT_NEAR(work.measures("extrude-1").volume, 80.0 * 80 * FLOOR + ribs - slots, 0.01);
}

TEST(BatteryCheck, TC1_a_board_nearer_than_a_millimetre_is_a_warning) {
    BatteryWork wide;
    wide.board_above(1.2);
    ASSERT_EQ(wide.look(Kind::room).size(), 1U);
    EXPECT_NEAR(wide.look(Kind::room).front().distance, 1.2, 1e-3);
    EXPECT_EQ(wide.level_of("room"), "ok");
    BatteryWork close;
    close.board_above(0.5);
    EXPECT_NEAR(close.look(Kind::room).front().distance, 0.5, 1e-3);
    EXPECT_EQ(close.level_of("room"), "warning");
    BatteryWork inside;
    inside.board_above(-1);
    EXPECT_EQ(inside.level_of("room"), "error");
}

TEST(BatteryCheck, TC1_a_screw_within_five_millimetres_is_named) {
    // Over the middle of the battery with its point down: where it ends is found with a first try far above.
    const auto over = [](BatteryWork &work, double z) { EXPECT_EQ("ok", work.insert(builtin("button-head-screw-metric").text, R"("as":"part",)" + place(40, 40, z))); };
    BatteryWork first, work, away;
    over(first, 60);
    const auto parts = assembly::placed_parts(first.model(), [] { return false; }).value();
    const double at = 60 - (parts.bodies.back().box.low.z - FLOOR - BATTERY);
    over(work, at + 3);
    over(away, at + 6);
    const auto near_one = work.look(Kind::screw);
    ASSERT_EQ(near_one.size(), 1U);
    EXPECT_NEAR(near_one.front().distance, 3, 1e-3);
    EXPECT_FALSE(near_one.front().other.empty());
    EXPECT_EQ(work.level_of("screw"), "warning");
    for (const auto &row : work.rows())
        if (const auto *state = row.member("state"); state && *state->as<std::string>() == "screw")
            EXPECT_FALSE(row.member("other_name")->as<std::string>()->empty());
    EXPECT_TRUE(away.look(Kind::screw).empty());
}

TEST(BatteryCheck, only_edges_sharper_than_a_right_angle_near_the_battery_count) {
    EXPECT_TRUE(BatteryWork().look(Kind::edge).empty()); // the pocket itself has none
    const auto soft = *kernel::box(10, 10, 10), block = *kernel::box(10, 10, 10);
    EXPECT_TRUE(kernel::sharp_edges(moved_by(block, 12, 0, 0), soft, 5)->empty());
    // An inner corner is none, whichever side the battery is on.
    const auto corner = *kernel::combine(kernel::Boolean::cut, *kernel::box(30, 30, 10), moved_by(*kernel::box(30, 30, 10), 12, 12, 0));
    EXPECT_TRUE(kernel::sharp_edges(corner, moved_by(soft, 14, 14, 0), 5)->empty());
    // A wedge, whose edges have 45, 45 and 90 degrees.
    const kernel::Profile triangle{{kernel::Line{{0, 0}, {20, 0}}, kernel::Line{{20, 0}, {0, 20}}, kernel::Line{{0, 20}, {0, 0}}}, {}, {}};
    const auto wedge = *kernel::extrude(triangle, {0, 0, 1}, 10);
    const auto found = *kernel::sharp_edges(moved_by(wedge, -23, 0, 0), soft, 5);
    ASSERT_EQ(found.size(), 1U);
    EXPECT_NEAR(found.front().angle, 45, 0.01);
    EXPECT_NEAR(found.front().distance, 3, 1e-6);
    EXPECT_TRUE(kernel::sharp_edges(moved_by(wedge, -26, 0, 0), soft, 5)->empty());
}

TEST(BatteryCheck, the_points_are_kept_until_the_battery_is_another) {
    BatteryWork work;
    ASSERT_EQ(work.look(Kind::points).size(), 1U);
    EXPECT_TRUE(work.look(Kind::points).front().confirmed.empty());
    EXPECT_EQ(work.level_of("points"), "warning");
    EXPECT_EQ("ok", work.confirm(R"("fuse","protected")"));
    EXPECT_EQ(work.look(Kind::points).front().confirmed, (std::vector<std::string>{"protected", "fuse"}));
    EXPECT_EQ(work.level_of("points"), "warning");
    EXPECT_EQ("ok", work.confirm(R"("protected","fuse","edges")"));
    EXPECT_EQ(work.level_of("points"), "ok");
    // A change of the pocket keeps them, another battery does not.
    EXPECT_EQ("ok", work.edit(work.battery, R"("settings":{"clearance":"1.5 mm"})"));
    EXPECT_EQ(work.level_of("points"), "ok");
    EXPECT_EQ("ok", work.edit(work.battery, R"("size":"Pimoroni 500 mAh")"));
    EXPECT_TRUE(work.look(Kind::points).front().confirmed.empty());
    EXPECT_EQ(work.level_of("points"), "warning");
}

TEST(BatteryCheck, only_a_battery_has_points) {
    BatteryWork work;
    work.board_above(3);
    work.battery = "reference_board-1";
    EXPECT_NE("ok", work.confirm(R"("fuse")"));
}
