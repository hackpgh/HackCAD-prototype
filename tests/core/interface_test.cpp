// The interface sketch of a joint (R-SKT-045): one sketch where two parts meet, a shape on one of them and its cut, a clearance larger, in the
// other, without the screen.
#include "core/assembly/interfaces.h"
#include "core/attach/attachment.h"
#include "core/attach/links.h"
#include "core/bodies.h"
#include "core/eval/preview.h"
#include "core/kernel/measure.h"
#include "core/schema.h"
#include "core/session.h"
#include "core/sketch/sketch.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <numbers>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "copy_work.h"
#include "mate_work.h"
#include "sketch_fixtures.h"

namespace {

using mate_work::in_quotes;
using mate_work::shifted;

constexpr double BLOCK = 60 * 40 * 20;
/** The rule that sets how wide the trapezoid is at its top. */
const std::string TOP_WIDTH = "c-9";

/** 10 wide at the base, 16 at the top and 8 high, its middle at 0,0. */
sketch::Sketch trapezoid() {
    sketch::Sketch s;
    s.entities = {fixtures::line("line-1", -5, -4, 5, -4), fixtures::line("line-2", 5, -4, 8, 4), fixtures::line("line-3", 8, 4, -8, 4),
                  fixtures::line("line-4", -8, 4, -5, -4)};
    for (int i = 1; i <= 4; ++i)
        fixtures::rule(s, "coincident", {fixtures::end("line-" + std::to_string(i)), fixtures::start("line-" + std::to_string(i % 4 + 1))});
    fixtures::hold(s, fixtures::start("line-1"));
    fixtures::hold(s, fixtures::end("line-1"));
    fixtures::rule(s, "horizontal", {fixtures::whole("line-3")});
    fixtures::rule(s, "vertical_distance", {fixtures::start("line-1"), fixtures::end("line-3")}, 8);
    fixtures::rule(s, "length", {fixtures::whole("line-3")}, 16);
    fixtures::rule(s, "equal", {fixtures::whole("line-2"), fixtures::whole("line-4")});
    return s;
}
double area(double top) { return (10 + top) / 2 * 8; }
/** The area of the trapezoid a distance larger all round, with sharp corners. */
double grown(double top, double by) {
    const double slope = std::atan((top - 10) / 2 / 8), quarter = std::numbers::pi / 4;
    const double round = 10 + top + 2 * std::hypot((top - 10) / 2, 8), corners = 2 / std::tan(quarter + slope / 2) + 2 / std::tan(quarter - slope / 2);
    return area(top) + round * by + corners * by * by;
}

/** Two blocks of 60 x 40 x 20 mm, Back on top of Front, held by the fixed joint "Corner". */
struct Join : mate_work::Bench {
    std::string front, back, lower, upper, joint;

