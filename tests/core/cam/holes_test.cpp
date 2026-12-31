// The operations that make holes, on parts with holes (R-CAM-013, R-CAM-014 C1): what comes from the model, what is refused, and that no path does harm.
#include "../hole_parts.h"
#include "core/cam/hole_path.h"
#include "machined.h"
#include "random_shapes.h"
#include "round_bits.h"
#include "table_job.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <utility>
#include <vector>

using namespace cam_work;
using core::cam::Motion;
using drawings::hole;
using drawings::plate;
using drawings::THROUGH;

namespace {

/** The places where the bit goes down, each once. */
std::set<std::pair<long, long>> places_of(const cam::Toolpath &result) {
    std::set<std::pair<long, long>> places;
    for (const auto &path : result.paths)
        for (const auto &move : path->moves)
            if (move.motion == Motion::plunge)
                places.emplace(std::lround(move.to.x * 100), std::lround(move.to.y * 100));
    return places;
}

std::string types(const cam::Job &job) {
    std::string result;
    for (const auto &one : job.setups[0].operations)
        result += one.name + "=" + one.type + "; ";
    return result;
}

const drawings::Places SIX{{10, 10}, {50, 10}, {90, 10}, {10, 50}, {50, 50}, {90, 50}};

} // namespace

// tests: R-CAM-013/TC-1
TEST(holes, six_tapped_ones_get_a_mark_a_drill_and_a_tap_at_six_places) {
    Machined mill(plate({hole("tapped", R"("M5")", deep(12), SIX)}, 100, 60, 20));
    ASSERT_EQ(mill.add_job("extrude-1", shapeoko(), from_model()), "");
    const auto &proposed = mill.job();
    ASSERT_EQ(proposed.setups[0].operations.size(), 4U) << types(proposed);
    EXPECT_EQ(types(proposed).substr(0, types(proposed).rfind("Outline")), "Marks (Hole 1)=spot; Holes (Hole 1)=drill; Tap M5 (Hole 1)=tap; ");

    mill.tapping = true;
    const std::vector<cam::Bit> bits{round_bit("v_bit", 6, 6, 90), drill(4.2), tap(5, 0.8)};
    for (std::size_t i = 0; i < bits.size(); ++i) {
        const auto &one = proposed.setups[0].operations[i];
        mill.add(one.type, one.geometry, bits[i], i == 2 ? at_speed(300) : cutting(), one.need);
        const auto path = mill.last();
        ASSERT_EQ(path.problem, "") << one.type;
        if (i > 0)
            EXPECT_EQ(places_of(path).size(), 6U) << one.type;
        else
            expect_safe(*mill.piece, path, bits[i]);
    }
}

// tests: R-CAM-013/TC-2
TEST(holes, one_with_a_fit_is_bored_to_the_middle_of_its_limits) {
    Machined mill(plate({hole("simple", custom(22), THROUGH, {{50, 30}}), commands::make("set_tolerance", R"({"feature":"hole-1","field":"diameter","type":"fit","code":"H7"})")}, 100, 60, 12));
    ASSERT_EQ(mill.add_job("extrude-1", shapeoko(), from_model()), "");
    EXPECT_EQ(types(mill.job()).substr(0, types(mill.job()).rfind("Outline")), "Holes (Hole 1)=drill; Bore (Hole 1)=bore; ");
    const auto bit = flat(6);
    mill.add("bore", mill.round(), bit);
    const auto path = mill.last();
    ASSERT_EQ(path.problem, "");
    double widest = 0, before = 0;
    const auto centre = mill.middle();
    for (const auto &move : path.paths.at(0)->moves) {
        const double wide = 2 * (apart(move.to, centre) + bit.width() / 2);
        if (move.motion != Motion::cut || wide < widest - 1e-6)
            continue;
        if (wide > widest + 1e-6)
            before = widest;
        widest = wide;
    }
    EXPECT_NEAR(widest, 22.0105, 0.005);
    EXPECT_NEAR((widest - before) / 2, 0.1, cam::GRAZE + 1e-6);
    expect_safe(*mill.piece, path, bit);
}

