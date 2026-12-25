// Another sketch in the open one: shown as a reference (R-SKT-041 TC-1 to TC-6 without the screen) or copied into it (R-SKT-040 C5).
#include "core/attach/attachment.h"
#include "core/attach/copies.h"
#include "core/attach/overlay_commands.h"
#include "core/cutting/layout.h"
#include "core/cutting/profile.h"
#include "core/cutting/sources.h"
#include "core/cutting/writers.h"
#include "core/document.h"
#include "core/files.h"
#include "core/schema.h"
#include "core/session.h"
#include "core/sketch/commands.h"
#include "core/sketch/overlay.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"
#include "core/sketch/solver.h"
#include "core/sketch/views.h"

#include "hackcad/hc_api.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <numbers>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "params_fixtures.h"
#include "sketch_fixtures.h"

using namespace params_fixtures;

namespace {

using fixtures::center;
using fixtures::end;
using fixtures::start;
using fixtures::whole;

const std::string TOP = R"({"plane":"top"})";

// A rectangle with a diagonal and a point in its middle, its sizes given: lines 1 to 4, line-5 and point-1.
sketch::Sketch window(double x, double y, double w, double h) {
    auto s = fixtures::rectangle(x - w / 2, y - h / 2, w, h);
    s.entities.push_back(fixtures::line("line-5", x - w / 2, y - h / 2, x + w / 2, y + h / 2));
    s.entities.back().construction = true;
    s.entities.push_back(fixtures::point("point-1", x, y));
    fixtures::rule(s, "coincident", {start("line-5"), start("line-1")});
    fixtures::rule(s, "coincident", {end("line-5"), end("line-2")});
    fixtures::rule(s, "midpoint", {whole("point-1"), whole("line-5")});
    fixtures::rule(s, "length", {whole("line-1")}, w);
    fixtures::rule(s, "length", {whole("line-2")}, h);
    return s;
}

// The same held by the place of its middle, c-14 along x and c-15 along y.
sketch::Sketch held(double x, double y, double w, double h) {
    auto s = window(x, y, w, h);
    fixtures::rule(s, "horizontal_distance", {whole("point-1")}, x);
    fixtures::rule(s, "vertical_distance", {whole("point-1")}, y);
    return s;
}

std::string add_sketch(const std::string &attachment, const sketch::Sketch &drawn, const std::string &part = "part-1") {
    const json::Value shapes{sketch::to_json(drawn)};
    return commands::make("add_sketch", R"({"part":")" + part + R"(","entities":)" + json::write(*shapes.member("entities")) + R"(,"constraints":)" +
                                            json::write(*shapes.member("constraints")) + R"(,"attachment":)" + attachment + "}");
}

std::string rule(const std::string &feature, const std::string &type, const std::string &items) {
    return commands::make("add_rule", R"({"feature":")" + feature + R"(","type":")" + type + R"(","items":)" + items + "}");
}

std::string size(const std::string &feature, const std::string &id, double value) {
    return commands::make("change_rule", R"({"feature":")" + feature + R"(","rule":")" + id + R"(","value":)" + std::to_string(value) + "}");
}

// The least and the most of the ends of lines, x and then y.
std::array<double, 4> box(const std::vector<const sketch::Entity *> &lines) {
    std::array<double, 4> b{1e9, 1e9, -1e9, -1e9};
    for (const auto *line : lines)
        for (std::size_t i = 0; i < 4; ++i) {
            b[i % 2] = std::min(b[i % 2], line->numbers[i]);
            b[2 + i % 2] = std::max(b[2 + i % 2], line->numbers[i]);
        }
    return b;
}

void expect_box(const std::vector<const sketch::Entity *> &lines, double x, double y, double w, double h) {
    ASSERT_FALSE(lines.empty());
    const auto b = box(lines);
    EXPECT_NEAR((b[0] + b[2]) / 2, x, 1e-6);
    EXPECT_NEAR((b[1] + b[3]) / 2, y, 1e-6);
    EXPECT_NEAR(b[2] - b[0], w, 1e-6);
    EXPECT_NEAR(b[3] - b[1], h, 1e-6);
}

// Plate (part-1) with sketch-1, the case window, and sketch-2, the board outline.
struct Bench {
    core::Session session;

