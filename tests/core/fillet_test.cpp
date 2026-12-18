// Fillets and chamfers with edge groups, and smooth corners (R-FEAT-010, R-FEAT-011, R-FEAT-012), through the commands that a
// member's clicks become.
#include "core/attach/body.h"
#include "core/eval/evaluator.h"
#include "core/eval/model_rounds.h"
#include "core/eval/plan.h"
#include "core/json.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/kernel.h"
#include "core/kernel/measure.h"
#include "core/kernel/rounds.h"
#include "core/queries.h"
#include "core/session.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "params_fixtures.h"

namespace {

const std::string TOP = "region(line-1,line-2,line-3,line-4)/end";

// The name of the edge where two faces of the block extrude-1 meet, as add_fillet takes it.
std::string edge(const std::string &a, const std::string &b) {
    const auto first = std::min(a, b), second = std::max(a, b);
    return R"({"feature":"extrude-1","path":"extrude-1/)" + first + "+extrude-1/" + second + "\"}";
}
std::string side(int line) { return "line-" + std::to_string(line) + "/side"; }

// The four vertical edges of the block, and the four edges round its top.
std::string vertical() {
    return edge(side(1), side(2)) + "," + edge(side(2), side(3)) + "," + edge(side(3), side(4)) + "," + edge(side(1), side(4));
}
std::string top_loop() { return edge(side(1), TOP) + "," + edge(side(2), TOP) + "," + edge(side(3), TOP) + "," + edge(side(4), TOP); }

std::string group(const std::string &letter, const std::string &edges, const std::string &more = "") {
    return R"({"letter":")" + letter + R"(","edges":[)" + edges + "]" + more + "}";
}

// What became of the body extrude-1 of a model.
eval::BodyReport body_of(const core::Model &model, eval::Cache &cache) {
    const auto all = *eval::evaluate(eval::plan_of(model), {.cache = cache});
    const auto *found = all.body("extrude-1");
    EXPECT_NE(found, nullptr);
    return found ? *found : eval::BodyReport{};
}

// The faces of a body whose name ends so.
std::vector<std::uint32_t> named(const eval::BodyReport &body, const std::string &ending) {
    std::vector<std::uint32_t> found;
    if (!body.solid)
        return found;
    for (std::size_t i = 0; i < body.solid->faces.size(); ++i)
        for (const auto &one : body.solid->faces[i])
            if (one.ends_with(ending))
                found.push_back(static_cast<std::uint32_t>(i + 1));
    return found;
}

// A block with its corner in the origin, given commands as a member would, and what its body comes to.
struct Work : commands::Work {
    mutable eval::Cache cache;
    mutable eval::BodyReport kept;

    Work(double width, double depth, double height) {
        good(commands::part("Box"));
        good(commands::extrude("part-1", width, depth, height));
    }
    std::string add(const std::string &type, const std::string &groups, const std::string &more) {
        return run(commands::make("add_" + type, R"({"part":"part-1","groups":[)" + groups + "]," + more + "}"));
    }
    std::string edit(const std::string &type, const std::string &settings) {
        return run(commands::make("edit_" + type, R"({"feature":")" + type + "-1\"," + settings + "}"));
    }
    const eval::BodyReport &body() const { return kept = body_of(model(), cache); }
    const eval::StepReport &last() const { return body().steps.back(); }
    const kernel::Shape &shape() const {
        const auto &made = body();
        EXPECT_TRUE(made.up_to_date) << made.failed;
        if (!made.solid)
            throw std::runtime_error("The body has no solid: " + made.failed);
        return made.solid->shape;
    }
    double volume() const { return kernel::measure(shape())->volume; }
};

constexpr double BOX = 40.0 * 30 * 20;

} // namespace

// R-FEAT-010 TC-1
TEST(fillet, groups_are_rounded_together_whatever_their_letters) {
    Work work(40, 30, 20);
    ASSERT_EQ(work.add("fillet", group("A", vertical()), R"("sizeA":3)"), "ok");
    EXPECT_NEAR(work.volume(), 23845.487, 0.01);
    EXPECT_EQ(kernel::face_count(work.shape()), 10u);

    ASSERT_EQ(work.edit("fillet", R"("groups":[)" + group("A", vertical()) + "," + group("B", top_loop()) + R"(],"sizeB":1)"), "ok");
    const double both = work.volume();
    EXPECT_LT(both, 23845.487);
    ASSERT_EQ(work.edit("fillet", R"("groups":[)" + group("B", vertical()) + "," + group("A", top_loop()) + R"(],"sizeA":1,"sizeB":3)"),
              "ok");
    EXPECT_NEAR(work.volume(), both, 1e-6);
}