// tests: R-CAM-013/TC-3
TEST(holes, a_deep_one_is_drilled_in_pecks) {
    Machined mill(plate({hole("simple", custom(3), deep(20), {{50, 30}})}, 100, 60, 25));
    mill.add("drill", mill.round(), drill(3), {{"feed", num(300)}});
    const auto path = mill.last();
    ASSERT_EQ(path.problem, "");
    double lowest = mill.piece->blank_top, deepest = 0;
    int out = 0;
    for (const auto &move : path.paths.at(0)->moves) {
        if (move.motion == Motion::plunge && move.z < lowest) {
            deepest = std::max(deepest, lowest - move.z);
            lowest = move.z;
        }
        out += move.motion == Motion::rapid && std::abs(move.z - mill.piece->blank_top - 2) < 1e-6;
    }
    EXPECT_LE(deepest, 9 + 1e-6);
    EXPECT_GE(out, 2);
    EXPECT_NEAR(path.numbers.depth.value(), 9, 1e-6);
}

// tests: R-CAM-013/TC-4
TEST(holes, a_machine_that_cannot_tap_gets_the_other_steps_and_a_note) {
    Machined mill(plate({hole("tapped", R"("M5")", deep(12), SIX)}, 100, 60, 20));
    mill.add("spot", mill.round(), round_bit("v_bit", 6, 6, 90));
    EXPECT_EQ(mill.last().problem, "");
    mill.add("drill", mill.round(), drill(4.2));
    EXPECT_EQ(mill.last().problem, "");
    mill.add("tap", mill.round(), tap(5, 0.8), at_speed(300));
    EXPECT_EQ(mill.last().problem, "This machine cannot turn a tap in time with its way down. Leave this step out and tap these by hand.");

    ASSERT_EQ(mill.add_job("extrude-1", shapeoko(), from_model()), "");
    const auto shown = mill.read("toolpaths", {json::Object{{"machines", {json::Array{cam::to_json(shapeoko())}}}}});
    const auto &operations = list(list(list(shown, "jobs").at(0), "setups").at(0), "operations");
    EXPECT_NE(word(operations.at(2), "problem").find("tap these by hand"), std::string::npos);
}

// tests: R-CAM-013/TC-5
TEST(holes, the_feed_of_a_tap_is_its_pitch_times_its_speed) {
    Machined mill(plate({hole("tapped", R"("M5")", deep(12), SIX)}, 100, 60, 20));
    mill.tapping = true;
    mill.add("drill", mill.round(), drill(4.2));
    mill.add("tap", mill.round(), tap(5, 0.8), at_speed(300));
    auto path = mill.last();
    ASSERT_EQ(path.problem, "");
    EXPECT_NEAR(path.numbers.feed.value(), 240, 1e-9);
    EXPECT_NEAR(path.numbers.plunge.value(), 240, 1e-9);
    // A machine that moves down more slowly turns the tap more slowly too; the two never part.
    mill.limits.feed_z = 120;
    path = mill.last();
    EXPECT_NEAR(path.numbers.feed.value(), 120, 1e-9);
    EXPECT_NEAR(path.numbers.speed, 150, 1e-9);
    mill.limits.lowest = 200;
    EXPECT_NE(mill.last().problem, "");

    ASSERT_EQ(mill.add_job("extrude-1", shapeoko(), from_model()), "");
    const auto id = mill.job().setups[0].operations.at(2).id;
    for (const char *name : {"feed", "plungeFeed"})
        EXPECT_EQ(mill.refused("change_operation", {{"operation", text(id)}, {"settings", {json::Object{{name, num(500)}}}}}),
                  "The feed of a tap is its pitch times the spindle speed. Change the spindle speed instead.");
}

