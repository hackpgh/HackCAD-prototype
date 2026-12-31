// A belt between pulleys that stand in the assembly, its clamp, its link and what is told about it (R-MOT-006).
#include "belt_work.h"

#include "core/library/parts_list.h"

#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

namespace {

using namespace belt_work;
using assembly::solver::Type;

struct Line {
    std::string name, shown;
    double length = 0, buy = 0, count = 0;
};
std::vector<Line> belts_on_bom(const link_work::Machine &bench) {
    std::vector<Line> all;
    const auto list = core::library_commands::parts_list(bench.model());
    for (const auto &one : *list.member("rows")->as<json::Array>())
        if (const auto name = text_of(one, "name"); name.starts_with("GT2 belt,"))
            all.push_back({.name = name, .shown = text_of(one, "shown"), .length = number_of(one, "length"), .buy = one.member("buy") ? within(one, "buy", "length") : 0,
                           .count = number_of(one, "count")});
    return all;
}

// R-MOT-006 TC-1
TEST(BeltDriveTest, AnOpenBeltHasItsLengthItsClampAndItsRatio) {
    Drive drive;
    drive.wheels(665);
    drive.slider();
    const auto before = drive->model().instances.size();
    const auto link = drive.belt(drive.clamped());
    const auto shown = drive->link_shown(link);
    EXPECT_NEAR(within(shown, "belt", "loop"), 1370.0, 0.1);
    EXPECT_NEAR(within(shown, "belt", "buy"), 1450, 1e-9);
    EXPECT_EQ(remarks(*shown.member("belt")), "");
    EXPECT_EQ(text_of(shown, "ratio"), "40 mm per turn");

    const auto model = drive->model();
    ASSERT_EQ(model.instances.size(), before + 1) << "the clamp";
    const auto clamp = model.instances.back()->id;
    EXPECT_EQ(model.links.back()->belt->clamp, clamp);
    const auto &fixed = *model.mates.back();
    EXPECT_EQ(fixed.type, Type::fastened);
    EXPECT_EQ(fixed.still.place, drive.carriage);
    EXPECT_EQ(fixed.moving.place, clamp);
    const auto belts = belts_on_bom(*drive.bench);
    ASSERT_EQ(belts.size(), 1U);
    EXPECT_NEAR(belts[0].length, 1370.0, 0.1);
    EXPECT_NEAR(belts[0].buy, 1450, 1e-9);
    EXPECT_NEAR(belts[0].count, 1, 1e-9);

    // The carriage is clamped to the run at the lower y, which the belt goes along +x when the pulley turns counter-clockwise.
    drive->bring(drive.turning, 360);
    EXPECT_NEAR(drive->origin(drive.carriage).x, 340, 1e-6);
    drive->bring(drive.turning, -180);
    EXPECT_NEAR(drive->origin(drive.carriage).x, 280, 1e-6);
}

// R-MOT-006 C5
TEST(BeltDriveTest, TheBeltItsClampAndItsLinkAreOneStepToUndo) {
    Drive drive;
    drive.wheels(665);
    drive.slider();
    const auto before = drive->model();
    drive.belt(drive.clamped());
    ASSERT_TRUE(drive->undo());
    const auto after = drive->model();
    EXPECT_EQ(after.instances.size(), before.instances.size());
    EXPECT_EQ(after.mates.size(), before.mates.size());
    EXPECT_TRUE(after.links.empty());
    EXPECT_TRUE(belts_on_bom(*drive.bench).empty());
}

// R-MOT-006 C1: the belt on the other side of the pulley pulls the other way.
TEST(BeltDriveTest, ACarriageOnTheOtherRunGoesTheOtherWay) {
    Drive drive;
    drive.wheels(665);
    drive.carriage = drive->place(drive->box("Carriage", 40, 40, 10), shifted(300, 95, 46.5));
    drive.sliding = drive.hinge(Type::slider, drive.frame, drive.carriage, {1, 0, 0});
    drive.belt(drive.clamped());
    drive->bring(drive.turning, 360);
    EXPECT_NEAR(drive->origin(drive.carriage).x, 260, 1e-6);
}

// R-MOT-006 TC-2
TEST(BeltDriveTest, TwoPulleysOfDifferentSizes) {
    Drive drive;
    drive.wheels(100);
    const auto big = drive.shelf_part("gt2-pulley", "40 teeth", shifted(100, 200, 30));
    const auto turns = drive.hinge(Type::revolute, drive.frame, big);
    drive->act("add_belt_drive", R"({"pulley":)" + in_quotes(drive.pulley) + R"(,"idlers":[)" + in_quotes(big) + R"(],"closed":true})");
    const auto shown = drive->link_shown(drive->model().links.back()->id);
    EXPECT_NEAR(within(shown, "belt", "loop"), 260.41, 0.1);
    drive->bring(drive.turning, 90);
    EXPECT_NEAR(drive->value(turns), 45, 1e-6) << "the same way round, half as far";
}

// R-MOT-006 TC-3
TEST(BeltDriveTest, AClosedLoopTakesTheNearestStockLength) {
    Drive drive;
    drive.wheels(98);
    drive.slider(130);
    const std::string stock = R"("closed":true,"stock":[200,240,280],"slot":5,"clamp":)";
    const auto plan = drive.plan(stock + in_quotes(drive.carriage));
    ASSERT_TRUE(*plan.member("fits")->as<bool>()) << text_of(plan, "reason");
    const auto &belt = *plan.member("link")->member("belt");
    EXPECT_NEAR(number_of(belt, "stock"), 240, 1e-9);
    EXPECT_NEAR(number_of(belt, "move"), 2.0, 0.05);
    EXPECT_EQ(text_of(belt, "moveText"), "Move the idler 2.0 mm away from the motor");

    const auto link = drive.belt(stock + in_quotes(drive.carriage) + R"(,"move_idler":true)");
    EXPECT_NEAR(drive->origin(drive.idler).x, 200, 1e-6) << "100 mm from the pulley";
    const auto shown = drive->link_shown(link);
    EXPECT_NEAR(within(shown, "belt", "loop"), 240, 1e-6);
    EXPECT_FALSE(shown.member("belt")->member("moveText"));
    const auto belts = belts_on_bom(*drive.bench);
    ASSERT_EQ(belts.size(), 1U);
    EXPECT_NEAR(belts[0].length, 240, 1e-9);
    EXPECT_NEAR(belts[0].buy, 0, 1e-9);
}

// R-MOT-006 TC-3, C4
TEST(BeltDriveTest, AnIdlerDoesNotMoveFurtherThanItsSlot) {
    Drive drive;
    drive.wheels(110);
    drive.slider(130);
    const auto why = drive->refused("add_belt_drive", drive.wish(R"("closed":true,"stock":[200,240,280],"slot":5,"clamp":)" + in_quotes(drive.carriage)));
    EXPECT_NE(why.find("10.0 mm"), std::string::npos) << why;
    EXPECT_NE(why.find("slot allows only 5 mm"), std::string::npos) << why;
}

// R-MOT-006 TC-4, C6
TEST(BeltDriveTest, PulleysOutOfLineAreToldAndLinedUp) {
    Drive drive;
    drive.wheels(665, "20 teeth", 3);
    drive.slider();
    const auto plan = drive.plan(drive.clamped());
    ASSERT_TRUE(*plan.member("fits")->as<bool>());
    EXPECT_NEAR(within(*plan.member("link"), "belt", "off"), 3, 1e-6);
    EXPECT_EQ(text_within(*plan.member("link"), "belt", "lineText"), "The pulleys are 3 mm out of line");
    const auto link = drive.belt(drive.clamped() + R"(,"line_up":true)");
    EXPECT_NEAR(drive->origin(drive.idler).z, 35.5, 1e-6);
    EXPECT_NEAR(within(drive->link_shown(link), "belt", "off"), 0, 1e-6);
}

// R-MOT-006 C6: the limits themselves.
TEST(BeltDriveTest, HalfAMillimetreAndHalfADegreeAreStillInLine) {
    for (const auto &[higher, told] : {std::pair(0.49, false), std::pair(0.51, true)}) {
        Drive drive;
        drive.wheels(665, "20 teeth", higher);
        drive.slider();
        EXPECT_EQ(drive.plan(drive.clamped()).member("link")->member("belt")->member("lineText") != nullptr, told) << higher;
    }
}

// R-MOT-006 TC-4, C7
TEST(BeltDriveTest, ThePartInTheWayIsNamed) {
    Drive drive;
    drive.wheels(665);
    drive.slider();
    EXPECT_TRUE(drive.plan(drive.clamped()).member("blocked")->as<json::Array>()->empty());
    const auto post = drive->place(drive->box("Post", 10, 20, 60), shifted(600, 85, 20));
    const auto plan = drive.plan(drive.clamped());
    const auto &blocked = *plan.member("blocked")->as<json::Array>();
    ASSERT_EQ(blocked.size(), 1U);
    EXPECT_EQ(text_of(blocked[0], "path"), post);
    EXPECT_NE(text_of(blocked[0], "name").find("Post"), std::string::npos);
}

// R-MOT-006 C8: 16 teeth beside 60 at 45 mm have the belt round less than half; 45 mm apart, sin = (19.099 - 5.093) / 45 gives 143.8 degrees = 6.4 teeth, 30 mm apart 5.5.
TEST(BeltDriveTest, TooFewTeethInTheBeltAreTold) {
    for (const auto &[apart, told] : {std::pair(45.0, false), std::pair(30.0, true)}) {
        Drive drive;
        drive.wheels(300, "16 teeth");
        const auto big = drive.shelf_part("gt2-pulley", "60 teeth", shifted(100, 100 + apart, 30));
        drive.hinge(Type::revolute, drive.frame, big);
        drive->act("add_belt_drive", R"({"pulley":)" + in_quotes(drive.pulley) + R"(,"idlers":[)" + in_quotes(big) + R"(],"closed":true})");
        const auto shown = drive->link_shown(drive->model().links.back()->id);
        EXPECT_EQ(remarks(*shown.member("belt")).find("teeth of") != std::string::npos, told) << apart << remarks(*shown.member("belt"));
    }
}

// R-MOT-006 TC-5, C9
TEST(BeltDriveTest, TheBeltFollowsATravelThatChanges) {
    Drive drive;
    drive->act("add_parameter", R"({"name":"travel","formula":"500 mm","kind":"length"})");
    // A rail along x whose far end carries the idler.
    const auto rail = drive.shelf_part("v-slot-2040", "2040", "[0,0,1,1,0,0,0,1,0,100,300,35.5]", R"({"length":"travel + 165 mm"})");
    drive.pulley = drive.shelf_part("gt2-pulley", "20 teeth", shifted(100, 100, 30));
    drive.turning = drive.hinge(Type::revolute, drive.frame, drive.pulley);
    drive.slider();
    drive.idler = drive.shelf_part("gt2-idler", "20 teeth", shifted(765, 100, 35.5));
    drive.fix_to_end(rail, "end", drive.idler);
    drive->act("add_mate", mate_work::Bench::joint("fastened", mate_work::Bench::whole(drive.frame), mate_work::Bench::whole(rail)));
    const auto link = drive.belt(drive.clamped());
    EXPECT_NEAR(within(drive->link_shown(link), "belt", "loop"), 1370.0, 0.1);
    drive->act("edit_parameter", R"({"parameter":)" + in_quotes(drive->model().parameters.front()->id) + R"(,"formula":"700 mm"})");
    drive->act("settle_mates", "{}");
    EXPECT_NEAR(drive->origin(drive.idler).x, 965, 1e-6);
    EXPECT_NEAR(within(drive->link_shown(link), "belt", "loop"), 1770.0, 0.1);
    EXPECT_NEAR(within(drive->link_shown(link), "belt", "buy"), 1900, 1e-9);
    const auto belts = belts_on_bom(*drive.bench);
    ASSERT_EQ(belts.size(), 1U);
    EXPECT_NEAR(belts[0].buy, 1900, 1e-9);
}

// R-MOT-006 C5: what a belt needs before it can drive.
TEST(BeltDriveTest, WhatIsMissingIsSaid) {
    Drive drive;
    drive.pulley = drive.shelf_part("gt2-pulley", "20 teeth", shifted(100, 100, 30));
    drive.idler = drive.shelf_part("gt2-idler", "20 teeth", shifted(765, 100, 35.5));
    drive.carriage = drive->place(drive->box("Carriage", 40, 40, 10), shifted(300, 70, 46.5));
    EXPECT_NE(drive->refused("add_belt_drive", drive.wish(drive.clamped())).find("turns in no joint"), std::string::npos);
    drive.turning = drive.hinge(Type::revolute, drive.frame, drive.pulley);
    EXPECT_NE(drive->refused("add_belt_drive", drive.wish(drive.clamped())).find("slides in no joint"), std::string::npos);
    EXPECT_NE(drive->refused("add_belt_drive", drive.wish("")).find("Click the part that the belt pulls"), std::string::npos);
    drive.sliding = drive.hinge(Type::slider, drive.frame, drive.carriage, {0, 1, 0});
    EXPECT_NE(drive->refused("add_belt_drive", drive.wish(drive.clamped())).find("No straight run"), std::string::npos);
    EXPECT_NE(drive->refused("add_belt_drive", R"({"pulley":)" + in_quotes(drive.carriage) + R"(,"idlers":[)" + in_quotes(drive.idler) + "]}").find("is no pulley"), std::string::npos);
}

// R-MOT-002 C6 with a belt drive: 200 steps, 1/16, 20 teeth of 2 mm.
TEST(BeltDriveTest, TheFirmwareIsToldEightyStepsPerMillimetre) {
    Drive drive;
    drive.wheels(665);
    drive.slider();
    const auto link = drive.belt(drive.clamped() + R"(,"steps":200,"microsteps":16)");
    EXPECT_NE(json::write(drive->link_shown(link)).find("80.00 steps per mm"), std::string::npos) << json::write(drive->link_shown(link));
}

// A pulley that is deleted takes the belt with it, the clamp stays.
TEST(BeltDriveTest, ABeltWithoutItsIdlerIsGone) {
    Drive drive;
    drive.wheels(665);
    drive.slider();
    drive.belt(drive.clamped());
    drive->act("delete_instances", R"({"instances":[)" + in_quotes(drive.idler) + "]}");
    EXPECT_TRUE(belts_on_bom(*drive.bench).empty());
    for (const auto &link : drive->model().links)
        EXPECT_FALSE(link->belt);
}

} // namespace
