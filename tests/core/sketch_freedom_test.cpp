// What is still free of a sketch (R-SKT-002).
#include "core/sketch/solver.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <numbers>

#include <gtest/gtest.h>

#include "sketch_fixtures.h"

using namespace fixtures;
using sketch::Freedom;
using sketch::State;

namespace {

const sketch::EntityFreedom &of(const sketch::Analysis &analysis, const std::string &id) {
    for (const auto &e : analysis.entities)
        if (e.entity == id)
            return e;
    throw std::runtime_error("no entity " + id);
}

} // namespace

// R-SKT-002 TC-1
TEST(sketch_freedom, counts_the_freedoms_of_lone_entities) {
    const std::vector<std::pair<Entity, int>> cases{{point("point-1", 1, 2), 2},
                                                    {line("line-1", 0, 0, 50, 0), 4},
                                                    {circle("circle-1", 0, 0, 10), 3},
                                                    {arc("arc-1", 0, 0, 10, 0, 2), 5},
                                                    {ellipse("ellipse-1", 0, 0, 8, 0, 6), 5}};
    for (const auto &[entity, count] : cases) {
        SCOPED_TRACE(entity.id);
        Sketch s;
        s.entities = {entity};
        const auto analysis = sketch::analyse(s);
        EXPECT_EQ(analysis.freedoms, count);
        EXPECT_EQ(analysis.state, State::free);
        ASSERT_EQ(analysis.entities.size(), 1u);
        EXPECT_TRUE(analysis.entities[0].free);
        EXPECT_EQ(analysis.entities[0].directions.size(), static_cast<std::size_t>(count));
    }
}

// R-SKT-002 TC-2
TEST(sketch_freedom, a_rectangle_becomes_defined) {
    auto s = rectangle(0, 0, 50, 30);
    auto analysis = sketch::analyse(s);
    EXPECT_EQ(analysis.freedoms, 4);
    EXPECT_EQ(analysis.state, State::free);
    rule(s, "length", {whole("line-1")}, 50);
    analysis = sketch::analyse(s);
    EXPECT_EQ(analysis.freedoms, 3);
    EXPECT_EQ(analysis.state, State::free);
    rule(s, "length", {whole("line-2")}, 30);
    analysis = sketch::analyse(s);
    EXPECT_EQ(analysis.freedoms, 2);
    EXPECT_EQ(analysis.state, State::free);
    hold(s, start("line-1"));
    analysis = sketch::analyse(s);
    EXPECT_EQ(analysis.freedoms, 0);
    EXPECT_EQ(analysis.state, State::defined);
    for (const auto &e : analysis.entities) {
        EXPECT_FALSE(e.free) << e.entity;
        EXPECT_TRUE(e.directions.empty()) << e.entity;
    }
}

// R-SKT-002 TC-3
TEST(sketch_freedom, names_the_direction_left_free) {
    auto s = rectangle(0, 0, 50, 30);
    hold(s, start("line-1"));
    rule(s, "length", {whole("line-1")}, 50);
    const auto analysis = sketch::analyse(s);
    EXPECT_EQ(analysis.freedoms, 1);
    const auto &top = of(analysis, "line-3");
    ASSERT_TRUE(top.free);
    ASSERT_EQ(top.directions.size(), 1u);
    EXPECT_EQ(top.directions[0].kind, Freedom::Kind::move);
    EXPECT_NEAR(top.directions[0].x, 0, 1e-9);
    EXPECT_NEAR(std::abs(top.directions[0].y), 1, 1e-9);
    EXPECT_FALSE(of(analysis, "line-1").free);
}

// R-SKT-002 C3: a turn about a point.
TEST(sketch_freedom, names_the_point_a_line_turns_about) {
    Sketch s;
    s.entities = {line("line-1", 10, 20, 40, 60)};
    hold(s, start("line-1"));
    rule(s, "length", {whole("line-1")}, 50);
    const auto analysis = sketch::analyse(s);
    EXPECT_EQ(analysis.freedoms, 1);
    ASSERT_EQ(analysis.entities[0].directions.size(), 1u);
    const auto turn = analysis.entities[0].directions[0];
    EXPECT_EQ(turn.kind, Freedom::Kind::rotate);
    EXPECT_NEAR(turn.x, 10, 1e-6);
    EXPECT_NEAR(turn.y, 20, 1e-6);
}

// R-SKT-002 TC-4
TEST(sketch_freedom, reference_and_construction_geometry_add_no_freedom) {
    auto s = rectangle(0, 0, 50, 30);
    rule(s, "length", {whole("line-1")}, 50);
    rule(s, "length", {whole("line-2")}, 30);
    hold(s, start("line-1"));
    ASSERT_EQ(sketch::analyse(s).freedoms, 0);
    auto projected = line("line-5", -10, -10, 70, -10);
    projected.reference = true;
    s.entities.push_back(projected);
    auto analysis = sketch::analyse(s);
    EXPECT_EQ(analysis.freedoms, 0);
    EXPECT_EQ(analysis.state, State::defined);
    EXPECT_FALSE(of(analysis, "line-5").free);
    s.entities[3].construction = true;
    analysis = sketch::analyse(s);
    EXPECT_EQ(analysis.freedoms, 0);
    EXPECT_EQ(analysis.state, State::defined);
}

// R-SKT-002 C4
TEST(sketch_freedom, names_the_rules_that_disagree) {
    auto s = rectangle(0, 0, 50, 30);
    rule(s, "length", {whole("line-1")}, 50);
    rule(s, "length", {whole("line-3")}, 60);
    const auto analysis = sketch::analyse(s);
    EXPECT_EQ(analysis.state, State::conflict);
    EXPECT_FALSE(analysis.conflicting.empty());
    const auto named = [&](const char *id) {
        return std::find(analysis.conflicting.begin(), analysis.conflicting.end(), id) != analysis.conflicting.end();
    };
    EXPECT_TRUE(named("c-9") || named("c-10"));
}

// R-SKT-002: what problem() finds comes back instead.
TEST(sketch_freedom, reports_a_sketch_it_cannot_read) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 50, 0)};
    rule(s, "radius", {whole("line-1")}, 5);
    const auto analysis = sketch::analyse(s);
    EXPECT_EQ(analysis.reason, "radius: needs a circle or arc, got line");
}
