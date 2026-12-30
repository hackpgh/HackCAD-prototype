// Links between joints and motors in a project (R-MOT-001, R-MOT-002). Every number they are held against is worked out by hand.

#include "document_work.h"
#include "link_work.h"
#include "timing.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <string>
#include <variant>
#include <vector>

namespace {

using link_work::in_quotes;
using link_work::Machine;
using link_work::number;
using link_work::number_of;
using link_work::text_of;
using mate_work::shifted;
using mate_work::turned;

constexpr double CLOSE = 0.001; // mm and degrees, R-MOT-001 C2
constexpr double PI = 3.14159265358979323846;

/** The command that gives a part a value of its own. */
std::string stating(const std::string &name, const std::string &value, const std::string &part) {
    return commands::make("add_parameter", R"({"name":)" + in_quotes(name) + R"(,"formula":)" + in_quotes(value) + R"(,"part":)" + in_quotes(part) + "}");
}

// R-MOT-001 TC-1: one turn of every driver, and the driven one back again.
TEST(Links, MoveBothWaysAtTheRatioOfTheirParts) {
    struct Case {
        const char *kind, *sizes;
        bool turns;
        double moves;
        const char *ratio;
    };
    const std::vector<Case> cases{{"gears", R"(,"sizes":{"teeth":20,"driven_teeth":60})", true, 120, "3 : 1"},
                                  {"belt", R"(,"sizes":{"teeth":20,"pitch":2})", false, 40, "40 mm per turn"},
                                  {"belt", R"(,"sizes":{"teeth":20,"driven_teeth":40})", true, 180, "2 : 1"},
                                  {"screw", R"(,"sizes":{"pitch":2,"starts":4})", false, 8, "8 mm per turn"},
                                  {"rack", R"(,"sizes":{"teeth":20,"module":1})", false, 20 * PI, ""}};
    for (const auto &one : cases) {
        SCOPED_TRACE(std::string(one.kind) + (one.turns ? " turns" : " slides"));
        Machine bench;
        const auto driver = bench.wheel(100, 100), driven = one.turns ? bench.wheel(200, 100) : bench.slide();
        const auto id = bench.link(one.kind, driver, driven, one.sizes);
        if (*one.ratio)
            EXPECT_EQ(text_of(bench.link_shown(id), "ratio"), one.ratio);
        bench.bring(driver, 360);
        EXPECT_NEAR(bench.value(driver), 360, CLOSE);
        EXPECT_NEAR(std::abs(bench.value(driven)), one.moves, CLOSE);
        bench.bring(driven, 0);
        EXPECT_NEAR(bench.value(driver), 0, CLOSE);
        EXPECT_NEAR(bench.value(driven), 0, CLOSE);

        // C7: the other way round.
        bench.bring(driver, 90);
        const double way = bench.value(driven);
        bench.bring(driver, 0);
        bench.act("edit_link", R"({"link":)" + in_quotes(id) + R"(,"reverse":true})");
        bench.bring(driver, 90);
        EXPECT_NEAR(bench.value(driven), -way, CLOSE);
    }
}

// Wheels in mesh turn against each other and a belt turns both alike, whichever way round their joints were made.
TEST(Links, TurnTheWayTheirPartsDo) {
    for (const bool over : {false, true})
        for (const std::string kind : {"gears", "belt"}) {
            Machine bench;
            const auto one = bench.wheel(100, 100), other = bench.wheel(200, 100);
            if (over)
                bench.act("edit_mate", R"({"mate":)" + in_quotes(other) + R"(,"reverse":true})");
            bench.link(kind, one, other);
            const auto shaft = bench.mate(other).moving.place;
            bench.bring(one, 30);
            const auto turn = bench.at(shaft).turn;
            const auto first = bench.at(bench.mate(one).moving.place).turn;
            const double way = std::atan2(turn[3], turn[0]) * std::atan2(first[3], first[0]);
            EXPECT_EQ(way > 0, kind == "belt") << kind << over;
        }
}

// A cylindrical joint is a screw and its nut: turning it moves it along.
TEST(Links, MakeAScrewOfACylindricalJoint) {
    Machine bench;
    const auto shaft = bench.wheel(100, 100);
    bench.act("edit_mate", R"({"mate":)" + in_quotes(shaft) + R"(,"type":"cylindrical"})");
    bench.link("screw", shaft, shaft, R"(,"sizes":{"lead":8})");
    const auto names = assembly::solver::freedoms(assembly::solver::Type::cylindrical);
    const std::size_t turn = names[0] == std::string("turn") ? 0 : 1;
    const double stood = bench.origin(bench.mate(shaft).moving.place).z;
    bench.bring(shaft, 720);
    EXPECT_NEAR(bench.value(shaft, turn), 720, CLOSE);
    EXPECT_NEAR(std::abs(bench.value(shaft, 1 - turn)), 16, CLOSE);
    EXPECT_NEAR(std::abs(bench.origin(bench.mate(shaft).moving.place).z - stood), 16, CLOSE);
}

// R-MOT-001 TC-2 and V1: a gantry on two screws of 8 mm goes 8 mm per turn of either, and all stops at its limit.
TEST(Links, StopTogetherAtALimit) {
    Machine bench;
    const auto left = bench.wheel(100, 100), right = bench.wheel(100, 300), gantry = bench.slide(Machine::limits("travel", 0, 400));
    const auto screw = bench.link("screw", left + " " + right, gantry, R"(,"sizes":{"lead":8})");
    if (bench.step(left, 360).member("stopped")) // the axis of the slider looks the other way
        bench.act("edit_link", R"({"link":)" + in_quotes(screw) + R"(,"reverse":true})");
    bench.bring(left, 360);
    EXPECT_NEAR(bench.value(gantry), 8, CLOSE);
    bench.bring(right, 720);
    EXPECT_NEAR(bench.value(gantry), 16, CLOSE);
    EXPECT_NEAR(bench.value(left), 720, CLOSE);
    bench.told();
    bench.bring(left, 60 * 360);
    EXPECT_NEAR(bench.value(gantry), 400, CLOSE);
    EXPECT_NEAR(bench.value(left), 50 * 360, CLOSE);
    EXPECT_NEAR(bench.value(right), 50 * 360, CLOSE);
    const auto told = bench.told();
    EXPECT_NE(told.find("stopped at 18000"), std::string::npos) << told;
    EXPECT_NE(told.find("is at its limit of 400 mm"), std::string::npos) << told;

    // Dragged by hand, the carriage takes the screws along, and stops at the other end.
    const auto carriage = bench.mate(gantry).moving.place;
    const double x = bench.origin(carriage).x;
    bench.drag(carriage, x > 0 ? -80 : 80, 0, 0);
    EXPECT_NEAR(bench.value(gantry), 320, CLOSE);
    EXPECT_NEAR(bench.value(right), 40 * 360, CLOSE);
    bench.drag(carriage, x > 0 ? -5000 : 5000, 0, 0);
    EXPECT_NEAR(bench.value(gantry), 0, CLOSE);
    EXPECT_NEAR(bench.value(left), 0, CLOSE);
}

// R-MOT-001 TC-3.
TEST(Links, SayTheStepsForTheFirmware) {
    Machine bench;
    const auto motor = bench.wheel(100, 100), slider = bench.slide(), other = bench.wheel(300, 100), table = bench.wheel(400, 100), slide = bench.slide();
    const auto screw = bench.link("screw", motor, slider, R"(,"sizes":{"lead":8},"steps":200,"microsteps":16)");
    const auto belt = bench.link("belt", other, slide, R"(,"sizes":{"teeth":20,"pitch":2})");
    const auto gears = bench.link("gears", other, table, R"(,"sizes":{"teeth":20,"driven_teeth":60})");
    EXPECT_EQ(text_of(bench.link_shown(screw), "firmware"), "400.00 steps per mm");
    EXPECT_EQ(text_of(bench.link_shown(belt), "firmware"), "80.00 steps per mm");
    EXPECT_EQ(text_of(bench.link_shown(gears), "firmware"), "26.67 steps per degree");
    bench.act("edit_link", R"({"link":)" + in_quotes(belt) + R"(,"microsteps":32})");
    EXPECT_EQ(text_of(bench.link_shown(belt), "firmware"), "160.00 steps per mm");
}

// R-MOT-001 TC-4: C5 and C9.
TEST(Links, RefuseASecondDriverAndKeepWhatIsIncomplete) {
    Machine bench;
    const auto motor = bench.wheel(100, 100), other = bench.wheel(300, 100), slider = bench.slide();
    const auto belt = bench.link("belt", motor, slider);
    const auto stood = document_work::text(bench.document());
    const auto why = bench.refused("add_link", Machine::wish("screw", other, slider));
    EXPECT_EQ(why, "This joint is already driven by Belt drive.");
    EXPECT_EQ(document_work::text(bench.document()), stood);
    EXPECT_EQ(text_of(bench.tried("add_link", Machine::wish("screw", other, slider)), "reason"), why);
    EXPECT_EQ(text_of(*bench.tried("edit_link", R"({"link":)" + in_quotes(belt) + R"(,"kind":"rack"})").member("link"), "ratio"), "62.832 mm per turn");
    EXPECT_EQ(document_work::text(bench.document()), stood);

    bench.act("delete_mates", R"({"mates":[)" + in_quotes(motor) + "]}");
    const auto shown = bench.link_shown(belt);
    EXPECT_EQ(json::write(*shown.member("complete")), "false");
    EXPECT_NE(text_of(shown, "problem").find("is gone"), std::string::npos);
    EXPECT_EQ(bench.ways(bench.mate(slider).moving.place), 1);
    bench.bring(slider, 70);
    EXPECT_NEAR(bench.value(slider), 70, CLOSE);
    // Repaired with another joint it holds from where the parts stand.
    bench.act("edit_link", R"({"link":)" + in_quotes(belt) + R"(,"drivers":[)" + in_quotes(other) + "]}");
    EXPECT_NEAR(bench.value(slider), 70, CLOSE);
    bench.bring(other, 360);
    EXPECT_NEAR(std::abs(bench.value(slider) - 70), 40, CLOSE);
}

// C5: a loop of links that agrees is held, one with another ratio is not.
TEST(Links, CloseALoopOnlyAtTheSameRatio) {
    Machine bench;
    const auto a = bench.wheel(100, 100), b = bench.wheel(200, 100), c = bench.wheel(300, 100), d = bench.wheel(400, 100);
    const auto belt = [](int driver, int driven) { return R"(,"sizes":{"teeth":)" + std::to_string(driver) + R"(,"driven_teeth":)" + std::to_string(driven) + "}"; };
    bench.link("belt", a, b, belt(20, 40));
    bench.link("belt", b, c, belt(20, 40));
    EXPECT_EQ(bench.refused("add_link", Machine::wish("belt", c, a, belt(20, 40))), "These joints go together already, with another ratio, by Belt drive, so this link was not made.");
    bench.link("belt", c, a, belt(80, 20));
    bench.link("gears", a, d, belt(20, 20));
    bench.bring(b, 1000);
    EXPECT_NEAR(bench.value(a), 2000, CLOSE);
    EXPECT_NEAR(bench.value(c), 500, CLOSE);
    EXPECT_NEAR(bench.value(d), -2000, CLOSE);
}

// A-MOT-1 K1: no jump at 360 degrees, and exact after any number of turns, in small steps and in one.
TEST(Links, CountTurnsWithoutAnEnd) {
    Machine bench;
    const auto pinion = bench.wheel(100, 100), table = bench.wheel(200, 100);
    bench.link("gears", pinion, table, R"(,"sizes":{"teeth":7,"driven_teeth":31})");
    for (int degrees = 0; degrees <= 1080; degrees += 45) {
        bench.bring(pinion, degrees);
        ASSERT_NEAR(bench.value(table), -degrees * 7.0 / 31, 360e-6) << degrees;
    }
    bench.bring(pinion, 1e6 * 360);
    EXPECT_NEAR(bench.value(table), -1e6 * 360 * 7 / 31, 360e-6);
    bench.bring(pinion, -90);
    EXPECT_NEAR(bench.value(table), 90 * 7.0 / 31, 360e-6);
}

// Four bars of these lengths on revolute joints, as in mate_test.cpp.
struct FourBars : Machine {
    std::string crank, swing;
    double degrees = 0; ///< Where the crank stands when its joint is at 0.
    FourBars(double length, double coupler, double rocker, double ground, double start = 0) {
        const auto bar = [&](const std::string &name, double size, double x, double y, double turn) { return place(box(name, size, 2, 2), turned(turn, x, y, 100)); };
        const double x = length * std::cos(start * PI / 180), y = length * std::sin(start * PI / 180), apart = std::hypot(ground - x, y);
        const double along = (coupler * coupler - rocker * rocker + apart * apart) / (2 * apart), up = std::sqrt(coupler * coupler - along * along);
        const double toward = std::atan2(-y, ground - x), meet = toward + std::atan2(up, along);
        const double end_x = x + coupler * std::cos(meet), end_y = y + coupler * std::sin(meet);
        const auto base = bar("Ground", ground, 0, 0, 0), first = bar("Crank", length, 0, 0, start), second = bar("Coupler", coupler, x, y, meet * 180 / PI),
                   third = bar("Rocker", rocker, ground, 0, std::atan2(end_y, end_x - ground) * 180 / PI);
        const auto inner = [&](const std::string &one) { return edge(one, "line-1", "line-4"); };
        const auto outer = [&](const std::string &one) { return edge(one, "line-1", "line-2"); };
        crank = join("revolute", inner(base), inner(first));
        join("revolute", outer(first), inner(second));
        swing = join("revolute", outer(base), inner(third));
        join("revolute", outer(third), outer(second));
        ends_ = {third, second};
        lengths_ = {rocker, coupler};
    }
    double open() const {
        const auto a = kernel::applied(at(ends_[0]), {lengths_[0], 0, 0}), b = kernel::applied(at(ends_[1]), {lengths_[1], 0, 0});
        return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z);
    }

