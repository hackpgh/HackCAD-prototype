// The joints of an assembly in a project (R-ASM-004, R-ASM-005, R-ASM-006 C6 and C7, R-ASM-002 TC-1 and TC-3). The solver alone is
// tried in mate_solver_test.cpp.

#include "document_work.h"
#include "marked_plate.h"
#include "mate_work.h"
#include "timing.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace {

using assembly_work::number_of;
using assembly_work::text_of;
using mate_work::Bench;
using mate_work::shifted;
using mate_work::turned;

constexpr double CLOSE = 0.001; // mm and degrees, R-ASM-004 C2

/** How far a part is shifted from where it stood, and how far it is turned in degrees. */
struct Way {
    double shift = 0, turn = 0;
};
Way way(const kernel::Motion &from, const kernel::Motion &to) {
    const auto by = kernel::then(assembly::back(from), to);
    const double trace = by.turn[0] + by.turn[4] + by.turn[8];
    const double sine = std::hypot(by.turn[7] - by.turn[5], by.turn[2] - by.turn[6], by.turn[3] - by.turn[1]);
    return {std::hypot(to.shift.x - from.shift.x, to.shift.y - from.shift.y, to.shift.z - from.shift.z), std::atan2(sine, trace - 1) * 180 / 3.14159265358979323846};
}

#define EXPECT_AT(place, X, Y, Z, NEAR)                                                                                                    \
    do {                                                                                                                                   \
        const auto point = (place);                                                                                                        \
        EXPECT_NEAR(point.x, X, NEAR);                                                                                                     \
        EXPECT_NEAR(point.y, Y, NEAR);                                                                                                     \
        EXPECT_NEAR(point.z, Z, NEAR);                                                                                                     \
    } while (false)

/** Whether shapes changed since the joints were read. */
bool behind(const Bench &bench) {
    const auto view = bench.apart("mate_upkeep");
    return *view.member("behind")->as<bool>();
}

/** A rail of 600 x 20 x 20 mm along x with a carriage of 40 x 40 x 10 mm on it. */
struct Rail : Bench {
    std::string rail, carriage;
    Rail() {
        rail = place(box("Rail", 600, 20, 20));
        carriage = place(box("Carriage", 40, 40, 10), shifted(0, -10, 20));
    }
    std::string slide(const std::string &more = {}) { return join("slider", edge(rail, "end", "line-1"), side(carriage, "line-1"), more); }
};

// R-ASM-004 TC-1: the six types, what each lets move, and what it holds.
TEST(Mates, MoveAsTheirTypeSays) {
    struct Case {
        const char *type;
        double ways;
        bool x, y, z, turn_x, turn_y, turn_z; // what is free
    };
    // The frame of each is on the top face or a vertical edge of the block, so z is up; the line of the slider goes up as well.
    const std::vector<Case> cases{{"fastened", 0, false, false, false, false, false, false}, {"slider", 1, false, false, true, false, false, false},
                                  {"revolute", 1, false, false, false, false, false, true},  {"cylindrical", 2, false, false, true, false, false, true},
                                  {"planar", 3, true, true, false, false, false, true},      {"ball", 3, false, false, false, true, true, true}};
    for (const auto &one : cases) {
        Bench bench;
        const auto block = bench.place(bench.box("Block", 100, 100, 100)), cube = bench.place(bench.box("Cube", 20, 20, 20), shifted(100, 0, 100));
        const std::string type = one.type;
        const auto still = type == "planar" ? bench.side(block, "end") : type == "ball" ? bench.corner(block, "line-1", "line-2", "end") : bench.edge(block, "line-1", "line-2");
        const auto moving = type == "planar" ? bench.side(cube, "start") : type == "ball" ? bench.corner(cube, "line-1", "line-4", "start") : bench.edge(cube, "line-1", "line-4");
        ASSERT_EQ(bench.join(type, still, moving), "mate-1") << type;
        EXPECT_EQ(bench.ways(cube), one.ways) << type;
        const auto start = bench.at(cube);
        EXPECT_LT(way(assembly::motion_of({1, 0, 0, 0, 1, 0, 0, 0, 1, 100, 0, 100}), start).shift, 1e-9) << type;

        const bool shifts[] = {one.x, one.y, one.z};
        for (int axis = 0; axis < 3; ++axis) {
            bench.drag(cube, axis == 0 ? 7 : 0, axis == 1 ? 7 : 0, axis == 2 ? 7 : 0);
            const auto by = way(start, bench.at(cube));
            if (shifts[axis])
                EXPECT_NEAR(by.shift, 7, CLOSE) << type << " " << axis;
            else if (type != "ball" && type != "revolute" && type != "cylindrical") // a push beside the axis turns those
                EXPECT_LT(by.shift, CLOSE) << type << " " << axis;
            EXPECT_TRUE(bench.undo());
        }
        // A turn of 30 degrees about each axis through the corner at which they are joined.
        const bool turns[] = {one.turn_x, one.turn_y, one.turn_z};
        for (int axis = 0; axis < 3; ++axis) {
            const kernel::Vec3 about{axis == 0 ? 1.0 : 0, axis == 1 ? 1.0 : 0, axis == 2 ? 1.0 : 0};
            const auto turn = assembly::at_of(kernel::turned({{100, 0, 100}, about}, 30));
            std::string by;
            for (const double number : turn)
                by += (by.empty() ? "[" : ",") + json::write(json::Value{number});
            bench.act("move_instances", R"({"instances":[")" + cube + R"("],"by":)" + by + "]}");
            const auto done = way(start, bench.at(cube));
            if (turns[axis])
                EXPECT_NEAR(done.turn, 30, CLOSE) << type << " about " << axis;
            else if (one.ways < 3 && !(one.turn_z || one.z))
                EXPECT_LT(done.turn, CLOSE) << type << " about " << axis;
            EXPECT_TRUE(bench.undo());
        }
    }
}