// R-FEAT-010 TC-2
TEST(fillet, a_group_takes_its_radius_from_another_or_a_parameter) {
    Work work(40, 30, 20);
    work.good(commands::make("add_parameter", R"({"name":"r_top","formula":"12 mm","kind":"length"})"));
    const auto c = group("C", edge(side(1), TOP));
    ASSERT_EQ(work.add("fillet", group("A", edge(side(1), side(2))) + "," + group("B", edge(side(3), side(4)), R"(,"same":"A")") + "," + c,
                       R"("sizeA":"r_top","sizeC":4)"),
              "ok");
    EXPECT_DOUBLE_EQ(work.last().values.at("sizeA"), 12);
    work.good(commands::make("edit_parameter", R"({"parameter":"parameter-1","formula":"10 mm"})"));
    const auto values = work.last().values;
    EXPECT_DOUBLE_EQ(values.at("sizeA"), 10);
    EXPECT_DOUBLE_EQ(values.at("sizeB"), 10);
    EXPECT_DOUBLE_EQ(values.at("sizeC"), 4);

    const auto refused = work.edit("fillet", R"("groups":[)" + group("A", edge(side(1), side(2)), R"(,"same":"B")") + "," +
                                                 group("B", edge(side(3), side(4)), R"(,"same":"A")") + "," + c + "]");
    EXPECT_EQ(refused, "Group A and B take their sizes from each other.");
    // C6: an edge is in one group at most.
    EXPECT_EQ(work.edit("fillet", R"("groups":[)" + group("A", vertical()) + "," + group("B", edge(side(1), side(2))) + "]"),
              "An edge is in more than one group: extrude-1/line-1/side+extrude-1/line-2/side.");
}

// R-FEAT-010 TC-3, the plate: Inside corners takes every root of the rim and the rib and the inside corners, and nothing outside.
TEST(fillet, inside_corners_are_the_roots_of_rim_and_rib) {
    using namespace kernel;
    auto shape = combine(Boolean::cut, *box(200, 190, 22), *moved(*box(188, 178, 20), {6, 6, 10}));
    ASSERT_TRUE(shape) << shape.failure().reason;
    shape = combine(Boolean::join, *shape, *moved(*box(188, 6, 12), {6, 92, 10}));
    ASSERT_TRUE(shape);
    shape = combine(Boolean::join, *shape, *moved(*box(6, 178, 12), {97, 6, 10}));
    ASSERT_TRUE(shape);
    const auto inside = inside_edges(*shape);
    ASSERT_TRUE(inside) << inside.failure().reason;
    const auto looks = kernel::looks(*shape, Part::edge, *inside);
    ASSERT_TRUE(looks);
    double roots = 0;
    std::size_t upright = 0;
    for (const auto &one : *looks) {
        const auto &c = one.centre;
        EXPECT_TRUE(c.x > 5.9 && c.x < 194.1 && c.y > 5.9 && c.y < 184.1) << "an outside edge at " << c.x << ", " << c.y;
        if (std::abs(c.z - 10) < 1e-6)
            roots += one.size;
        else
            upright += std::abs(c.z - 16) < 1e-6 ? 1 : 0;
    }
    // Four cells inside the rim, each with four roots round it and four inside vertical corners.
    EXPECT_NEAR(roots, 2 * (188 + 178) * 2 - 4 * 2 * 6, 1e-6);
    EXPECT_EQ(upright, 16u);
    EXPECT_EQ(inside->size() - upright, 16u);
}