    explicit Bench(const sketch::Sketch &shown = held(12, 20, 50, 35), const sketch::Sketch &open = window(3, 4, 40, 30)) {
        run(session, commands::part("Plate"));
        run(session, add_sketch(TOP, shown));
        run(session, add_sketch(TOP, open));
        run(session, commands::make("rename_feature", R"({"feature":"sketch-1","name":"Case window"})"));
    }
    std::string give(const std::string &command) { return refusal(session, command); }
    std::string give(const std::string &type, const std::string &args) { return refusal(session, commands::make(type, args)); }
    sketch::Sketch sketch(const std::string &id = "sketch-2") const {
        auto read = core::sketch_commands::read(*session.document().snapshot(), id);
        if (const auto *refused = std::get_if<core::Refusal>(&read)) {
            ADD_FAILURE() << refused->reason;
            return {};
        }
        return std::get<sketch::Sketch>(read);
    }
    std::string show(const std::string &source = "sketch-1", const std::string &open = "sketch-2") {
        return give("show_overlay", R"({"feature":")" + open + R"(","sketch":")" + source + R"("})");
    }
    json::Value view(const std::string &source, const std::string &open = "sketch-2") const {
        auto seen = core::attach::read_overlay(session, json::Value{json::Object{{"feature", {open}}, {"sketch", {source}}}});
        EXPECT_EQ(schema::check(seen, *schema::definition("view:sketch_overlay")).value_or(""), "");
        return seen;
    }
};

// The ID that a shape of the other sketch has in this one.
std::string here(const sketch::Sketch &s, const std::string &entity, const std::string &overlay = "overlay-1") {
    for (const auto &one : s.entities)
        if (one.overlay && one.overlay->overlay == overlay && one.overlay->entity == entity)
            return one.id;
    ADD_FAILURE() << "not shown: " << entity;
    return "";
}

std::size_t shapes_shown(const sketch::Sketch &s) {
    return static_cast<std::size_t>(std::count_if(s.entities.begin(), s.entities.end(), [](const auto &one) { return one.overlay.has_value(); }));
}

std::vector<const sketch::Entity *> outline(const sketch::Sketch &s, bool shown) {
    std::vector<const sketch::Entity *> lines;
    for (const auto &one : s.entities)
        if (one.kind == sketch::Kind::line && one.overlay.has_value() == shown && !(shown ? one.overlay->construction : one.construction))
            lines.push_back(&one);
    return lines;
}

// A bench whose board has its middle on the middle of the window that is shown in it.
struct Centred : Bench {
    Centred() {
        EXPECT_EQ(show(), "");
        EXPECT_EQ(give(rule("sketch-2", "coincident", R"([{"entity":"point-1"},{"entity":")" + here(sketch(), "point-1") + R"("}])")), "");
    }
};

} // namespace

// R-SKT-041 TC-1
TEST(sketch_overlay, the_drawing_follows_the_sketch_it_is_lined_up_with) {
    Bench bench;
    const auto freedoms = sketch::analyse(bench.sketch()).freedoms;
    ASSERT_EQ(bench.show(), "");
    EXPECT_EQ(shapes_shown(bench.sketch()), 6U);
    const auto seen = core::attach::read_sketches(bench.session, json::Value{json::Object{}});
    EXPECT_EQ(*seen.member("sketches")->as<json::Array>()->at(0).member("uses")->as<double>(), 1) << "a sketch that is shown is used";
    EXPECT_EQ(sketch::analyse(bench.sketch()).freedoms, freedoms) << "a reference is fixed (C3)";
    ASSERT_EQ(bench.give(rule("sketch-2", "coincident", R"([{"entity":"point-1"},{"entity":")" + here(bench.sketch(), "point-1") + R"("}])")), "");
    expect_box(outline(bench.sketch(), false), 12, 20, 40, 30);
    EXPECT_EQ(sketch::analyse(bench.sketch()).freedoms, freedoms - 2);
    ASSERT_EQ(bench.give(size("sketch-1", "c-14", 15)), "");
    ASSERT_EQ(bench.give(size("sketch-1", "c-15", 22)), "");
    expect_box(outline(bench.sketch(), true), 15, 22, 50, 35);
    expect_box(outline(bench.sketch(), false), 15, 22, 40, 30);
    ASSERT_TRUE(bench.session.undo());
    ASSERT_TRUE(bench.session.undo());
    expect_box(outline(bench.sketch(), false), 12, 20, 40, 30);
}

