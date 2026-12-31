// The motor of a printed gear (R-MOT-005), and the check for a full turn as the panel reads it (R-MOT-004).
#include "gear_work.h"

#include "../library/library_work.h"

#include "core/assembly/gear_motors.h"
#include "core/assembly/interference.h"
#include "core/assembly/mates.h"
#include "core/kernel/motion.h"
#include "core/kernel/thread.h"
#include "core/library/electronic.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace {

using gear_work::Gears;
using gear_work::in_quotes;
using gear_work::number;
using mate_work::shifted;

constexpr double PI = 3.14159265358979323846;

std::string drive(const std::string &mate, std::string_view motor, const std::string &more = {}) {
    return R"({"mate":)" + in_quotes(mate) + R"(,"motor":{"file":)" + json::write(json::Value{library_work::builtin(motor).text}) + "}" + more + "}";
}

const core::Feature &mount(const Gears &gears) {
    for (const auto &part : gears.model().parts)
        for (const auto &feature : part->features)
            if (feature->type == "gear_mount")
                return *feature;
    throw std::runtime_error("no holes for a motor");
}

kernel::Motion motor_at(const Gears &gears, const std::string &link) {
    const auto motors = assembly::motors_of(gears.model(), gears.pair(link));
    if (motors.size() != 1)
        throw std::runtime_error("not one motor");
    const auto mate = assembly::find_mate(gears.model(), motors.front().mate);
    return assembly::motion_of(assembly::find(gears.model(), mate->moving.place)->at);
}

/** Whether there is material of the carriage at a place of the assembly, seen from above. */
bool solid_at(const Gears &gears, double x, double y) {
    const auto bodies = core::attach::bodies_of(gears.model());
    const auto body = bodies(gears.model().parts.front()->features.front()->id);
    const auto crossed = kernel::crossings(body->shape(), {x, y, 100}, {0, 0, -1});
    return crossed && !crossed->empty();
}

/** The places of the four holes of a motor, moved by `by` along the line of the gears; `across` turns that by a right angle. */
int open_holes(const Gears &gears, const std::string &link, double by, double across = 0) {
    const auto at = motor_at(gears, link);
    const double way = assembly::placed(gears.model(), gears.pair(link)).direction * PI / 180;
    int open = 0;
    for (const double x : {-15.5, 15.5})
        for (const double y : {-15.5, 15.5}) {
            const auto hole = kernel::applied(at, {x, y, 0});
            if (!solid_at(gears, hole.x + by * std::cos(way) - across * std::sin(way), hole.y + by * std::sin(way) + across * std::cos(way)))
                ++open;
        }
    return open;
}

// R-MOT-005 TC-1 (C1, C2, C3, C4): a NEMA 17 below a carriage of 6 mm, with its bore, its holes and its drive, and one Undo takes all.
TEST(gear_motor, stands_below_with_its_bore_and_holes) {
    Gears gears;
    const auto link = gears.make(R"("ratio":3)");
    const auto before = gears.model();
    const auto pinion = gears.pair(link).pinion;
    gears.act("drive_gear", drive(pinion.joint->id, "stepper-motor-nema-17"));

    const auto pair = gears.pair(link);
    EXPECT_DOUBLE_EQ(assembly::number_in(*pair.pinion.gear, "bore"), 5);
    EXPECT_DOUBLE_EQ(assembly::number_in(*pair.pinion.gear, "flat"), 4.5);
    EXPECT_FALSE(pair.gear.gear->params.contains("bore"));
    ASSERT_TRUE(assembly::driven_by(gears.model(), pair.pinion.joint->id));

    const auto motor = motor_at(gears, link), gear = assembly::gear_at(gears.model(), pair.pinion);
    EXPECT_NEAR(motor.shift.x, gear.shift.x, 1e-9);
    EXPECT_NEAR(motor.shift.y, gear.shift.y, 1e-9);
    EXPECT_NEAR(motor.shift.z, 0, 1e-6); // its seat on the underside
    EXPECT_NEAR(motor.turn[8], -1, 1e-9); // and its body below

    // Holes of 3.4 mm that let it move by 1.5 mm, along the line between the gears only.
    for (const double by : {-3.0, -1.5, 0.0, 1.5, 3.0})
        EXPECT_EQ(open_holes(gears, link, by), 4) << by;
    for (const double by : {-3.3, 3.3})
        EXPECT_EQ(open_holes(gears, link, by), 0) << by;
    for (const double across : {-1.8, 1.8})
        EXPECT_EQ(open_holes(gears, link, 0, across), 0) << across;
    EXPECT_FALSE(solid_at(gears, motor.shift.x, motor.shift.y));

    gears.undo();
    EXPECT_EQ(gears.model().parts.size(), before.parts.size());
    EXPECT_EQ(gears.model().mates.size(), before.mates.size());
    EXPECT_EQ(gears.model().instances.size(), before.instances.size());
    EXPECT_TRUE(gears.model().drives.empty());
    EXPECT_FALSE(gears.pair(link).pinion.gear->params.contains("bore"));
}

