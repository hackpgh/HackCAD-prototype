// A sketch on a face that is moved or taken away by a step before the one it names: R-SKT-006 TC-8, R-SKT-026 TC-9 and
// R-SKT-041 TC-8 (#428). The step that the face is named after, extrude-1, never changes itself here.
#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/bodies.h"
#include "core/files.h"
#include "core/model.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <cstddef>
#include <memory>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "sketch_fixtures.h"

using namespace core;
using fixtures::rule;
using fixtures::start;
using fixtures::whole;
using sketch::Sketch;

namespace {

const std::string SIDE = R"({"face":{"feature":"extrude-1","path":"extrude-1/line-2/side"}})"; // at x = 100, looking along x
const std::string TOP = R"({"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}})";

// A rectangle from (x, y) whose width is c-10 and whose height is c-11.
Sketch rectangle(double x, double y, double width, double height) {
    auto drawn = fixtures::rectangle(x, y, width, height);
    fixtures::hold(drawn, start("line-1")); // c-9
    rule(drawn, "length", {whole("line-1")}, width);
    rule(drawn, "length", {whole("line-2")}, height);
    return drawn;
}

// A block of 100 x 60 x 10 mm: sketch-1 and extrude-1 of part-1.
struct Block : commands::Work {
    Block() {
        good(commands::part("Block"));
        sketch(rectangle(0, 0, 100, 60));
        extrude("sketch-1");
    }
    void sketch(const Sketch &drawn, const std::string &attachment = R"({"plane":"top"})", const std::string &part = "part-1") {
        const json::Value shapes{sketch::to_json(drawn)};
        good(commands::make("add_sketch", R"({"part":")" + part + R"(","entities":)" + json::write(*shapes.member("entities")) + R"(,"constraints":)" +
                                              json::write(*shapes.member("constraints")) + R"(,"attachment":)" + attachment + "}"));
    }
    void extrude(const std::string &from, const std::string &more = "", const std::string &part = "part-1") {
        good(commands::make("add_extrude", R"({"part":")" + part + R"(","sketch":")" + from + R"(","regions":[")" +
                                               sketch::regions(drawn(from)).list.at(0).name + R"("],"distance":10)" + more + "}"));
    }
    void size(const std::string &feature, const std::string &rule, double value) {
        good(commands::make("change_rule", R"({"feature":")" + feature + R"(","rule":")" + rule + R"(","value":)" + std::to_string(value) + "}"));
    }
    void roll_back(const std::string &at) { good(commands::make("roll_back", R"({"part":"part-1","at":")" + at + "\"}")); }
    Sketch drawn(const std::string &id) const { return std::get<Sketch>(sketch::from_json(attach::feature_of(model(), id)->params)); }
};

attach::Place place(const Model &model, const std::string &id = "sketch-2") { return attach::place_of(model, *attach::feature_of(model, id)); }

// The sketch is at a place, and what is kept about its face is what a look at the model finds, also in the model opened from a file.
void expect_found(const Model &model, const kernel::Vec3 &origin, const std::string &id = "sketch-2") {
    const auto opened = core::read(core::write(model));
    ASSERT_TRUE(std::holds_alternative<Model>(opened));
    for (const auto *one : {&model, &std::get<Model>(opened)}) {
        const auto sketch = attach::feature_of(*one, id);
        const auto there = place(*one, id);
        EXPECT_FALSE(there.lost);
        EXPECT_FALSE(sketch->params.contains("lastPlane"));
        EXPECT_NEAR(there.face.plane.origin.x, origin.x, 1e-6);
        EXPECT_NEAR(there.face.plane.origin.y, origin.y, 1e-6);
        EXPECT_NEAR(there.face.plane.origin.z, origin.z, 1e-6);
        const auto &attachment = sketch->params.at("attachment");
        const auto name = attach::part_name_from(attachment.member("face"));
        const auto found = attach::find_face(attach::before_sketch(*one, *sketch), attachment);
        ASSERT_TRUE(name && name->seen && found.body && found.problem.empty());
        const auto looks = found.body->looks(kernel::Part::face, found.outcome.numbers, name->path);
        ASSERT_TRUE(looks);
        EXPECT_NEAR(name->seen->looks.centre.x, looks->looks.centre.x, 1e-6);
        EXPECT_NEAR(name->seen->looks.centre.y, looks->looks.centre.y, 1e-6);
    }
}

// The face is gone, and the sketch is where it was last.
void expect_lost(const Model &model, const kernel::Vec3 &origin, const std::string &id = "sketch-2") {
    const auto opened = core::read(core::write(model));
    ASSERT_TRUE(std::holds_alternative<Model>(opened));
    for (const auto *one : {&model, &std::get<Model>(opened)}) {
        const auto there = place(*one, id);
        EXPECT_TRUE(there.lost);
        EXPECT_NEAR(there.face.plane.origin.x, origin.x, 1e-6);
        EXPECT_NEAR(there.face.plane.origin.y, origin.y, 1e-6);
        EXPECT_NEAR(there.face.plane.origin.z, origin.z, 1e-6);
    }
}

