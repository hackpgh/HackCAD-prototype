// Solving a sketch (R-SKT-001): every rule met, measured on the geometry that comes back.
#include "core/sketch/solver.h"

#include "core/document.h"

#include <cmath>
#include <cstring>
#include <numbers>

#include <gtest/gtest.h>

#include "commands.h"
#include "sketch_fixtures.h"

using namespace fixtures;

namespace {

constexpr double tolerance = 1e-6;
const double ten_degrees = 10 * std::numbers::pi / 180;

/** A sketch of one rule, each 5 mm or 10 degrees from being met. */
struct Case {
    const char *type;
    Sketch sketch;
};

std::vector<Case> one_of_each() {
    const double t = std::tan(ten_degrees);
    std::vector<Case> cases;
    const auto add = [&](const char *type, std::vector<Entity> entities, std::vector<Ref> refs) {
        Sketch s;
        s.entities = std::move(entities);
        if (std::string(type) == "lock") {
            s.constraints.push_back(sketch::lock(s, "c-1", refs[0]));
            s.entities[0].numbers[0] += 5;
        } else
            rule(s, type, std::move(refs));
        cases.push_back({type, std::move(s)});
    };
    add("coincident", {point("point-1", 0, 0), point("point-2", 5, 0)}, {whole("point-1"), whole("point-2")});
    add("horizontal", {line("line-1", 0, 0, 50, 4)}, {whole("line-1")});
    add("vertical", {line("line-1", 0, 0, 5, 50)}, {whole("line-1")});
    add("parallel", {line("line-1", 0, 0, 50, 0), line("line-2", 0, 10, 50, 10 + 50 * t)},
        {whole("line-1"), whole("line-2")});
    add("perpendicular", {line("line-1", 0, 0, 50, 0), line("line-2", 0, 0, 50 * t, 50)},
        {whole("line-1"), whole("line-2")});
    add("tangent", {line("line-1", 0, 0, 50, 0), circle("circle-2", 25, 15, 10)}, {whole("line-1"), whole("circle-2")});
    add("equal", {circle("circle-1", 0, 0, 8), circle("circle-2", 30, 0, 11)}, {whole("circle-1"), whole("circle-2")});
    add("symmetric", {point("point-1", -10, 0), point("point-2", 15, 0), line("line-3", 0, -20, 0, 20)},
        {whole("point-1"), whole("point-2"), whole("line-3")});
    add("midpoint", {point("point-1", 30, 5), line("line-2", 0, 0, 50, 0)}, {whole("point-1"), whole("line-2")});
    add("concentric", {circle("circle-1", 0, 0, 10), circle("circle-2", 5, 0, 20)},
        {whole("circle-1"), whole("circle-2")});
    add("collinear", {line("line-1", 0, 0, 50, 0), line("line-2", 60, 5, 100, 5)}, {whole("line-1"), whole("line-2")});
    add("on", {point("point-1", 20, 5), line("line-2", 0, 0, 50, 0)}, {whole("point-1"), whole("line-2")});
    add("lock", {point("point-1", 0, 0)}, {whole("point-1")});
    return cases;
}

bool same_bits(const Sketch &a, const Sketch &b) {
    if (a.entities.size() != b.entities.size())
        return false;
    for (std::size_t i = 0; i < a.entities.size(); ++i) {
        const auto &x = a.entities[i].numbers, &y = b.entities[i].numbers;
        if (x.size() != y.size() || std::memcmp(x.data(), y.data(), x.size() * sizeof(double)) != 0)
            return false;
    }
    return true;
}

} // namespace

// R-SKT-001 TC-1
TEST(sketch_solve, meets_each_of_the_thirteen_rules) {
    const auto cases = one_of_each();
    ASSERT_EQ(cases.size(), 13u);
    for (const auto &c : cases) {
        SCOPED_TRACE(c.type);
        ASSERT_GT(worst_miss(c.sketch), 0.1); // unmet before solving, by far more than the tolerance
        const auto result = sketch::solve(c.sketch);
        ASSERT_EQ(result.status, sketch::Status::solved) << result.reason;
        EXPECT_LE(worst_miss(result.sketch), tolerance);
    }
}

// R-SKT-001 C1, C2: arcs and ellipses take rules too.
TEST(sketch_solve, solves_arcs_and_ellipses) {
    Sketch s;
    s.entities = {arc("arc-1", 0, 0, 10, 0, std::numbers::pi / 2), line("line-2", -20, 15, 20, 12),
                  ellipse("ellipse-3", 50, 0, 58, 0, 6), point("point-4", 50, 12), point("point-5", 3, 3)};
    rule(s, "tangent", {whole("line-2"), whole("arc-1")});
    rule(s, "on", {whole("point-4"), whole("ellipse-3")});
    rule(s, "on", {whole("point-5"), whole("arc-1")});
    rule(s, "radius", {whole("arc-1")}, 12);
    rule(s, "horizontal", {start("arc-1"), center("ellipse-3")});
    const auto result = sketch::solve(s);
    ASSERT_EQ(result.status, sketch::Status::solved) << result.reason;
    EXPECT_LE(worst_miss(result.sketch), tolerance);
}

