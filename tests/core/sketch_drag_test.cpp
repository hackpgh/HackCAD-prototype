// Dragging a point of a sketch (R-SKT-003).
#include "core/sketch/solver.h"

#include "core/document.h"

#include <cmath>
#include <cstdint>
#include <numbers>
#include <random>

#include <gtest/gtest.h>

#include "commands.h"
#include "sketch_fixtures.h"

using namespace fixtures;

namespace {

constexpr double tolerance = 1e-6;

/** The points of a sketch that can be dragged. */
std::vector<Ref> handles(const Sketch &s) {
    std::vector<Ref> result;
    for (const auto &e : s.entities)
        switch (e.kind) {
        case Kind::point:
            result.push_back(whole(e.id));
            break;
        case Kind::line:
            result.push_back(start(e.id));
            result.push_back(end(e.id));
            break;
        case Kind::arc:
            result.push_back(start(e.id));
            result.push_back(end(e.id));
            result.push_back(center(e.id));
            break;
        default:
            result.push_back(center(e.id));
        }
    return result;
}

/** Twice the signed area of the closed shapes of a random fixture, each by the first of its lines. */
std::vector<double> windings(const Sketch &s) {
    std::vector<double> result;
    const auto corner = [&](int n, bool at_end) {
        const auto &l = *s.find("line-" + std::to_string(n));
        return at_end ? line_end(l) : line_start(l);
    };
    for (const auto &e : s.entities) {
        if (e.kind != Kind::line)
            continue;
        const int n = std::stoi(e.id.substr(5));
        if (n % 10 != 1)
            continue;
        const std::vector<XY> polygon = n < 1000 ? std::vector<XY>{corner(n, false), corner(n + 1, false), corner(n + 2, false)}
                                                 : std::vector<XY>{corner(n, false), corner(n, true), corner(n + 2, false),
                                                                   corner(n + 2, true)};
        double area = 0;
        for (std::size_t i = 0; i < polygon.size(); ++i)
            area += cross(polygon[i], polygon[(i + 1) % polygon.size()]);
        result.push_back(area);
    }
    return result;
}

/** How far each arc goes, counter-clockwise, in (0, 2 pi). */
std::vector<double> sweeps(const Sketch &s) {
    std::vector<double> result;
    for (const auto &e : s.entities)
        if (e.kind == Kind::arc) {
            const double sweep = std::fmod(e.numbers[4] - e.numbers[3], 2 * std::numbers::pi);
            result.push_back(sweep < 0 ? sweep + 2 * std::numbers::pi : sweep);
        }
    return result;
}

bool finite(const Sketch &s) {
    for (const auto &e : s.entities)
        for (double v : e.numbers)
            if (!std::isfinite(v))
                return false;
    return true;
}

} // namespace

// R-SKT-003 TC-1
TEST(sketch_drag, a_point_on_a_line_follows_as_far_as_it_may) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 100, 0), point("point-2", 20, 0)};
    hold(s, whole("line-1"));
    rule(s, "on", {whole("point-2"), whole("line-1")});
    sketch::Drag drag(s, whole("point-2"));
    const auto step = drag.to(60, 25);
    ASSERT_EQ(step.status, sketch::Status::solved) << step.reason;
    EXPECT_NEAR(step.sketch.find("point-2")->numbers[0], 60, tolerance);
    EXPECT_NEAR(step.sketch.find("point-2")->numbers[1], 0, tolerance);
    EXPECT_EQ(step.sketch.find("line-1")->numbers, s.entities[0].numbers);
}

// R-SKT-003 TC-2
TEST(sketch_drag, defined_geometry_stays_in_place) {
    auto s = rectangle(0, 0, 50, 30);
    rule(s, "length", {whole("line-1")}, 50);
    rule(s, "length", {whole("line-2")}, 30);
    hold(s, start("line-1"));
    sketch::Drag drag(s, end("line-2"));
    const auto step = drag.to(60, 40);
    ASSERT_NE(step.status, sketch::Status::rejected) << step.reason;
    for (std::size_t i = 0; i < s.entities.size(); ++i)
        for (std::size_t j = 0; j < 4; ++j)
            EXPECT_NEAR(step.sketch.entities[i].numbers[j], s.entities[i].numbers[j], 1e-9);
}

// R-SKT-003 TC-3: twenty fixtures, one test each so that they can run side by side, of 500 drags each.
class sketch_drags : public testing::TestWithParam<int> {};

