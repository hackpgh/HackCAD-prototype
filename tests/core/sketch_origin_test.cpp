// The origin of a sketch that the member can set: R-SKT-056 TC-1 to TC-5 without the screen.
#include "core/document.h"
#include "core/schema.h"
#include "core/sketch/sketch.h"
#include "core/sketch/solver.h"
#include "hackcad/hc_api.h"

#include <array>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "sketch_fixtures.h"
#include "temporary.h"

using namespace fixtures;
using sketch::Constraint;

namespace {

const std::string TOP = R"({"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}})";

// A document with a sketch `sketch-1`, worked on as the shell does.
struct Bench {
    std::unique_ptr<hc_context, decltype(&hc_destroy)> context{hc_create(), &hc_destroy};

    // On a plane; with `box` also a box of 40 x 20 x 10 mm in the project.
    explicit Bench(const Sketch &drawn, const std::string &attachment = {}, bool box = false) {
        EXPECT_EQ(run(commands::part("Plate")), "");
        if (box)
            EXPECT_EQ(run(commands::extrude("part-1", 40, 20, 10)), "");
        const json::Value written{sketch::to_json(drawn)};
        EXPECT_EQ(run(commands::make("add_sketch", R"({"part":"part-1","entities":)" + json::write(*written.member("entities")) + R"(,"constraints":)" +
                                                       json::write(*written.member("constraints")) + (attachment.empty() ? "" : R"(,"attachment":)" + attachment) + "}")),
                  "");
    }
    std::string run(const std::string &command) { return hc_execute(context.get(), command.c_str(), nullptr) == HC_OK ? "" : hc_last_error(); }
    std::string send(const std::string &type, const std::string &more = {}) {
        return run(commands::make(type, R"({"feature":"sketch-1")" + (more.empty() ? "" : "," + more) + "}"));
    }
    json::Value read(const std::string &view, const std::string &args) {
        const char *text = nullptr;
        EXPECT_EQ(hc_query(context.get(), view.c_str(), args.c_str(), &text), HC_OK) << hc_last_error();
        auto value = json::parse(text).value();
        EXPECT_EQ(schema::check(value, *schema::definition("view:" + view)).value_or(""), "");
        return value;
    }
    json::Value view() { return read("sketch", R"({"sketch":"sketch-1"})"); }
    Sketch sketch() { return std::get<Sketch>(sketch::from_json(*view().as<json::Object>())); }
    // Where the sketch lies: its plane's 0,0 in the project.
    std::vector<double> at() {
        std::vector<double> all;
        const auto shown = view();
        for (const auto &one : *shown.member("place")->member("origin")->as<json::Array>())
            all.push_back(*one.as<double>());
        return all;
    }
    json::Value offer(const std::string &items, const std::string &at) {
        return read("sketch_dimension", R"({"feature":"sketch-1","origin":true,"items":)" + items + R"(,"at":)" + at + "}");
    }
    // What the row of a rule says.
    std::string says(const std::string &rule) {
        const auto rules = read("sketch_rules", R"({"sketch":"sketch-1"})");
        for (const auto &row : *rules.member("rows")->as<json::Array>())
            for (const auto &id : *row.member("rules")->as<json::Array>())
                if (*id.as<std::string>() == rule)
                    return *row.member("text")->as<std::string>();
        return "no row";
    }
    void undo() { EXPECT_EQ(hc_undo(context.get(), nullptr), HC_OK); }
    void redo() { EXPECT_EQ(hc_redo(context.get(), nullptr), HC_OK); }
};

using Origin = std::optional<std::array<double, 2>>;
const Origin NONE;
Origin place(double x, double y) { return std::array{x, y}; }

// A rectangle of 100 x 60 with its bottom left corner at 10, 5; its edges are line-1 to line-4 from the bottom, counter-clockwise.
Sketch drawn() { return rectangle(10, 5, 100, 60); }

// Everything that a sketch has but its origin, as the file has it.
std::string all_but_origin(Sketch sketch) {
    sketch.origin.reset();
    return json::write(json::Value{sketch::to_json(sketch)});
}

std::string word(const json::Value &value, const char *name) { return value.member(name) ? *value.member(name)->as<std::string>() : ""; }

} // namespace

