// The view `face_steps`: the steps behind a face that someone clicked, newest first, followed by its sketch (R-HIST-015), and
// `step_settings`, what a step was given, for its panel when it is opened again (R-HIST-013).
#include "core/attach/body.h"
#include "core/json.h"
#include "core/history/history.h"
#include "core/schema.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "pattern_work.h"

namespace {

// Sketch 1, a 40 x 30 block Extrude 1 10 high, Fillet 1 on a vertical edge with the radius r_top, Hole 1 in the top, and Pattern 1
// with two copies of the body. The test case numbers them across the types (Fillet 2, Hole 3, Pattern 4); HackCAD per type.
struct Work : pattern_work::Work {
    Work() {
        EXPECT_EQ(parameter("r_top", "3 mm"), "ok");
        block(0, 0, 40, 30, "10");
        EXPECT_EQ(command("add_fillet", R"({"part":"part-1","groups":[{"letter":"A","edges":[{"feature":"extrude-1",)"
                                        R"("path":"extrude-1/line-1/side+extrude-1/line-2/side"}]}],"sizeA":"r_top"})"),
                  "ok");
        EXPECT_EQ(command("add_hole", R"({"part":"part-1","face":)" + face("extrude-1") +
                                          R"(,"kind":"simple","size":"custom","diameter":5,"through":true,"positions":[{"x":10,"y":10}]})"),
                  "ok");
        EXPECT_EQ(command("add_pattern", R"({"part":"part-1","body":"extrude-1","items":"body","kind":"linear","direction1":[1,0,0],)"
                                         R"("count1":2,"spacing1":100})"),
                  "ok");
    }
    // The number of the face of the body with this name; 0 when it has none.
    std::uint32_t face_named(const std::string &name) const {
        const auto body = core::attach::bodies_of(model())("extrude-1");
        const auto &faces = body->index.faces();
        for (std::size_t i = 0; i < faces.size(); ++i)
            for (const auto &one : faces[i])
                if (one == name)
                    return static_cast<std::uint32_t>(i + 1);
        ADD_FAILURE() << "no face " << name;
        return 0;
    }
    json::Value view(const std::string &name, const std::string &args) const {
        const auto read = name == "face_steps" ? &core::history::face_steps : &core::history::step_settings;
        const auto value = read(model(), *json::parse(args));
        EXPECT_EQ(schema::check(value, *schema::definition("view:" + name)).value_or(""), "") << json::write(value);
        return value;
    }
    // The names of the steps behind a face, in the order of the list.
    std::vector<std::string> steps(const std::string &face) const {
        const auto read = view("face_steps", R"({"body":"extrude-1","face":)" + std::to_string(face_named(face)) + "}");
        std::vector<std::string> names;
        if (const auto *list = read.member("steps"))
            for (const auto &step : *list->as<json::Array>())
                names.push_back(*step.member("name")->as<std::string>());
        return names;
    }
};

const std::string ROUND = "fillet-1/(extrude-1/line-1/side+extrude-1/line-2/side)/round";
const std::string TOP = "extrude-1/region(line-1,line-2,line-3,line-4)/end";

} // namespace

// R-HIST-015 TC-1: the round, the top and the round of a copy, each with the steps behind it.
TEST(face_steps, the_steps_behind_a_face) {
    const Work work;
    EXPECT_EQ(work.steps(ROUND), (std::vector<std::string>{"Fillet 1", "Extrude 1", "Sketch 1"}));
    EXPECT_EQ(work.steps(TOP), (std::vector<std::string>{"Hole 1", "Extrude 1", "Sketch 1"}));
    EXPECT_EQ(work.steps("pattern-1/2/" + ROUND), (std::vector<std::string>{"Pattern 1", "Fillet 1", "Extrude 1", "Sketch 1"}));
}