// R-ASM-004 TC-2: four bars of 6, 30, 18 and 28 mm go round and back.
TEST(Mates, CloseALoopAllTheWayRound) {
    Bench bench;
    const auto bar = [&](const std::string &name, double length, double x, double y, double degrees) {
        return bench.place(bench.box(name, length, 2, 2), turned(degrees, x, y, 0));
    };
    // The crank points along the ground; the joint between coupler and rocker is where 30 mm from (6, 0) and 18 mm from (28, 0) meet.
    const double along = (30.0 * 30 - 18 * 18 + 22 * 22) / (2 * 22), up = std::sqrt(30 * 30 - along * along), degree = 180 / 3.14159265358979323846;
    const auto ground = bar("Ground", 28, 0, 0, 0), crank = bar("Crank", 6, 0, 0, 0);
    const auto coupler = bar("Coupler", 30, 6, 0, std::atan2(up, along) * degree), rocker = bar("Rocker", 18, 28, 0, std::atan2(up, 6 + along - 28) * degree);
    const auto inner = [&](const std::string &one) { return bench.edge(one, "line-1", "line-4"); };
    const auto outer = [&](const std::string &one) { return bench.edge(one, "line-1", "line-2"); };
    const auto drive = bench.join("revolute", inner(ground), inner(crank));
    bench.join("revolute", outer(crank), inner(coupler));
    const auto swing = bench.join("revolute", outer(ground), inner(rocker));
    bench.join("revolute", outer(rocker), outer(coupler));
    EXPECT_EQ(bench.ways(crank), 1);
    const auto start = bench.at(rocker);
    const auto end_of = [&](const std::string &one, double length) { return kernel::applied(bench.at(one), {length, 0, 0}); };
    double worst = 0, before = bench.mate(swing).values[0], least = before, most = before;
    for (int step = 1; step <= 144; ++step) {
        const int degrees = 5 * (step <= 72 ? step : 144 - step);
        bench.act("edit_mate", R"({"mate":")" + drive + R"(","values":{"turn":)" + std::to_string(degrees) + "}}");
        EXPECT_NEAR(bench.mate(drive).values[0], degrees, CLOSE);
        const auto a = end_of(rocker, 18), b = end_of(coupler, 30), c = end_of(crank, 6), d = end_of(coupler, 0);
        worst = std::max({worst, std::hypot(a.x - b.x, a.y - b.y, a.z - b.z), std::hypot(c.x - d.x, c.y - d.y, c.z - d.z)});
        const double now = bench.mate(swing).values[0];
        EXPECT_LT(std::abs(now - before), 10) << "jumped at " << degrees;
        before = now;
        least = std::min(least, now);
        most = std::max(most, now);
        EXPECT_GT(a.y, 0) << "the rocker changed sides at " << degrees;
    }
    EXPECT_LT(worst, CLOSE);
    EXPECT_GT(most - least, 30);
    EXPECT_LT(way(start, bench.at(rocker)).shift, CLOSE);
    EXPECT_LT(way(start, bench.at(rocker)).turn, CLOSE);
}