// tests: R-CAM-013/TC-6
TEST(holes, a_drill_of_another_size_is_refused_until_somebody_accepts_it) {
    Machined mill(plate({hole("simple", custom(6), THROUGH, {{50, 30}})}));
    mill.add("drill", mill.round(), drill(6.35));
    const auto path = mill.last();
    EXPECT_NE(path.problem.find("0.35 mm too wide"), std::string::npos) << path.problem;
    EXPECT_NE(path.problem.find("flat bit"), std::string::npos);
    mill.work.setups[0].operations.back().settings.emplace("acceptedDifference", num(0.35));
    const auto accepted = mill.last();
    EXPECT_EQ(accepted.problem, "");
    ASSERT_FALSE(accepted.warnings.empty());
    EXPECT_NE(accepted.warnings[0].find("0.35 mm too wide"), std::string::npos) << accepted.warnings[0];

    // The flat bit goes round and round to the width that is drawn.
    const auto bit = flat(3.175);
    mill.add("drill", mill.round(), bit);
    const auto cut = mill.last();
    ASSERT_EQ(cut.problem, "");
    expect_safe(*mill.piece, cut, bit);
    double wide = 0;
    for (const auto &move : cut.paths.at(0)->moves)
        if (move.motion == Motion::cut)
            wide = std::max(wide, 2 * apart(move.to, mill.middle()) + bit.width());
    EXPECT_NEAR(wide, 6, 0.01);
}

// trace: R-CAM-013.C7, C8
TEST(holes, a_drill_that_is_close_enough_says_how_far_it_is_off) {
    Machined mill(plate({hole("simple", custom(6), THROUGH, {{50, 30}})}));
    mill.add("drill", mill.round(), drill(6.04));
    const auto little_off = mill.last();
    EXPECT_EQ(little_off.problem, "");
    EXPECT_TRUE(std::ranges::any_of(little_off.warnings, [](const std::string &one) { return one.find("too wide") != std::string::npos; }));
    mill.add("drill", mill.round(), drill(6.06));
    EXPECT_NE(mill.last().problem, "");
}

// tests: R-CAM-014/TC-2
TEST(holes, a_countersink_is_as_wide_as_the_head_with_the_angle_of_the_bit) {
    Machined mill(plate({hole("countersink", R"("custom","diameter":4.8,"head":9.8,"sinkAngle":82)", THROUGH, {{50, 30}})}, 100, 60, 18));
    const auto bore = mill.round(), sink = mill.round(kernel::Form::cone);
    mill.add("drill", bore, drill(4.8));
    for (const auto &[angle, tip] : {std::pair{90.0, 4.90}, std::pair{82.0, 5.64}}) {
        const auto bit = round_bit("countersink", 12, 12, angle);
        mill.add("countersink", sink, bit);
        const auto path = mill.last();
        ASSERT_EQ(path.problem, "");
        EXPECT_NEAR(mill.piece->top - path.floors.at(0), tip, 0.005);
        const auto left = harm_of(*mill.piece, path, end_of(bit)).left;
        // The bit goes straight down in the middle: at the surface it is as wide as the head.
        EXPECT_NEAR(2 * end_of(bit).slope * (mill.piece->top - path.floors.at(0)), 9.8, 0.05);
        EXPECT_LT(left.height(mill.middle() + core::cutting::Point{4.6, 0}), mill.piece->top - 0.05);
        EXPECT_DOUBLE_EQ(left.height(mill.middle() + core::cutting::Point{5.2, 0}), mill.piece->top);
    }
}

// trace: A-CAM-1.K3
TEST(holes, a_mark_in_a_shallow_hole_stays_a_cone_and_above_its_floor) {
    Machined mill(plate({hole("simple", custom(10), deep(2.5), {{50, 30}})}));
    const auto bit = round_bit("v_bit", 7, 20, 36); // for a mark of 5 mm it would go 7.7 mm deep
    mill.add("spot", mill.round(), bit);
    const auto path = mill.last();
    ASSERT_EQ(path.problem, "");
    EXPECT_NEAR(path.floors.at(0), mill.piece->top - 2.5, 1e-6);
    expect_safe(*mill.piece, path, bit);
    const auto left = harm_of(*mill.piece, path, end_of(bit)).left;
    EXPECT_DOUBLE_EQ(left.height(mill.middle() + core::cutting::Point{1.2, 0}), mill.piece->top); // it is 1.6 mm wide
}