// R-SKT-056 TC-1, R-SKT-056.C1: nothing is stored until one is set, on each plane and on a face, whose 0,0 is its middle.
TEST(sketch_origin, starts_at_the_planes_own_zero) {
    for (const auto *plane : {"", R"({"plane":"front","offset":15})", R"({"plane":"right","offset":0})"}) {
        Bench bench(drawn(), plane);
        EXPECT_FALSE(bench.view().member("origin")) << plane;
        EXPECT_EQ(bench.sketch().origin, NONE);
        EXPECT_EQ(sketch::origin_of(bench.sketch()), (std::array{0.0, 0.0}));
    }
    Bench face(drawn(), TOP, true);
    EXPECT_FALSE(face.view().member("origin"));
    const auto at = face.at();
    EXPECT_NEAR(at[0], 20, 1e-9);
    EXPECT_NEAR(at[1], 10, 1e-9);
    EXPECT_NEAR(at[2], 10, 1e-9);
}

// R-SKT-056 TC-2, R-SKT-056.C2, R-SKT-056.C3, R-SKT-056.C4: by numbers and formulas; what is no size is refused; back again.
TEST(sketch_origin, is_set_and_reset) {
    Bench bench(drawn());
    EXPECT_NE(bench.send("set_origin"), "") << "it is there already";
    EXPECT_EQ(bench.send("set_origin", R"("x":10,"y":5)"), "");
    EXPECT_EQ(bench.sketch().origin, place(10, 5));
    EXPECT_NE(bench.send("set_origin", R"("x":10,"y":5)"), "");
    EXPECT_NE(bench.send("set_origin", R"("x":3)"), "");
    EXPECT_NE(bench.send("set_origin", R"("x":"abc","y":5)"), "");
    EXPECT_EQ(bench.sketch().origin, place(10, 5));
    EXPECT_EQ(bench.run(commands::make("add_parameter", R"({"name":"width","formula":"100"})")), "");
    EXPECT_EQ(bench.send("set_origin", R"("x":"width / 2","y":-4)"), "");
    EXPECT_EQ(bench.sketch().origin, place(50, -4));
    EXPECT_EQ(bench.send("set_origin", R"("x":"depth","y":0,"create":[{"name":"depth","formula":"12"}])"), "");
    EXPECT_EQ(bench.sketch().origin, place(12, 0));
    EXPECT_EQ(bench.send("set_origin"), "");
    EXPECT_EQ(bench.sketch().origin, NONE);
}

// R-SKT-056 TC-3, R-SKT-056.C5: every change is one step back, and moves and changes nothing.
TEST(sketch_origin, changes_nothing_that_is_drawn) {
    auto sketch = drawn();
    sketch.entities.push_back(circle("circle-9", 60, 80, 7)); // free
    Bench bench(sketch);
    EXPECT_EQ(bench.send("lock_position", R"("items":[{"entity":"line-1"}])"), "");
    EXPECT_EQ(bench.send("add_rule", R"("type":"horizontal_distance","items":[{"entity":"circle-9","at":"center"}],"value":60)"), "");
    const auto before = all_but_origin(bench.sketch());
    const auto unset = bench.view();
    EXPECT_EQ(bench.send("set_origin", R"("x":10,"y":5)"), "");
    EXPECT_EQ(all_but_origin(bench.sketch()), before);
    bench.undo();
    EXPECT_EQ(json::write(bench.view()), json::write(unset));
    bench.redo();
    EXPECT_EQ(bench.sketch().origin, place(10, 5));
    // What is added or moved afterwards keeps it.
    EXPECT_EQ(bench.send("drag_sketch", R"("entity":"circle-9","at":"center","to":[60,90])"), "");
    EXPECT_EQ(bench.sketch().origin, place(10, 5));
    bench.undo();
    EXPECT_EQ(bench.send("set_origin"), "");
    EXPECT_EQ(all_but_origin(bench.sketch()), before);
    bench.undo();
    EXPECT_EQ(bench.sketch().origin, place(10, 5));
}