// R-SKT-041 TC-2
TEST(sketch_overlay, is_in_no_region_and_no_export) {
    Bench bench(held(12, 20, 20, 10), window(12, 20, 60, 50));
    const auto before = sketch::regions(bench.sketch());
    ASSERT_EQ(bench.show(), "");
    const auto s = bench.sketch();
    const auto after = sketch::regions(s);
    ASSERT_EQ(before.list.size(), 1U);
    ASSERT_EQ(after.list.size(), 1U);
    EXPECT_NEAR(after.list.front().area, 3000, 1e-6);
    namespace cutting = core::cutting;
    const auto pieces = cutting::sketch_pieces(s);
    EXPECT_EQ(pieces.size(), 4U);
    const auto flat = cutting::arrange(pieces, {});
    std::vector<cutting::Operation> operations;
    for (std::size_t i = 0; i < flat.contours.size(); ++i)
        operations.push_back(cutting::proposed(flat, i));
    const auto all = cutting::make_cut_profiles({});
    const auto dxf = cutting::dxf_text(cutting::lay_out(flat, operations, cutting::check(flat, operations, 0)), *cutting::find_cut_profile(all, "plain"),
                                       cutting::DxfVersion::r2000, false);
    std::size_t lines = 0;
    for (auto i = dxf.find("\nLINE"); i != std::string::npos; i = dxf.find("\nLINE", i + 1))
        ++lines;
    EXPECT_LE(lines, 4U);
    // The style is the screen's (viewport_overlay_test); the view says what the lines are.
    const auto rules = core::views().at("sketch_rules").read(bench.session, json::Value{json::Object{{"sketch", {"sketch-2"}}}});
    std::size_t references = 0;
    for (const auto &one : *rules.member("entities")->as<json::Array>())
        if (*one.member("state")->as<std::string>() == "reference") {
            ++references;
            EXPECT_NE(one.member("name")->as<std::string>()->find("of Case window"), std::string::npos);
        }
    EXPECT_EQ(references, 6U);
}

// R-SKT-041 TC-3
TEST(sketch_overlay, lines_become_ordinary_ones_and_keep_the_rules_on_them) {
    Centred bench;
    const auto top = here(bench.sketch(), "line-3");
    const auto rules = bench.sketch().constraints.size();
    ASSERT_EQ(bench.give("copy_overlay", R"({"feature":"sketch-2","overlay":"overlay-1","entities":[")" + top + R"("]})"), "");
    auto s = bench.sketch();
    EXPECT_EQ(shapes_shown(s), 5U);
    ASSERT_NE(s.find(top), nullptr);
    EXPECT_FALSE(s.find(top)->reference || s.find(top)->construction || s.find(top)->overlay);
    EXPECT_EQ(outline(s, false).size(), 5U);
    EXPECT_EQ(s.constraints.size(), rules + 1) << "locked where it is";
    // It is a line of this sketch from now on, and is not shown again when the window moves.
    ASSERT_EQ(bench.give(size("sketch-1", "c-14", 13)), "");
    s = bench.sketch();
    EXPECT_EQ(shapes_shown(s), 5U);
    EXPECT_NEAR(s.find(top)->numbers[0], 37, 1e-6);
    ASSERT_TRUE(bench.session.undo());

    ASSERT_EQ(bench.give("copy_overlay", R"({"feature":"sketch-2","overlay":"overlay-1"})"), "");
    s = bench.sketch();
    EXPECT_TRUE(s.overlays.empty());
    EXPECT_EQ(shapes_shown(s), 0U);
    EXPECT_EQ(outline(s, false).size(), 8U);
    std::vector<const sketch::Entity *> board;
    for (const auto *id : {"line-1", "line-2", "line-3", "line-4"})
        board.push_back(s.find(id));
    expect_box(board, 12, 20, 40, 30);
    ASSERT_EQ(bench.give(size("sketch-2", "c-12", 44)), "");
    s = bench.sketch();
    board.clear();
    for (const auto *id : {"line-1", "line-2", "line-3", "line-4"})
        board.push_back(s.find(id));
    expect_box(board, 12, 20, 44, 30);
}