// tests: R-CAM-013/TC-8
TEST(holes, a_tap_needs_a_hole_first) {
    Machined mill(plate({hole("tapped", R"("M5")", deep(12), SIX)}, 100, 60, 20));
    mill.tapping = true;
    mill.add("tap", mill.round(), tap(5, 0.8), at_speed(300));
    EXPECT_NE(mill.last().problem.find("A tap breaks in solid material"), std::string::npos);
    mill.add("drill", mill.round(), drill(4.2));
    mill.add("tap", mill.round(), tap(5, 0.8), at_speed(300));
    EXPECT_EQ(mill.last().problem, "");
    mill.add("tap", mill.round(), tap(5, 1), at_speed(300));
    EXPECT_NE(mill.last().problem.find("It would tear the thread"), std::string::npos);
    mill.add("tap", mill.round(), tap(5, 0.8));
    EXPECT_NE(mill.last().problem.find("Type the spindle speed"), std::string::npos);
}

namespace {

struct RandomHolesInAPart : testing::TestWithParam<unsigned> {};

} // namespace

// tests: R-CAM-013/TC-7
// trace: A-CAM-1.K3, R-CAM-014.C1
TEST_P(RandomHolesInAPart, no_path_that_is_ready_does_harm) {
    random_shapes::Source random(GetParam());
    int ready = 0;
    for (int part = 0; part < 3; ++part) {
        const double high = random.from(4, 30), wide = random.from(2, 14);
        const bool through = random.below(2) == 0, cone = random.below(3) == 0;
        const double head = wide + std::min(wide * random.from(0.2, 1), high * 0.6); // a cone no deeper than the part
        const std::string depth = through ? THROUGH : deep(random.from(cone ? high * 0.4 : 1, high * 0.7)); // and the hole goes on below it
        const std::string size = cone ? R"("custom","diameter":)" + std::to_string(wide) + R"(,"head":)" + std::to_string(head) + R"(,"sinkAngle":)" + std::to_string(random.below(2) ? 90 : 82) : custom(wide);
        Machined mill(plate({hole(cone ? "countersink" : "simple", size, depth, {{random.from(15, 28), 20}, {random.from(45, 62), random.from(15, 25)}})}, 80, 40, high),
                      {.margin = random.from(0, 10), .above = random.below(2) ? random.from(0, 4) : 0, .under = random.below(2) ? random.from(0, 3) : 0});
        const auto bore = mill.round(), sink = mill.round(kernel::Form::cone);
        for (int turn = 0; turn < 6; ++turn) {
            const double reach = random.from(5, 45);
            auto settings = cutting({{"depthPerPass", num(random.from(0.5, 5))}});
            double below = cam::BELOW;
            if (random.below(3) == 0)
                settings.emplace("below", num(below = random.from(0, 4)));
            if (random.below(3) == 0)
                settings.emplace("depth", num(random.from(0.5, high)));
            cam::Bit bit;
            std::string type;
            switch (turn) {
            case 0:
            case 1:
                type = turn ? "drill" : "peck_drill";
                bit = drill(wide + random.from(-0.06, 0.06), reach);
                break;
            case 2:
                type = "spot";
                bit = round_bit("v_bit", random.from(3, 13), reach, random.from(30, 120));
                break;
            case 3:
                type = "countersink";
                bit = round_bit(random.below(2) ? "countersink" : "v_bit", random.from(wide, 2.5 * wide), reach, random.below(2) ? 90 : 82);
                break;
            default:
                type = turn == 4 ? "bore" : "drill";
                bit = flat(random.from(1, wide * 1.1), reach);
                bit.centre_cutting = random.below(2) == 0;
            }
            if (type == "countersink" && !cone)
                continue;
            mill.add(type, type == "countersink" ? sink : bore, bit, settings);
            const auto path = mill.last();
            if (path.progress != cam::Progress::ready) {
                EXPECT_NE(path.problem, "");
                continue;
            }
            ++ready;
            SCOPED_TRACE(type + " " + std::to_string(bit.width()) + " in " + std::to_string(wide) + " deep " + depth + ", turn " + std::to_string(turn));
            expect_safe(*mill.piece, path, bit, {.below = below, .drilled = type == "countersink"});
        }
    }
    RecordProperty("ready", ready);
}

INSTANTIATE_TEST_SUITE_P(holes, RandomHolesInAPart, testing::Range(1U, 25U));