// R-HIST-015 C3, C4: each entry has the faces its step made, to light them, and the formula of its value.
TEST(face_steps, entries_light_their_faces) {
    const Work work;
    const auto read = work.view("face_steps", R"({"body":"extrude-1","face":)" + std::to_string(work.face_named(ROUND)) + "}");
    const auto &list = *read.member("steps")->as<json::Array>();
    ASSERT_EQ(list.size(), 3u);
    const auto *value = list[0].member("value");
    ASSERT_NE(value, nullptr);
    EXPECT_EQ(*value->member("formula")->as<std::string>(), "r_top");
    const auto &extruded = *list[1].member("faces")->as<json::Array>();
    std::vector<double> numbers;
    for (const auto &one : extruded)
        numbers.push_back(*one.as<double>());
    EXPECT_EQ(numbers.size(), 6u) << "the top, the bottom and four sides of the original";
    EXPECT_NE(std::find(numbers.begin(), numbers.end(), double(work.face_named("extrude-1/line-3/side"))), numbers.end());
    EXPECT_TRUE(list[2].member("faces")->as<json::Array>()->empty()) << "a sketch makes no face";
    EXPECT_TRUE(work.view("face_steps", R"({"body":"extrude-9","face":1})").member("problem"));
}

// R-HIST-013: a step's settings, as the command that added it gave them, with their formulas.
TEST(face_steps, the_settings_of_a_step) {
    const Work work;
    const auto read = work.view("step_settings", R"({"feature":"fillet-1"})");
    EXPECT_EQ(*read.member("type")->as<std::string>(), "fillet");
    EXPECT_EQ(*read.member("part")->as<std::string>(), "part-1");
    EXPECT_DOUBLE_EQ(*read.member("settings")->member("sizeA")->as<double>(), 3);
    EXPECT_EQ(*read.member("formulas")->member("sizeA")->member("formula")->as<std::string>(), "r_top");
    EXPECT_TRUE(work.view("step_settings", R"({"feature":"fillet-9"})").member("problem"));
}

// R-HIST-013: a step opened again gets what its panel shows, and nothing else; the edit commands keep what they are not given.
TEST(replace_step, the_settings_of_the_panel_and_no_others) {
    Work work;
    EXPECT_EQ(work.command("edit_extrude", R"({"feature":"extrude-1","offset":2,"taper":5})"), "ok");
    EXPECT_EQ(work.command("replace_step", R"({"feature":"extrude-1","type":"extrude","settings":{"sketch":"sketch-1",)"
                                           R"("regions":["line-1+line-2+line-3+line-4"],"distance":"r_top * 4"}})"),
              "ok");
    const auto read = work.view("step_settings", R"({"feature":"extrude-1"})");
    const auto &settings = *read.member("settings");
    EXPECT_EQ(settings.member("offset"), nullptr);
    EXPECT_EQ(settings.member("taper"), nullptr);
    EXPECT_EQ(*settings.member("distance")->as<double>(), 12.0);
    EXPECT_NE(read.member("formulas")->member("distance"), nullptr);
    EXPECT_EQ(work.model().parts[0]->features[1]->name, "Extrude 1");
}

TEST(replace_step, refused_as_its_edit_would_be) {
    Work work;
    EXPECT_NE(work.command("replace_step", R"({"feature":"extrude-1","type":"fillet","settings":{"sizeA":2}})"), "ok");
    EXPECT_NE(work.command("replace_step", R"({"feature":"extrude-1","type":"extrude","settings":{"distance":2}})"), "ok"); // no sketch
    EXPECT_NE(work.command("replace_step", R"({"feature":"sketch-1","type":"sketch","settings":{}})"), "ok");
    EXPECT_NE(work.command("replace_step", R"({"feature":"extrude-1","type":"extrude","settings":{"what":1}})"), "ok");
    EXPECT_EQ(*work.view("step_settings", R"({"feature":"extrude-1"})").member("settings")->member("distance")->as<double>(), 10.0);
}