// R-FEAT-010 TC-3, the block: a top edge with Tangent chain takes the whole loop, without it only itself.
TEST(fillet, a_tangent_chain_follows_the_outline) {
    core::Session session;
    params_fixtures::run(session, commands::part("Box"));
    params_fixtures::run(session, commands::make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})"));
    params_fixtures::run(session, commands::make("draw_shape", R"({"feature":"sketch-1","shape":"rectangle",)"
                                                               R"("points":[[0,0],[40,30]],"values":[40,30],"automatic":false})"));
    const auto corners = [&](const std::string &how) {
        params_fixtures::run(session, commands::make("set_corners", R"({"feature":"sketch-1","entity":"line-1",)" + how + "}"));
    };
    corners(R"("preset":"each","value":5)");
    corners(R"("group":"D","value":0)"); // three round corners and a sharp one
    const auto drawn = std::get<sketch::Sketch>(sketch::from_json(session.document().snapshot()->parts[0]->features[0]->params));
    const auto regions = sketch::regions(drawn).list;
    ASSERT_EQ(regions.size(), 1u);
    params_fixtures::run(session, commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":[")" +
                                                                    regions[0].name + R"("],"distance":10})"));

    const auto model = session.document().snapshot();
    const auto body = core::attach::bodies_of(*model)("extrude-1");
    ASSERT_TRUE(body);
    std::optional<std::uint32_t> top;
    for (std::uint32_t i = 1; i <= 40 && !top; ++i)
        if (const auto name = body->name_of(kernel::Part::edge, i, "extrude-1");
            name && name->path.starts_with("extrude-1/line-1/side+") && name->path.ends_with("/end"))
            top = i;
    ASSERT_TRUE(top) << "the top edge of line-1";
    const auto pick = [&](bool chain) {
        const auto view = core::views().at("edge_pick").read(
            session, *json::parse(R"({"body":"extrude-1","edge":)" + std::to_string(*top) + R"(,"chain":)" + (chain ? "true" : "false") + "}"));
        const auto *edges = view.member("edges");
        EXPECT_TRUE(edges) << json::write(view);
        return edges ? *edges->as<json::Array>() : json::Array{};
    };
    EXPECT_EQ(pick(false).size(), 1u);
    const auto loop = pick(true);
    EXPECT_EQ(loop.size(), 7u) << "four lines and three arcs, up to the sharp corner from both sides";

    const auto edges = json::write(json::Value{loop});
    params_fixtures::run(session, commands::make("add_fillet", R"({"part":"part-1","groups":[{"letter":"A","edges":)" + edges +
                                                                   R"(}],"sizeA":1})"));
    eval::Cache cache;
    const auto before = body_of(*session.document().snapshot(), cache);
    ASSERT_TRUE(before.up_to_date) << before.failed;
    EXPECT_EQ(named(before, "/round").size(), 7u);

    // Not built (R-FEAT-010 TC-3, last part): rounding the sharp corner later renames the region (R-SKT-011 C3 names it from
    // its entities, and the new arc is one), so the extrude, and with it every edge of its top face, loses its name.
}

// R-FEAT-011 TC-1
TEST(chamfer, by_distance_two_distances_and_angle) {
    for (const auto &[more, removed] : std::vector<std::pair<std::string, double>>{
             {R"("sizeA":2)", 80}, {R"("type":"two","sizeA":2,"size2A":4)", 160}, {R"("type":"angle","sizeA":3,"angleA":30)", 103.923}}) {
        Work work(40, 30, 20);
        ASSERT_EQ(work.add("chamfer", group("A", edge(side(1), TOP)), more), "ok") << more;
        EXPECT_NEAR(BOX - work.volume(), removed, 0.01) << more;
    }
}

// R-FEAT-011 TC-3, the part of the core: the loop of the top bevelled 2 on the top and 4 on the sides; Flip side puts the 4 mm on
// the top on all four sides, so that the top is 8 mm smaller each way instead of 4 (C3, C4).
TEST(chamfer, flip_side_swaps_the_faces_on_every_edge) {
    for (const auto &[more, top] : std::vector<std::pair<std::string, double>>{{"", 36.0 * 26}, {R"(,"flip":true)", 32.0 * 22}}) {
        Work work(40, 30, 20);
        ASSERT_EQ(work.add("chamfer", group("A", top_loop(), more), R"("type":"two","sizeA":2,"size2A":4)"), "ok") << more;
        const auto faces = named(work.body(), TOP);
        ASSERT_EQ(faces.size(), 1u) << more;
        const auto size = kernel::size_of(work.shape(), kernel::Part::face, faces.front());
        ASSERT_TRUE(size);
        EXPECT_NEAR(size->area, top, 0.01) << more;
    }
}