  private:
    std::vector<std::string> ends_;
    std::vector<double> lengths_;
};

// R-MOT-002 TC-1: the motor of 60 rpm on the crank; its speed is that of the part.
TEST(Motors, TakeTheSpeedOfTheirPart) {
    FourBars bench(6, 30, 18, 28);
    const auto part = assembly::find(bench.model(), bench.mate(bench.crank).moving.place)->source;
    run(bench, stating("speed", "60", part));
    bench.act("add_drive", R"({"mate":)" + in_quotes(bench.crank) + "}");
    const auto view = bench.look("links");
    const auto &drive = view.member("drives")->as<json::Array>()->front();
    EXPECT_EQ(text_of(drive, "words"), "60 rpm");
    EXPECT_EQ(json::write(*drive.member("stated")), "true");
    bench.bring(bench.crank, 90);
    EXPECT_NEAR(bench.value(bench.crank), 90, CLOSE);
    EXPECT_LT(bench.open(), CLOSE);

    // It follows the part until a speed is typed, and again when it is told to.
    const auto speed = [&] { return bench.model().drives.front()->speed; };
    run(bench, params_fixtures::edit(bench.model().parameters.back()->id, "90"));
    EXPECT_EQ(speed(), 90);
    bench.act("edit_drive", R"({"drive":"drive-1","speed":-12.5})");
    EXPECT_EQ(speed(), -12.5);
    bench.act("edit_drive", R"({"drive":"drive-1","follow":true})");
    EXPECT_EQ(speed(), 90);
}