// R-ASM-004 TC-3: what contradicts is refused by name, and what repeats is taken.
TEST(Mates, NameWhatContradicts) {
    Rail bench;
    bench.slide();
    const auto before = document_work::text(bench.document());
    const auto why = bench.refused("add_mate", Bench::joint("fastened", Bench::whole(bench.rail), Bench::whole(bench.carriage), R"(,"offset":)" + shifted(0, 0, 30)));
    EXPECT_EQ(why, "This fixed joint and Slider: Carriage on Rail contradict each other, so nothing was moved.");
    EXPECT_EQ(document_work::text(bench.document()), before);
    const auto trial = bench.apart("mate_preview", R"({"type":"add_mate","args":)" +
                                                       Bench::joint("fastened", Bench::whole(bench.rail), Bench::whole(bench.carriage), R"(,"offset":)" + shifted(0, 0, 30)) + "}");
    EXPECT_EQ(json::write(*trial.member("holds")), "false");
    EXPECT_EQ(text_of(trial, "reason"), why);
    ASSERT_TRUE(trial.member("conflicts"));
    EXPECT_EQ(*trial.member("conflicts")->as<json::Array>()->front().as<std::string>(), "mate-1");

    const auto second = bench.join("slider", bench.edge(bench.rail, "end", "line-3"), bench.side(bench.carriage, "line-3"));
    ASSERT_EQ(second, "mate-2");
    EXPECT_TRUE(bench.shown(second).member("notNeeded"));
    EXPECT_EQ(bench.ways(bench.carriage), 1);
    EXPECT_LT(way(bench.at(bench.carriage), assembly::motion_of({1, 0, 0, 0, 1, 0, 0, 0, 1, 0, -10, 20})).shift, 1e-9);
}

// R-ASM-004 C8 and C9 in the core: what does not suit a type is refused with what is needed. C10: the first stays, or the chosen one.
TEST(Mates, SayWhatTheyNeed) {
    Rail bench;
    const auto &rail = bench.rail, &carriage = bench.carriage;
    const auto corner = [&](const std::string &one) { return bench.corner(one, "line-1", "line-2", "end"); };
    EXPECT_NE(bench.refused("add_mate", Bench::joint("slider", corner(rail), corner(carriage))).find("A Slider joint needs a straight edge"), std::string::npos)
        << bench.refused("add_mate", Bench::joint("slider", corner(rail), corner(carriage)));
    EXPECT_NE(bench.refused("add_mate", Bench::joint("ball", bench.side(rail, "end"), bench.side(carriage, "end"))).find("A Ball joint needs"), std::string::npos);
    EXPECT_NE(bench.refused("add_mate", Bench::joint("revolute", Bench::whole(rail), Bench::whole(carriage))).find("A Revolute joint needs"), std::string::npos);
    EXPECT_NE(bench.refused("add_mate", Bench::joint("fastened", Bench::whole(rail), Bench::whole(rail))).find("cannot be joined to itself"), std::string::npos);
    EXPECT_TRUE(bench.model().mates.empty());

    bench.slide();
    const auto stood = bench.at(rail);
    bench.drag(carriage, 100, 50, 50);
    EXPECT_LT(way(stood, bench.at(rail)).shift, 1e-12);
    EXPECT_AT(bench.origin(carriage), 100, -10, 20, CLOSE);
    // The other one stays still when it is chosen, and the rail goes.
    bench.act("set_instance", R"({"instance":")" + carriage + R"(","grounded":true})");
    bench.drag(rail, 30, 10, 0);
    EXPECT_AT(bench.origin(carriage), 100, -10, 20, 1e-6);
    EXPECT_AT(bench.origin(rail), 30, 0, 0, CLOSE);
}

