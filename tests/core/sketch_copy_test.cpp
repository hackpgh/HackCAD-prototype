// A sketch used again as an independent copy (R-SKT-039 TC-2 to TC-4 without the screen), the moves that place it, and the view of
// the Sketches panel: uses, tags and the key of its thumbnail (R-SKT-038 C2, C4, C5).
#include "core/attach/attachment.h"
#include "core/attach/copies.h"
#include "core/document.h"
#include "core/files.h"
#include "core/schema.h"
#include "core/session.h"
#include "core/sketch/commands.h"
#include "core/sketch/placed.h"
#include "core/sketch/sketch.h"
#include "core/sketch/solver.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "commands.h"
#include "params_fixtures.h"
#include "sketch_fixtures.h"

using namespace params_fixtures;

namespace {

using fixtures::center;

// Three holes at (0,0), (31,0) and (0,10), the first one locked, as big as each other.
sketch::Sketch holes() {
    sketch::Sketch s;
    s.entities = {fixtures::circle("circle-1", 0, 0, 1.5), fixtures::circle("circle-2", 31, 0, 1.5), fixtures::circle("circle-3", 0, 10, 1.5)};
    fixtures::hold(s, center("circle-1"));
    fixtures::rule(s, "horizontal_distance", {center("circle-1"), center("circle-2")}, 31);
    fixtures::rule(s, "vertical_distance", {center("circle-1"), center("circle-3")}, 10);
    fixtures::rule(s, "horizontal", {center("circle-1"), center("circle-2")});
    fixtures::rule(s, "vertical", {center("circle-1"), center("circle-3")});
    fixtures::rule(s, "equal", {fixtures::whole("circle-1"), fixtures::whole("circle-2")});
    fixtures::rule(s, "equal", {fixtures::whole("circle-1"), fixtures::whole("circle-3")});
    return s;
}

std::string add_sketch(const std::string &part, const std::string &attachment, const sketch::Sketch &drawn) {
    const json::Value shapes{sketch::to_json(drawn)};
    return commands::make("add_sketch", R"({"part":")" + part + R"(","entities":)" + json::write(*shapes.member("entities")) +
                                            R"(,"constraints":)" + json::write(*shapes.member("constraints")) + R"(,"attachment":)" + attachment + "}");
}

std::string copy(const std::string &from, const std::string &more) {
    return commands::make("copy_sketch", R"({"from":")" + from + R"(","part":"part-1","attachment":{"plane":"top"})" + more + "}");
}

const std::string first_hole = R"(,"anchor":{"kind":"centre","entity":"circle-1"})";

sketch::Sketch drawing(const core::Model &model, const std::string &id) {
    auto read = core::sketch_commands::read(model, id);
    if (const auto *refused = std::get_if<core::Refusal>(&read)) {
        ADD_FAILURE() << refused->reason;
        return {};
    }
    return std::get<sketch::Sketch>(read);
}

void expect_centre(const sketch::Sketch &s, const std::string &id, double x, double y) {
    const auto *found = s.find(id);
    ASSERT_NE(found, nullptr) << id;
    EXPECT_NEAR(found->numbers[0], x, 1e-6) << id;
    EXPECT_NEAR(found->numbers[1], y, 1e-6) << id;
}

// A project with Plate (part-1) and the three holes on its top plane, sketch-1.
struct Bench {
    core::Session session;

    Bench() {
        run(session, commands::part("Plate"));
        run(session, add_sketch("part-1", R"({"plane":"top"})", holes()));
    }
    std::string give(const std::string &command) { return refusal(session, command); }
    sketch::Sketch sketch(const std::string &id) const { return drawing(*session.document().snapshot(), id); }
    const core::Feature &feature_of(const std::string &id) const { return *feature(session.document(), id); }
    json::Value view() const {
        auto seen = core::attach::read_sketches(session, json::Value{json::Object{}});
        EXPECT_EQ(schema::check(seen, *schema::definition("view:sketches")).value_or(""), "");
        return seen;
    }
};

double rule_value(const sketch::Sketch &s, const std::string &id) {
    for (const auto &rule : s.constraints)
        if (rule.id == id && rule.value)
            return *rule.value;
    ADD_FAILURE() << "no size " << id;
    return 0;
}

std::string key_of(const json::Value &view, std::size_t i) {
    return *view.member("sketches")->as<json::Array>()->at(i).member("key")->as<std::string>();
}

} // namespace