// R-MOT-002 TC-2: C2, C3 and C5.
TEST(Motors, RefuseASecondOne) {
    Machine bench;
    const auto pinion = bench.wheel(100, 100), table = bench.wheel(200, 100), other = bench.wheel(300, 100);
    bench.link("gears", pinion, table, R"(,"sizes":{"teeth":20,"driven_teeth":60})");
    EXPECT_NE(bench.refused("add_drive", R"({"mate":)" + in_quotes(pinion) + R"(,"speed":NaN})"), "");
    EXPECT_NE(bench.refused("add_drive", R"({"mate":)" + in_quotes(pinion) + R"(,"speed":1e999})"), "");
    bench.act("add_drive", R"({"mate":)" + in_quotes(pinion) + R"(,"speed":-60})");
    EXPECT_EQ(bench.model().drives.front()->speed, -60);
    EXPECT_NE(bench.refused("edit_drive", R"({"drive":"drive-1","speed":1e999})"), "");
    const auto why = bench.refused("add_drive", R"({"mate":)" + in_quotes(table) + "}");
    EXPECT_EQ(why, "This joint goes together with Revolute: Wheel 1 on Post 1, which has a motor already. Drive that one, or delete its motor first.");
    EXPECT_EQ(bench.refused("add_drive", R"({"mate":)" + in_quotes(pinion) + "}"), "This joint has a motor already.");
    // Nor can a link bring two motors together.
    bench.act("add_drive", R"({"mate":)" + in_quotes(other) + "}");
    EXPECT_NE(bench.refused("add_link", Machine::wish("gears", other, pinion)).find("Two motors would drive these joints"), std::string::npos);
    EXPECT_NE(bench.refused("add_drive", R"({"mate":)" + in_quotes(bench.mate("mate-1").id) + "}").find("A motor can drive a joint that turns or slides"), std::string::npos);
}