// R-ASM-005 TC-1 and TC-2: a carriage with four wheels between 0 and a parameter, and the parameter changes.
TEST(Mates, StopAtLimitsThatFollowParameters) {
    Rail bench;
    run(bench, params_fixtures::add("travel", "500 mm"));
    const auto wheel = bench.box("Wheel", 5, 5, 5);
    std::vector<std::string> wheels;
    for (const auto &[x, y] : {std::pair(0, -15), std::pair(35, -15), std::pair(0, 30), std::pair(35, 30)}) {
        wheels.push_back(bench.place(wheel, shifted(x, y, 20)));
        bench.join("fastened", Bench::whole(bench.carriage), Bench::whole(wheels.back()));
    }
    const auto slide = bench.slide(R"(,"limits":{"travel":{"lowest":0,"highest":"=travel"}})");
    const auto stands = [&](double x) {
        EXPECT_AT(bench.origin(bench.carriage), x, -10, 20, CLOSE);
        EXPECT_AT(bench.origin(wheels[0]), x, -15, 20, CLOSE);
        EXPECT_AT(bench.origin(wheels[3]), x + 35, 30, 20, CLOSE);
    };
    bench.drag(bench.carriage, -300, 0, 0);
    stands(0);
    bench.drag(bench.carriage, 2000, 0, 0);
    stands(500);
    bench.drag(wheels[1], -100, 40, 0); // a wheel takes the carriage along
    stands(400);
    bench.drag(bench.carriage, 100, 0, 0);

    const auto shown = bench.shown(slide);
    const auto &highest = *shown.member("freedoms")->as<json::Array>()->front().member("highest");
    EXPECT_EQ(json::write(*highest.member("formula")), "\"=travel\"") << "as it was typed, for the field of the panel";
    const auto travel = params_fixtures::id_of(bench.document(), "travel");
    run(bench, params_fixtures::edit(travel, "700 mm"));
    stands(500);
    bench.drag(bench.carriage, 2000, 0, 0);
    stands(700);
    const auto before = bench.model();
    run(bench, params_fixtures::edit(travel, "300 mm"));
    stands(300);
    const auto notices = assembly::notices(before, bench.model());
    ASSERT_EQ(notices.size(), 1u);
    EXPECT_NE(notices[0].find("Carriage"), std::string::npos) << notices[0];
    EXPECT_NE(notices[0].find("300 mm"), std::string::npos) << notices[0];
    // One step back brings both the parameter and the carriage.
    EXPECT_TRUE(bench.undo());
    stands(700);
    EXPECT_TRUE(bench.redo());
    stands(300);

    // Below the lowest: the limits stay as they were, and the list says so.
    run(bench, params_fixtures::edit(travel, "-10 mm"));
    EXPECT_EQ(bench.mate(slide).limits[0].highest->value, 300);
    EXPECT_NE(text_of(bench.shown(slide), "problem"), "");
    stands(300);
}

// R-ASM-005 TC-3: three drawers, each on its own slide.
TEST(Mates, AreRepeatedForTheSamePart) {
    Bench bench;
    const auto cabinet = bench.place(bench.box("Cabinet", 20, 600, 900));
    const auto runner = bench.box("slide", 10, 560, 20), drawer = bench.box("Drawer", 300, 560, 150);
    run(bench, params_fixtures::add_to(runner, "travel", "22 in", true));
    std::vector<std::string> slides, drawers;
    for (int i = 0; i < 3; ++i) {
        slides.push_back(bench.place(runner, shifted(20, 0, 100 + 250 * i)));
        drawers.push_back(bench.place(drawer, shifted(30, 0, 100 + 250 * i)));
        bench.join("fastened", Bench::whole(cabinet), Bench::whole(slides.back()));
    }
    const auto first = bench.join("slider", bench.edge(slides[0], "line-2", "end"), bench.side(drawers[0], "line-1"),
                                  R"(,"limits":{"travel":{"lowest":0,"highest":"=slide.travel"}})");
    bench.act("repeat_mate", R"({"mate":")" + first + R"(","instances":[")" + drawers[1] + R"(",")" + drawers[2] + R"("]})");
    ASSERT_EQ(bench.model().mates.size(), 6u);
    for (std::size_t i = 0; i < 3; ++i) {
        const auto mate = i == 0 ? bench.mate(first) : *bench.model().mates[3 + i];
        EXPECT_EQ(mate.still.body(), slides[i]);
        EXPECT_EQ(mate.moving.body(), drawers[i]);
        const auto axis = kernel::applied(assembly::motion_of(mate.still.frame), {0, 0, 1});
        const double sign = axis.y > mate.still.frame[10] ? 1 : -1;
        bench.drag(drawers[i], 0, sign * 5000, 0);
        EXPECT_NEAR(std::abs(bench.origin(drawers[i]).y), 558.8, CLOSE) << i;
        EXPECT_NEAR(bench.origin(drawers[i]).z, 100 + 250.0 * static_cast<double>(i), CLOSE);
    }
    EXPECT_TRUE(bench.undo());
    EXPECT_NEAR(bench.origin(drawers[2]).y, 0, CLOSE);
}