// R-SKT-001 TC-2
TEST(sketch_solve, ids_survive_solving_and_saving) {
    const auto first = sketch::solve(bracket());
    ASSERT_EQ(first.status, sketch::Status::solved) << first.reason;
    const auto text = json::write(json::Value{sketch::to_json(first.sketch)});
    const auto read = sketch::from_json(*json::parse(text)->as<json::Object>());
    ASSERT_TRUE(std::holds_alternative<Sketch>(read)) << std::get<std::string>(read);
    const auto again = sketch::solve(std::get<Sketch>(read));
    ASSERT_EQ(again.status, sketch::Status::solved);
    const auto original = bracket();
    ASSERT_EQ(again.sketch.entities.size(), original.entities.size());
    for (std::size_t i = 0; i < original.entities.size(); ++i)
        EXPECT_EQ(again.sketch.entities[i].id, original.entities[i].id);
    for (std::size_t i = 0; i < original.constraints.size(); ++i)
        EXPECT_EQ(again.sketch.constraints[i].id, original.constraints[i].id);
    EXPECT_LE(worst_miss(again.sketch), tolerance);
}

// R-SKT-001 TC-3
TEST(sketch_solve, a_sketch_without_a_solution_is_left_as_it_was) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 50, 4)};
    hold(s, whole("line-1"));
    rule(s, "horizontal", {whole("line-1")});
    const auto result = sketch::solve(s);
    EXPECT_EQ(result.status, sketch::Status::failed);
    EXPECT_FALSE(result.reason.empty());
    EXPECT_TRUE(same_bits(result.sketch, s));
}

// R-SKT-001 TC-4
TEST(sketch_solve, the_same_sketch_and_drag_give_the_same_bits) {
    const auto base = sketch::solve(bracket());
    ASSERT_EQ(base.status, sketch::Status::solved) << base.reason;
    ASSERT_EQ(base.sketch.entities.size(), 40u);
    const Ref hole = whole("point-10");
    const auto from = sketch::position(base.sketch, hole).value();
    Sketch first;
    for (int i = 0; i < 100; ++i) {
        sketch::Drag drag(base.sketch, hole);
        const auto step = drag.to(from[0] + 3, from[1] - 2);
        ASSERT_EQ(step.status, sketch::Status::solved) << step.reason;
        if (i == 0)
            first = step.sketch;
        else
            ASSERT_TRUE(same_bits(step.sketch, first)) << "drag " << i;
        ASSERT_TRUE(same_bits(sketch::solve(bracket()).sketch, base.sketch)) << "solve " << i;
    }
    EXPECT_NEAR(sketch::position(first, hole).value()[1], from[1] - 2, tolerance);
}

// R-SKT-001 TC-5
TEST(sketch_solve, refuses_a_rule_on_the_wrong_kind_of_entity) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 50, 0), line("line-2", 0, 10, 50, 10)};
    rule(s, "concentric", {whole("line-1"), whole("line-2")});
    EXPECT_EQ(sketch::problem(s, s.constraints[0]), "concentric: needs arcs or circles, got line, line");
    const auto result = sketch::solve(s);
    EXPECT_EQ(result.status, sketch::Status::rejected);
    EXPECT_EQ(result.reason, "concentric: needs arcs or circles, got line, line");

    core::Document document;
    ASSERT_FALSE(std::holds_alternative<core::Refusal>(document.execute(commands::part("Plate"))));
    const auto refused = document.execute(commands::make(
        "add_sketch", R"({"part":"part-1","entities":[{"id":"line-1","kind":"line","start":[0,0],"end":[50,0]},)"
                      R"({"id":"line-2","kind":"line","start":[0,10],"end":[50,10]}],)"
                      R"("constraints":[{"id":"c-1","type":"concentric","refs":[{"entity":"line-1"},{"entity":"line-2"}]}]})"));
    ASSERT_TRUE(std::holds_alternative<core::Refusal>(refused));
    EXPECT_NE(std::get<core::Refusal>(refused).reason.find("concentric: needs arcs or circles, got line, line"),
              std::string::npos);
    EXPECT_TRUE(document.snapshot()->parts[0]->features.empty());
}

// R-SKT-001 C6: the parts of entities that a rule names count too.
TEST(sketch_solve, names_the_parts_of_entities_in_a_refusal) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 50, 0), circle("circle-2", 0, 10, 5)};
    rule(s, "parallel", {start("line-1"), whole("circle-2")});
    EXPECT_EQ(sketch::problem(s), "parallel: needs two lines, got line start, circle");
    s.constraints[0] = {"c-1", "radius", {whole("line-1")}, 5.0, {}, true};
    EXPECT_EQ(sketch::problem(s), "radius: needs a circle or arc, got line");
    s.constraints[0] = {"c-1", "on", {whole("point-9"), whole("line-1")}, {}, {}, true};
    EXPECT_EQ(sketch::problem(s), "on: no entity point-9");
}