// R-SKT-041 TC-4
TEST(sketch_overlay, is_hidden_turned_and_removed) {
    Centred bench;
    ASSERT_EQ(bench.give("hide_overlay", R"({"feature":"sketch-2","overlay":"overlay-1","hidden":true})"), "");
    EXPECT_TRUE(sketch::is_hidden(bench.sketch(), *bench.sketch().find(here(bench.sketch(), "line-1"))));
    ASSERT_EQ(bench.give(size("sketch-1", "c-14", 15)), "");
    expect_box(outline(bench.sketch(), false), 15, 20, 40, 30);
    ASSERT_EQ(bench.give("hide_overlay", R"({"feature":"sketch-2","overlay":"overlay-1","hidden":false})"), "");
    ASSERT_EQ(bench.give("place_overlay", R"({"feature":"sketch-2","overlay":"overlay-1","rotation":1})"), "");
    expect_box(outline(bench.sketch(), true), 15, 20, 35, 50);
    expect_box(outline(bench.sketch(), false), 15, 20, 40, 30);
    ASSERT_EQ(bench.give("remove_overlay", R"({"feature":"sketch-2","overlay":"overlay-1"})"), "");
    const auto s = bench.sketch();
    EXPECT_TRUE(s.overlays.empty());
    EXPECT_EQ(s.entities.size(), 6U);
    expect_box(outline(s, false), 15, 20, 40, 30);
    EXPECT_EQ(sketch::analyse(s).freedoms, 2);
}

// R-SKT-041 TC-5: through the C interface, since a face is needed.
TEST(sketch_overlay, a_sketch_built_from_this_one_cannot_be_shown) {
    const std::unique_ptr<hc_context, decltype(&hc_destroy)> context(hc_create(), &hc_destroy);
    const auto give = [&](const std::string &command) {
        const bool done = hc_execute(context.get(), command.c_str(), nullptr) == HC_OK && hc_wait_rebuild(context.get(), 60000) == HC_OK;
        return done ? std::string() : std::string(hc_last_error());
    };
    ASSERT_EQ(give(commands::part("Plate")), "");
    ASSERT_EQ(give(add_sketch(TOP, held(0, 0, 20, 20))), "");
    ASSERT_EQ(give(commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["line-1+line-2+line-3+line-4"],"distance":5})")), "");
    ASSERT_EQ(give(add_sketch(R"({"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}})", window(0, 0, 6, 6))), "");
    ASSERT_EQ(give(commands::make("rename_feature", R"({"feature":"sketch-2","name":"Sketch B"})")), "");
    EXPECT_EQ(give(commands::make("show_overlay", R"({"feature":"sketch-1","sketch":"sketch-2"})")), "Sketch B is built from this sketch");
    EXPECT_EQ(give(commands::make("show_overlay", R"({"feature":"sketch-2","sketch":"sketch-1"})")), "") << "the other way round it lies below";
}

// R-SKT-041 C6: it lies where its sketch does, seen square to this one, and is mirrored and moved from there.
TEST(sketch_overlay, lies_where_its_sketch_does) {
    sketch::Sketch round;
    round.entities = {fixtures::circle("circle-1", 10, 5, 3), fixtures::arc("arc-1", 0, 0, 4, 0, std::numbers::pi / 2)};
    Bench bench(round);
    run(bench.session, add_sketch(R"({"plane":"top","offset":7})", window(0, 0, 10, 10)));
    run(bench.session, add_sketch(R"({"plane":"front"})", window(0, 0, 10, 10)));
    ASSERT_EQ(bench.show("sketch-1", "sketch-3"), "");
    auto s = bench.sketch("sketch-3");
    EXPECT_NEAR(s.find(here(s, "circle-1"))->numbers[0], 10, 1e-9);
    EXPECT_NEAR(s.find(here(s, "circle-1"))->numbers[1], 5, 1e-9);
    ASSERT_EQ(bench.show("sketch-1", "sketch-4"), "");
    s = bench.sketch("sketch-4");
    EXPECT_EQ(s.find(here(s, "circle-1"))->kind, sketch::Kind::line) << "seen from its edge";
    EXPECT_NEAR(std::abs(s.find(here(s, "circle-1"))->numbers[2] - s.find(here(s, "circle-1"))->numbers[0]), 6, 1e-3);
    // Mirrored about its middle, the ends of the arc change places and a rule on one of them stays on its point.
    s = bench.sketch("sketch-3");
    const auto arc = here(s, "arc-1");
    ASSERT_EQ(bench.give(rule("sketch-3", "coincident", R"([{"entity":"point-1"},{"entity":")" + arc + R"(","at":"start"}])")), "");
    ASSERT_EQ(bench.give("place_overlay", R"({"feature":"sketch-3","overlay":"overlay-1","mirrored":true,"shift":[1,2]})"), "");
    s = bench.sketch("sketch-3");
    // An arc counts with its whole circle, so the middle of -4 to 13 is 4.5: 4 is seen at 5, and 1 further.
    EXPECT_NEAR(s.find("point-1")->numbers[0], 6, 1e-6);
    EXPECT_NEAR(s.find("point-1")->numbers[1], 2, 1e-6);
    ASSERT_EQ(bench.give("place_overlay", R"({"feature":"sketch-3","overlay":"overlay-1","mirrored":false,"shift":[0,0]})"), "");
    s = bench.sketch("sketch-3");
    EXPECT_NEAR(s.find("point-1")->numbers[0], 4, 1e-6);
    EXPECT_NEAR(s.find("point-1")->numbers[1], 0, 1e-6);
}