// R-SKT-056 TC-3, R-SKT-056.C6: a rule keeps the point that it was made to; a new one counts from the origin of now.
TEST(sketch_origin, rules_keep_the_point_they_were_made_to) {
    auto sketch = drawn();
    sketch.entities.push_back(point("point-9", 30, 0));
    Bench bench(sketch);
    const std::string end = R"([{"entity":"point-9"}])";
    const auto old = bench.offer(end, "[15,0]");
    EXPECT_EQ(word(old, "type"), "distance");
    EXPECT_EQ(word(old, "said"), "30 mm");
    EXPECT_EQ(bench.send("add_rule", R"("type":"distance","value":30,"items":)" + end), "");
    const auto first = bench.sketch().constraints.back();
    EXPECT_FALSE(first.from);
    EXPECT_EQ(bench.says(first.id), "Point 1 is 30 mm from the origin");

    EXPECT_EQ(bench.send("set_origin", R"("x":10,"y":5)"), "");
    EXPECT_EQ(bench.says(first.id), "Point 1 is 30 mm from the plane's 0,0");
    EXPECT_EQ(bench.sketch().constraints.back().value, 30);
    // The corner opposite, from the origin of now, right across.
    const std::string corner = R"([{"entity":"line-2","at":"end"}])";
    const auto now = bench.offer(corner, "[60,35]");
    EXPECT_EQ(word(now, "type"), "distance");
    EXPECT_NEAR(*json::parse(word(now, "said").substr(0, 6)).value().as<double>(), std::hypot(100, 60), 0.01);
    // Straight sideways and up, by where the pointer is.
    EXPECT_EQ(word(bench.offer(corner, "[60,90]"), "said"), "100 mm");
    EXPECT_EQ(word(bench.offer(corner, "[190,35]"), "said"), "60 mm");
    EXPECT_EQ(bench.send("add_rule", R"("type":"horizontal_distance","value":100,"items":)" + corner), "");
    const auto second = bench.sketch().constraints.back();
    EXPECT_EQ(second.from, place(10, 5));
    EXPECT_EQ(second.value, 100);
    EXPECT_EQ(bench.says(second.id), "The end of right edge is 100 mm from the origin sideways");
    // And it keeps that when the origin moves on; a changed size too.
    EXPECT_EQ(bench.send("set_origin", R"("x":-20,"y":0)"), "");
    EXPECT_EQ(bench.sketch().constraints.back().from, place(10, 5));
    EXPECT_EQ(bench.says(second.id), "The end of right edge is 100 mm from where the origin was sideways");
    EXPECT_EQ(bench.send("change_rule", R"("rule":")" + second.id + R"(","value":90)"), "");
    const auto changed = bench.sketch();
    EXPECT_EQ(changed.constraints.back().from, place(10, 5));
    EXPECT_NEAR(changed.find("line-2")->numbers[2], 100, 1e-6);
    EXPECT_NEAR(changed.find("point-9")->numbers[0], 30, 1e-6);
}

// R-SKT-056.C6: what a distance from the origin holds, to a point and to a line, when its size changes.
TEST(sketch_origin, a_distance_from_it_holds) {
    Sketch sketch;
    sketch.origin = place(10, 5);
    sketch.entities = {point("point-1", 40, 45), line("line-1", -50, 25, 90, 25)};
    Constraint straight{"c-1", "distance", {whole("point-1")}, 50.0, {}, true}, across{"c-2", "distance", {whole("line-1")}, 20.0, {}, true};
    straight.from = across.from = sketch.origin;
    sketch.constraints = {straight, across};
    EXPECT_FALSE(sketch::problem(sketch));
    sketch.constraints[0].value = 25;
    sketch.constraints[1].value = 30;
    const auto solved = sketch::solve(sketch);
    ASSERT_EQ(solved.status, sketch::Status::solved) << solved.reason;
    const auto &p = solved.sketch.find("point-1")->numbers, &l = solved.sketch.find("line-1")->numbers;
    EXPECT_NEAR(std::hypot(p[0] - 10, p[1] - 5), 25, 1e-6);
    EXPECT_NEAR(std::abs((l[2] - l[0]) * (5 - l[1]) - (l[3] - l[1]) * (10 - l[0])) / std::hypot(l[2] - l[0], l[3] - l[1]), 30, 1e-6);
    // On the origin itself.
    sketch.constraints[0].value = sketch.constraints[1].value = 0;
    const auto on = sketch::solve(sketch);
    ASSERT_EQ(on.status, sketch::Status::solved) << on.reason;
    EXPECT_NEAR(on.sketch.find("point-1")->numbers[0], 10, 1e-6);
    EXPECT_NEAR(on.sketch.find("point-1")->numbers[1], 5, 1e-6);
    // Only a rule that counts from somewhere has such a place.
    sketch.constraints = {{"c-1", "length", {whole("line-1")}, 140.0, {}, true}};
    sketch.constraints[0].from = place(1, 2);
    EXPECT_TRUE(sketch::problem(sketch));
}

