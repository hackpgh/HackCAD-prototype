// Tests of the auto-placement spike: that it counts right, and that the same seed gives the same board (R-ELEC-019 TC-1, TC-2).
#include "spikes/auto_place/boards.h"
#include "spikes/auto_place/measure.h"
#include "spikes/auto_place/place.h"
#include "spikes/auto_place/report.h"
#include "spikes/auto_place/walk.h"

#include "core/electronics/board.h"
#include "core/electronics/copper.h"
#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"
#include "core/electronics/placed.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

namespace {

using namespace auto_place;

Item square(const std::string &name, double side, const std::vector<Pad> &pads = {}) {
    const double half = side / 2;
    return item_of(name, {{-half, -half}, {half, -half}, {half, half}, {-half, half}}, pads);
}

Item point(const std::string &name, int net) { return square(name, 1, {{.pin = name + ".1", .at = {0, 0}, .radius = 0.5, .net = net}}); }

// Two nets, 10 mm across and 20 mm up, that cross in the middle of both.
Bench cross() {
    return {.width = 40, .height = 40, .nets = {"a", "b"}, .items = {point("A", 0), point("B", 0), point("C", 1), point("D", 1)},
            .start = {{{-5, 0}, 0}, {{5, 0}, 0}, {{0, -10}, 0}, {{0, 10}, 0}}};
}

TEST(AutoPlace, CountsAirwiresAndCrossings) {
    const auto bench = cross();
    const auto counted = count(bench, bench.start);
    EXPECT_DOUBLE_EQ(counted.length, 30);
    EXPECT_EQ(counted.crossings, 1U);
    EXPECT_EQ(counted.overlaps, 0U);
    auto apart = bench.start;
    apart[2].at = {8, -10}; // Now from (8, -10) to (0, 10): it passes (4, 0), still inside the other.
    EXPECT_EQ(count(bench, apart).crossings, 1U);
    apart[2].at = {20, -10}; // It passes (10, 0), beyond it.
    EXPECT_EQ(count(bench, apart).crossings, 0U);
    auto touching = bench.start;
    touching[2].at = {0, 0}; // It ends on the other and does not cross it.
    EXPECT_EQ(count(bench, touching).crossings, 0U);
}

TEST(AutoPlace, JoinsANetByTheShortestTree) {
    Bench bench{.width = 100, .height = 100, .nets = {"a"}, .items = {point("A", 0), point("B", 0), point("C", 0)}, .start = {{{0, 0}, 0}, {{30, 0}, 0}, {{10, 0}, 0}}};
    EXPECT_DOUBLE_EQ(count(bench, bench.start).length, 30);
    EXPECT_EQ(airwires(bench, bench.start).size(), 2U);
}

TEST(AutoPlace, CountsOverlapsClashesAndPartsOutside) {
    Bench bench{.width = 40, .height = 40, .nets = {}, .items = {square("A", 10), square("B", 10), square("C", 4, {{.pin = "C.1", .at = {4, 0}, .radius = 1, .net = -1}})},
                .start = {{{-5, 0}, 0}, {{4.9, 0}, 0}, {{0, 15}, 0}}};
    EXPECT_EQ(count(bench, bench.start).overlaps, 1U);
    auto places = bench.start;
    places[1].at = {5, 0}; // They touch along an edge, and share no area.
    EXPECT_EQ(count(bench, places).overlaps, 0U);
    places[2] = {{0, 8.9}, 3}; // Its outline is clear of B, but its pad points down into it.
    EXPECT_EQ(count(bench, places).overlaps, 0U);
    EXPECT_EQ(count(bench, places).clashes, 2U);
    places[2] = {{0, 16.1}, 0}; // Its edge is at 18.1, and 18 is the most.
    EXPECT_EQ(count(bench, places).outside, 1U);
    EXPECT_EQ(count(bench, places).inside, 0);
    bench.items[0].role = Role::edge; // From -10 to 0: 10 mm from the left edge, and 2 is the least.
    EXPECT_DOUBLE_EQ(count(bench, places).inside, 8);
}

TEST(AutoPlace, CountsAFixedPartThatMoved) {
    auto bench = cross();
    bench.items[1].fixed = true;
    EXPECT_EQ(count(bench, bench.start).moved, 0U);
    auto places = bench.start;
    places[1].at.x += 0.01;
    places[0].at.x += 1; // Not fixed.
    EXPECT_EQ(count(bench, places).moved, 1U);
}

TEST(AutoPlace, BoardsAreThoseOfTheRequirement) {
    const auto light = night_light(), held = handheld();
    EXPECT_EQ(light.bench.width, 70);
    EXPECT_EQ(light.bench.height, 50);
    EXPECT_EQ(light.model.layouts.back()->board.copper, 1);
    EXPECT_EQ(core::electronics::connections(*light.model.netlist), 10U);
    EXPECT_EQ(held.bench.width, 220);
    EXPECT_EQ(held.bench.height, 88);
    EXPECT_EQ(held.model.layouts.back()->board.copper, 2);
    EXPECT_EQ(core::electronics::connections(*held.model.netlist), 22U);
    EXPECT_EQ(std::ranges::count_if(held.bench.items, &Item::fixed), 7);
    EXPECT_EQ(core::electronics::connections(*whole_handheld().model.netlist), 31U);
    for (const auto *board : {&light, &held}) { // The app measures the same airwires.
        const auto &layout = *board->model.layouts.back();
        const auto parts = core::electronics::placed_parts(board->model, layout);
        double length = 0;
        for (const auto &wire : core::electronics::differences(board->model, parts, core::electronics::copper_of(layout, parts)).open)
            length += std::hypot(wire.start->x - wire.end->x, wire.start->y - wire.end->y);
        EXPECT_NEAR(count(board->bench, board->bench.start).length, length, 1e-6) << board->name;
    }
}

TEST(AutoPlace, SameSeedSameRow) {
    const auto light = night_light();
    const auto row = [&](std::uint64_t seed) { return csv({run(light, Method::improved, {}, seed, 2000).row}, false); };
    EXPECT_EQ(row(3), row(3));
    EXPECT_NE(row(3), row(4));
}

TEST(AutoPlace, KeepsFixedPartsAndTheStart) {
    const auto held = handheld();
    EXPECT_EQ(place(held.bench, Method::as_is, {}, 7), held.bench.start);
    for (const auto method : {Method::improved, Method::scattered}) {
        const auto counted = count(held.bench, place(held.bench, method, {}, 1, 5000));
        EXPECT_EQ(counted.moved, 0U);
        EXPECT_EQ(counted.overlaps, 0U);
        EXPECT_EQ(counted.outside, 0U);
    }
}

// The night light with one net connected by hand, and then wrongly.
TEST(AutoPlace, WalkFollowsTheCopper) {
    auto model = night_light().model;
    auto layout = *model.layouts.back();
    const auto &netlist = *model.netlist;
    const auto spot = [&](const std::string &pin) {
        for (const auto &part : core::electronics::placed_parts(model, *model.layouts.back()))
            for (const auto &pad : part.pads)
                if (part.part + "." + pad.pin == pin)
                    return pad.copper.core.front();
        return Point2{};
    };
    const auto walked = [&] {
        model.layouts.back() = std::make_shared<const core::electronics::Layout>(layout);
        return walk(model, 0.4);
    };
    EXPECT_EQ(walked().joined, 0U);
    EXPECT_EQ(walked().shorts, 0U);
    const auto &led = netlist.nets[3]; // LED_A: R1.2 and D1.1.
    const auto from = spot(led.pins[0]), to = spot(led.pins[1]);
    layout.board.jumpers.push_back({.id = "J1", .net = led.id, .from = from, .to = to, .drill = 0.9, .size = 2});
    EXPECT_EQ(walked().joined, 1U);
    EXPECT_EQ(walked().shorts, 0U);
    layout.board.jumpers.clear();
    layout.board.traces.push_back({.id = "trace-1", .net = led.id, .top = false, .width = 0.6, .points = {from, {from.x + ((to.x - from.x) / 4), from.y + ((to.y - from.y) / 4)}}});
    EXPECT_EQ(walked().joined, 0U) << "it ends after a quarter of the way";
    layout.board.traces = {{.id = "trace-1", .net = led.id, .top = false, .width = 0.6, .points = {spot("D1.2"), to}}};
    EXPECT_EQ(walked().shorts, 1U);
    EXPECT_GE(walked().close, 1U);
}

Row row(const std::string &board, Method method, std::uint64_t seed, std::size_t without, std::size_t jumpers) {
    return {.board = board, .method = method, .seed = seed, .count = {}, .connections = 10, .without = without, .jumpers = jumpers};
}

TEST(AutoPlace, JudgesTheTargetsFromTheRows) {
    std::vector<Row> rows;
    for (std::uint64_t seed = 1; seed <= SEEDS; ++seed) {
        rows.push_back(row("night light", Method::as_is, seed, seed <= 7 ? 9 : 8, 1));
        rows.push_back(row("night light", Method::improved, seed, seed <= 8 ? 9 : 8, 1));
        rows.push_back(row("handheld", Method::improved, seed, 1, 9));
    }
    rows[0].count.overlaps = 1;
    rows[1].count.moved = 1;
    rows[2].seconds = 2.01;
    std::vector<std::string> missed;
    const auto all = verdicts(rows);
    for (const auto &one : all)
        if (!one.met)
            missed.push_back(one.board + ", " + std::string(name_of(one.method)) + ": " + one.value);
    EXPECT_EQ(all.size(), 11U);
    EXPECT_EQ(missed, (std::vector<std::string>{"night light, as it is: 7 of 10 seeds", "night light, as it is: 1", "night light, improved: 1", "handheld, improved: longest 2.01 s"}));
}

TEST(AutoPlace, FullRunHasARowForEachBoardMethodAndSeed) {
    const std::vector<Board> boards{night_light(), made(CHECK[0])}; // Quick ones; the handheld has a test of its own.
    std::size_t seen = 0;
    const auto rows = full_run(boards, {}, 300, [&](const auto_place::Run &) { ++seen; });
    EXPECT_EQ(rows.size(), boards.size() * METHODS.size() * SEEDS);
    EXPECT_EQ(seen, rows.size());
    const auto text = summary(rows);
    for (const auto &one : verdicts(rows))
        EXPECT_NE(text.find(one.target + " | " + one.value + " | " + (one.met ? "met" : "**not met**")), std::string::npos) << one.target;
    for (const auto &one : rows)
        EXPECT_EQ(one.without + one.jumpers + one.open, one.connections);
}

// run() throws when the walk along the copper finds other connections than the app says.
TEST(AutoPlace, ConnectsTheHandheld) {
    const auto one = run(handheld(), Method::improved, {}, 1, 2000);
    EXPECT_EQ(one.row.connections, 22U);
    EXPECT_EQ(one.row.without + one.row.jumpers + one.row.open, 22U);
    EXPECT_EQ(one.row.count.moved, 0U);
}

} // namespace
