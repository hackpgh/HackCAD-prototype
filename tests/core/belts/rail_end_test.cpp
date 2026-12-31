// A motor at the end of a rail: where it stands, how far from the rail and its wheels, and that it stays with the end (R-MOT-007).
#include "belt_work.h"

#include "core/attach/body.h"
#include "core/kernel/kernel.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <utility>

namespace {

using namespace belt_work;

/** A rail along x from the origin, its section 20 mm wide and 40 mm high, with a motor somewhere. */
struct Railed : Drive {
    std::string rail, motor;
    explicit Railed(const std::string &length = "600 mm") {
        rail = shelf_part("v-slot-2040", "2040", "[0,0,1,1,0,0,0,1,0,0,0,100]", R"({"length":)" + in_quotes(length) + "}");
        motor = shelf_part("stepper-motor-nema-17", {}, shifted(-200, 300, 0));
    }
    std::string wish(const std::string &one, const std::string &end, const std::string &more = {}) const {
        return R"({"motor":)" + in_quotes(one) + R"(,"rail":)" + in_quotes(rail) + R"(,"end":)" + in_quotes(end) + (more.empty() ? "" : "," + more) + "}";
    }
    static std::string with_pulley() { return R"("pulley":)" + shelf("gt2-pulley", "20 teeth"); }
    void snap(const std::string &more = {}) { bench->act("snap_motor", wish(motor, "start", more)); }
    /** The smallest distance between two placed parts. */
    double gap(const std::string &one, const std::string &other) const {
        const auto model = bench->model();
        const auto bodies = core::attach::bodies_of(model);
        const auto shape = [&](const std::string &id) {
            const auto step = assembly::library_part_of(model, assembly::find(model, id)->source);
            return kernel::placed(bodies(step->id)->shape(), bench->at(id))->shape;
        };
        return *kernel::gap(shape(one), shape(other));
    }
};

// R-MOT-007 TC-1 in the core, C2, C5
TEST(RailEndTest, TheMotorStandsBesideTheEndWithItsShaftUp) {
    for (const auto &[side, y] : {std::pair("back", 64.0), std::pair("front", -64.0)}) {
        Railed railed;
        railed.snap(R"("side":)" + in_quotes(side) + "," + Railed::with_pulley());
        const auto stands = railed->at(railed.motor);
        EXPECT_NEAR(stands.shift.x, -32, 1e-6);
        EXPECT_NEAR(stands.shift.y, y, 1e-6);
        EXPECT_NEAR(assembly::column(stands, 2).z, -1, 1e-9) << "its body hangs down, the shaft goes up";
        const auto model = railed->model();
        const auto pulley = model.instances.back()->id;
        EXPECT_NEAR(railed->origin(pulley).x, -32, 1e-6);
        EXPECT_NEAR(railed->origin(pulley).y, y, 1e-6);
        EXPECT_GT(railed->origin(pulley).z, stands.shift.z);
        EXPECT_EQ(model.mates.back()->type, assembly::solver::Type::revolute) << "it turns on the shaft";
        ASSERT_TRUE(railed->undo());
        EXPECT_NEAR(railed->origin(railed.motor).x, -200, 1e-6) << "one step";
    }
}

// R-MOT-007 TC-2, C3
TEST(RailEndTest, TheMotorAndItsPulleyStayClearOfRailAndWheels) {
    for (const double out : {25.0, 45.0}) {
        Railed railed;
        std::vector<std::string> wheels;
        for (const double y : {-out, out})
            wheels.push_back(railed.shelf_part("v-wheel-kit", {}, shifted(12, y, 88)));
        railed.snap(Railed::with_pulley());
        const auto pulley = railed->model().instances.back()->id;
        for (const auto &one : {railed.motor, pulley}) {
            EXPECT_GE(railed.gap(one, railed.rail), 2 - 1e-6) << out;
            for (const auto &wheel : wheels)
                EXPECT_GE(railed.gap(one, wheel), 2 - 1e-6) << out;
        }
        EXPECT_NEAR(railed->origin(railed.motor).x, -32, 1e-6);
        if (out < 30)
            EXPECT_NEAR(railed->origin(railed.motor).y, 64, 1e-6);
        else
            EXPECT_GT(railed->origin(railed.motor).y, 64);
    }
}

// R-MOT-007 TC-3, C6
TEST(RailEndTest, EachMotorStaysWithItsEndWhenTheRailGetsLonger) {
    Railed first("500 mm");
    first->act("add_parameter", R"({"name":"rail_len","formula":"600 mm","kind":"length"})");
    first.rail = first.shelf_part("v-slot-2040", "2040", "[0,0,1,1,0,0,0,1,0,0,500,100]", R"({"length":"rail_len"})");
    const auto second = first.shelf_part("stepper-motor-nema-17", {}, shifted(900, 300, 0));
    first->act("snap_motor", first.wish(first.motor, "start"));
    first->act("snap_motor", first.wish(second, "end"));
    EXPECT_NEAR(first->origin(first.motor).x, -32, 1e-6);
    EXPECT_NEAR(first->origin(second).x, 632, 1e-6);
    EXPECT_NEAR(first->origin(second).y, 564, 1e-6) << "the back is the same side at both ends";
    first->act("edit_parameter", R"({"parameter":)" + in_quotes(first->model().parameters.front()->id) + R"(,"formula":"800 mm"})");
    first->act("settle_mates", "{}");
    EXPECT_NEAR(first->origin(first.motor).x, -32, 1e-6);
    EXPECT_NEAR(first->origin(second).x, 832, 1e-6);
}

// R-MOT-007 C5
TEST(RailEndTest, TheBeltIsLevelWithTheIdler) {
    for (const double z : {92.0, 140.0}) { // one that the shaft reaches, and one for which the motor has to go up
        Railed railed;
        railed.shelf_part("gt2-idler", "20 teeth", shifted(632, 64, z));
        railed.snap(Railed::with_pulley());
        const auto model = railed->model();
        const auto pulley = std::get<assembly::BeltWheel>(assembly::belt_wheel(model, "", model.instances.back()->id));
        EXPECT_NEAR(pulley.at.shift.z, z + 4.5, 1e-6);
        const double foot = railed->origin(railed.motor).z;
        EXPECT_EQ(railed->told().find("so that the belt is level") != std::string::npos, std::abs(foot - 80) > 1e-3) << foot;
        EXPECT_GE(railed->origin(pulley.way).z, foot + 2) << "above the boss of the motor";
        EXPECT_LE(pulley.at.shift.z, foot + 24) << "on the shaft";
    }
}

// R-MOT-007 C4
TEST(RailEndTest, TypedOffsetsAreTakenAndTooCloseIsTold) {
    Railed railed;
    railed.snap(R"("out":40,"beside":70)");
    EXPECT_NEAR(railed->origin(railed.motor).x, -40, 1e-6);
    EXPECT_NEAR(railed->origin(railed.motor).y, 70, 1e-6);
    // Again from where it is: the joint is replaced.
    const auto joints = railed->model().mates.size();
    railed->told();
    railed.snap(R"("out":10,"beside":30)");
    EXPECT_EQ(railed->model().mates.size(), joints);
    EXPECT_NEAR(railed->origin(railed.motor).x, -10, 1e-6);
    EXPECT_NE(railed->told().find("less than 2 mm from the rail"), std::string::npos);
}

TEST(RailEndTest, APulleyThatIsOnTheShaftGoesAlong) {
    Railed railed;
    railed.snap(Railed::with_pulley());
    const auto pulley = railed->model().instances.back()->id;
    const auto placed = railed->model().instances.size();
    railed.snap(R"("side":"front",)" + Railed::with_pulley());
    EXPECT_EQ(railed->model().instances.size(), placed);
    EXPECT_NEAR(railed->origin(pulley).y, -64, 1e-6);
}

TEST(RailEndTest, ThePlanIsWhatTheCommandDoes) {
    Railed railed;
    const auto plan = railed->apart("snap_plan", R"({"motor":)" + in_quotes(railed.motor) + R"(,"rail":)" + in_quotes(railed.rail) + R"(,"at":[590,0,100]})");
    ASSERT_TRUE(*plan.member("fits")->as<bool>()) << text_of(plan, "reason");
    EXPECT_EQ(text_of(plan, "end"), "end");
    EXPECT_NEAR(number_of(plan, "out"), 32, 1e-9);
    EXPECT_NEAR(number_of(plan, "beside"), 64, 1e-9);
    railed->act("snap_motor", railed.wish(railed.motor, "end"));
    const auto stands = railed->origin(railed.motor);
    const auto &shown = *plan.member("motor")->as<json::Array>();
    EXPECT_NEAR(*shown[9].as<double>(), stands.x, 1e-6);
    EXPECT_NEAR(*shown[10].as<double>(), stands.y, 1e-6);
    EXPECT_NEAR(*shown[11].as<double>(), stands.z, 1e-6);
}

TEST(RailEndTest, WhatDoesNotSnapIsSaid) {
    Railed railed;
    EXPECT_NE(railed->refused("snap_motor", R"({"motor":)" + in_quotes(railed.motor) + R"(,"rail":)" + in_quotes(railed.frame) + R"(,"end":"start"})").find("no rail"), std::string::npos);
    EXPECT_NE(railed->refused("snap_motor", railed.wish(railed.frame, "start")).find("no motor"), std::string::npos);
    railed->join("fastened", mate_work::Bench::whole(railed.frame), mate_work::Bench::whole(railed.motor));
    EXPECT_NE(railed->refused("snap_motor", railed.wish(railed.motor, "start")).find("Delete that joint first"), std::string::npos);
}

// C1: what the pointer can come near to with which parts.
TEST(RailEndTest, TheEndsAndTheMotorsAreListed) {
    Railed railed;
    const auto all = railed->look("snap_ends");
    const auto &ends = *all.member("ends")->as<json::Array>();
    ASSERT_EQ(ends.size(), 2U);
    for (const auto &[end, x] : {std::pair(0, 0.0), std::pair(1, 600.0)}) {
        EXPECT_EQ(text_of(ends[end], "rail"), railed.rail);
        EXPECT_EQ(text_of(ends[end], "end"), end == 0 ? "start" : "end");
        const auto &at = *ends[end].member("at")->as<json::Array>();
        EXPECT_NEAR(*at[0].as<double>(), x, 1e-6);
        EXPECT_NEAR(*at[1].as<double>(), 0, 1e-6);
        EXPECT_NEAR(*at[2].as<double>(), 100, 1e-6);
    }
    const auto &motors = *all.member("motors")->as<json::Array>();
    ASSERT_EQ(motors.size(), 1U);
    EXPECT_EQ(*motors[0].as<std::string>(), railed.motor);
}

// The other rails of the library have ends too.
TEST(RailEndTest, EveryRailOfTheLibraryHasTwoEnds) {
    for (const char *id : {"v-slot-2020", "v-slot-2040", "c-beam-40x80", "linear-rail-mgn9", "linear-rail-mgn12"}) {
        Drive drive;
        const auto rail = drive.shelf_part(id, {}, shifted(0, 0, 100));
        const auto model = drive->model();
        const auto ends = assembly::rail_ends(model, "", rail);
        ASSERT_EQ(ends.size(), 2U) << id;
        for (const auto &end : ends)
            EXPECT_TRUE(assembly::end_face(model, core::attach::bodies_of(model), "", rail, end)) << id << end.name;
    }
}

} // namespace