// R-ASM-005 TC-4.
TEST(Mates, RefuseLimitsTheWrongWayRound) {
    Rail bench;
    const auto slide = bench.slide(R"(,"limits":{"travel":{"lowest":0,"highest":500}})");
    const auto why = bench.refused("edit_mate", R"({"mate":")" + slide + R"(","limits":{"travel":{"lowest":600}}})");
    EXPECT_EQ(why, "The lowest limit, 600 mm, is above the highest, 500 mm.");
    EXPECT_EQ(bench.mate(slide).limits[0].lowest->value, 0);
    EXPECT_EQ(bench.mate(slide).limits[0].highest->value, 500);
    EXPECT_NE(bench.refused("edit_mate", R"({"mate":")" + slide + R"(","limits":{"turn":{"lowest":0}}})").find("no movement called turn"), std::string::npos);
    // null takes one away.
    bench.act("edit_mate", R"({"mate":")" + slide + R"(","limits":{"travel":{"highest":null}}})");
    bench.drag(bench.carriage, 900, 0, 0);
    EXPECT_AT(bench.origin(bench.carriage), 900, -10, 20, CLOSE);
}

// The other way, another type and another pick keep the parts where they stand.
TEST(Mates, StayWhereTheyAreWhenTheyAreEdited) {
    Bench bench;
    const auto plate = bench.place(bench.box("Plate", 300, 300, 10)), block = bench.place(bench.box("Block", 40, 30, 20), turned(25, 120, 90, 10));
    const auto flat = bench.join("planar", bench.side(plate, "end"), bench.side(block, "start"));
    bench.act("edit_mate", R"({"mate":")" + flat + R"(","values":{"x":12,"y":-7,"turn":40}})");
    const auto stood = bench.at(block);
    EXPECT_NEAR(way(assembly::motion_of({1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}), stood).turn, 65, CLOSE);
    for (const char *change : {R"("reverse":true)", R"("reverse":true)", R"("type":"planar")", R"("type":"fastened")"}) {
        bench.act("edit_mate", R"({"mate":")" + flat + "\"," + change + "}");
        EXPECT_LT(way(stood, bench.at(block)).shift, 1e-6) << change;
        EXPECT_LT(way(stood, bench.at(block)).turn, 1e-6) << change;
    }
    EXPECT_EQ(bench.ways(block), 0);
}

// "Bring them together" puts face on face, edge on edge and corner on corner.
TEST(Mates, BringPicksTogether) {
    Bench bench;
    const auto block = bench.place(bench.box("Block", 100, 100, 100)), cube = bench.place(bench.box("Cube", 20, 20, 20), turned(10, 300, 40, 250));
    bench.join("planar", bench.side(block, "end"), bench.side(cube, "start"), R"(,"align":true)");
    EXPECT_NEAR(bench.origin(cube).z, 100, CLOSE);
    EXPECT_TRUE(bench.undo());
    bench.join("ball", bench.corner(block, "line-1", "line-2", "end"), bench.corner(cube, "line-1", "line-4", "start"), R"(,"align":true)");
    EXPECT_AT(bench.origin(cube), 100, 0, 100, CLOSE);
    EXPECT_TRUE(bench.undo());
    bench.join("cylindrical", bench.edge(block, "line-1", "line-2"), bench.edge(cube, "line-1", "line-4"), R"(,"align":true)");
    EXPECT_AT(bench.origin(cube), 100, 0, 250, CLOSE);
}

// Saved and opened again: the same text, and the same places after the same drags.
TEST(Mates, AreTheSameAfterOpening) {
    const auto work = [](Bench &bench, const std::string &carriage) {
        bench.drag(carriage, 33.3, 7, -2);
        bench.act("edit_mate", R"({"mate":"mate-1","values":{"travel":211.7}})");
        bench.drag(carriage, 1000, 0, 0);
        return document_work::text(bench.document());
    };
    Rail bench;
    run(bench, params_fixtures::add("travel", "500 mm"));
    bench.slide(R"(,"limits":{"travel":{"lowest":"=-travel/2","highest":"=travel"}})");
    const auto text = core::write(bench.model());
    const auto read = core::read(text);
    ASSERT_TRUE(std::holds_alternative<core::Model>(read)) << std::get<core::Refusal>(read).reason;
    EXPECT_EQ(core::write(std::get<core::Model>(read)), text);
    Bench again(std::get<core::Model>(read));
    EXPECT_EQ(work(again, bench.carriage), work(bench, bench.carriage));
}

