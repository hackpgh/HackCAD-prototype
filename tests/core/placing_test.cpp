// Positioning parts by constraints (R-ASM-011), and what of them is placed (R-ASM-012), through the commands and views of the assembly.
#include "placing_work.h"

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <string>
#include <variant>
#include <vector>

namespace {

using placing_work::Bench;
using placing_work::in_quotes;
using placing_work::number_of;
using placing_work::shifted;
using placing_work::text_of;
using placing_work::turned;

constexpr double HOLDS = 1e-3;

::testing::AssertionResult is_at(const kernel::Vec3 &point, double x, double y) {
    if (std::abs(point.x - x) < HOLDS && std::abs(point.y - y) < HOLDS)
        return ::testing::AssertionSuccess();
    return ::testing::AssertionFailure() << "at " << point.x << ", " << point.y << " rather than " << x << ", " << y;
}

/** A case with a D-pad on it. */
struct Pad : Bench {
    std::string base = place(box("Case", 100, 60, 3));
    std::string pad = place(box("D-pad", 20, 20, 5), shifted(50, 30, 10));
    std::string left() const { return side(base, "line-4"); }
    double from_left() const { return point(pad, 10, 10).x; }
};

// R-ASM-011 TC-1, TC-4
TEST(Placings, KeepADisplayInTheMiddleOfItsOpening) {
    Bench bench;
    const auto front = bench.place(bench.front());
    const auto display = bench.place(bench.box("Display", 72, 44, 4), shifted(200, 90, 20));
    const auto steps = bench.document().log().size();
    const auto centre = bench.hold("centre", {Bench::whole(display), Bench::opening(front)});
    EXPECT_TRUE(is_at(bench.point(display, 36, 22), 60, 30));
    EXPECT_NEAR(bench.origin(display).z, 20, 1e-9) << "its depth is not what the constraint is about";
    EXPECT_EQ(bench.words(centre), "Display is centred on Screen window");
    EXPECT_EQ(bench.document().log().size(), steps + 1) << "one step to undo";

    bench.set("wide", "74 mm");
    bench.settle();
    EXPECT_TRUE(is_at(bench.point(display, 36, 22), 62, 30));
    bench.set("left", "28 mm");
    bench.settle();
    EXPECT_TRUE(is_at(bench.point(display, 36, 22), 65, 30));
    EXPECT_TRUE(bench.undo());
    EXPECT_TRUE(bench.undo());
    EXPECT_TRUE(is_at(bench.point(display, 36, 22), 60, 30));
    EXPECT_TRUE(bench.redo());
    EXPECT_TRUE(bench.redo());
    EXPECT_TRUE(is_at(bench.point(display, 36, 22), 65, 30));

    bench.act("delete_feature", R"({"feature":"extrude-2"})");
    bench.settle();
    EXPECT_TRUE(is_at(bench.point(display, 36, 22), 65, 30));
    EXPECT_EQ(text_of(bench.its(centre), "problem"), "Screen window is no longer there, so this holds the place where it was. Pick it again.");
    EXPECT_EQ(text_of(bench.its(centre).member("ends")->as<json::Array>()->back(), "state"), "lost");
    EXPECT_EQ(bench.edit(centre, R"("ends":[)" + Bench::whole(display) + "," + bench.side(front, "end") + "]"), "");
    EXPECT_TRUE(is_at(bench.point(display, 36, 22), 60, 30)) << "the middle of the whole face";
    EXPECT_EQ(bench.its(centre).member("problem"), nullptr);
}

// R-ASM-011 TC-2
TEST(Placings, SpaceARowEvenly) {
    Bench bench;
    bench.act("add_parameter", R"({"name":"gap","formula":"12 mm"})");
    bench.place(bench.box("Case", 100, 60, 3));
    const auto button = bench.box("Button", 6, 6, 4);
    std::vector<std::string> row;
    for (const double x : {41.0, 10.0, 28.0, 55.0}) // picked in any order
        row.push_back(bench.place(button, shifted(x, 20 + x / 10, 3)));
    std::vector<std::string> ends;
    for (const auto &one : row)
        ends.push_back(Bench::whole(one));
    const auto spacing = bench.hold("spacing", ends, R"(,"value":"=gap")");
    const auto apart = [&](double gap) {
        EXPECT_NEAR(bench.origin(row[1]).x, 10, HOLDS) << "the first stays";
        EXPECT_NEAR(bench.origin(row[2]).x - bench.origin(row[1]).x, gap, HOLDS);
        EXPECT_NEAR(bench.origin(row[0]).x - bench.origin(row[2]).x, gap, HOLDS);
        EXPECT_NEAR(bench.origin(row[3]).x - bench.origin(row[0]).x, gap, HOLDS);
        EXPECT_NEAR(bench.origin(row[3]).y, 21, HOLDS) << "a row is straight, level with its first part";
    };
    apart(12);
    bench.set("gap", "14 mm");
    apart(14);
    EXPECT_EQ(bench.words(spacing), "Button 2, Button 3, Button and Button 4 are 14 mm apart");
    EXPECT_EQ(bench.edit(spacing, R"("value":0)"), "The distance between the parts of a row must be more than 0.");

    // Without a value the ends of the row stay, and what is between them is spread.
    EXPECT_EQ(bench.edit(spacing, R"("value":null)"), "");
    bench.drag(row[3], 9, 0, 0);
    EXPECT_NEAR(bench.origin(row[2]).x - bench.origin(row[1]).x, (bench.origin(row[3]).x - bench.origin(row[1]).x) / 3, HOLDS);
    bench.act("delete_instances", R"({"instances":[)" + in_quotes(row[2]) + "]}");
    EXPECT_EQ(bench.its(spacing).member("ends")->as<json::Array>()->size(), 3U);
}

// R-ASM-011 TC-3
TEST(Placings, RefuseWhatContradictsAndNameIt) {
    Pad bench;
    const auto first = bench.hold("distance", {Bench::whole(bench.pad), bench.left()}, R"(,"value":22)");
    EXPECT_NEAR(bench.from_left(), 22, HOLDS);
    EXPECT_EQ(bench.words(first), "D-pad is 22 mm from the left side of Case");
    const auto before = bench.at(bench.pad);
    const auto second = placing_work::rule("distance", {Bench::whole(bench.pad), bench.left()}, R"(,"value":30)");
    const auto refused = bench.refused("add_placing", second);
    EXPECT_NE(refused.find("D-pad is 22 mm from the left side of Case"), std::string::npos) << refused;
    EXPECT_EQ(bench.at(bench.pad).shift.x, before.shift.x);
    EXPECT_EQ(bench.at(bench.pad).shift.y, before.shift.y);

    const auto card = bench.apart("mate_preview", R"({"type":"add_placing","args":)" + second + "}");
    EXPECT_FALSE(*card.member("holds")->as<bool>());
    EXPECT_EQ(json::write(*card.member("placings")), "[" + in_quotes(first) + "]");
    EXPECT_NEAR(number_of(card, "measured"), 22, HOLDS);
    EXPECT_TRUE(card.member("placed")->as<json::Array>()->empty());

    // The ways out: the new one without the old one, or only measured.
    bench.act("add_placing", placing_work::rule("distance", {Bench::whole(bench.pad), bench.left()}, R"(,"value":30,"off":true)"));
    EXPECT_NEAR(bench.from_left(), 22, HOLDS);
    EXPECT_TRUE(bench.undo());
    bench.act("add_placing", placing_work::rule("distance", {Bench::whole(bench.pad), bench.left()}, R"(,"value":30,"without":[)" + in_quotes(first) + "]"));
    EXPECT_NEAR(bench.from_left(), 30, HOLDS);
    EXPECT_EQ(bench.model().placings.size(), 1U);
    EXPECT_TRUE(bench.undo());
    EXPECT_NEAR(bench.from_left(), 22, HOLDS) << "one step takes back both";
    EXPECT_EQ(bench.model().placings.size(), 1U);
}

TEST(Placings, HoldMoreThanIsNeededWhenItAgrees) {
    Pad bench;
    bench.hold("distance", {Bench::whole(bench.pad), bench.left()}, R"(,"value":22)");
    bench.hold("angle", {bench.side(bench.pad, "line-4"), bench.left()}, R"(,"value":0)");
    bench.hold("distance", {bench.side(bench.pad, "line-4"), bench.left()}, R"(,"value":12)");
    bench.hold("distance", {Bench::whole(bench.pad), bench.side(bench.base, "line-2")}, R"(,"value":78)");
    EXPECT_NEAR(bench.from_left(), 22, HOLDS);
    EXPECT_EQ(bench.state(bench.pad), "partly: up-down");
    EXPECT_NE(bench.no("distance", {Bench::whole(bench.pad), bench.side(bench.base, "line-2")}, R"(,"value":77)"), "");
}

TEST(Placings, GoToTheOtherSideWithAMinus) {
    Pad bench;
    const auto first = bench.hold("distance", {Bench::whole(bench.pad), bench.left()}, R"(,"value":22)");
    EXPECT_EQ(bench.edit(first, R"("value":-15)"), "");
    EXPECT_NEAR(bench.from_left(), -15, HOLDS);
    EXPECT_EQ(bench.words(first), "D-pad is 15 mm from the left side of Case");
    EXPECT_EQ(bench.edit(first, R"("value":18)"), "");
    EXPECT_NEAR(bench.from_left(), -18, HOLDS) << "it stays on its side";
}

TEST(Placings, MoveThePartThatWasPickedFirst) {
    Bench bench;
    bench.place(bench.box("Case", 100, 60, 3));
    const auto box = bench.box("Block", 10, 10, 10);
    const auto one = bench.place(box, shifted(150, 5, 0)), other = bench.place(box, shifted(200, 45, 0));
    const auto still = bench.origin(other);
    bench.hold("align", {Bench::whole(one), Bench::whole(other)}, R"(,"along":"x")");
    EXPECT_NEAR(bench.origin(one).y, still.y, HOLDS);
    EXPECT_NEAR(bench.origin(one).x, 150, HOLDS);
    EXPECT_NEAR(bench.origin(other).x, still.x, 1e-9);
    EXPECT_NEAR(bench.origin(other).y, still.y, 1e-9);

    // What the other one is positioned by takes it along; it goes itself only where it is free.
    bench.drag(other, 0, 7, 0);
    EXPECT_NEAR(bench.origin(one).y, still.y + 7, HOLDS);
    bench.drag(one, -5, -7, 0);
    EXPECT_NEAR(bench.origin(other).y, still.y + 7, HOLDS);
    EXPECT_NEAR(bench.origin(one).y, still.y + 7, HOLDS);
    EXPECT_NEAR(bench.origin(one).x, 145, HOLDS);
    bench.hold("lock", {Bench::whole(other)});
    EXPECT_NE(bench.no("lock", {Bench::whole("inst-1")}), "");
    const auto refused = bench.no("distance", {Bench::whole("inst-1"), Bench::whole(other)}, R"(,"value":500,"along":"x")");
    EXPECT_NE(refused, "") << "the locked block is in the way";
}

// A row, a loop of constraints and a joint at once.
TEST(Placings, CloseALoopOverSeveralParts) {
    Bench bench;
    const auto base = bench.place(bench.box("Case", 200, 100, 3));
    const auto box = bench.box("Block", 10, 10, 10);
    const auto a = bench.place(box, shifted(30, 20, 3)), b = bench.place(box, shifted(70, 24, 3)), c = bench.place(box, shifted(66, 71, 3));
    bench.hold("distance", {Bench::whole(a), bench.side(base, "line-4")}, R"(,"value":30)");
    bench.hold("distance", {Bench::whole(a), bench.side(base, "line-1")}, R"(,"value":25)");
    bench.hold("distance", {Bench::whole(b), Bench::whole(a)}, R"(,"value":40,"along":"straight")");
    bench.hold("distance", {Bench::whole(c), Bench::whole(b)}, R"(,"value":50,"along":"straight")");
    bench.hold("distance", {Bench::whole(c), Bench::whole(a)}, R"(,"value":30,"along":"straight")");
    const auto far_apart = [&](const std::string &one, const std::string &other) {
        const auto p = bench.point(one, 5, 5), q = bench.point(other, 5, 5);
        return std::hypot(p.x - q.x, p.y - q.y);
    };
    const auto closed = [&] {
        EXPECT_TRUE(is_at(bench.point(a, 5, 5), 30, 25));
        EXPECT_NEAR(far_apart(a, b), 40, HOLDS);
        EXPECT_NEAR(far_apart(b, c), 50, HOLDS);
        EXPECT_NEAR(far_apart(a, c), 30, HOLDS);
    };
    closed();
    bench.drag(b, -5, 12, 0);
    closed();
    EXPECT_NE(bench.no("distance", {Bench::whole(c), Bench::whole(a)}, R"(,"value":95,"along":"x")"), "") << "the triangle does not reach so far";
    closed();
}

TEST(Placings, LeaveJointsTheirMovement) {
    Bench bench;
    const auto rail = bench.place(bench.box("Rail", 200, 20, 20));
    const auto carriage = bench.place(bench.box("Carriage", 20, 20, 10), shifted(20, 0, 20));
    const auto tool = bench.place(bench.box("Tool", 10, 10, 10), shifted(80, 50, 30));
    const auto slide = bench.join("slider", bench.edge(rail, "line-1", "end"), bench.edge(carriage, "line-1", "start"));
    bench.hold("centre", {Bench::whole(tool), Bench::whole(carriage)});
    EXPECT_TRUE(is_at(bench.point(tool, 5, 5), bench.origin(carriage).x + 10, 10));
    // It still slides, and what is centred on it goes along.
    bench.drag(carriage, 35, 0, 0);
    EXPECT_NEAR(bench.origin(carriage).x, 55, HOLDS);
    EXPECT_TRUE(is_at(bench.point(tool, 5, 5), 65, 10));
    // A constraint on the carriage uses up its movement, and no more than that.
    const auto stop = bench.hold("distance", {bench.side(carriage, "line-4"), bench.side(rail, "line-4")}, R"(,"value":70)");
    EXPECT_NEAR(bench.origin(carriage).x, 70, HOLDS);
    EXPECT_NEAR(bench.origin(carriage).y, 0, HOLDS);
    EXPECT_EQ(bench.state(carriage), "placed");
    // The joint does not let it off its rail, and is named.
    const auto refused = bench.no("distance", {bench.side(carriage, "line-1"), bench.side(rail, "line-1")}, R"(,"value":8)");
    EXPECT_NE(refused, "");
    const auto card = bench.apart("mate_preview", R"({"type":"add_placing","args":)" +
                                                      placing_work::rule("distance", {bench.side(carriage, "line-1"), bench.side(rail, "line-1")}, R"(,"value":8)") + "}");
    EXPECT_EQ(json::write(*card.member("conflicts")), "[" + in_quotes(slide) + "]");
    // A limit of the joint holds as well.
    bench.act("edit_mate", R"({"mate":)" + in_quotes(slide) + R"(,"limits":{"travel":{"highest":80}}})");
    EXPECT_NE(bench.edit(stop, R"("value":150)"), "");
    EXPECT_NEAR(bench.origin(carriage).x, 70, HOLDS);
}

TEST(Placings, TakeTheirPartsOutOfWhatHackCadJoined) {
    Pad bench;
    bench.act("add_automatic_mates", R"({"pairs":[{"still":)" + in_quotes(bench.base) + R"(,"moving":)" + in_quotes(bench.pad) + "}]}");
    ASSERT_EQ(bench.model().mates.size(), 1U);
    bench.hold("distance", {Bench::whole(bench.pad), bench.left()}, R"(,"value":22)");
    EXPECT_TRUE(bench.model().mates.empty());
    bench.act("add_automatic_mates", R"({"pairs":[{"still":)" + in_quotes(bench.base) + R"(,"moving":)" + in_quotes(bench.pad) + "}]}");
    EXPECT_TRUE(bench.model().mates.empty()) << "it does not come back";
}

TEST(Placings, SayWhenTheirPartIsGone) {
    Pad bench;
    const auto other = bench.place(bench.box("Post", 10, 10, 40), shifted(10, 10, 3));
    const auto id = bench.hold("distance", {Bench::whole(bench.pad), Bench::whole(other)}, R"(,"value":25,"along":"x")");
    const auto was = bench.origin(bench.pad);
    bench.act("delete_instances", R"({"instances":[)" + in_quotes(other) + "]}");
    EXPECT_EQ(text_of(bench.its(id), "problem"), "Post is no longer there, so this holds nothing. Pick something else.");
    EXPECT_EQ(bench.origin(bench.pad).x, was.x);
    EXPECT_EQ(bench.state(bench.pad), "free");
    EXPECT_EQ(bench.edit(id, R"("ends":[)" + Bench::whole(bench.pad) + "," + Bench::whole(bench.base) + "]"), "");
    EXPECT_EQ(bench.its(id).member("problem"), nullptr);
    bench.act("delete_instances", R"({"instances":[)" + in_quotes(bench.pad) + "]}");
    EXPECT_TRUE(bench.model().placings.empty()) << "a constraint goes with the part that it moves";
}

TEST(Placings, AreTurnedOffAndDeleted) {
    Pad bench;
    const auto id = bench.hold("distance", {Bench::whole(bench.pad), bench.left()}, R"(,"value":22)");
    EXPECT_EQ(bench.edit(id, R"("off":true)"), "");
    EXPECT_EQ(bench.state(bench.pad), "free");
    bench.drag(bench.pad, 11, 0, 4);
    EXPECT_NEAR(number_of(bench.its(id), "measured"), 33, HOLDS);
    EXPECT_EQ(bench.edit(id, R"("off":false)"), "");
    EXPECT_NEAR(bench.from_left(), 22, HOLDS);
    bench.act("delete_placings", R"({"placings":[)" + in_quotes(id) + "]}");
    EXPECT_NEAR(bench.from_left(), 22, HOLDS);
    EXPECT_NE(bench.refused("delete_placings", R"({"placings":[)" + in_quotes(id) + "]}"), "");
}

TEST(Placings, WorkInASubAssemblyAndOnItsCopies) {
    Pad bench;
    const auto distance = bench.hold("distance", {Bench::whole(bench.pad), bench.left()}, R"(,"value":22)");
    bench.act("create_assembly", R"({"name":"Remote","instances":[)" + in_quotes(bench.base) + "," + in_quotes(bench.pad) + "]}");
    const auto remote = bench.model().instances.back()->id, group = bench.model().assemblies.back()->id;
    EXPECT_EQ(bench.model().placings.front()->parent, group);
    EXPECT_EQ(bench.state(bench.pad, group), "partly: up-down turn");
    bench.act("insert_instance", R"({"assembly":)" + in_quotes(group) + R"(,"at":)" + turned(90, 300, 0, 0) + "}");
    const auto copy = bench.model().instances.back()->id;
    EXPECT_EQ(bench.edit(distance, R"("value":40)"), "");
    EXPECT_NEAR(bench.from_left(), 40, HOLDS) << "in the axes of the sub-assembly, so in both copies";
    // A copy as a whole, and a part of a copy as the target.
    bench.hold("distance", {Bench::whole(copy), Bench::whole(remote)}, R"(,"value":150,"along":"x")");
    const auto button = bench.place(bench.box("Button", 6, 6, 3), shifted(400, 200, 3));
    bench.hold("centre", {Bench::whole(button), Bench::whole(copy + "/" + bench.pad)});
    const auto wanted = kernel::applied(bench.at(copy), bench.point(bench.pad, 10, 10));
    EXPECT_TRUE(is_at(bench.point(button, 3, 3), wanted.x, wanted.y));
    bench.act("dissolve_assembly", R"({"instance":)" + in_quotes(remote) + "}");
    EXPECT_NEAR(bench.origin(copy).x, bench.origin(copy).x, HOLDS);
}

TEST(Placings, AreTheSameAfterOpening) {
    Pad bench;
    bench.hold("distance", {Bench::whole(bench.pad), bench.left()}, R"(,"value":"=20 mm + 2 mm")");
    bench.hold("angle", {bench.side(bench.pad, "line-1"), bench.side(bench.base, "line-1")}, R"(,"value":30)");
    const auto model = bench.model();
    const auto text = core::write(model);
    const auto read = core::read(text);
    ASSERT_TRUE(std::holds_alternative<core::Model>(read)) << std::get<core::Refusal>(read).reason;
    EXPECT_EQ(core::write(std::get<core::Model>(read)), text);
}

// R-ASM-012 TC-1
TEST(Placings, CountWhatIsPlaced) {
    Bench bench;
    const auto base = bench.place(bench.box("Case", 200, 100, 3));
    const auto box = bench.box("Block", 10, 10, 10);
    for (int i = 1; i <= 5; ++i)
        bench.hold("lock", {Bench::whole(bench.place(box, shifted(20.0 * i, 5, 3)))});
    const auto loose = bench.place(box, shifted(20, 50, 3)), slides = bench.place(box, shifted(70, 50, 3));
    bench.hold("distance", {Bench::whole(slides), bench.side(base, "line-4")}, R"(,"value":77)");
    EXPECT_EQ(bench.totals(), (std::array<double, 3>{6, 1, 1}));
    EXPECT_EQ(bench.state(slides), "partly: up-down turn");
    EXPECT_EQ(bench.state(loose), "free");
    const auto all = bench.look("placements");
    EXPECT_EQ(text_of(all.member("states")->as<json::Array>()->back(), "words"), "Partly placed: can slide up and down and turn");
}

// R-ASM-012 TC-2
TEST(Placings, LetAPartMoveOnlyAsFarAsItIsFree) {
    Bench bench;
    const auto base = bench.place(bench.box("Case", 200, 100, 3));
    const auto button = bench.place(bench.box("Button", 6, 6, 3), shifted(30, 40, 3));
    const auto display = bench.place(bench.box("Display", 40, 20, 3), shifted(100, 40, 3));
    bench.hold("lock", {Bench::whole(display)});
    bench.hold("align", {Bench::whole(button), Bench::whole(display)}, R"(,"along":"x")");
    bench.hold("angle", {bench.side(button, "line-1"), bench.side(base, "line-1")}, R"(,"value":0)");
    const auto from = bench.origin(button), stays = bench.origin(display);
    bench.drag(button, 10, 7, 0);
    EXPECT_NEAR(bench.origin(button).x - from.x, 10, HOLDS);
    EXPECT_NEAR(bench.origin(button).y - from.y, 0, HOLDS);
    bench.refused("move_instances", R"({"instances":[)" + in_quotes(display) + R"(],"by":)" + shifted(10, 7, 0) + "}");
    EXPECT_NEAR(bench.origin(display).x, stays.x, HOLDS);
    EXPECT_NEAR(bench.origin(display).y, stays.y, HOLDS);
}

} // namespace