// The lines that a sketch shows or projects are those that a new sketch on the same face gets by the same command.
void expect_as_new(Block &block, const std::string &id, const std::string &attachment, const std::string &type, const std::string &what) {
    const auto before = block.document.snapshot();
    block.sketch({}, attachment);
    const auto fresh = before->parts[0]->features.size();
    const auto made = block.model().parts[0]->features.at(fresh)->id;
    block.good(commands::make(type, R"({"feature":")" + made + "\"," + what + "}"));
    const auto is = block.drawn(id), want = block.drawn(made);
    ASSERT_EQ(is.entities.size(), want.entities.size());
    for (std::size_t i = 0; i < is.entities.size(); ++i)
        for (std::size_t n = 0; n < want.entities[i].numbers.size(); ++n)
            EXPECT_NEAR(is.entities[i].numbers.at(n), want.entities[i].numbers[n], 1e-6) << is.entities[i].id << " number " << n;
    EXPECT_TRUE(block.document.undo());
    EXPECT_TRUE(block.document.undo());
}

// So much is taken from the corners that nothing is left of the short sides, and the body cannot be made.
const auto CORNERS = R"({"feature":"sketch-1","entity":"line-1","preset":"all","value":20})";

} // namespace

// R-SKT-006 TC-8
TEST(attach_earlier, a_sketch_follows_its_face) {
    Block block;
    block.sketch({}, SIDE);
    expect_found(block.model(), {100, 30, 5});
    block.size("sketch-1", "c-10", 140);
    expect_found(block.model(), {140, 30, 5});
    EXPECT_TRUE(block.document.undo());
    expect_found(block.model(), {100, 30, 5});
    EXPECT_TRUE(block.document.redo());
    expect_found(block.model(), {140, 30, 5});

    block.roll_back("sketch-1");
    block.size("sketch-1", "c-11", 80);
    block.roll_back("end");
    expect_found(block.model(), {140, 40, 5});
}

TEST(attach_earlier, a_sketch_follows_a_step_between) {
    Block block;
    block.sketch(rectangle(0, 0, 20, 20));
    block.extrude("sketch-2", R"(,"operation":"cut")");
    block.sketch({}, TOP); // sketch-3
    const auto middle = [](double a) { return (100 * 60 * 50 - a * 20 * a / 2) / (6000 - a * 20); };
    const auto across = [](double a) { return (100 * 60 * 30 - a * 20 * 10) / (6000 - a * 20); };
    expect_found(block.model(), {middle(20), across(20), 10}, "sketch-3");
    block.size("sketch-2", "c-10", 50);
    expect_found(block.model(), {middle(50), across(50), 10}, "sketch-3");
}

// R-SKT-006 TC-8, C3
TEST(attach_earlier, a_sketch_stays_where_its_face_was) {
    Block block;
    block.good(commands::make("set_corners", CORNERS));
    block.good(commands::make("delete_feature", R"({"feature":"extrude-1"})"));
    block.extrude("sketch-1"); // extrude-2 with the round corners
    const std::string side = R"({"face":{"feature":"extrude-2","path":"extrude-2/line-2/side"}})";
    block.sketch({}, side);
    expect_found(block.model(), {100, 30, 5});
    block.size("sketch-1", "c-11", 30);
    expect_lost(block.model(), {100, 30, 5});
    EXPECT_TRUE(block.document.undo());
    expect_found(block.model(), {100, 30, 5});
    EXPECT_TRUE(block.document.redo());
    expect_lost(block.model(), {100, 30, 5});
    block.size("sketch-1", "c-11", 70);
    expect_found(block.model(), {100, 35, 5});

    // The same while the timeline is rolled back: the model before the command has no such body either.
    block.roll_back("sketch-1");
    block.size("sketch-1", "c-11", 30);
    block.roll_back("end");
    expect_lost(block.model(), {100, 35, 5});
    block.roll_back("sketch-1");
    block.size("sketch-1", "c-11", 60);
    block.roll_back("end");
    expect_found(block.model(), {100, 30, 5});
}