TEST_P(sketch_drags, keep_the_rules_and_the_shapes) {
    const int k = GetParam();
    std::mt19937_64 random(20261214 + static_cast<std::uint64_t>(k));
    std::uniform_real_distribution<double> turn(0, 2 * std::numbers::pi), reach(0, 5);
    auto start = sketch::solve(random_fixture(k));
    ASSERT_EQ(start.status, sketch::Status::solved) << "fixture " << k << ": " << start.reason;
    Sketch s = start.sketch;
    ASSERT_GE(s.entities.size(), 5U);
    ASSERT_LE(s.entities.size(), 200U);
    const auto points = handles(s);
    int drags = 0;
    for (int d = 0; d < 500; ++d, ++drags) {
        SCOPED_TRACE("fixture " + std::to_string(k) + ", drag " + std::to_string(d));
        const auto &handle = points[std::uniform_int_distribution<std::size_t>(0, points.size() - 1)(random)];
        const auto from = sketch::position(s, handle).value();
        const double a = turn(random), r = reach(random);
        sketch::Drag drag(s, handle);
        const auto step = drag.to(from[0] + r * std::cos(a), from[1] + r * std::sin(a));
        ASSERT_NE(step.status, sketch::Status::rejected) << step.reason;
        ASSERT_TRUE(finite(step.sketch));
        ASSERT_LE(worst_miss(step.sketch), tolerance);
        const auto before = windings(s), after = windings(step.sketch);
        for (std::size_t i = 0; i < before.size(); ++i)
            ASSERT_GT(before[i] * after[i], 0) << "shape " << i << " turned over";
        const auto old_sweeps = sweeps(s), new_sweeps = sweeps(step.sketch);
        for (std::size_t i = 0; i < old_sweeps.size(); ++i)
            ASSERT_LT(std::abs(new_sweeps[i] - old_sweeps[i]), std::numbers::pi / 2) << "arc " << i << " turned round";
        s = step.sketch;
    }
    EXPECT_EQ(drags, 500);
}

INSTANTIATE_TEST_SUITE_P(fixture, sketch_drags, testing::Range(0, 20));

// R-SKT-003 C3: an arc is not turned round, however far it is pulled.
TEST(sketch_drag, an_arc_does_not_turn_round) {
    Sketch s;
    s.entities = {arc("arc-1", 0, 0, 10, 0, std::numbers::pi / 2)};
    hold(s, center("arc-1"));
    sketch::Drag drag(s, start("arc-1"));
    for (int i = 1; i <= 40; ++i) {
        const auto step = drag.to(10 - i, -i * 0.5);
        ASSERT_TRUE(finite(step.sketch));
        const auto sweep = sweeps(drag.sketch())[0];
        ASSERT_GT(sweep, 0);
        ASSERT_LT(sweep, 2 * std::numbers::pi);
    }
    EXPECT_LE(worst_miss(drag.sketch()), tolerance);
}

// R-SKT-003 TC-4
TEST(sketch_drag, one_drag_is_one_undo_step) {
    core::Document document;
    ASSERT_FALSE(std::holds_alternative<core::Refusal>(document.execute(commands::part("Plate"))));
    const auto added = document.execute(commands::make(
        "add_sketch", R"({"part":"part-1","entities":[{"id":"point-1","kind":"point","position":[0,0]}],"constraints":[]})"));
    ASSERT_FALSE(std::holds_alternative<core::Refusal>(added)) << std::get<core::Refusal>(added).reason;
    const auto where = [&] {
        const auto &feature = *document.snapshot()->parts[0]->features.at(0);
        EXPECT_EQ(feature.id, "sketch-1");
        EXPECT_EQ(feature.type, "sketch");
        const auto read = sketch::from_json(feature.params);
        return std::get<Sketch>(read).find("point-1")->numbers;
    };
    for (int i = 1; i <= 30; ++i) {
        const auto to = "[" + std::to_string(40.0 * i / 30) + "," + std::to_string(10.0 * i / 30) + "]";
        const auto moved = document.execute(commands::make(
            "drag_sketch", R"({"feature":"sketch-1","entity":"point-1","to":)" + to + "}", "drag-1"));
        ASSERT_FALSE(std::holds_alternative<core::Refusal>(moved)) << std::get<core::Refusal>(moved).reason;
    }
    EXPECT_NEAR(where()[0], 40, tolerance);
    EXPECT_NEAR(where()[1], 10, tolerance);
    ASSERT_TRUE(document.undo());
    EXPECT_EQ(where(), (std::vector<double>{0, 0}));
}

// R-SKT-003: a drag names a sketch and a point of it.
TEST(sketch_drag, refuses_a_drag_of_nothing) {
    core::Document document;
    ASSERT_FALSE(std::holds_alternative<core::Refusal>(document.execute(commands::part("Plate"))));
    ASSERT_FALSE(std::holds_alternative<core::Refusal>(document.execute(commands::make(
        "add_sketch", R"({"part":"part-1","entities":[{"id":"line-1","kind":"line","start":[0,0],"end":[9,0]}],"constraints":[]})"))));
    const auto missing = document.execute(
        commands::make("drag_sketch", R"({"feature":"sketch-1","entity":"line-9","at":"end","to":[1,1]})"));
    ASSERT_TRUE(std::holds_alternative<core::Refusal>(missing));
    const auto whole_line = document.execute(
        commands::make("drag_sketch", R"({"feature":"sketch-1","entity":"line-1","to":[1,1]})"));
    ASSERT_TRUE(std::holds_alternative<core::Refusal>(whole_line));
    const auto moved = document.execute(
        commands::make("drag_sketch", R"({"feature":"sketch-1","entity":"line-1","at":"end","to":[20,5]})"));
    EXPECT_FALSE(std::holds_alternative<core::Refusal>(moved));
}