// R-MOT-005 TC-1 (C2): the bore is as tight as the printer's press fit, and the check for interference knows that this is meant.
TEST(gear_motor, press_fit_is_meant) {
    Gears gears;
    const auto link = gears.make(R"("ratio":3)");
    gears.act("drive_gear", drive(gears.pair(link).pinion.joint->id, "stepper-motor-nema-17"));
    const auto found = assembly::interference(gears.model(), {}, [] { return false; });
    ASSERT_TRUE(found);
    for (const auto &one : found->overlaps)
        ADD_FAILURE() << one.first_name << " and " << one.second_name << " share " << one.volume << " mm³";
    EXPECT_EQ(found->meant.size(), 1U);
}

// R-MOT-005 TC-2 (C5): what is in the way is named, and so is what is missing of a shaft; nothing is made then.
TEST(gear_motor, refuses_what_is_in_the_way_and_a_short_shaft) {
    Gears gears;
    const auto link = gears.make(R"("ratio":3)");
    gears.place(gears.box("Rail", 200, 200, 5), shifted(0, 0, -15));
    const auto pinion = gears.pair(link).pinion.joint->id;
    const auto reason = gears.refused("drive_gear", drive(pinion, "stepper-motor-nema-17"));
    EXPECT_NE(reason.find("Rail"), std::string::npos) << reason;
    EXPECT_EQ(gears.model().parts.size(), 4U);

    Gears thick(25);
    const auto other = thick.make(R"("ratio":3)");
    const auto too_short = thick.refused("drive_gear", drive(thick.pair(other).pinion.joint->id, "stepper-motor-nema-17"));
    EXPECT_NE(too_short.find("5.5 mm too short"), std::string::npos) << too_short;
    EXPECT_NE(too_short.find("Carriage"), std::string::npos) << too_short;
}

// R-MOT-005 TC-3 (C6): the pinion goes 30° round the large gear, and its motor and the holes go with it and point at the large gear.
TEST(gear_motor, follows_its_gear) {
    Gears gears;
    const auto link = gears.make(R"("ratio":3)");
    gears.act("drive_gear", drive(gears.pair(link).pinion.joint->id, "stepper-motor-nema-17"));
    const double was = assembly::placed(gears.model(), gears.pair(link)).direction;
    for (const double by : {30.0, 70.0, 211.0}) {
        gears.act("move_gear", gears.change(link, R"("direction":)" + number(was + by)));
        const auto pair = gears.pair(link);
        const auto motor = motor_at(gears, link), little = assembly::gear_at(gears.model(), pair.pinion), large = assembly::gear_at(gears.model(), pair.gear);
        EXPECT_NEAR(std::hypot(motor.shift.x - little.shift.x, motor.shift.y - little.shift.y), 0, 1e-6);
        const double line = std::atan2(large.shift.y - motor.shift.y, large.shift.x - motor.shift.x);
        const double slot = std::atan2(motor.turn[3], motor.turn[0]) - assembly::number_in(mount(gears), "slot") * PI / 180;
        EXPECT_NEAR(std::remainder(slot - line, PI) * 180 / PI, 0, 0.1) << by;
        EXPECT_EQ(open_holes(gears, link, 3), 4) << by;
        EXPECT_EQ(open_holes(gears, link, 0, 1.8), 0) << by;
        EXPECT_TRUE(gears.runs_free(link)) << by;
    }
    // Another ratio puts the pinion elsewhere, and the motor with it.
    gears.act("edit_gear_pair", gears.change(link, R"("ratio":4)"));
    const auto motor = motor_at(gears, link), little = assembly::gear_at(gears.model(), gears.pair(link).pinion);
    EXPECT_NEAR(std::hypot(motor.shift.x - little.shift.x, motor.shift.y - little.shift.y), 0, 1e-6);
    EXPECT_EQ(open_holes(gears, link, 3), 4);
}