// R-MOT-002 TC-3: these four bars cannot go round; C6 says at which angle they stop.
TEST(Motors, SayWhereTheMechanismStops) {
    FourBars bench(17, 30, 18, 28, 90);
    // They fold where the end of the crank is 30 - 18 = 12 mm from the other end of the ground: cos = (17² + 28² - 12²) / (2 · 17 · 28).
    // The crank starts at 90 degrees, so it gets there from below after 270 degrees less that angle.
    const double folded = std::acos((17.0 * 17 + 28 * 28 - 12 * 12) / (2 * 17 * 28)) * 180 / PI;
    bench.told();
    bench.bring(bench.crank, 360);
    const auto told = bench.told();
    const double there = bench.value(bench.crank);
    EXPECT_NE(told.find("the parts cannot move further that way"), std::string::npos) << told;
    EXPECT_NEAR(there, 270 - folded, 0.01);
    EXPECT_LT(bench.open(), CLOSE);
    // It is a true end: back from it the bars move again.
    bench.bring(bench.crank, there - 5);
    EXPECT_NEAR(bench.value(bench.crank), there - 5, CLOSE);
}

// A linkage behind a pair of gears: ratio, closed loop and end together.
TEST(Motors, DriveALinkageThroughGears) {
    FourBars bench(6, 30, 18, 28);
    const auto pinion = bench.wheel(500, 500);
    bench.link("gears", pinion, bench.crank, R"(,"sizes":{"teeth":10,"driven_teeth":30})");
    for (int degrees = 30; degrees <= 2160; degrees += 30) {
        bench.bring(pinion, degrees);
        ASSERT_NEAR(std::abs(bench.value(bench.crank)), degrees / 3.0, CLOSE) << degrees;
        ASSERT_LT(bench.open(), CLOSE) << degrees;
    }
}