// The moves of a placement: mirrored first, then turned, the anchor at the position.
TEST(sketch_copy, a_placement_mirrors_then_turns) {
    const auto move = sketch::rigid_of({{0, 0}, {0, 0}, 3, true});
    EXPECT_EQ(move({31, 0}), (std::array<double, 2>{0, 31}));
    EXPECT_EQ(move({0, 10}), (std::array<double, 2>{10, 0}));
    EXPECT_TRUE(move.mirrors());
    EXPECT_TRUE(move.crosses());
    const auto there = sketch::rigid_of({{5, 5}, {10, -5}, 1, false});
    EXPECT_EQ(there({5, 5}), (std::array<double, 2>{10, -5}));
    EXPECT_EQ(sketch::then(there, sketch::inverse(there))({7, 3}), (std::array<double, 2>{7, 3}));
}

// R-SKT-039 TC-1 without the screen: R once and M once are three quarter turns of a mirror image.
TEST(sketch_copy, is_placed_turned_and_mirrored) {
    Bench bench;
    ASSERT_EQ(bench.give(copy("sketch-1", first_hole + R"(,"rotation":3,"mirrored":true)")), "");
    const auto made = bench.sketch("sketch-2");
    expect_centre(made, "circle-1", 0, 0);
    expect_centre(made, "circle-2", 0, 31);
    expect_centre(made, "circle-3", 10, 0);
    EXPECT_EQ(sketch::analyse(made).freedoms, sketch::analyse(bench.sketch("sketch-1")).freedoms);
    EXPECT_EQ(bench.feature_of("sketch-2").name, "Sketch 2");
}

// R-SKT-039 TC-2
TEST(sketch_copy, is_independent_of_its_source) {
    Bench bench;
    ASSERT_EQ(bench.give(copy("sketch-1", first_hole + R"(,"rotation":3,"mirrored":true)")), "");
    ASSERT_EQ(bench.give(commands::make("change_rule", R"({"feature":"sketch-1","rule":"c-2","value":40})")), "");
    expect_centre(bench.sketch("sketch-1"), "circle-2", 40, 0);
    expect_centre(bench.sketch("sketch-2"), "circle-2", 0, 31);
    EXPECT_NEAR(std::abs(rule_value(bench.sketch("sketch-2"), "c-2")), 31, 1e-9);
    // No command takes a shape out of a sketch; Trim takes away a circle that nothing crosses (R-SKT-013 C6).
    ASSERT_EQ(bench.give(commands::make("edit_sketch", R"({"feature":"sketch-2","tool":"trim","points":[[11.5,0]],"reach":1})")), "");
    EXPECT_EQ(bench.sketch("sketch-2").find("circle-3"), nullptr);
    EXPECT_EQ(bench.sketch("sketch-1").entities.size(), 3U);
    EXPECT_EQ(json::write(bench.feature_of("sketch-2").params.at("copiedFrom")), R"({"name":"Sketch 1","sketch":"sketch-1"})");
    EXPECT_EQ(bench.feature_of("sketch-1").params.count("copiedFrom"), 0U);
}

// R-SKT-039 TC-3
TEST(sketch_copy, its_placement_changes_and_is_saved) {
    Bench bench;
    ASSERT_EQ(bench.give(copy("sketch-1", first_hole + R"(,"rotation":3,"mirrored":true)")), "");
    ASSERT_EQ(bench.give(commands::make("place_copy", R"({"feature":"sketch-2","rotation":2,"position":[10,-5]})")), "");
    auto again = core::read(core::write(*bench.session.document().snapshot()));
    ASSERT_TRUE(std::holds_alternative<core::Model>(again)) << std::get<core::Refusal>(again).reason;
    const auto &opened = std::get<core::Model>(again);
    const auto made = drawing(opened, "sketch-2");
    // Mirrored left to right and turned by half: (x, y) becomes (x, -y), from (10, -5).
    expect_centre(made, "circle-1", 10, -5);
    expect_centre(made, "circle-2", 41, -5);
    expect_centre(made, "circle-3", 10, -15);
    EXPECT_EQ(json::write(core::attach::feature_of(opened, "sketch-2")->params.at("placement")),
              R"({"anchor":{"at":[0,0],"entity":"circle-1","kind":"centre"},"face":{"plane":"top"},)"
              R"("mirrored":true,"position":[10,-5],"rotation":2})");
    EXPECT_EQ(bench.give(commands::make("place_copy", R"({"feature":"sketch-1","rotation":1})")), "This sketch was not placed as a copy");
}