// R-FEAT-011 TC-2: the lower edge of the label tab, bevelled by 11 mm along the tab at 45 degrees from it, makes a 45 degree slope.
TEST(chamfer, the_label_tab_slopes_at_the_angle) {
    using namespace kernel;
    // A wall 2 mm thick and 40 mm high along x, with a tab 12 mm deep and 1.2 mm thick at its top, standing out along y.
    auto shape = combine(Boolean::join, *box(60, 2, 40), *moved(*box(60, 14, 1.2), {0, 0, 38.8}));
    ASSERT_TRUE(shape) << shape.failure().reason;
    const auto inside = inside_edges(*shape);
    ASSERT_TRUE(inside);
    ASSERT_EQ(inside->size(), 1u) << "the root under the tab";
    const auto anatomy = kernel::anatomy(*shape);
    ASSERT_TRUE(anatomy);
    const auto &faces = anatomy->edges[inside->front() - 1];
    const auto looks = kernel::looks(*shape, Part::face, {faces.first, faces.second});
    ASSERT_TRUE(looks && (*looks)[0].direction);
    const auto under = (*looks)[0].direction->z < -0.5 ? faces.first : faces.second;
    const auto made = bevel_sized(*shape, {{.edge = inside->front(), .size = 11, .size2 = 0, .angle = 45, .face = under}});
    ASSERT_TRUE(made) << made.failure().reason;
    bool found = false;
    for (std::uint32_t face = 1; face <= face_count(made->shape); ++face) {
        const auto one = kernel::looks(made->shape, Part::face, {face});
        if (!one || !(*one)[0].direction || (*one)[0].form != Form::flat)
            continue;
        const auto &n = *(*one)[0].direction;
        if (std::abs(n.y) < 0.1 || std::abs(n.z) < 0.1)
            continue;
        found = true;
        EXPECT_NEAR(std::atan2(std::abs(n.y), std::abs(n.z)) * 180 / std::numbers::pi, 45, 0.01);
    }
    EXPECT_TRUE(found) << "no sloping face";
}

// R-FEAT-012 TC-1
TEST(fillet, a_smooth_blend_fills_each_corner_with_one_patch) {
    Work work(90, 60, 70);
    ASSERT_EQ(work.add("fillet", group("A", vertical()) + "," + group("B", top_loop()), R"("sizeA":8,"sizeB":12,"corners":"smooth")"),
              "ok");
    const auto &shape = work.shape();
    const auto corners = named(work.kept, "/corner");
    EXPECT_EQ(corners.size(), 4u);
    EXPECT_TRUE(kernel::measure(shape)->solids == 1);
    for (const auto face : corners) {
        const auto seam = kernel::seam_of(shape, face, 20);
        ASSERT_TRUE(seam) << seam.failure().reason;
        EXPECT_LT(seam->angle, 0.5);
        EXPECT_LT(seam->gap, 0.001);
    }

    ASSERT_EQ(work.edit("fillet", R"("corners":"standard")"), "ok");
    const auto &standard = work.body();
    if (standard.up_to_date)
        EXPECT_TRUE(kernel::measure(standard.solid->shape)->solids == 1);
    else
        EXPECT_NE(standard.steps.back().failure->part, 0u) << standard.steps.back().failure->reason;
}

// R-FEAT-012 TC-2
TEST(fillet, what_went_wrong_names_the_edge_the_radius_and_the_room) {
    Work wall(40, 3, 20);
    ASSERT_EQ(wall.add("fillet", group("A", edge(side(1), TOP)), R"("sizeA":5)"), "ok");
    const auto failed = wall.last().failure;
    ASSERT_TRUE(failed);
    EXPECT_EQ(failed->error, kernel::Error::too_large);
    EXPECT_NEAR(failed->value.value_or(0), 3, 1e-6);
    EXPECT_NE(failed->reason.find("5 mm on"), std::string::npos) << failed->reason;
    EXPECT_NE(failed->reason.find("room for 3 mm"), std::string::npos) << failed->reason;
    EXPECT_NE(failed->reason.find("Try 1.5 mm"), std::string::npos) << failed->reason;

    eval::model_rounds::set_blend([](const kernel::Shape &, const std::vector<kernel::EdgeSize> &) -> kernel::Result<kernel::Made> {
        return kernel::Failure{kernel::Error::kernel_failure, "The blend does not close."};
    });
    Work box(90, 60, 70);
    ASSERT_EQ(box.add("fillet", group("A", vertical()) + "," + group("B", top_loop()), R"("sizeA":8,"sizeB":12,"corners":"smooth")"),
              "ok");
    const auto blend = box.last().failure;
    eval::model_rounds::set_blend(nullptr);
    ASSERT_TRUE(blend);
    EXPECT_EQ(blend->error, kernel::Error::blend_failed);
    EXPECT_EQ(eval::advice(*blend), "Use standard corners.");
    ASSERT_EQ(box.edit("fillet", R"("corners":"standard")"), "ok");
    const auto &standard = box.body();
    EXPECT_TRUE(standard.up_to_date || standard.steps.back().failure->error != kernel::Error::blend_failed);
}
