// The gear pair generator on a project (R-MOT-003, R-MOT-004, UXR-MOTION-001): one step that makes everything, and changes later.
#include "gear_work.h"

#include "../library/library_work.h"

#include "core/assembly/mates.h"
#include "core/eval/evaluator.h"
#include "core/kernel/measure.h"
#include "core/kernel/motion.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <optional>
#include <random>
#include <string>

namespace {

using gear_work::Gears;
using gear_work::in_quotes;
using gear_work::number;

/** The bodies of the two gears overlap nowhere, by the kernel. */
double overlap_of(const Gears &gears, const std::string &link) {
    const auto pair = gears.pair(link);
    const auto placed = assembly::placed_parts(gears.model(), [] { return false; });
    std::optional<kernel::Shape> one, other;
    for (const auto &body : placed->bodies) {
        if (body.path == pair.pinion.instance())
            one = kernel::placed(body.solid->shape, body.at)->shape;
        if (body.path == pair.gear.instance())
            other = kernel::placed(body.solid->shape, body.at)->shape;
    }
    if (!one || !other)
        throw std::runtime_error("a gear has no body");
    const auto common = kernel::combine(kernel::Boolean::intersect, *one, *other);
    const auto measured = common ? kernel::measure(*common) : common.failure();
    return measured ? measured->volume : 0;
}

TEST(GearPair, OneStepMakesTheGearsTheirJointsAndTheLinkAndOneUndoTakesThemAway) {
    Gears gears;
    const auto parts = gears.model().parts.size();
    const auto link = gears.make(R"("ratio":3)");
    const auto &model = gears.model();
    ASSERT_EQ(model.parts.size(), parts + 2);
    EXPECT_EQ(model.parts[parts]->name, "Pinion 20T");
    EXPECT_EQ(model.parts[parts + 1]->name, "Gear 60T");
    ASSERT_EQ(model.mates.size(), 2);
    for (const auto &mate : model.mates) {
        EXPECT_EQ(mate->type, assembly::solver::Type::revolute);
        EXPECT_EQ(mate->still.body(), gears.carriage);
    }
    ASSERT_EQ(model.links.size(), 1);
    EXPECT_NEAR(std::abs(assembly::per_degree(*model.links.front(), true)), 1.0 / 3, 1e-12);
    EXPECT_NEAR(gears.distance(link), 40, 1e-9);
    ASSERT_TRUE(gears.undo());
    EXPECT_EQ(gears.model().parts.size(), parts);
    EXPECT_TRUE(gears.model().mates.empty());
    EXPECT_TRUE(gears.model().links.empty());
    EXPECT_EQ(gears.model().instances.size(), 1);
}

TEST(GearPair, TwentyAndSixtyTeethHaveTheirSizesAndDoNotOverlap) {
    Gears gears;
    const auto link = gears.make(R"("ratio":3,"backlash":0.1)");
    const auto pair = gears.pair(link);
    const auto placed = assembly::placed_parts(gears.model(), [] { return false; });
    for (const auto &body : placed->bodies) {
        const double width = body.box.high.x - body.box.low.x;
        if (body.path == pair.pinion.instance())
            EXPECT_NEAR(width, 22, 0.3);
        if (body.path == pair.gear.instance())
            EXPECT_NEAR(width, 62, 0.1);
    }
    EXPECT_TRUE(gears.runs_free(link));
    EXPECT_LT(overlap_of(gears, link), 1e-6);
}

TEST(GearPair, ThePinionTurnsTheTableAThirdAsFarTheOtherWay) {
    Gears gears;
    const auto pair = gears.pair(gears.make(R"("ratio":3)"));
    gears.act("drive_joint", R"({"mate":)" + in_quotes(pair.pinion.joint->id) + R"(,"value":45})");
    EXPECT_NEAR(gears.mate(pair.pinion.joint->id).values[0], 45, 1e-6);
    EXPECT_NEAR(gears.mate(pair.gear.joint->id).values[0], -15, 1e-4);
    EXPECT_TRUE(gears.runs_free(gears.model().links.front()->id));
}

TEST(GearPair, OtherTeethChangeTheSameGears) {
    Gears gears;
    const auto link = gears.make(R"("ratio":3)");
    const auto was = gears.pair(link);
    gears.act("edit_gear_pair", gears.change(link, R"("ratio":2.5,"module":1.5)"));
    const auto now = gears.pair(link);
    EXPECT_EQ(now.pinion.part->id, was.pinion.part->id);
    EXPECT_EQ(now.gear.gear->id, was.gear.gear->id);
    EXPECT_EQ(now.pinion.joint->id, was.pinion.joint->id);
    EXPECT_EQ(now.gear.part->name, "Gear 50T");
    EXPECT_EQ(assembly::find(gears.model(), now.gear.instance())->name, "Gear 50T");
    EXPECT_NEAR(gears.distance(link), 52.5, 1e-9);
    EXPECT_NEAR(std::abs(assembly::per_degree(*now.link, true)), 0.4, 1e-12);
    EXPECT_TRUE(gears.runs_free(link));
    // Nothing that cannot be made takes the last pair away (R-MOT-003 C6).
    for (const auto *wrong : {R"("teeth":[11,33])", R"("ratio":0)", R"("ratio":12)", R"("angle":40)"}) {
        const auto reason = gears.refused("edit_gear_pair", gears.change(link, wrong));
        EXPECT_TRUE(std::ranges::any_of(reason, [](char c) { return c >= '0' && c <= '9'; })) << reason;
        EXPECT_EQ(gears.teeth(link).gear, 50);
    }
}

TEST(GearPair, ThePinionGoesRoundTheLargeGearAtTheSameDistance) {
    Gears gears;
    const auto link = gears.make(R"("ratio":3)");
    const auto first = assembly::placed(gears.model(), gears.pair(link));
    gears.act("move_gear", gears.change(link, R"("direction":)" + number(first.direction + 70)));
    const auto now = assembly::placed(gears.model(), gears.pair(link));
    EXPECT_NEAR(now.distance, 40, 1e-9);
    EXPECT_NEAR(std::remainder(now.direction - first.direction, 360), 70, 1e-9);
    EXPECT_TRUE(gears.runs_free(link));
}

TEST(GearPair, BetweenTwoShaftsTheDistanceStays) {
    Gears gears;
    std::string picks;
    for (const double x : {50.0, 90.0}) {
        gears.act("insert_instance", R"({"library":{"file":)" + json::write(json::Value{library_work::builtin("smooth-rod-8").text}) + R"(,"size":"8 mm","as":"part"},"at":)" + mate_work::shifted(x, 80, 6) + "}");
        picks += (picks.empty() ? "" : ",") + gears.round_side(gears.model().instances.back()->id, 4);
    }
    const auto where = R"("shafts":[)" + picks + "]";
    const auto reason = gears.refused("add_gear_pair", "{" + where + R"(,"ratio":2.5})");
    EXPECT_NE(reason.find("2.48 : 1 with 23 and 57 teeth"), std::string::npos) << reason;
    EXPECT_NE(reason.find("2.64 : 1 with 22 and 58 teeth"), std::string::npos) << reason;
    const auto link = gears.make(R"("ratio":3)", where);
    EXPECT_EQ(gears.teeth(link).pinion, 20);
    EXPECT_EQ(gears.teeth(link).gear, 60);
    EXPECT_NEAR(gears.distance(link), 40, 1e-6);
    EXPECT_TRUE(gears.runs_free(link));
    EXPECT_NE(gears.refused("move_gear", gears.change(link, R"("direction":10)")).find("shafts"), std::string::npos);
    EXPECT_NE(gears.refused("edit_gear_pair", gears.change(link, R"("ratio":2.5)")).find("These fit"), std::string::npos);
    gears.act("edit_gear_pair", gears.change(link, R"("module":0.8)"));
    EXPECT_EQ(gears.teeth(link).pinion + gears.teeth(link).gear, 100);
    EXPECT_NEAR(gears.distance(link), 40, 1e-6);
    EXPECT_TRUE(gears.runs_free(link));
}

TEST(GearPair, RandomPairsKeepRatioDistanceAndMeshThroughEveryChange) {
    std::mt19937 random{1090};
    Gears gears;
    const auto link = gears.make("");
    for (int i = 0; i < 40; ++i) {
        const int pinion = 12 + static_cast<int>(random() % 30);
        const int gear = std::min(200, pinion + static_cast<int>(random() % static_cast<unsigned>(pinion * 4)));
        const double module = 0.6 + 0.1 * static_cast<double>(random() % 20);
        const auto what = R"("teeth":[)" + std::to_string(pinion) + "," + std::to_string(gear) + R"(],"module":)" + number(module);
        SCOPED_TRACE(what);
        gears.act("edit_gear_pair", gears.change(link, what));
        if (random() % 2 == 0)
            gears.act("move_gear", gears.change(link, R"("direction":)" + std::to_string(random() % 360)));
        const auto joint = gears.pair(link).pinion.joint->id;
        const double turn = static_cast<double>(random() % 7200) / 10 - 360;
        gears.act("drive_joint", R"({"mate":)" + in_quotes(joint) + R"(,"value":)" + number(turn) + "}");
        EXPECT_NEAR(gears.distance(link), module * (pinion + gear) / 2, 1e-7);
        EXPECT_NEAR(std::abs(assembly::per_degree(*gears.pair(link).link, true)), static_cast<double>(pinion) / gear, 1e-12);
        EXPECT_TRUE(gears.runs_free(link));
    }
}

// An assembly of 500 parts has to turn smoothly, and R-ASM-003 counts with 4000 triangles for a part: a small gear is one such part, 60 teeth
// are three. As free curves the rounds at the foot alone took 1700 triangles a tooth.
TEST(GearPair, GearsAreLightToDraw) {
    Gears gears;
    const auto link = gears.make(R"("teeth":[20,200])");
    const auto pair = gears.pair(link);
    const auto placed = assembly::placed_parts(gears.model(), [] { return false; });
    int looked = 0;
    for (const auto &[teeth, instance] : {std::pair(20U, pair.pinion.instance()), std::pair(200U, pair.gear.instance())})
        for (const auto &body : placed->bodies)
            if (body.path == instance) {
                const auto mesh = kernel::tessellate(body.solid->shape, eval::SCREEN_CHORD, eval::SCREEN_ANGLE);
                ASSERT_TRUE(mesh);
                const auto each = mesh->triangles.size() / teeth;
                RecordProperty("triangles_" + std::to_string(teeth), std::to_string(mesh->triangles.size()));
                EXPECT_LE(each, 250U) << teeth << " teeth: " << mesh->triangles.size();
                ++looked;
            }
    EXPECT_EQ(looked, 2);
}

} // namespace