// What a running motor reads needs nothing but where it was: the same steps give the same places, whoever reads them and when.
TEST(Motors, RunFromStepToStep) {
    FourBars bench(6, 30, 18, 28);
    const auto stood = document_work::text(bench.document());
    std::string from = "{}", first;
    for (int step = 1; step <= 50; ++step) {
        const auto now = bench.step(bench.crank, step * 12.0, R"(,"from":)" + from);
        ASSERT_NEAR(number_of(now, "value"), step * 12.0, CLOSE);
        from = json::write(*now.member("values"));
        if (step == 50)
            first = json::write(now);
    }
    EXPECT_EQ(document_work::text(bench.document()), stood);
    std::string again = "{}", second;
    for (int step = 1; step <= 50; ++step) {
        const auto now = bench.step(bench.crank, step * 12.0, R"(,"from":)" + again);
        again = json::write(*now.member("values"));
        second = json::write(now);
    }
    EXPECT_EQ(first, second);
}

// Links live in a sub-assembly, are read and written, and are left alone by what does not concern them.
TEST(Links, SurviveChangesOfTheModel) {
    Machine bench;
    const auto pinion = bench.wheel(100, 100), table = bench.wheel(200, 100), slider = bench.slide(Machine::limits("travel", -100, 100));
    const auto gears = bench.link("gears", pinion, table, R"(,"sizes":{"teeth":20,"driven_teeth":60})");
    bench.link("rack", table, slider, R"(,"sizes":{"teeth":10,"module":1})");
    bench.act("add_drive", R"({"mate":)" + in_quotes(pinion) + "}");
    bench.bring(pinion, 400);
    const double moved = bench.value(slider);
    EXPECT_NEAR(std::abs(moved), 10 * PI * 400 / 3 / 360, CLOSE);

    const auto text = core::write(bench.model());
    const auto read = core::read(text);
    ASSERT_TRUE(std::holds_alternative<core::Model>(read)) << std::get<core::Refusal>(read).reason;
    EXPECT_EQ(core::write(std::get<core::Model>(read)), text);

    // In a sub-assembly, and out of it again.
    std::string ids;
    for (const auto &one : bench.model().instances)
        ids += (ids.empty() ? "" : ",") + in_quotes(one->id);
    bench.act("create_assembly", R"({"name":"Table","instances":[)" + ids + "]}");
    EXPECT_NE(bench.mate(pinion).parent, "");
    EXPECT_EQ(json::write(*bench.link_shown(gears).member("complete")), "true");
    bench.bring(pinion, 800);
    EXPECT_NEAR(std::abs(bench.value(slider)), 10 * PI * 800 / 3 / 360, CLOSE);
    bench.act("dissolve_assembly", R"({"instance":)" + in_quotes(bench.model().instances.back()->id) + "}");
    ASSERT_EQ(bench.model().links.size(), 2u);
    ASSERT_EQ(bench.model().drives.size(), 1u);
    for (const auto &link : bench.model().links)
        EXPECT_EQ(assembly::incomplete(bench.model(), *link), "") << link->id;
    bench.bring(bench.model().drives.front()->mate, 0);
    EXPECT_NEAR(bench.value(bench.model().links.back()->driven), 0, CLOSE);

    // One undo step each.
    EXPECT_TRUE(bench.undo());
    EXPECT_TRUE(bench.undo());
    EXPECT_NEAR(bench.value(pinion), 800, CLOSE);
    bench.act("delete_links", R"({"links":[)" + in_quotes(gears) + "]}");
    const double left = bench.value(table);
    bench.bring(pinion, 0);
    EXPECT_NEAR(bench.value(table), left, CLOSE);
    bench.act("delete_drives", R"({"drives":["drive-1"]})");
    EXPECT_TRUE(bench.model().drives.empty());
}