// R-MOT-005 (C1): on the side of the gear nothing is cut, and the member is told that the motor needs a holder.
TEST(gear_motor, goes_on_the_side_of_the_gear) {
    Gears gears;
    const auto link = gears.make(R"("ratio":3)");
    gears.act("drive_gear", drive(gears.pair(link).pinion.joint->id, "stepper-motor-nema-17", R"(,"side":"gear")"));
    EXPECT_THROW(mount(gears), std::runtime_error);
    const auto motor = motor_at(gears, link);
    EXPECT_NEAR(motor.turn[8], 1, 1e-9);
    EXPECT_GT(motor.shift.z, 6 + 8);
    const auto again = gears.refused("drive_gear", drive(gears.pair(link).pinion.joint->id, "stepper-motor-nema-17"));
    EXPECT_NE(again.find("has a motor already"), std::string::npos) << again;
}

// R-MOT-005 (C2, C3): every motor of the library says what its shaft is, and its holes stay apart when they are made long.
TEST(gear_motor, every_motor_of_the_library_fits) {
    struct One {
        const char *id;
        double shaft, across, thick;
    };
    for (const auto &[id, shaft, across, thick] : {One{"gear-motor-n20", 3, 2.5, 3}, One{"stepper-motor-nema-14", 5, 4.5, 6}, One{"stepper-motor-nema-17", 5, 4.5, 6},
                                                   One{"stepper-motor-nema-23", 6.35, 5.85, 6}}) {
        SCOPED_TRACE(id);
        Gears gears(thick);
        const auto link = gears.make(R"("ratio":2,"module":1.5)");
        gears.act("drive_gear", drive(gears.pair(link).pinion.joint->id, id));
        const auto pair = gears.pair(link);
        EXPECT_NEAR(assembly::number_in(*pair.pinion.gear, "bore"), shaft, 1e-9);
        EXPECT_NEAR(assembly::number_in(*pair.pinion.gear, "flat"), across, 1e-9);
        // The flat that is stated is the flat of the shape: the shaft is thinner there.
        const auto motor = assembly::find_mate(gears.model(), assembly::motors_of(gears.model(), pair).front().mate);
        const auto source = assembly::find(gears.model(), motor->moving.place)->source;
        for (const auto &part : gears.model().parts)
            if (part->id == source) {
                const auto body = core::attach::bodies_of(gears.model())(part->features.front()->id);
                const double end = *assembly::stated_by(gears.model(), *part, "shaft_length");
                const auto crossed = kernel::crossings(body->shape(), {-50, 0, -end + 0.5}, {1, 0, 0});
                ASSERT_TRUE(crossed);
                ASSERT_EQ(crossed->size(), 2U);
                EXPECT_NEAR((*crossed)[1] - (*crossed)[0], across, 1e-6);
            }
        // Its wires begin on its body, behind the face with the holes, so in no gear and in none of the holes (R-ELEC-031 C3).
        const auto &electronic = library_work::builtin(id).electronic;
        ASSERT_TRUE(electronic && !electronic->offboard.empty());
        const auto stands = motor_at(gears, link);
        for (const auto &[pin, at] : electronic->offboard)
            EXPECT_LT(kernel::applied(stands, {at.x, at.y, at.z}).z, -5) << pin;
        const auto found = assembly::interference(gears.model(), {}, [] { return false; });
        EXPECT_TRUE(found->overlaps.empty()) << (found->overlaps.empty() ? "" : found->overlaps.front().first_name + found->overlaps.front().second_name);
    }
}

// R-MOT-005 (C2): a gear that is too small for a shaft is refused, and so is a change that would make it so.
TEST(gear_motor, a_gear_has_room_for_the_shaft) {
    Gears gears;
    const auto link = gears.make(R"("teeth":[12,36],"module":0.8)");
    const auto pinion = gears.pair(link).pinion.joint->id;
    const auto thin = gears.refused("drive_gear", drive(pinion, "stepper-motor-nema-23"));
    EXPECT_NE(thin.find("leaves no wall"), std::string::npos) << thin;
    gears.act("edit_gear_pair", gears.change(link, R"("module":1.5)"));
    gears.act("drive_gear", drive(pinion, "stepper-motor-nema-23"));
    const auto smaller = gears.refused("edit_gear_pair", gears.change(link, R"("module":0.8)"));
    EXPECT_NE(smaller.find("leaves no wall"), std::string::npos) << smaller;
}