// A plane at an angle sees a circle as an ellipse, by the lengths of its axes.
TEST(sketch_overlay, a_circle_seen_at_an_angle_is_an_ellipse) {
    sketch::Sketch round;
    round.entities = {fixtures::circle("circle-1", 10, 5, 4), fixtures::arc("arc-1", 0, 0, 4, 0, std::numbers::pi / 2)};
    const sketch::Affine half{0.5, 0, 0, 1, {0, 0}};
    const auto shown = sketch::shown(round, half, {});
    ASSERT_EQ(shown.shapes.size(), 1U + 17 + 1);
    const auto &ellipse = shown.shapes.front();
    ASSERT_EQ(ellipse.kind, sketch::Kind::ellipse);
    EXPECT_NEAR(ellipse.numbers[0], 5, 1e-9);
    EXPECT_NEAR(ellipse.numbers[4], 2, 1e-9);
    EXPECT_NEAR(std::hypot(ellipse.numbers[2] - 5, ellipse.numbers[3] - 5), std::sqrt(12), 1e-9);
    EXPECT_EQ(shown.shapes.back().kind, sketch::Kind::spline);
    EXPECT_EQ(shown.shapes.back().through.size(), 17U);
}

// What follows a sketch may be shown in the next one, and a sketch that is deleted leaves its lines.
TEST(sketch_overlay, follows_through_more_than_one_sketch_and_outlives_its_source) {
    Centred bench;
    run(bench.session, add_sketch(TOP, window(0, 0, 5, 5)));
    ASSERT_EQ(bench.show("sketch-2", "sketch-3"), "");
    EXPECT_EQ(shapes_shown(bench.sketch("sketch-3")), 6U) << "without what sketch-2 shows itself";
    ASSERT_EQ(bench.give(size("sketch-1", "c-14", 15)), "");
    expect_box(outline(bench.sketch("sketch-3"), true), 15, 20, 40, 30);
    EXPECT_EQ(bench.show("sketch-3", "sketch-1"), "Sketch 3 is built from this sketch") << "through sketch-2";
    EXPECT_EQ(bench.show("sketch-1", "sketch-1"), "This is the sketch that is open");
}

TEST(sketch_overlay, a_ring_is_refused_with_the_reason) {
    Bench bench;
    ASSERT_EQ(bench.show(), "");
    EXPECT_EQ(bench.show("sketch-2", "sketch-1"), "Sketch 2 is built from this sketch");
    EXPECT_EQ(bench.show(), "Case window is shown here already");
    const auto seen = bench.view("sketch-2", "sketch-1");
    EXPECT_EQ(*seen.member("refused")->as<std::string>(), "Sketch 2 is built from this sketch");
    EXPECT_EQ(seen.member("add")->as<json::Array>()->size(), 6U) << "without what it shows itself";
}