    explicit Join(double height = 20) {
        front = box("Front", 60, 40, 20);
        back = box("Back", 60, 40, height);
        lower = place(front);
        upper = place(back, shifted(0, 0, 20));
        joint = join("fastened", side(lower, "end"), side(upper, "start"), R"(,"name":"Corner")");
    }
    std::string text() const { return core::write(model()); }
    std::string body(const std::string &part) const {
        for (const auto &one : model().parts)
            if (one->id == part)
                return one->features.front()->id;
        return {};
    }
    std::string sketch() const {
        const auto found = assembly::sketch_of_joint(model(), joint);
        return found ? found->id : std::string();
    }
    /** The interface sketch with these lines or circles drawn in it, and held by these rules, as a member does it. */
    void draw(const sketch::Sketch &drawn) {
        act("add_interface_sketch", R"({"mate":)" + in_quotes(joint) + "}");
        const auto into = R"({"feature":)" + in_quotes(sketch());
        const auto point = [](double x, double y) { return "[" + std::to_string(x) + "," + std::to_string(y) + "]"; };
        for (const auto &one : drawn.entities) {
            const auto &n = one.numbers;
            const bool round = one.kind == sketch::Kind::circle;
            act("draw_shape", into + R"(,"automatic":false,"shape":)" + (round ? R"("circle")" : R"("line")") + R"(,"points":[)" + point(n[0], n[1]) + "," +
                                  (round ? point(n[0] + n[2], n[1]) : point(n[2], n[3])) + "]}");
        }
        const json::Value shapes{sketch::to_json(drawn)};
        for (const auto &rule : *shapes.member("constraints")->as<json::Array>()) {
            const auto *value = rule.member("type")->as<std::string>()->ends_with("lock") ? nullptr : rule.member("value");
            act("add_rule", into + R"(,"type":)" + json::write(*rule.member("type")) + R"(,"items":)" + json::write(*rule.member("refs")) +
                                (value ? R"(,"value":)" + json::write(*value) : std::string()) + "}");
        }
    }
    void build(const std::string &more = R"(,"adds":"still","depth":5,"gap":0.2)") {
        act("add_interface", R"({"sketch":)" + in_quotes(sketch()) + more + "}");
    }
    void widen(double top) {
        act("change_rule", R"({"feature":)" + in_quotes(sketch()) + R"(,"rule":)" + in_quotes(TOP_WIDTH) + R"(,"value":)" + std::to_string(top) + "}");
    }
    void edit(const std::string &more, const std::string &step = "interface-1") { act("edit_interface", R"({"feature":)" + in_quotes(step) + more + "}"); }
    double volume(const std::string &part) const {
        const auto found = core::shape(model(), body(part));
        EXPECT_TRUE(found && *found) << part << (found && !*found ? found->failure().reason : "");
        return found && *found ? kernel::volume_and_box(**found)->volume : 0;
    }
    /** Why a part cannot be built; empty when it can. */
    std::string problem(const std::string &part) const {
        const auto found = core::shape(model(), body(part));
        return found && !*found ? found->failure().reason : std::string();
    }
    std::vector<std::string> names(const std::string &part) const {
        std::vector<std::string> all;
        for (const auto &one : model().parts)
            if (one->id == part)
                for (const auto &feature : one->features)
                    all.push_back(feature->name);
        return all;
    }
    /** The smallest distance from a sloped side of the shape to the walls of the cut, as the parts stand in the assembly. */
    double flank(const std::string &shape, const std::string &cut) const {
        const auto solid_of = [&](const std::string &part) { return **core::solid(model(), body(part)); };
        const auto a = solid_of(shape), b = solid_of(cut);
        const auto stands = [&](const std::string &part) { return at(part == front ? lower : upper); };
        const auto first = kernel::placed(a->shape, stands(shape)), second = kernel::placed(b->shape, stands(cut));
        const auto faces = [](const eval::Solid &solid, const std::string &ends) {
            std::vector<std::uint32_t> found;
            for (std::size_t i = 0; i < solid.faces.size(); ++i)
                for (const auto &name : solid.faces[i])
                    if (name.starts_with("interface-") && name.ends_with(ends))
                        found.push_back(static_cast<std::uint32_t>(i + 1));
            return found;
        };
        const auto sides = faces(*a, "line-2/side"), walls = faces(*b, "wall/side");
        EXPECT_EQ(sides.size(), 1U);
        EXPECT_FALSE(walls.empty());
        double least = 1e9;
        for (const auto side : sides)
            for (const auto wall : walls)
                least = std::min(least, kernel::between({first->shape, kernel::Part::face, side}, {second->shape, kernel::Part::face, wall})->distance);
        return least;
    }
    json::Value seen() const {
        const auto args = R"({"mate":)" + in_quotes(joint) + "}";
        return look("interface", args);
    }
};

// R-SKT-045 TC-1: one trapezoid gives a dovetail on the first block and a slot that is 0.2 mm larger in the second.
TEST(interface_sketch, a_shape_and_its_cut_with_clearance) {
    Join work;
    work.draw(trapezoid());
    work.build();
    EXPECT_NEAR(work.volume(work.front), BLOCK + 520, 0.1);
    EXPECT_NEAR(work.volume(work.back), BLOCK - grown(16, 0.2) * 5.2, 0.1);
    EXPECT_NEAR(work.flank(work.front, work.back), 0.2, 1e-3);
    EXPECT_NEAR(work.origin(work.upper).z, 20, 1e-9);
}

// R-SKT-045 TC-2: a change of the drawing reaches both parts, and the two can be swapped.
TEST(interface_sketch, one_change_two_parts_and_a_swap) {
    Join work;
    work.draw(trapezoid());
    work.build();
    work.widen(18);
    EXPECT_NEAR(work.volume(work.front), BLOCK + area(18) * 5, 0.1);
    EXPECT_NEAR(work.volume(work.back), BLOCK - grown(18, 0.2) * 5.2, 0.1);
    EXPECT_NEAR(work.flank(work.front, work.back), 0.2, 1e-3);
    work.edit(R"(,"adds":"moving")", "interface-2");
    EXPECT_NEAR(work.volume(work.back), BLOCK + area(18) * 5, 0.1);
    EXPECT_NEAR(work.volume(work.front), BLOCK - grown(18, 0.2) * 5.2, 0.1);
    EXPECT_NEAR(work.flank(work.back, work.front), 0.2, 1e-3);
    work.edit(R"(,"depth":7)");
    EXPECT_NEAR(work.volume(work.back), BLOCK + area(18) * 7, 0.1);
    EXPECT_NEAR(work.volume(work.front), BLOCK - grown(18, 0.2) * 7.2, 0.1);
}

// R-SKT-045 TC-4: the step is in the history of both parts, can be switched off in one of them, and goes with the joint.
TEST(interface_sketch, stands_in_both_histories_and_goes_with_the_joint) {
    Join work;
    const auto empty = work.text();
    work.draw(trapezoid());
    work.build();
    EXPECT_EQ(work.names(work.front).back(), "Corner interface");
    EXPECT_EQ(work.names(work.back).back(), "Corner interface");
    const auto off = [&](const char *value) { work.act("suppress_steps", R"({"features":["interface-2"],"suppressed":)" + std::string(value) + "}"); };
    off("true");
    EXPECT_NEAR(work.volume(work.back), BLOCK, 1e-6);
    EXPECT_NEAR(work.volume(work.front), BLOCK + 520, 0.1);
    off("false");
    EXPECT_NEAR(work.volume(work.back), BLOCK - grown(16, 0.2) * 5.2, 0.1);
    const auto built = work.text();
    work.act("delete_mates", R"({"mates":[)" + in_quotes(work.joint) + "]}");
    EXPECT_NEAR(work.volume(work.back), BLOCK, 1e-6);
    EXPECT_NEAR(work.volume(work.front), BLOCK, 1e-6);
    EXPECT_EQ(work.sketch(), "");
    EXPECT_EQ(work.names(work.front).size(), 1U);
    EXPECT_EQ(work.names(work.back).size(), 1U);
    work.undo();
    EXPECT_EQ(work.text(), built);
    work.act("rename_feature", R"({"feature":"interface-2","name":"Slot"})");
    work.act("edit_mate", R"({"mate":)" + in_quotes(work.joint) + R"(,"name":"Edge"})");
    EXPECT_EQ(work.names(work.front).back(), "Edge interface");
    EXPECT_EQ(work.names(work.back).back(), "Slot"); // a name of the member's own stays
}

// The new sketch is empty, lies in the middle of the face where the parts meet, and a joint has one of them only.
TEST(interface_sketch, the_sketch_lies_where_the_parts_meet) {
    Join work;
    work.act("add_interface_sketch", R"({"mate":)" + in_quotes(work.joint) + "}");
    const auto view = work.seen();
    EXPECT_EQ(assembly_work::text_of(view, "sketch"), work.sketch());
    EXPECT_EQ(assembly_work::text_of(view, "name"), "Corner");
    EXPECT_EQ(assembly_work::text_of(*view.member("still"), "name"), "Front");
    EXPECT_EQ(view.member("feature"), nullptr);
    const auto lies = core::attach::resolve(work.model(), params_fixtures::feature(work.document(), work.sketch())->params.at("attachment"));
    const auto *face = std::get_if<kernel::FlatFace>(&lies);
    ASSERT_NE(face, nullptr);
    EXPECT_NEAR(face->plane.origin.x, 30, 1e-6);
    EXPECT_NEAR(face->plane.origin.y, 20, 1e-6);
    EXPECT_NEAR(face->plane.origin.z, 20, 1e-6);
    EXPECT_NEAR(face->plane.normal.z, 1, 1e-9);
    EXPECT_NE(work.refused("add_interface_sketch", R"({"mate":)" + in_quotes(work.joint) + "}").find("already has"), std::string::npos);
    EXPECT_EQ(work.refused("add_interface", R"({"sketch":)" + in_quotes(work.sketch()) + R"(,"adds":"still","depth":5})"), "Draw the shape of the join.");
}

// R-SKT-045 C4: the clearance is that of the fit, from the printer, until a number is typed; a fit that is chosen counts again.
TEST(interface_sketch, the_fit_gives_the_clearance) {
    Join work;
    work.act("set_printer", R"({"printer":{"id":"P1","name":"MK4","values":{"slip":0.3,"press":0}}})");
    work.draw(trapezoid());
    work.build(R"(,"adds":"still","depth":5)");
    EXPECT_NEAR(work.volume(work.back), BLOCK - grown(16, 0.3) * 5.3, 0.1);
    work.edit(R"(,"fit":"press")");
    EXPECT_NEAR(work.volume(work.back), BLOCK - 520, 0.1);
    work.edit(R"(,"gap":0.35)");
    EXPECT_NEAR(work.volume(work.back), BLOCK - grown(16, 0.35) * 5.35, 0.1);
    EXPECT_NEAR(work.volume(work.front), BLOCK + 520, 0.1);
    work.edit(R"(,"fit":"slip")");
    EXPECT_EQ(work.seen().member("gap"), nullptr);
    EXPECT_NEAR(work.volume(work.back), BLOCK - grown(16, 0.3) * 5.3, 0.1);
}

// R-SKT-045 C5 with a parameter: the depth can be a formula, and both parts follow it.
TEST(interface_sketch, the_depth_follows_a_parameter) {
    Join work;
    work.draw(trapezoid());
    run(work, params_fixtures::add("tongue", "4 mm"));
    work.build(R"(,"adds":"still","depth":"tongue","gap":0.2)");
    EXPECT_NEAR(work.volume(work.front), BLOCK + 416, 0.1);
    run(work, params_fixtures::edit(params_fixtures::id_of(work.document(), "tongue"), "6 mm"));
    EXPECT_NEAR(work.volume(work.front), BLOCK + 624, 0.1);
    EXPECT_NEAR(work.volume(work.back), BLOCK - grown(16, 0.2) * 6.2, 0.1);
}

// R-SKT-045 C8: a cut that goes through its part says so, also when the preview is asked for the step in the other part.
TEST(interface_sketch, a_cut_that_goes_through_is_named) {
    Join work(2);
    sketch::Sketch s;
    s.entities = {fixtures::circle("circle-1", 0, 0, 5)};
    work.draw(s);
    const auto before = work.model();
    work.build(R"(,"adds":"still","depth":3,"gap":0.2)");
    const std::string why = "The cut goes through Back, which is only 2 mm thick.";
    EXPECT_EQ(work.problem(work.back), why);
    const auto step = eval::changed_feature(before, work.model());
    EXPECT_EQ(step, "interface-2");
    for (const std::string asked : {"interface-1", "interface-2"}) {
        const auto plan = eval::preview_plan(work.model(), asked);
        ASSERT_TRUE(plan) << asked;
        const auto results = eval::evaluate(plan->plan, {eval::shared_cache()});
        const auto ghost = eval::ghost_of(*results, *plan);
        ASSERT_TRUE(ghost.failure) << asked;
        EXPECT_EQ(ghost.failure->reason, why);
    }
    work.edit(R"(,"depth":1)");
    EXPECT_EQ(work.problem(work.back), "");
}

// A shape beside the other part is no join.
TEST(interface_sketch, a_shape_beside_the_part_is_named) {
    Join work;
    sketch::Sketch s;
    s.entities = {fixtures::circle("circle-1", 200, 0, 5)};
    work.draw(s);
    work.build();
    EXPECT_EQ(work.problem(work.front), "The shape does not reach Front.");
    EXPECT_EQ(work.problem(work.back), "The shape does not reach Back.");
}

// The parts can change: taller, wider or moved in the assembly, the shape stays where they meet.
TEST(interface_sketch, the_join_follows_the_parts) {
    Join work;
    work.draw(trapezoid());
    work.build();
    run(work, commands::distance(work.body(work.front), 35));
    work.act("settle_mates", "{}"); // as the window does once the bodies are there
    EXPECT_NEAR(work.origin(work.upper).z, 35, 1e-6);
    EXPECT_NEAR(work.volume(work.front), 60 * 40 * 35 + 520, 0.1);
    EXPECT_NEAR(work.volume(work.back), BLOCK - grown(16, 0.2) * 5.2, 0.1);
    EXPECT_NEAR(work.flank(work.front, work.back), 0.2, 1e-3);
}

// A groove right across the face splits it in two; the joint keeps holding on to it and warns of nothing.
TEST(interface_sketch, a_groove_across_the_whole_face_keeps_the_joint) {
    Join work;
    work.draw(fixtures::rectangle(-30, -4, 60, 8));
    work.build(R"(,"adds":"still","depth":5,"gap":0)");
    EXPECT_NEAR(work.volume(work.back), BLOCK - 60 * 8 * 5, 0.01);
    EXPECT_EQ(work.shown(work.joint).member("problem"), nullptr) << json::write(work.shown(work.joint));
    run(work, commands::distance(work.body(work.front), 25));
    work.act("settle_mates", "{}"); // as the window does once the bodies are there
    EXPECT_NEAR(work.origin(work.upper).z, 25, 1e-6);
    EXPECT_EQ(work.shown(work.joint).member("problem"), nullptr) << json::write(work.shown(work.joint));
    EXPECT_NEAR(work.volume(work.front), 60 * 40 * 25 + 60 * 8 * 5, 0.01);
}

// A turned joint: the moving part stands on its side and the shape goes into the right face of it.
TEST(interface_sketch, works_for_a_turned_part) {
    mate_work::Bench bench;
    const auto front = bench.box("Front", 60, 40, 20), back = bench.box("Back", 60, 40, 20);
    const auto a = bench.place(front), b = bench.place(back, shifted(200, 10, -20));
    for (const char *reverse : {"false", "true"}) {
        const auto joint = bench.join("fastened", bench.side(a, "line-2"), bench.side(b, "end"), R"(,"align":true,"reverse":)" + std::string(reverse));
        const auto why = bench.refused("add_interface_sketch", R"({"mate":)" + in_quotes(joint) + "}");
        ASSERT_EQ(why, "") << reverse;
        const auto sketch = assembly::sketch_of_joint(bench.model(), joint)->id;
        bench.act("draw_shape", R"({"feature":)" + in_quotes(sketch) + R"(,"shape":"circle","points":[[0,0],[4,0]],"automatic":false})");
        bench.act("add_interface", R"({"sketch":)" + in_quotes(sketch) + R"(,"adds":"moving","depth":5,"gap":0})");
        const auto volume = [&](const std::string &part) {
            for (const auto &one : bench.model().parts)
                if (one->id == part) {
                    const auto found = core::shape(bench.model(), one->features.front()->id);
                    EXPECT_TRUE(*found) << part << (*found ? "" : found->failure().reason);
                    return *found ? kernel::volume_and_box(**found)->volume : 0.0;
                }
            return 0.0;
        };
        EXPECT_NEAR(volume(back), BLOCK + std::numbers::pi * 80, 0.1);
        EXPECT_NEAR(volume(front), BLOCK - std::numbers::pi * 80, 0.1);
        bench.act("delete_mates", R"({"mates":[)" + in_quotes(joint) + "]}");
    }
    // The two faces look the same way: one block is inside the other.
    const auto inside = bench.join("fastened", bench.side(a, "end"), bench.side(b, "end"), R"(,"offset":)" + shifted(0, 0, 0));
    EXPECT_EQ(bench.refused("add_interface_sketch", R"({"mate":)" + in_quotes(inside) + "}"),
              "An interface sketch needs a joint between two flat faces that lie against each other.");
}

// A joint that holds the parts as a whole is held by the faces that touch from then on, and nothing moves.
TEST(interface_sketch, a_joint_of_whole_parts_gets_its_faces) {
    mate_work::Bench bench;
    const auto front = bench.box("Front", 60, 40, 20), back = bench.box("Back", 60, 40, 20);
    const auto a = bench.place(front), b = bench.place(back, shifted(10, 5, 20));
    const auto joint = bench.join("fastened", mate_work::Bench::whole(a), mate_work::Bench::whole(b));
    bench.act("add_interface_sketch", R"({"mate":)" + in_quotes(joint) + "}");
    EXPECT_EQ(bench.mate(joint).still.on, "face");
    EXPECT_EQ(bench.mate(joint).moving.on, "face");
    EXPECT_NEAR(bench.origin(b).x, 10, 1e-6);
    EXPECT_NEAR(bench.origin(b).z, 20, 1e-6);
    // Two parts that stand apart meet nowhere.
    const auto c = bench.place(back, shifted(200, 0, 0));
    const auto apart = bench.join("fastened", mate_work::Bench::whole(a), mate_work::Bench::whole(c));
    EXPECT_EQ(bench.refused("add_interface_sketch", R"({"mate":)" + in_quotes(apart) + "}"),
              "An interface sketch needs a joint between two flat faces that lie against each other.");
    // Two copies of one part would both get the shape.
    const auto d = bench.place(front, shifted(0, 0, -20));
    const auto same = bench.join("fastened", bench.side(a, "start"), bench.side(d, "end"));
    EXPECT_NE(bench.refused("add_interface_sketch", R"({"mate":)" + in_quotes(same) + "}").find("copies of the same part"), std::string::npos);
}

// Deleting: of one of the two steps, of the sketch, of a part or an instance; nothing is left over, and undo brings all back.
TEST(interface_sketch, nothing_is_left_over_when_a_piece_of_it_goes) {
    const auto left = [](const core::Model &model) {
        int steps = 0;
        for (const auto &part : model.parts)
            for (const auto &feature : part->features)
                steps += feature->type == "interface";
        return steps;
    };
    const auto check = [&](const std::string &type, auto args, int steps, bool drawn) {
        Join work;
        work.draw(trapezoid());
        work.build();
        const auto built = work.text();
        work.act(type, args(work));
        EXPECT_EQ(left(work.model()), steps) << type << args(work);
        EXPECT_EQ(!work.sketch().empty(), drawn) << type;
        const auto after = work.text();
        const auto again = core::read(after);
        ASSERT_TRUE(std::holds_alternative<core::Model>(again));
        EXPECT_EQ(core::write(std::get<core::Model>(again)), after);
        work.undo();
        EXPECT_EQ(work.text(), built) << type;
        work.redo();
        EXPECT_EQ(work.text(), after) << type;
    };
    check("delete_feature", [](const Join &) { return std::string(R"({"feature":"interface-1"})"); }, 0, true);
    check("delete_feature", [](const Join &) { return std::string(R"({"feature":"interface-2"})"); }, 0, true);
    check("delete_feature", [](const Join &work) { return R"({"feature":)" + in_quotes(work.sketch()) + "}"; }, 0, false);
    check("delete_part", [](const Join &work) { return R"({"part":)" + in_quotes(work.back) + "}"; }, 0, true); // its place in the assembly and the joint stay as well
    check("delete_instances", [](const Join &work) { return R"({"instances":[)" + in_quotes(work.upper) + "]}"; }, 0, false);
}

// R-SKT-044 C6: the sketch of a joint goes with the joint, and those linked to it become copies of their own, back again with undo.
TEST(interface_sketch, what_is_linked_to_it_is_kept_when_the_joint_goes) {
    for (const bool is_joint : {true, false}) {
        Join work;
        work.draw(trapezoid());
        work.build();
        const auto third = work.box("Third", 60, 40, 20);
        work.act("copy_sketch", R"({"linked":true,"from":)" + in_quotes(work.sketch()) + R"(,"part":)" + in_quotes(third) + R"(,"attachment":{"plane":"top"}})");
        const auto copy = [&] { return work.model().parts.back()->features.back(); };
        ASSERT_TRUE(core::attach::link_of(*copy()));
        const auto entities = json::write(copy()->params.at("entities"));
        const auto linked = work.text();
        if (is_joint)
            work.act("delete_mates", R"({"mates":[)" + in_quotes(work.joint) + "]}");
        else
            work.act("delete_instances", R"({"instances":[)" + in_quotes(work.upper) + "]}");
        EXPECT_EQ(work.sketch(), "");
        EXPECT_FALSE(core::attach::link_of(*copy()));
        EXPECT_EQ(json::write(copy()->params.at("entities")), entities);
        work.undo();
        EXPECT_EQ(work.text(), linked);
    }
}

// A step that is not there, or is another one, is refused.
TEST(interface_sketch, only_an_interface_is_edited) {
    Join work;
    EXPECT_NE(work.refused("edit_interface", R"({"feature":"interface-1","depth":2})").find("names no feature"), std::string::npos);
    EXPECT_NE(work.refused("edit_interface", R"({"feature":"extrude-1","depth":2})").find("is not an interface"), std::string::npos);
    EXPECT_EQ(json::write(work.look("interface", R"({"feature":"extrude-1"})")), R"({"joint":null})");
}

// The joint cannot be given to other parts while it has an interface sketch.
TEST(interface_sketch, the_joint_keeps_its_parts) {
    Join work;
    work.draw(trapezoid());
    const auto why = work.refused("edit_mate", R"({"mate":)" + in_quotes(work.joint) + R"(,"still":)" + work.side(work.lower, "line-2") + "}");
    EXPECT_EQ(why, "The interface sketch of this joint belongs to Front and Back. Delete it before the joint goes to other parts or faces.");
}

// R-SKT-044 C1 through a joint: the shape in Back comes from the sketch in Front, so nothing in Front may be built from what follows in Back.
TEST(interface_sketch, a_loop_through_a_joint_is_refused) {
    Join work;
    work.draw(trapezoid());
    work.build();
    const std::string floor = "interface-2/region(line-1,line-2,line-3,line-4)/end";
    run(work, copy_work::add_sketch(work.back, R"({"face":{"feature":)" + in_quotes(work.body(work.back)) + R"(,"path":)" + in_quotes(floor) + "}}", trapezoid()));
    const auto follows = work.model().parts.back()->features.back()->id;
    const auto before = work.text();
    // Into Front before the sketch of the joint: the block of Front itself would then be built from it.
    work.act("roll_back", R"({"part":)" + in_quotes(work.front) + R"(,"at":)" + in_quotes(work.body(work.front)) + "}");
    const auto why = work.refused("copy_sketch", R"({"linked":true,"from":)" + in_quotes(follows) + R"(,"part":)" + in_quotes(work.front) + R"(,"attachment":{"plane":"top"}})");
    EXPECT_NE(why.find("loop"), std::string::npos) << why;
    work.undo();
    EXPECT_EQ(work.text(), before);
}

// Saved and opened, it is the same and goes on following.
TEST(interface_sketch, is_saved_and_opened) {
    Join work;
    work.draw(trapezoid());
    work.build(R"(,"adds":"moving","depth":"2 * 2 mm","fit":"running")");
    const auto again = core::read(work.text());
    ASSERT_TRUE(std::holds_alternative<core::Model>(again)) << std::get<core::Refusal>(again).reason;
    EXPECT_EQ(core::write(std::get<core::Model>(again)), work.text());
    core::Session opened(core::Project{std::get<core::Model>(again), nullptr});
    params_fixtures::run(opened, commands::make("change_rule", R"({"feature":)" + in_quotes(work.sketch()) + R"(,"rule":)" + in_quotes(TOP_WIDTH) + R"(,"value":12})"));
    work.widen(12);
    EXPECT_EQ(core::write(*opened.document().snapshot()), work.text());
    EXPECT_NEAR(work.volume(work.back), BLOCK + area(12) * 4, 0.1);
}

// Random changes there and back: the shape is on one part, its cut in the other, and both are there or neither.
TEST(interface_sketch, random_changes_there_and_back) {
    for (unsigned seed = 1; seed <= 3; ++seed) {
        Join work;
        work.draw(trapezoid());
        work.build();
        std::mt19937 random(seed);
        const auto below = [&](unsigned most) { return random() % most; };
        std::vector<std::string> texts{work.text()};
        for (int i = 0; i < 50; ++i) {
            const auto sketch = work.sketch();
            const auto drawn = assembly::main_of_sketch(work.model(), sketch);
            const auto step = !drawn ? std::string("interface-1") : below(2) ? drawn->id : assembly::other_steps(work.model(), drawn->id).front()->id;
            std::string command;
            switch (below(9)) {
            case 0:
                command = commands::make("edit_interface", R"({"feature":)" + in_quotes(step) + R"(,"depth":)" + std::to_string(1 + below(9)) + "}");
                break;
            case 1:
                command = commands::make("edit_interface", R"({"feature":)" + in_quotes(step) + R"(,"adds":)" + (below(2) ? "\"still\"" : "\"moving\"") + "}");
                break;
            case 2:
                command = commands::make("edit_interface", R"({"feature":)" + in_quotes(step) + R"(,"fit":)" + (below(2) ? "\"press\"" : "\"clearance\"") + "}");
                break;
            case 3:
                command = commands::make("change_rule", R"({"feature":)" + in_quotes(sketch) + R"(,"rule":)" + in_quotes(TOP_WIDTH) + R"(,"value":)" +
                                                            std::to_string(11 + below(8)) + "}");
                break;
            case 4:
                command = commands::make("suppress_steps", R"({"features":[)" + in_quotes(step) + R"(],"suppressed":)" + (below(2) ? "true" : "false") + "}");
                break;
            case 5:
                command = commands::make("delete_feature", R"({"feature":)" + in_quotes(step) + "}");
                break;
            case 6:
            case 7:
                command = commands::make("add_interface", R"({"sketch":)" + in_quotes(sketch) + R"(,"adds":"still","depth":4})");
                break;
            default:
                command = commands::make("edit_mate", R"({"mate":)" + in_quotes(work.joint) + R"(,"name":"Joint )" + std::to_string(below(5)) + "\"}");
            }
            if (refusal(work, command).empty() && work.text() != texts.back())
                texts.push_back(work.text());
            const auto main = assembly::main_of_sketch(work.model(), work.sketch());
            ASSERT_FALSE(work.sketch().empty());
            if (main) {
                ASSERT_EQ(assembly::other_steps(work.model(), main->id).size(), 1U) << command;
            }
            EXPECT_EQ(work.problem(work.front) + work.problem(work.back), "") << command;
        }
        EXPECT_GT(texts.size(), 15U);
        for (std::size_t i = texts.size() - 1; i-- > 0;) {
            for (const auto at = work.text(); work.text() == at && work.document().next_step(true);)
                work.undo();
            ASSERT_EQ(work.text(), texts[i]) << "seed " << seed;
        }
        for (std::size_t i = 1; i < texts.size(); ++i) {
            for (const auto at = work.text(); work.text() == at && work.document().next_step(false);)
                work.redo();
            ASSERT_EQ(work.text(), texts[i]);
        }
    }
}

} // namespace