// R-ASM-001 C4 and C7: the joints of a deleted instance go with it in one step; without its source they stay and hold.
TEST(Mates, GoWithTheirInstanceButNotWithTheSource) {
    Rail bench;
    bench.slide();
    const auto text = document_work::text(bench.document());
    bench.act("delete_instances", R"({"instances":[")" + bench.carriage + R"("]})");
    EXPECT_TRUE(bench.model().mates.empty());
    EXPECT_TRUE(bench.undo());
    EXPECT_EQ(document_work::text(bench.document()), text);
    bench.act("delete_part", R"({"part":"part-2"})");
    ASSERT_EQ(bench.model().mates.size(), 1u);
    bench.drag(bench.carriage, 50, 50, 0);
    EXPECT_AT(bench.origin(bench.carriage), 50, -10, 20, CLOSE);
    bench.act("settle_mates", "{}");
    EXPECT_EQ(bench.mate("mate-1").moving.state, "lost");
    EXPECT_NE(text_of(bench.shown("mate-1"), "problem"), "");
}

// A shape that changes: the joint finds its faces again, its part goes with them, and undo takes both back at once.
TEST(Mates, FollowTheShapeOfTheirParts) {
    Rail bench;
    const auto slide = bench.join("planar", bench.side(bench.rail, "end"), bench.side(bench.carriage, "start"));
    EXPECT_FALSE(behind(bench));
    bench.act("edit_extrude", R"({"feature":"extrude-1","distance":35})");
    EXPECT_TRUE(behind(bench));
    bench.act("settle_mates", "{}");
    EXPECT_AT(bench.origin(bench.carriage), 0, -10, 35, CLOSE);
    EXPECT_FALSE(behind(bench));
    EXPECT_TRUE(bench.mate(slide).still.state.empty());
    EXPECT_TRUE(bench.undo());
    EXPECT_AT(bench.origin(bench.carriage), 0, -10, 20, CLOSE);
    EXPECT_FALSE(behind(bench));
    EXPECT_TRUE(bench.redo());
    EXPECT_AT(bench.origin(bench.carriage), 0, -10, 35, CLOSE);
}

// A face that is joined and marked as machined at once (R-MACH-006): both follow it, and undo takes both back.
TEST(Mates, ShareTheirFaceWithAMachinedMark) {
    Rail bench;
    const auto top = [&](double height) { return marked::flat(bench.model(), 300, 10, height); };
    const auto on = [&] { return *marked::marks(bench.model()).member("faces")->as<json::Array>()->front().member("faces")->as<json::Array>()->front().as<double>(); };
    const auto number = [](const std::string &face) { return *json::parse(face)->member("face")->as<double>(); };
    const auto slide = bench.join("planar", bench.side(bench.rail, "end"), bench.side(bench.carriage, "start"));
    run(bench, marked::mark({top(20)}));
    const std::vector<std::string> one{"Ra 3.2 ok 1"};
    EXPECT_EQ(marked::machined(bench.model()), one);
    EXPECT_FALSE(behind(bench)); // a mark changes no shape
    bench.act("edit_extrude", R"({"feature":"extrude-1","distance":35})");
    bench.act("settle_mates", "{}");
    EXPECT_AT(bench.origin(bench.carriage), 0, -10, 35, CLOSE);
    EXPECT_TRUE(bench.mate(slide).still.state.empty());
    EXPECT_EQ(marked::machined(bench.model()), one);
    EXPECT_EQ(on(), number(top(35)));
    EXPECT_TRUE(bench.undo());
    EXPECT_AT(bench.origin(bench.carriage), 0, -10, 20, CLOSE);
    EXPECT_EQ(marked::machined(bench.model()), one);
    EXPECT_EQ(on(), number(top(20)));
    bench.act("delete_mates", R"({"mates":[")" + slide + R"("]})");
    EXPECT_EQ(marked::machined(bench.model()), one);
}