// R-SKT-039 TC-4
TEST(sketch_copy, keeps_parameter_names_and_locks_projected_lines) {
    core::Session session;
    run(session, commands::part("Box"));
    run(session, commands::extrude("part-1", 40, 20, 10));
    run(session, add("hole_d", "3", "length"));
    run(session, add_sketch("part-1", R"({"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}})",
                            holes()));
    run(session, commands::make("add_rule", R"({"feature":"sketch-1","type":"diameter","items":[{"entity":"circle-1"}],"value":"hole_d"})"));
    run(session, commands::make("project_edges", R"({"feature":"sketch-1","edges":[{"feature":"extrude-1","path":)"
                                                 R"("extrude-1/line-1/side+extrude-1/region(line-1,line-2,line-3,line-4)/end"}]})"));
    const auto source = drawing(*session.document().snapshot(), "sketch-1");
    std::string projected, sized;
    for (const auto &entity : source.entities)
        if (entity.source)
            projected = entity.id;
    for (const auto &rule : source.constraints)
        if (rule.type == "diameter")
            sized = rule.id;
    ASSERT_FALSE(projected.empty());
    ASSERT_FALSE(sized.empty());
    ASSERT_EQ(refusal(session, copy("sketch-1", R"(,"position":[50,0],"rotation":1)")), "");
    const auto made = drawing(*session.document().snapshot(), "sketch-2");
    const auto *line = made.find(projected);
    ASSERT_NE(line, nullptr);
    EXPECT_FALSE(line->reference);
    EXPECT_FALSE(line->source.has_value());
    bool locked = false;
    for (const auto &rule : made.constraints)
        locked = locked || (rule.type == "lock" && !rule.refs.empty() && rule.refs[0].entity == projected);
    EXPECT_TRUE(locked) << "an ordinary line, locked in its place";
    const auto &formulas = feature(session.document(), "sketch-2")->formulas;
    ASSERT_TRUE(formulas.contains(sized));
    EXPECT_EQ(json::write(formulas.at(sized)), json::write(feature(session.document(), "sketch-1")->formulas.at(sized)));
    run(session, edit(id_of(session.document(), "hole_d"), "4"));
    EXPECT_NEAR(drawing(*session.document().snapshot(), "sketch-2").find("circle-1")->numbers[2], 2, 1e-9) << "the name still drives it";
}

// A copy needs a sketch and a point of it; nothing is made when it is refused.
TEST(sketch_copy, a_copy_needs_a_sketch_and_a_point_of_it) {
    Bench bench;
    EXPECT_NE(bench.give(copy("sketch-9", "")), "");
    EXPECT_EQ(bench.give(copy("sketch-1", R"(,"anchor":{"kind":"point","entity":"line-7"})")), "`args.anchor` names no point of the sketch: line-7");
    EXPECT_EQ(bench.view().member("sketches")->as<json::Array>()->size(), 1U);
}

// R-SKT-038 C2, C4, C5 without the screen.
TEST(sketch_copy, the_panel_view_counts_uses_and_gives_tags_and_keys) {
    Bench bench;
    ASSERT_EQ(bench.give(copy("sketch-1", "")), "");
    ASSERT_EQ(bench.give(commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["circle-1"],"distance":2})")), "");
    ASSERT_EQ(bench.give(commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["circle-2"],"distance":3})")), "");
    ASSERT_EQ(bench.give(commands::make("tag_sketch", R"({"feature":"sketch-2","tags":[" openings","openings","","case "]})")), "");
    auto seen = bench.view();
    const auto list = *seen.member("sketches")->as<json::Array>();
    ASSERT_EQ(list.size(), 2U);
    EXPECT_EQ(*list[0].member("uses")->as<double>(), 2) << "two features built from it; the copy is no use";
    EXPECT_EQ(*list[1].member("uses")->as<double>(), 0);
    EXPECT_EQ(json::write(*list[1].member("tags")), R"(["openings","case"])");
    EXPECT_EQ(json::write(*list[0].member("tags")), "[]");
    EXPECT_EQ(*list[1].member("partName")->as<std::string>(), "Plate");
    const auto key_one = key_of(seen, 0), key_two = key_of(seen, 1);
    ASSERT_EQ(bench.give(commands::make("add_rule", R"({"feature":"sketch-2","type":"diameter","items":[{"entity":"circle-1"}],"value":5})")), "");
    seen = bench.view();
    EXPECT_EQ(key_of(seen, 0), key_one);
    EXPECT_NE(key_of(seen, 1), key_two);
    ASSERT_EQ(bench.give(commands::make("tag_sketch", R"({"feature":"sketch-2","tags":[]})")), "");
    EXPECT_EQ(bench.feature_of("sketch-2").params.count("tags"), 0U);
}