// R-MOT-004 TC-3 (C5, C6): free at 40 mm, overlap with its angle at 39.8, lost contact at 41.5, and a check says of which pair it was.
TEST(gear_views, check_finds_overlap_and_lost_contact) {
    Gears gears;
    gears.place(gears.box("Post", 5, 5, 5));
    const auto link = gears.make(R"("ratio":3)");
    const auto check = [&] { return gears.apart("mesh_check", R"({"link":)" + in_quotes(link) + "}"); };
    const auto key = [&] {
        const auto links = gears.look("links"); // it lives as long as what is read from it
        return assembly_work::text_of(*links.member("links")->as<json::Array>()->front().member("gears"), "meshKey");
    };
    const auto free = check();
    EXPECT_EQ(assembly_work::text_of(free, "state"), "free");
    EXPECT_EQ(assembly_work::text_of(free, "said"), "No tooth collisions in a full turn.");
    EXPECT_EQ(assembly_work::text_of(free, "key"), key());

    const auto pinion = gears.pair(link).pinion;
    const auto stands = [&](double distance) {
        auto model = gears.model();
        assembly::put_pinion(model, gears.pair(link), distance, assembly::placed(model, gears.pair(link)).direction);
        for (const auto &one : assembly::apart_views())
            if (std::string_view(one.name) == "mesh_check")
                return one.read(model, *json::parse(R"({"link":)" + in_quotes(link) + "}"), [] { return false; });
        throw std::runtime_error("no view");
    };
    const auto close = stands(39.8);
    EXPECT_EQ(assembly_work::text_of(close, "state"), "overlap");
    EXPECT_GE(assembly_work::number_of(close, "angle"), 0);
    EXPECT_GT(assembly_work::number_of(close, "size"), 0.01);
    EXPECT_NE(assembly_work::text_of(close, "key"), key());
    const auto wide = stands(41.5);
    EXPECT_EQ(assembly_work::text_of(wide, "state"), "apart");
    EXPECT_NE(assembly_work::text_of(wide, "key"), key());

    // Turning the gears changes nothing of it; other teeth, a bore, or another place do.
    const auto was = key();
    gears.act("drive_joint", R"({"mate":)" + in_quotes(pinion.joint->id) + R"(,"value":45})");
    EXPECT_EQ(key(), was);
    gears.act("drive_gear", drive(pinion.joint->id, "stepper-motor-nema-17"));
    const auto bored = key();
    EXPECT_NE(bored, was);
    gears.act("edit_gear_pair", gears.change(link, R"("module":0.8)"));
    EXPECT_NE(key(), bored);
}

// R-MOT-003 (C5), DLG-MOTION-01 (E1, E3, E5, E7, E8): the panel sees the pair before it is made, and that whole teeth give another ratio.
TEST(gear_views, plan_shows_what_a_ratio_gives) {
    Gears gears;
    const auto plan = [&](const std::string &what) {
        return gears.apart("gear_plan", R"({"type":"add_gear_pair","args":{)" + gears.on_top() + "," + what + "}}");
    };
    const auto parts = gears.model().parts.size();
    const auto good = plan(R"("ratio":3)");
    EXPECT_TRUE(*good.member("fits")->as<bool>());
    EXPECT_TRUE(*good.member("exact")->as<bool>());
    EXPECT_EQ(assembly_work::text_of(*good.member("pair"), "distanceText"), "40 mm");
    EXPECT_EQ(good.member("outlines")->as<json::Array>()->size(), 2U);
    EXPECT_EQ(gears.model().parts.size(), parts);

    const auto near_it = plan(R"("ratio":3.14159)");
    EXPECT_TRUE(*near_it.member("fits")->as<bool>());
    EXPECT_FALSE(*near_it.member("exact")->as<bool>());
    EXPECT_NEAR(assembly_work::number_of(*near_it.member("pair"), "ratio"), 3.14159, 0.03);
    // 22 : 7 reads as 3.14 as well, so both ratios get the digits in which they differ.
    EXPECT_EQ(assembly_work::text_of(near_it, "askedText"), "3.142 : 1");
    EXPECT_EQ(assembly_work::text_of(near_it, "realText"), "3.143 : 1");
    EXPECT_EQ(good.member("realText"), nullptr);

    // Before a face is clicked there are teeth, a distance and outlines, but no place.
    const auto nowhere = gears.apart("gear_plan", R"({"type":"add_gear_pair","args":{"ratio":3}})");
    EXPECT_TRUE(*nowhere.member("fits")->as<bool>());
    EXPECT_EQ(assembly_work::text_of(*nowhere.member("pair"), "distanceText"), "40 mm");
    EXPECT_EQ(nowhere.member("outlines")->as<json::Array>()->size(), 2U);
    for (const char *name : {"at", "height", "width", "direction"})
        EXPECT_EQ(nowhere.member(name), nullptr) << name;

    const auto none = plan(R"("ratio":12)");
    EXPECT_FALSE(*none.member("fits")->as<bool>());
    EXPECT_NE(assembly_work::text_of(none, "reason"), "");
}

} // namespace