// C3, C11, C12: a size that a part states is followed until a member types one, and what changes it moves nothing.
TEST(Links, TakeTheirSizesFromTheParts) {
    Machine bench;
    const auto pinion = bench.wheel(100, 100), table = bench.wheel(200, 100);
    run(bench, stating("teeth", "12", assembly::find(bench.model(), bench.mate(pinion).moving.place)->source));
    const auto id = bench.link("gears", pinion, table, R"(,"sizes":{"driven_teeth":36})");
    EXPECT_EQ(text_of(bench.link_shown(id), "ratio"), "3 : 1");
    bench.bring(pinion, 90);
    run(bench, params_fixtures::edit(bench.model().parameters.back()->id, "18"));
    EXPECT_EQ(text_of(bench.link_shown(id), "ratio"), "2 : 1");
    EXPECT_NEAR(bench.value(table), -30, CLOSE) << "nothing moves by a change of the ratio";
    bench.bring(pinion, 180);
    EXPECT_NEAR(bench.value(table), -75, CLOSE);
    bench.act("edit_link", R"({"link":)" + in_quotes(id) + R"(,"sizes":{"teeth":9}})");
    EXPECT_EQ(text_of(bench.link_shown(id), "ratio"), "4 : 1");
    bench.act("edit_link", R"({"link":)" + in_quotes(id) + R"(,"follow":["teeth"]})");
    EXPECT_EQ(text_of(bench.link_shown(id), "ratio"), "2 : 1");
    bench.act("delete_mates", R"({"mates":[)" + in_quotes(pinion) + "," + in_quotes(table) + "]}");
    EXPECT_TRUE(bench.model().links.empty()) << "a link with no joint left goes";
}