// R-SKT-001 TC-6
TEST(sketch_solve, meets_the_numeric_rules) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 48, 2), line("line-2", 48, 2, 45, 38), line("line-3", 45, 38, 0, 0),
                  circle("circle-4", 80, 0, 9), point("point-5", 100, 0), point("point-6", 108, 12)};
    for (int i = 1; i <= 3; ++i)
        rule(s, "coincident", {end("line-" + std::to_string(i)), start("line-" + std::to_string(i % 3 + 1))});
    s.constraints.push_back({"c-4", "lock", {start("line-1")}, {}, {0, 0}});
    rule(s, "horizontal", {whole("line-1")});
    rule(s, "length", {whole("line-1")}, 50);
    rule(s, "length", {whole("line-2")}, 40);
    rule(s, "angle", {whole("line-1"), whole("line-2")}, std::numbers::pi / 2);
    rule(s, "diameter", {whole("circle-4")}, 22);
    s.constraints.push_back({"c-10", "lock", {whole("point-5")}, {}, {100, 0}});
    rule(s, "horizontal_distance", {whole("point-5"), whole("point-6")}, 10);
    rule(s, "vertical_distance", {whole("point-5"), whole("point-6")}, 15);
    const auto result = sketch::solve(s);
    ASSERT_EQ(result.status, sketch::Status::solved) << result.reason;
    EXPECT_LE(worst_miss(result.sketch), tolerance);
    EXPECT_NEAR(norm(direction(*result.sketch.find("line-3"))), 64.0312, 1e-4);
    EXPECT_NEAR(result.sketch.find("circle-4")->numbers[2], 11, tolerance);
    EXPECT_NEAR(result.sketch.find("point-6")->numbers[0], 110, tolerance);
    EXPECT_NEAR(result.sketch.find("point-6")->numbers[1], 15, tolerance);
}

// R-SKT-001 C7: distances from a point to a line and to a circle, and a dimension that only measures.
TEST(sketch_solve, meets_distances_and_leaves_measures_alone) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 50, 0), point("point-2", 10, 7), circle("circle-3", 0, 40, 10),
                  point("point-4", 25, 40)};
    hold(s, whole("line-1"));
    hold(s, whole("circle-3"));
    rule(s, "distance", {whole("point-2"), whole("line-1")}, 12);
    rule(s, "distance", {whole("point-4"), whole("circle-3")}, 4);
    rule(s, "length", {whole("line-1")}, 80);
    s.constraints.back().driving = false;
    const auto result = sketch::solve(s);
    ASSERT_EQ(result.status, sketch::Status::solved) << result.reason;
    EXPECT_LE(worst_miss(result.sketch), tolerance);
    EXPECT_EQ(result.sketch.find("line-1")->numbers[2], 50);
}

// The rules that slots, ellipses, centred rectangles and arcs at a joint need (R-SKT-008, R-SKT-009).
TEST(sketch_solve, meets_the_rules_of_the_drawn_shapes) {
    Sketch s;
    s.entities = {arc("arc-1", 0, 0, 4, 1, 2),          arc("arc-2", 20, 5, 4, 1, 2), ellipse("ellipse-3", 50, 0, 60, 3, 8),
                  line("line-4", 100, 0, 130, 2),       point("point-5", 112, 3),     line("line-6", 200, 0, 230, 0),
                  arc("arc-7", 231, 11, 10, -1.4, 0.5), arc("arc-8", 240, 24, 9, -2, 1)};
    rule(s, "overall_length", {whole("arc-1"), whole("arc-2")}, 30);
    rule(s, "major_diameter", {whole("ellipse-3")}, 40);
    rule(s, "minor_diameter", {whole("ellipse-3")}, 20);
    rule(s, "symmetric", {start("line-4"), end("line-4"), whole("point-5")});
    rule(s, "coincident", {end("line-6"), start("arc-7")});
    rule(s, "tangent", {whole("line-6"), whole("arc-7")});
    rule(s, "coincident", {end("arc-7"), start("arc-8")});
    rule(s, "tangent", {whole("arc-8"), whole("arc-7")});
    const auto before = sketch::analyse(s);
    EXPECT_TRUE(before.redundant.empty());
    EXPECT_EQ(before.freedoms, 5 * 4 + 5 + 4 + 2 + 4 - 11);
    const auto solved = sketch::solve(s);
    ASSERT_EQ(solved.status, sketch::Status::solved) << solved.reason;
    EXPECT_LE(worst_miss(solved.sketch), tolerance);
}