// R-SKT-056.C6: the picks of the Dimension tool beside the origin.
TEST(sketch_origin, what_can_be_measured_from_it) {
    auto sketch = drawn();
    sketch.entities.push_back(circle("circle-9", 60, 85, 7));
    Bench bench(sketch);
    EXPECT_EQ(bench.send("set_origin", R"("x":10,"y":85)"), "");
    EXPECT_EQ(word(bench.offer("[]", "[0,0]"), "hint"), "Click a point, a line or a circle to measure the distance from the origin");
    const auto round = bench.offer(R"([{"entity":"circle-9"}])", "[30,85]");
    EXPECT_EQ(word(round, "said"), "50 mm");
    const auto edge = bench.offer(R"([{"entity":"line-3"}])", "[30,70]");
    EXPECT_EQ(word(edge, "type"), "distance");
    EXPECT_EQ(word(edge, "said"), "20 mm");
    EXPECT_NE(word(bench.offer(R"([{"entity":"line-3"},{"entity":"line-1"}])", "[0,0]"), "hint"), "");
    EXPECT_NE(word(bench.offer(R"([{"entity":"line-4"}])", "[0,0]"), "hint"), "") << "the origin lies on it";
    // A size that is there is changed instead; one to another place is another one.
    EXPECT_EQ(bench.send("add_rule", R"("type":"distance","value":20,"items":[{"entity":"line-3"}])"), "");
    EXPECT_NE(word(bench.offer(R"([{"entity":"line-3"}])", "[30,70]"), "there"), "");
    EXPECT_EQ(bench.send("set_origin", R"("x":10,"y":95)"), "");
    EXPECT_EQ(word(bench.offer(R"([{"entity":"line-3"}])", "[30,70]"), "there"), "");
}

// R-SKT-056.C6: Lock position counts from the origin of now, and says so; it stays where it is afterwards.
TEST(sketch_origin, lock_position_counts_from_it) {
    Bench bench(drawn());
    EXPECT_EQ(bench.send("set_origin", R"("x":10,"y":5)"), "");
    EXPECT_EQ(bench.send("lock_position", R"("items":[])"), "");
    const auto rule = bench.sketch().constraints.back().id;
    EXPECT_EQ(bench.says(rule), "Position is locked to the origin");
    EXPECT_EQ(bench.send("set_origin"), "");
    EXPECT_EQ(bench.says(rule), "Position is locked to where the origin was");
    EXPECT_EQ(bench.sketch().find("line-1")->numbers[0], 10);
}

// R-SKT-056.C2: a file keeps it, and one from before it has none.
TEST(sketch_origin, is_saved_and_opened) {
    const Temporary folder;
    const auto path = folder.path("a.hcad");
    Bench bench(drawn());
    EXPECT_EQ(bench.send("set_origin", R"("x":10,"y":5)"), "");
    EXPECT_EQ(bench.send("add_rule", R"("type":"distance","value":20,"items":[{"entity":"line-3"}])"), "") << "the top edge comes nearer";
    const auto was = json::write(bench.view());
    ASSERT_EQ(hc_save(bench.context.get(), path.c_str()), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_open(bench.context.get(), path.c_str()), HC_OK) << hc_last_error();
    EXPECT_EQ(json::write(bench.view()), was);
    const auto bad = sketch::from_json(*json::parse(R"({"entities":[],"constraints":[],"origin":[1]})").value().as<json::Object>());
    EXPECT_TRUE(std::holds_alternative<std::string>(bad));
}

// R-SKT-056 TC-4: on a face it goes with the face, and stays where it is on it.
TEST(sketch_origin, stays_on_its_face_through_a_rebuild) {
    Bench bench(drawn(), TOP, true);
    EXPECT_EQ(bench.send("set_origin", R"("x":12,"y":8)"), "");
    EXPECT_EQ(bench.run(commands::make("edit_extrude", R"({"feature":"extrude-1","width":50})")), "");
    EXPECT_EQ(bench.sketch().origin, place(12, 8));
    EXPECT_NEAR(bench.at()[0], 25, 1e-9);
    const Temporary folder;
    ASSERT_EQ(hc_save(bench.context.get(), folder.path("a.hcad").c_str()), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_open(bench.context.get(), folder.path("a.hcad").c_str()), HC_OK) << hc_last_error();
    EXPECT_EQ(bench.sketch().origin, place(12, 8));
    EXPECT_EQ(bench.send("set_origin"), "");
    bench.undo();
    EXPECT_EQ(bench.sketch().origin, place(12, 8));
    bench.redo();
    EXPECT_EQ(bench.sketch().origin, NONE);
}

// Drawing on the origin holds what is drawn there: at the origin of now.
TEST(sketch_origin, drawing_finds_it) {
    Bench bench(Sketch{});
    EXPECT_EQ(bench.send("set_origin", R"("x":10,"y":5)"), "");
    EXPECT_EQ(bench.send("draw_shape", R"("shape":"line","points":[[10.2,5.1],[40,33]],"reach":1)"), "");
    const auto sketch = bench.sketch();
    ASSERT_EQ(sketch.constraints.size(), 1U);
    EXPECT_EQ(sketch.constraints[0].type, "lock");
    EXPECT_EQ(sketch.constraints[0].locked, (std::vector<double>{10, 5}));
    EXPECT_EQ(bench.says(sketch.constraints[0].id), "The start of Line 1 is locked to the origin");
    EXPECT_EQ(sketch.origin, place(10, 5));
}