// A-ASM-1 K4 with links: 500 parts, of them 200 shafts and carriages that go together in one chain.
TEST(Links, AreFastWithFiveHundredParts) {
    Machine bench;
    const auto shaft = bench.wheel(100, 100), slider = bench.slide();
    auto model = bench.model();
    const auto wheel = *bench.model().instances[2], carriage = *bench.model().instances[3];
    const auto turn = bench.mate(shaft), slide = bench.mate(slider);
    std::vector<std::string> chain{shaft};
    for (int i = 0; model.instances.size() < 500; ++i) {
        const bool turns = i % 2 == 0;
        auto one = turns ? wheel : carriage;
        one.id = "inst-" + std::to_string(100 + i);
        auto mate = turns ? turn : slide;
        mate.id = "mate-" + std::to_string(100 + i);
        mate.moving.place = one.id;
        if (turns && chain.size() < 200)
            chain.push_back(mate.id);
        model.instances.push_back(std::make_shared<const assembly::Instance>(std::move(one)));
        model.mates.push_back(std::make_shared<const assembly::Mate>(std::move(mate)));
    }
    for (std::size_t i = 1; i < chain.size(); ++i) {
        assembly::MotionLink link{.id = "link-" + std::to_string(i), .name = "Belt drive " + std::to_string(i), .kind = assembly::LinkKind::belt, .drivers = {chain[i - 1]}, .driven = chain[i]};
        assembly::take_hold(model, link);
        model.links.push_back(std::make_shared<const assembly::MotionLink>(std::move(link)));
    }
    double at = 0;
    const double each = timing::best_within(16, [&] {
        const auto begin = std::chrono::steady_clock::now();
        constexpr int STEPS = 10;
        for (int i = 0; i < STEPS; ++i)
            EXPECT_FALSE(assembly::move(model, {bench.mate(shaft).moving.place}, assembly::motion_of({0.99619469809174555, -0.087155742747658166, 0, 0.087155742747658166, 0.99619469809174555, 0, 0, 0, 1, 0, 0, 0})));
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count() / STEPS;
    });
    at = assembly::find_mate(model, shaft)->values[0];
    EXPECT_GT(std::abs(at), 1);
    EXPECT_NEAR(assembly::find_mate(model, chain.back())->values[0], at, CLOSE);
    RecordProperty("ms_each", std::to_string(each));
    EXPECT_LT(each, 16) << "A-ASM-1 K4";
}

} // namespace