// A breadboard has no body, so it is no part that can be placed or joined (R-ELEC-003).
TEST(Mates, LeaveOutBoardsWithoutABody) {
    Rail bench;
    bench.act("add_layout", R"({"type":"breadboard-half"})");
    ASSERT_EQ(bench.model().layouts.size(), 1u);
    const auto all = bench.look("assembly");
    EXPECT_EQ(all.member("sources")->as<json::Array>()->size(), 2u); // rail and carriage
    const auto why = bench.refused("insert_instance", R"({"part":"layout-1"})");
    EXPECT_NE(why.find("layout-1"), std::string::npos) << why;
    EXPECT_NE(bench.refused("add_mate", Bench::joint("fastened", Bench::whole(bench.rail), Bench::whole("layout-1"))), "");
}

// R-ASM-006 TC-3: a pod that stands on a cabinet is held, one 5 mm above it is not, and a joint of the member takes its place.
TEST(Mates, HoldPartsThatTouch) {
    Bench bench;
    const auto cabinet = bench.place(bench.box("Cabinet", 500, 300, 700));
    const auto pod = bench.box("Pod", 60, 40, 30);
    const auto stands = bench.place(pod, shifted(50, 50, 700)), floats = bench.place(pod, shifted(200, 50, 705));
    const auto held_loose = [&] { // the view has to live as long as its list is read
        const auto view = bench.apart("mate_upkeep");
        return *view.member("pairs")->as<json::Array>();
    };
    const auto pairs = held_loose();
    ASSERT_EQ(pairs.size(), 1u);
    EXPECT_EQ(text_of(pairs[0], "still"), cabinet);
    EXPECT_EQ(text_of(pairs[0], "moving"), stands);
    const auto add = R"({"pairs":)" + json::write(json::Value{pairs}) + "}";
    bench.act("add_automatic_mates", add);
    ASSERT_EQ(bench.model().mates.size(), 1u);
    EXPECT_TRUE(bench.model().mates[0]->automatic);
    EXPECT_TRUE(bench.shown("mate-1").member("automatic"));
    EXPECT_EQ(bench.ways(stands), 0);
    EXPECT_EQ(bench.ways(floats), -1);
    EXPECT_TRUE(held_loose().empty());
    // It belongs to the step before it.
    EXPECT_TRUE(bench.undo());
    EXPECT_EQ(bench.model().instances.size(), 2u);
    EXPECT_TRUE(bench.redo());
    ASSERT_EQ(bench.model().mates.size(), 1u);

    bench.join("slider", bench.edge(cabinet, "line-1", "end"), bench.side(stands, "line-1"));
    ASSERT_EQ(bench.model().mates.size(), 1u);
    EXPECT_FALSE(bench.model().mates[0]->automatic);
    EXPECT_TRUE(bench.undo());
    // Deleted by the member: it does not come back.
    bench.act("delete_mates", R"({"mates":["mate-1"]})");
    EXPECT_TRUE(held_loose().empty());
    // Moved away by hand it lets go.
    EXPECT_TRUE(bench.undo());
    bench.drag(stands, 0, 0, 40);
    EXPECT_TRUE(bench.model().mates.empty());
    EXPECT_AT(bench.origin(stands), 50, 50, 740, 1e-9);
}

/** Two side plates, a beam and two wheel kits held together as Gantry, on a rail. */
struct Gantry : Bench {
    std::string rail, group;
    std::vector<std::string> members;
    Gantry() {
        rail = place(box("Y rail", 20, 800, 20));
        const auto plate = box("Side plate", 10, 120, 200), beam = box("Beam", 400, 40, 40), kit = box("Wheel kit", 10, 60, 30);
        members = {place(plate, shifted(20, 0, 0)), place(plate, shifted(430, 0, 0)), place(beam, shifted(30, 40, 150)), place(kit, shifted(20, 120, 0)), place(kit, shifted(430, 120, 0))};
        for (std::size_t i = 1; i < members.size(); ++i)
            join("fastened", whole(members[i < 3 ? 0 : i - 3]), whole(members[i]));
        act("create_assembly", R"({"name":"Gantry","instances":)" + list(members) + "}");
        group = model().instances.back()->id;
    }
    static std::string list(const std::vector<std::string> &ids) {
        std::string all;
        for (const auto &id : ids)
            all += (all.empty() ? "[\"" : ",\"") + id + "\"";
        return all + "]";
    }
    std::map<std::string, kernel::Motion> places() const {
        std::map<std::string, kernel::Motion> all;
        for (const auto &leaf : assembly::leaves(model()))
            all.emplace(leaf.path.substr(leaf.path.rfind('/') + 1), leaf.at);
        return all;
    }
};