// R-SKT-026 TC-9: the body that is projected does not change, but the plane does.
TEST(attach_earlier, projected_edges_follow_the_plane) {
    Block block;
    block.good(commands::part("Post"));
    block.good(commands::extrude("part-2", 20, 20, 20)); // extrude-2
    block.sketch({}, SIDE);
    const std::string what =
        R"("edges":[{"feature":"extrude-2","path":"extrude-2/line-2/side+extrude-2/region(line-1,line-2,line-3,line-4)/end"}])";
    block.good(commands::make("project_edges", R"({"feature":"sketch-2",)" + what + "}"));
    expect_as_new(block, "sketch-2", SIDE, "project_edges", what);
    block.size("sketch-1", "c-11", 80);
    expect_as_new(block, "sketch-2", SIDE, "project_edges", what);
    EXPECT_TRUE(block.document.undo());
    expect_as_new(block, "sketch-2", SIDE, "project_edges", what);
    EXPECT_TRUE(block.document.redo());
    expect_as_new(block, "sketch-2", SIDE, "project_edges", what);
    block.roll_back("sketch-1");
    block.size("sketch-1", "c-11", 50);
    block.roll_back("end");
    expect_as_new(block, "sketch-2", SIDE, "project_edges", what);
}

// R-SKT-041 TC-8: both the sketch that shows another one and the one that is shown may lie on a face that a step between moves.
TEST(attach_earlier, a_shown_sketch_follows_the_plane) {
    Block block;
    block.sketch(rectangle(0, 0, 20, 20));
    block.extrude("sketch-2", R"(,"operation":"cut")");
    block.sketch(rectangle(5, 5, 10, 10));      // sketch-3, on the plane of the project
    block.sketch(rectangle(-5, -5, 10, 10), TOP); // sketch-4
    block.sketch({}, TOP);                      // sketch-5 shows sketch-3
    block.sketch({});                           // sketch-6 shows sketch-4
    const std::string still = R"("sketch":"sketch-3")", moving = R"("sketch":"sketch-4")", plane = R"({"plane":"top"})";
    block.good(commands::make("show_overlay", R"({"feature":"sketch-5",)" + still + "}"));
    block.good(commands::make("show_overlay", R"({"feature":"sketch-6",)" + moving + "}"));
    for (const double width : {50.0, 30.0}) {
        block.size("sketch-2", "c-10", width);
        expect_as_new(block, "sketch-5", TOP, "show_overlay", still);
        expect_as_new(block, "sketch-6", plane, "show_overlay", moving);
    }
}

// A chain over three parts, of which only the first changes, in both orders of the parts.
TEST(attach_earlier, a_sketch_follows_through_another_part) {
    for (const bool turned : {false, true}) {
        SCOPED_TRACE(turned);
        Block block;
        block.good(commands::part("Last")); // part-2
        block.good(commands::part("Middle"));
        const std::string middle = turned ? "part-3" : "part-2", last = turned ? "part-2" : "part-3";
        block.sketch(rectangle(-20, -5, 40, 10), SIDE, middle);
        block.extrude("sketch-2", "", middle); // extrude-2, from x = 100 to 110
        block.sketch({}, R"({"face":{"feature":"extrude-2","path":"extrude-2/region(line-1,line-2,line-3,line-4)/end"}})", last);
        expect_found(block.model(), {110, 30, 5}, "sketch-3");
        block.size("sketch-1", "c-10", 140);
        expect_found(block.model(), {150, 30, 5}, "sketch-3");
        block.size("sketch-1", "c-11", 80);
        expect_found(block.model(), {150, 40, 5}, "sketch-3");
        EXPECT_TRUE(block.document.undo());
        expect_found(block.model(), {150, 30, 5}, "sketch-3");
    }
}

// The outline of the body in the middle is projected, so it moves only after the sketches have been given their places.
TEST(attach_earlier, a_sketch_follows_through_projected_edges) {
    Block block;
    block.good(commands::part("Lid"));
    block.sketch({}, R"({"plane":"top"})", "part-2");
    std::string edges;
    for (const char *line : {"line-1", "line-2", "line-3", "line-4"})
        edges += (edges.empty() ? "" : ",") + (R"({"feature":"extrude-1","path":"extrude-1/)" + std::string(line)) +
                 R"(/side+extrude-1/region(line-1,line-2,line-3,line-4)/end"})";
    block.good(commands::make("project_edges", R"({"feature":"sketch-2","edges":[)" + edges + "]}"));
    block.extrude("sketch-2", "", "part-2"); // extrude-2
    block.sketch({}, R"({"face":{"feature":"extrude-2","path":"extrude-2/line-2/side"}})", "part-2");
    expect_found(block.model(), {100, 30, 5}, "sketch-3");
    block.size("sketch-1", "c-10", 140);
    expect_found(block.model(), {140, 30, 5}, "sketch-3");
    block.size("sketch-1", "c-11", 80);
    expect_found(block.model(), {140, 40, 5}, "sketch-3");
    EXPECT_TRUE(block.document.undo());
    expect_found(block.model(), {140, 30, 5}, "sketch-3");
}