// R-SKT-041 TC-6
TEST(sketch_overlay, is_lost_with_its_sketch_and_saved_with_the_project) {
    Centred bench;
    const auto written = json::write(json::Value{sketch::to_json(bench.sketch())});
    const auto read = sketch::from_json(*json::parse(written)->as<json::Object>());
    ASSERT_TRUE(std::holds_alternative<sketch::Sketch>(read));
    EXPECT_EQ(json::write(json::Value{sketch::to_json(std::get<sketch::Sketch>(read))}), written);
    ASSERT_EQ(bench.give("delete_feature", R"({"feature":"sketch-1"})"), "");
    auto s = bench.sketch();
    ASSERT_EQ(s.overlays.size(), 1U);
    EXPECT_TRUE(s.overlays.front().lost);
    EXPECT_EQ(s.overlays.front().name, "Case window");
    expect_box(outline(s, true), 12, 20, 50, 35);
    EXPECT_NE(bench.give("place_overlay", R"({"feature":"sketch-2","overlay":"overlay-1","rotation":1})"), "");
    ASSERT_TRUE(bench.session.undo());
    EXPECT_FALSE(bench.sketch().overlays.front().lost);
}

// R-SKT-041 C3: nothing drags, edits or deletes a line of a reference.
TEST(sketch_overlay, its_lines_are_not_changed_here) {
    Bench bench;
    ASSERT_EQ(bench.show(), "");
    const auto line = here(bench.sketch(), "line-1");
    EXPECT_NE(bench.give("edit_sketch", R"({"feature":"sketch-2","tool":"trim","points":[[12,2.5]],"reach":0.5})"), "");
    EXPECT_NE(bench.give("set_construction", R"({"feature":"sketch-2","entities":[")" + line + R"("],"construction":false})"), "");
    EXPECT_NE(bench.give("break_link", R"({"feature":"sketch-2","entities":[")" + line + R"("]})"), "");
    EXPECT_EQ(shapes_shown(bench.sketch()), 6U);
}

// R-SKT-040 TC-1 without the screen: the geometry, constraints and dimensions as one step.
TEST(sketch_overlay, another_sketch_is_copied_in_as_one_step) {
    Bench bench;
    const auto hash = json::write(json::Value{sketch::to_json(bench.sketch())});
    ASSERT_EQ(bench.give("add_from_sketch", R"({"feature":"sketch-2","from":"sketch-1"})"), "");
    const auto s = bench.sketch();
    EXPECT_EQ(s.entities.size(), 12U);
    EXPECT_EQ(s.constraints.size(), 13U + 15U);
    EXPECT_EQ(shapes_shown(s), 0U);
    EXPECT_EQ(sketch::problem(s).value_or(""), "");
    expect_box({&s.entities[6], &s.entities[7], &s.entities[8], &s.entities[9]}, 12, 20, 50, 35);
    EXPECT_EQ(sketch::analyse(s).freedoms, 2);
    ASSERT_TRUE(bench.session.undo());
    EXPECT_EQ(json::write(json::Value{sketch::to_json(bench.sketch())}), hash);
    EXPECT_EQ(bench.give("add_from_sketch", R"({"feature":"sketch-2","from":"sketch-2"})"), "This is the sketch that is open");
    const auto seen = bench.view("sketch-1");
    EXPECT_EQ(seen.member("add")->as<json::Array>()->size(), 6U);
    EXPECT_EQ(seen.member("reference")->as<json::Array>()->size(), 6U);
    EXPECT_EQ(seen.member("refused"), nullptr);
}

// Without the screen, a reference belongs to its sketch: a copy leaves it out, and it stays when a copy is placed again.
TEST(sketch_overlay, stays_when_a_copy_is_made_or_moved) {
    Bench bench;
    ASSERT_EQ(bench.give("copy_sketch", R"({"from":"sketch-2","part":"part-1","attachment":{"plane":"top"}})"), "");
    ASSERT_EQ(bench.show("sketch-1", "sketch-3"), "");
    ASSERT_EQ(bench.give("place_copy", R"({"feature":"sketch-3","position":[5,0]})"), "");
    expect_box(outline(bench.sketch("sketch-3"), true), 12, 20, 50, 35);
    expect_box(outline(bench.sketch("sketch-3"), false), 8, 4, 40, 30);
    ASSERT_EQ(bench.give("copy_sketch", R"({"from":"sketch-3","part":"part-1","attachment":{"plane":"top"}})"), "");
    EXPECT_EQ(shapes_shown(bench.sketch("sketch-4")), 0U);
    EXPECT_TRUE(bench.sketch("sketch-4").overlays.empty());
}