// R-ASM-002 TC-1 and TC-3 with joints, and C2: they stay inside the group.
TEST(Mates, KeepASubAssemblyTogether) {
    Gantry bench;
    ASSERT_EQ(bench.model().mates.size(), 4u);
    for (const auto &mate : bench.model().mates)
        EXPECT_EQ(mate->parent, assembly::find(bench.model(), bench.group)->source);
    const auto before = bench.places();
    const auto slide = bench.join("slider", bench.edge(bench.rail, "line-2", "end"), Bench::whole(bench.group), R"(,"limits":{"travel":{"lowest":0,"highest":400}})");
    bench.act("edit_mate", R"({"mate":")" + slide + R"(","values":{"travel":150}})");
    const double sign = bench.origin(bench.group).y > 0 ? 1 : -1;
    for (const auto &[id, at] : bench.places()) {
        const double by = id == bench.rail ? 0 : 150 * sign;
        EXPECT_AT(at.shift, before.at(id).shift.x, before.at(id).shift.y + by, before.at(id).shift.z, CLOSE);
        EXPECT_LT(way(before.at(id), at).turn, CLOSE);
    }
    const auto stood = bench.places();
    bench.act("dissolve_assembly", R"({"instance":")" + bench.group + "\"}");
    std::size_t fixed = 0;
    for (const auto &mate : bench.model().mates)
        fixed += mate->type == assembly::solver::Type::fastened && mate->parent.empty();
    EXPECT_EQ(fixed, 4u);
    for (const auto &[id, at] : bench.places())
        EXPECT_LT(way(stood.at(id), at).shift, CLOSE) << id;
    EXPECT_TRUE(bench.undo());
    EXPECT_EQ(bench.model().mates.size(), 5u);
}

// R-ASM-003 C3 in the core: a part on a slider in an assembly of 500 is dragged in far less than 33 ms.
TEST(Mates, AreFastWithFiveHundredParts) {
    Bench bench;
    const auto rail = bench.place(bench.box("Rail", 600, 20, 20)), part = bench.box("Carriage", 10, 10, 10);
    auto model = bench.model();
    for (int i = 2; i <= 500; ++i) {
        auto one = *model.instances.front();
        one.id = "inst-" + std::to_string(i);
        one.name = "Carriage " + std::to_string(i);
        one.source = part;
        one.at[9] = i;
        model.instances.push_back(std::make_shared<const assembly::Instance>(one));
    }
    const auto first = bench.place(part);
    const auto slide = bench.mate(bench.join("slider", bench.edge(rail, "line-1", "end"), bench.side(first, "line-1")));
    for (int i = 2; i <= 500; ++i) {
        auto mate = slide;
        mate.id = "mate-" + std::to_string(i);
        mate.moving.place = "inst-" + std::to_string(i);
        if (i % 2 == 0) { // each second one hangs on the one before it
            mate.type = assembly::solver::Type::fastened;
            mate.still = {.place = "inst-" + std::to_string(i - 1)};
            mate.moving = {.place = mate.moving.place};
            mate.moving.frame = assembly::at_of(assembly::motion_of({1, 0, 0, 0, 1, 0, 0, 0, 1, i == 2 ? -2.0 : -1.0, 0, 0}));
            mate.offset = assembly::HERE;
        } else {
            mate.offset[9] = mate.offset[10] = mate.offset[11] = 0;
            mate.moving.frame = mate.still.frame;
        }
        model.mates.push_back(std::make_shared<const assembly::Mate>(mate));
    }
    const double each = timing::best_within(16, [&] { // each run moves it on from where the last one left it
        const auto begin = std::chrono::steady_clock::now();
        constexpr int STEPS = 20;
        for (int i = 0; i < STEPS; ++i)
            EXPECT_FALSE(assembly::move(model, {"inst-251"}, assembly::motion_of({1, 0, 0, 0, 1, 0, 0, 0, 1, 1, 1, 0})));
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count() / STEPS;
    });
    RecordProperty("ms_each", std::to_string(each));
    EXPECT_LT(each, 16) << "A-ASM-1 K4";
}

} // namespace
