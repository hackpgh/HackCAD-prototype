// Projected edges: R-SKT-026 TC-1 to TC-6, R-SKT-027 TC-2 and TC-3, R-SKT-022 TC-3.
// A document has only boxes yet, so the tests with circles name the faces of shapes of the kernel themselves.
#include "core/attach/projection.h"
#include "core/attach/views.h"
#include "core/bodies.h"
#include "core/commands.h"
#include "core/document.h"
#include "core/files.h"
#include "core/sketch/commands.h"
#include "core/sketch/lock_position.h"
#include "core/sketch/regions.h"
#include "core/sketch/solver.h"
#include "core/sketch/words.h"
#include "hackcad/hc_api.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <map>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "command_work.h"
#include "sketch_fixtures.h"
#include "timing.h"

using namespace core;
using attach::Edge;
using fixtures::center;
using fixtures::rule;
using fixtures::whole;
using sketch::Kind;
using sketch::Sketch;

namespace {

const kernel::Plane TOP{{0, 0, 10}, {1, 0, 0}, {0, 0, 1}};

const auto always = [](const std::string &) { return true; };

kernel::Shape solid(const kernel::Profile &profile, double height = 10) {
    const auto made = kernel::extrude(profile, {0, 0, 1}, height);
    EXPECT_TRUE(made);
    return *made;
}

kernel::Outline round(double x, double y, double radius) { return {kernel::Circle{{x, y}, radius}}; }

// Bodies for a sketch without a document. Face n of one is called "<feature>/face-n".
struct Shelf {
    std::map<std::string, std::shared_ptr<const attach::Body>> bodies;

    void put(const std::string &feature, const kernel::Shape &shape, const std::string &part) {
        std::vector<std::string> faces;
        for (int i = 1; i <= kernel::measure(shape)->faces; ++i)
            faces.push_back(feature + "/face-" + std::to_string(i));
        bodies[feature] = attach::named(shape, part, faces);
    }
    attach::Bodies all() const {
        return [this](const std::string &feature) {
            const auto found = bodies.find(feature);
            return found == bodies.end() ? nullptr : found->second;
        };
    }
    // The edges that fall on a plane as `wanted` says.
    template <typename Wanted> std::vector<Edge> edges(const std::string &feature, const kernel::Plane &plane, const Wanted &wanted) const {
        std::vector<Edge> found;
        const auto &body = *bodies.at(feature);
        for (std::uint32_t edge = 1; edge <= body.index.anatomy().edges.size(); ++edge)
            if (!body.index.is_seam(edge) && wanted(kernel::project(body.shape(), {edge}, plane)->front(), edge))
                found.push_back(body.name_of(kernel::Part::edge, edge, feature).value());
        return found;
    }
    // The circle of a radius at a height, by its middle.
    Edge circle(const std::string &feature, double x, double y, double radius, double height = 10) const {
        const auto &body = *bodies.at(feature);
        const kernel::Plane side{{0, 0, 0}, {1, 0, 0}, {0, -1, 0}};
        const auto found = edges(feature, TOP, [&](const kernel::Shadow &is, std::uint32_t edge) {
            return is.form == kernel::Shadow::Form::circle && std::abs(is.numbers[0] - x) + std::abs(is.numbers[1] - y) + std::abs(is.numbers[2] - radius) < 1e-6 &&
                   std::abs(kernel::project(body.shape(), {edge}, side)->front().numbers[1] - height) < 1e-6;
        });
        EXPECT_EQ(found.size(), 1U);
        return found.at(0);
    }
};

// A plate with a boss of 22 and four holes of 3 on a square of 31, around (x, y).
kernel::Shape motor(double x = 0, double y = 0, double boss = 11) {
    kernel::Profile plate{{kernel::Line{{x - 21, y - 21}, {x + 21, y - 21}}, kernel::Line{{x + 21, y - 21}, {x + 21, y + 21}},
                           kernel::Line{{x + 21, y + 21}, {x - 21, y + 21}}, kernel::Line{{x - 21, y + 21}, {x - 21, y - 21}}},
                          {},
                          {}};
    for (const double dx : {-15.5, 15.5})
        for (const double dy : {-15.5, 15.5})
            plate.holes.push_back(round(x + dx, y + dy, 1.5));
    return *kernel::combine(kernel::Boolean::join, solid(plate), solid({round(x, y, boss), {}, {}}, 12));
}

Sketch projected(const Sketch &sketch, const std::vector<Edge> &edges, const Shelf &shelf, const kernel::Plane &plane = TOP) {
    auto made = attach::project(sketch, plane, edges, shelf.all());
    if (const auto *why = std::get_if<std::string>(&made)) {
        ADD_FAILURE() << *why;
        return sketch;
    }
    return std::get<attach::Projected>(made).sketch;
}

void expect_numbers(const sketch::Entity &entity, const std::vector<double> &want, double by = 1e-6) {
    ASSERT_EQ(entity.numbers.size(), want.size()) << entity.id;
    for (std::size_t i = 0; i < want.size(); ++i)
        EXPECT_NEAR(entity.numbers[i], want[i], by) << entity.id << " number " << i;
}

int count(const Sketch &sketch, Kind kind) {
    return static_cast<int>(std::count_if(sketch.entities.begin(), sketch.entities.end(), [&](const auto &entity) { return entity.kind == kind; }));
}

// A document that commands are given to as a member would.
struct Work : commands::Work {
    Sketch sketch(const std::string &id = "sketch-1") const { return std::get<Sketch>(core::sketch_commands::read(model(), id)); }
};

std::string add_sketch(const std::string &attachment, const Sketch &drawn = {}, const std::string &part = "part-1") {
    const json::Value shapes{sketch::to_json(drawn)};
    return commands::make("add_sketch", R"({"part":")" + part + R"(","entities":)" + json::write(*shapes.member("entities")) + R"(,"constraints":)" +
                                            json::write(*shapes.member("constraints")) + R"(,"attachment":)" + attachment + "}");
}

std::string top_of(const std::string &feature) { return R"({"face":{"feature":")" + feature + R"(","path":")" + feature + R"(/region(line-1,line-2,line-3,line-4)/end"}})"; }

// An edge of a box, as the two sides that meet in it.
std::string box_edge(const std::string &feature, const std::string &a, const std::string &b) {
    const auto one = feature + "/" + a, two = feature + "/" + b;
    return R"({"feature":")" + feature + R"(","path":")" + std::min(one, two) + "+" + std::max(one, two) + "\"}";
}

// The four edges around the upper side of a box.
std::string upper_edges(const std::string &feature) {
    std::string all;
    for (const char *side : {"line-1/side", "line-2/side", "line-3/side", "line-4/side"})
        all += (all.empty() ? "[" : ",") + box_edge(feature, side, "region(line-1,line-2,line-3,line-4)/end");
    return all + "]";
}

std::string project_edges(const std::string &edges, const std::string &sketch = "sketch-1") {
    return commands::make("project_edges", R"({"feature":")" + sketch + R"(","edges":)" + edges + "}");
}

std::string delete_part(const std::string &id) { return commands::make("delete_part", R"({"part":")" + id + "\"}"); }

// Width, height and lower left corner of all lines that `which` takes.
template <typename Which> std::vector<double> extent(const Sketch &sketch, const Which &which) {
    double low_x = 1e9, low_y = 1e9, high_x = -1e9, high_y = -1e9;
    for (const auto &entity : sketch.entities)
        if (entity.kind == Kind::line && which(entity))
            for (const std::size_t i : {0U, 2U}) {
                low_x = std::min(low_x, entity.numbers[i]);
                high_x = std::max(high_x, entity.numbers[i]);
                low_y = std::min(low_y, entity.numbers[i + 1]);
                high_y = std::max(high_y, entity.numbers[i + 1]);
            }
    return {high_x - low_x, high_y - low_y, low_x, low_y};
}

const auto linked = [](const sketch::Entity &entity) { return entity.source.has_value(); };
const auto ordinary = [](const sketch::Entity &entity) { return !entity.reference; };

void expect_extent(const std::vector<double> &is, double width, double height) {
    EXPECT_NEAR(is[0], width, 1e-6);
    EXPECT_NEAR(is[1], height, 1e-6);
}

std::vector<std::string> list(const Sketch &sketch) {
    std::vector<std::string> all;
    for (const auto &row : sketch::rows(sketch, sketch::Names(sketch), [](double size) { return std::to_string(std::lround(size)) + " mm"; }))
        all.push_back(row.text);
    return all;
}

} // namespace

// R-SKT-026 TC-1
TEST(projection, a_motors_boss_and_holes) {
    Shelf shelf;
    shelf.put("motor", motor(), "Motor");
    std::vector<Edge> edges{shelf.circle("motor", 0, 0, 11, 12)};
    for (const double x : {-15.5, 15.5})
        for (const double y : {-15.5, 15.5})
            edges.push_back(shelf.circle("motor", x, y, 1.5));
    const auto sketch = projected({}, edges, shelf);
    ASSERT_EQ(sketch.entities.size(), 5U);
    expect_numbers(sketch.entities[0], {0, 0, 11});
    expect_numbers(sketch.entities[1], {-15.5, -15.5, 1.5});
    expect_numbers(sketch.entities[2], {-15.5, 15.5, 1.5});
    expect_numbers(sketch.entities[3], {15.5, -15.5, 1.5});
    expect_numbers(sketch.entities[4], {15.5, 15.5, 1.5});
    const sketch::Names names(sketch);
    EXPECT_EQ(names.of("circle-1"), "Motor circle 1");
    EXPECT_EQ(names.of("circle-2"), "Motor hole 1");
    EXPECT_EQ(names.of("circle-5"), "Motor hole 4");
    for (const auto &entity : sketch.entities)
        EXPECT_TRUE(entity.reference && entity.source && !entity.construction);
}

// R-SKT-026 TC-2
TEST(projection, follows_a_rail_that_grows) {
    Work work;
    work.good(commands::part("Rail"));
    work.good(commands::extrude("part-1", 40, 20, 100));
    work.good(add_sketch(top_of("extrude-1"), fixtures::rectangle(-30, -20, 60, 40)));
    work.good(project_edges(upper_edges("extrude-1")));
    expect_extent(extent(work.sketch(), linked), 40, 20);
    // Each side of the rectangle 5 from the side of the rail beside it.
    for (const auto &drawn : {"line-1", "line-2", "line-3", "line-4"}) {
        const auto sketch = work.sketch();
        const auto &side = *sketch.find(drawn);
        const bool level = std::abs(side.numbers[1] - side.numbers[3]) < 1e-9;
        const sketch::Entity *beside = nullptr;
        double least = 1e9;
        for (const auto &entity : sketch.entities)
            if (entity.source && (std::abs(entity.numbers[1] - entity.numbers[3]) < 1e-9) == level)
                if (const double distant = std::abs(entity.numbers[level ? 1 : 0] - side.numbers[level ? 1 : 0]); distant < least) {
                    least = distant;
                    beside = &entity;
                }
        ASSERT_TRUE(beside);
        work.good(commands::make("add_rule", R"({"feature":"sketch-1","type":"distance","items":[{"entity":")" + std::string(drawn) +
                                                 R"(","at":"start"},{"entity":")" + beside->id + R"("}],"value":5})"));
    }
    expect_extent(extent(work.sketch(), ordinary), 50, 30);
    work.good(commands::make("edit_extrude", R"({"feature":"extrude-1","depth":40})"));
    expect_extent(extent(work.sketch(), linked), 40, 40);
    expect_extent(extent(work.sketch(), ordinary), 50, 50);
    EXPECT_LT(fixtures::worst_miss(work.sketch()), 1e-6);
    ASSERT_TRUE(work.document.undo());
    expect_extent(extent(work.sketch(), ordinary), 50, 30);
}

// A sketch on an origin plane may show a body that its own part gets only after the sketch.
TEST(projection, follows_a_body_made_after_the_sketch) {
    Work work;
    work.good(commands::part("Plate"));
    work.good(commands::make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})"));
    work.good(commands::extrude("part-1", 40, 20, 10));
    work.good(project_edges(upper_edges("extrude-1")));
    expect_extent(extent(work.sketch(), linked), 40, 20);
    work.good(commands::make("edit_extrude", R"({"feature":"extrude-1","depth":30})"));
    expect_extent(extent(work.sketch(), linked), 40, 30);
}

// R-SKT-026 TC-3
TEST(projection, is_fixed_and_never_free) {
    Work work;
    work.good(commands::part("Box"));
    work.good(commands::extrude("part-1", 40, 20, 10));
    work.good(add_sketch(top_of("extrude-1")));
    work.good(project_edges("[" + box_edge("extrude-1", "line-1/side", "region(line-1,line-2,line-3,line-4)/end") + "]"));
    const auto before = work.sketch();
    ASSERT_EQ(before.entities.size(), 1U);
    expect_numbers(before.entities[0], {-20, -10, 20, -10});
    EXPECT_EQ(sketch::analyse(before).freedoms, 0);
    work.run(commands::make("drag_sketch", R"({"feature":"sketch-1","entity":"line-1","at":"end","to":[30,-10]})"));
    EXPECT_EQ(work.sketch().entities[0].numbers, before.entities[0].numbers);
}

// R-SKT-026 TC-4
TEST(projection, a_projected_hole_is_a_hole) {
    Shelf shelf;
    shelf.put("motor", motor(), "Motor");
    auto sketch = projected(fixtures::rectangle(-30, -30, 60, 60), {shelf.circle("motor", 0, 0, 11, 12)}, shelf);
    EXPECT_EQ(sketch::regions(sketch).list.size(), 2U);
    sketch.entities.back().construction = true;
    EXPECT_EQ(sketch::regions(sketch).list.size(), 1U);
}

// R-SKT-026 TC-5
TEST(projection, never_twice_and_never_from_itself) {
    Work work;
    work.good(commands::part("Box"));
    work.good(commands::extrude("part-1", 40, 20, 10));
    work.good(commands::extrude("part-1", 10, 10, 30));
    work.good(add_sketch(top_of("extrude-1")));
    const auto edge = "[" + box_edge("extrude-1", "line-1/side", "region(line-1,line-2,line-3,line-4)/end") + "]";
    work.good(project_edges(edge));
    EXPECT_EQ(work.run(project_edges(edge)), "This edge is projected already");
    EXPECT_EQ(work.sketch().entities.size(), 1U);

    // No solid is made from a sketch yet, so one gets the sketch as a setting here, and another is made from that one.
    auto model = work.model();
    auto part = *model.parts[0];
    auto solid = *part.features[1];
    ASSERT_EQ(solid.id, "extrude-2");
    solid.params.insert_or_assign("profile", json::Value{json::Object{{"sketch", {std::string("sketch-1")}}}});
    part.features[1] = std::make_shared<const Feature>(solid);
    model.parts[0] = std::make_shared<const Part>(part);
    EXPECT_TRUE(attach::depends_on(model, "extrude-2", "sketch-1"));
    EXPECT_FALSE(attach::depends_on(model, "extrude-1", "sketch-1"));
    EXPECT_TRUE(attach::depends_on(model, "sketch-1", "extrude-1"));
    for (const auto &[type, command] : builtin_commands()) {
        const auto built = box_edge("extrude-2", "line-1/side", "region(line-1,line-2,line-3,line-4)/end");
        const auto args = type == "project_edges" ? R"({"feature":"sketch-1","edges":[)" + built + "]}"
                          : type == "relink_edge" ? R"({"feature":"sketch-1","entity":"line-1","edge":)" + built + "}"
                                                  : "";
        if (args.empty())
            continue;
        const auto done = command.apply(model, *json::parse(args));
        ASSERT_TRUE(std::holds_alternative<Refusal>(done)) << type;
        EXPECT_EQ(std::get<Refusal>(done).reason, "This edge is built from this sketch");
    }
}

// R-SKT-026 TC-6
TEST(projection, a_tilted_circle_is_an_ellipse) {
    Shelf shelf;
    shelf.put("disc", solid({round(3, 4, 10), {}, {}}), "Disc");
    const double turn = std::numbers::pi / 3;
    const kernel::Plane tilted{{0, 0, 0}, {1, 0, 0}, {0, -std::sin(turn), std::cos(turn)}};
    const auto sketch = projected({}, {shelf.circle("disc", 3, 4, 10)}, shelf, tilted);
    ASSERT_EQ(sketch.entities.size(), 1U);
    const auto &is = sketch.entities[0];
    ASSERT_EQ(is.kind, Kind::ellipse);
    EXPECT_NEAR(is.numbers[4], 5, 1e-9);
    EXPECT_NEAR(std::hypot(is.numbers[4], is.numbers[2] - is.numbers[0], is.numbers[3] - is.numbers[1]), 10, 1e-9);
    EXPECT_NEAR(is.numbers[0], 3, 1e-9);
    EXPECT_NEAR(is.numbers[3], is.numbers[1], 1e-9); // the long axis lies along the line that it turns about
}

// R-SKT-026 C2: what is neither a line nor a part of a circle; the forms a circle can take.
TEST(projection, other_forms) {
    Shelf shelf;
    shelf.put("disc", solid({round(0, 0, 10), {}, {}}), "Disc");
    const kernel::Plane side{{0, 0, 0}, {1, 0, 0}, {0, -1, 0}};
    const auto flat = projected({}, {shelf.circle("disc", 0, 0, 10)}, shelf, side);
    ASSERT_EQ(flat.entities[0].kind, Kind::line); // a circle from the side
    EXPECT_NEAR(std::abs(flat.entities[0].numbers[0] - flat.entities[0].numbers[2]), 20, 1e-6);

    // A bar through a pipe meets it in curves that are in no plane.
    const auto bar = kernel::extrude({round(0, 5, 3), {}, side}, {0, -1, 0}, 30);
    ASSERT_TRUE(bar);
    shelf.put("pipe", *kernel::combine(kernel::Boolean::join, solid({round(0, 0, 10), {}, {}}), *bar), "Pipe");
    const auto curves = shelf.edges("pipe", TOP, [](const kernel::Shadow &is, std::uint32_t) { return is.form == kernel::Shadow::Form::curve; });
    ASSERT_FALSE(curves.empty());
    const auto with_curve = projected({}, {curves[0]}, shelf);
    {
        EXPECT_EQ(count(with_curve, Kind::spline), 1);
        const auto &spline = with_curve.entities.back();
        EXPECT_EQ(sketch::Names(with_curve).of(spline.id), "projected edge of Pipe");
        for (const auto &entity : with_curve.entities)
            EXPECT_TRUE(entity.reference);
        EXPECT_EQ(sketch::analyse(with_curve).freedoms, 0);
        // Breaking the link holds it by its points.
        const auto free = std::get<Sketch>(attach::break_link(with_curve, {spline.through[1]}));
        EXPECT_EQ(sketch::analyse(free).state, sketch::State::defined);
        EXPECT_TRUE(std::none_of(free.entities.begin(), free.entities.end(), [](const auto &entity) { return entity.reference || entity.source; }));
    }
    EXPECT_FALSE(shelf.edges("pipe", side, [](const kernel::Shadow &is, std::uint32_t) { return is.form == kernel::Shadow::Form::circle; }).empty());
}

// R-SKT-026 C1: an edge along the normal is a point; all edges of a face come at once, each place once.
TEST(projection, points_and_whole_faces) {
    Work work;
    work.good(commands::part("Box"));
    work.good(commands::extrude("part-1", 40, 20, 10));
    work.good(add_sketch(top_of("extrude-1")));
    work.good(project_edges("[" + box_edge("extrude-1", "line-1/side", "line-2/side") + "]"));
    ASSERT_EQ(work.sketch().entities.size(), 1U);
    expect_numbers(work.sketch().entities[0], {20, -10});
    EXPECT_EQ(sketch::Names(work.sketch()).of("point-1"), "projected point of Box");

    // Side 1 stands upright: two edges fall on one line, and two are its ends.
    const std::string side = "[" + box_edge("extrude-1", "line-1/side", "region(line-1,line-2,line-3,line-4)/start") + "," + box_edge("extrude-1", "line-1/side", "line-2/side") + "," +
                             box_edge("extrude-1", "line-1/side", "region(line-1,line-2,line-3,line-4)/end") + "," + box_edge("extrude-1", "line-4/side", "line-1/side") + "]";
    work.good(project_edges(side));
    EXPECT_EQ(count(work.sketch(), Kind::line), 1);
    EXPECT_EQ(count(work.sketch(), Kind::point), 1);
    EXPECT_EQ(work.run(project_edges(side)), "These edges are projected already");
    EXPECT_EQ(work.run(project_edges(R"([{"feature":"extrude-9","path":"x"}])")), "This edge is not there any longer");
    EXPECT_EQ(work.run(project_edges("[]")), "Pick an edge or a face to project");
}

// R-SKT-026 C1: from a body of another part, and what the view says before anything is made.
TEST(projection, another_part_and_the_view) {
    const std::unique_ptr<hc_context, decltype(&hc_destroy)> context(hc_create(), &hc_destroy);
    ASSERT_EQ(hc_new(context.get()), HC_OK);
    const auto run = [&](const std::string &command) { EXPECT_EQ(hc_execute(context.get(), command.c_str(), nullptr), HC_OK) << hc_last_error(); };
    const auto view = [&](const std::string &name, const std::string &args) {
        const char *text = nullptr;
        EXPECT_EQ(hc_query(context.get(), name.c_str(), args.c_str(), &text), HC_OK) << hc_last_error();
        return json::parse(text ? text : "{}").value();
    };
    run(commands::part("Plate"));
    run(commands::extrude("part-1", 40, 20, 10));
    run(commands::part("Lid"));
    run(commands::extrude("part-2", 60, 30, 5));
    // The sketch names a face of the block: wait for the rebuild, or the command is refused as busy (A-API-1 K5).
    ASSERT_EQ(hc_wait_rebuild(context.get(), 60000), HC_OK) << hc_last_error();
    run(add_sketch(top_of("extrude-1")));
    ASSERT_EQ(hc_wait_rebuild(context.get(), 60000), HC_OK) << hc_last_error();
    std::size_t edges = 0, faces = 0;
    for (int i = 1; i <= 12; ++i) {
        const auto is = view("sketch_projection", R"({"feature":"sketch-1","body":"extrude-2","edge":)" + std::to_string(i) + "}");
        EXPECT_FALSE(is.member("problem")) << json::write(is);
        edges += is.member("edges")->as<json::Array>()->size();
        EXPECT_EQ(is.member("entities")->as<json::Array>()->size(), 1U);
    }
    for (int i = 1; i <= 6; ++i) {
        const auto is = view("sketch_projection", R"({"feature":"sketch-1","body":"extrude-2","face":)" + std::to_string(i) + "}");
        EXPECT_FALSE(is.member("problem"));
        edges += is.member("edges")->as<json::Array>()->size();
        faces += is.member("entities")->as<json::Array>()->size();
    }
    EXPECT_EQ(edges, 12U + 24U);
    EXPECT_EQ(faces, 2U * 4U + 4U); // the upright sides are a line each
    EXPECT_TRUE(view("sketch_projection", R"({"feature":"sketch-1","body":"extrude-2","edge":40})").member("problem"));
    EXPECT_TRUE(view("sketch_projection", R"({"feature":"sketch-1","body":"extrude-7","edge":1})").member("problem"));
    EXPECT_TRUE(view("sketch_projection", R"({"feature":"sketch-1","body":"extrude-2"})").member("problem"));

    run(project_edges(upper_edges("extrude-2")));
    run(delete_part("part-2"));
    const auto rules = view("sketch_rules", R"({"sketch":"sketch-1"})");
    for (const auto &entity : *rules.member("entities")->as<json::Array>())
        EXPECT_EQ(*entity.member("state")->as<std::string>(), "source lost");
    EXPECT_EQ(*rules.member("entities")->as<json::Array>()->at(1).member("name")->as<std::string>(), "projected edge 2 of Lid");
}

// R-SKT-027 C1, and what comes back by undo; numbers are not given out again.
TEST(projection, keeps_what_lost_its_source) {
    Work work;
    work.good(commands::part("Plate"));
    work.good(commands::extrude("part-1", 40, 20, 10));
    work.good(commands::part("Lid"));
    work.good(commands::extrude("part-2", 60, 30, 10));
    work.good(add_sketch(top_of("extrude-1"), fixtures::rectangle(0, 0, 5, 5)));
    work.good(project_edges(upper_edges("extrude-2")));
    work.good(commands::make("add_rule", R"({"feature":"sketch-1","type":"distance","items":[{"entity":"line-1","at":"start"},{"entity":"line-5"}],"value":3})"));
    const auto before = work.sketch();
    work.good(delete_part("part-2"));
    const auto lost = work.sketch();
    ASSERT_EQ(lost.entities.size(), before.entities.size());
    EXPECT_EQ(lost.constraints.size(), before.constraints.size());
    for (std::size_t i = 0; i < lost.entities.size(); ++i) {
        EXPECT_EQ(lost.entities[i].numbers, before.entities[i].numbers);
        EXPECT_EQ(lost.entities[i].source && lost.entities[i].source->lost, before.entities[i].source.has_value());
    }
    // Saved and opened it is the same; what comes after is none of the numbers that were there.
    const auto &params = attach::feature_of(work.model(), "sketch-1")->params;
    EXPECT_EQ(json::write(json::Value{sketch::to_json(std::get<Sketch>(sketch::from_json(params)))}), json::write(json::Value{sketch::to_json(lost)}));
    work.good(commands::make("edit_sketch", R"({"feature":"sketch-1","tool":"trim","entities":["line-8"],"points":[[-20,0]],"reach":1})"));
    EXPECT_FALSE(work.sketch().find("line-8"));
    work.good(project_edges("[" + box_edge("extrude-1", "line-2/side", "region(line-1,line-2,line-3,line-4)/end") + "]"));
    EXPECT_TRUE(work.sketch().find("line-9"));
    for (int i = 0; i < 3; ++i)
        ASSERT_TRUE(work.document.undo());
    const auto back = work.sketch();
    EXPECT_TRUE(std::none_of(back.entities.begin(), back.entities.end(), [](const auto &entity) { return entity.source && entity.source->lost; }));
    // It follows again.
    work.good(commands::make("edit_extrude", R"({"feature":"extrude-2","width":80})"));
    expect_extent(extent(work.sketch(), linked), 80, 30);
}

// R-SKT-026 C3: the numbers of the edges are another matter than their names; a divided edge is no guess.
TEST(projection, edges_that_are_renumbered_divided_or_of_another_form) {
    Shelf shelf;
    const auto square = [](std::size_t first, double size) {
        const kernel::Point2 corners[] = {{0, 0}, {size, 0}, {size, size}, {0, size}};
        kernel::Profile profile;
        for (std::size_t i = 0; i < 4; ++i)
            profile.outer.emplace_back(kernel::Line{corners[(first + i) % 4], corners[(first + i + 1) % 4]});
        return solid(profile);
    };
    // Faces are named by where they look, so that the names are the same whatever the numbers are.
    const auto put = [&](const kernel::Shape &shape, double size, const std::string &right = "box/right") {
        std::vector<std::string> names;
        for (std::uint32_t i = 1; i <= kernel::face_count(shape); ++i) {
            const auto at = kernel::flat_face(shape, i)->plane.origin;
            names.push_back(at.z > 9 ? "box/top" : at.z < 1 ? "box/bottom" : at.x > size - 1 ? right : at.x < 1 ? "box/left" : at.y < 1 ? "box/front" : at.y > size - 1 ? "box/back" : "");
        }
        shelf.bodies["box"] = attach::named(shape, "Box", names);
        return shelf.bodies["box"]->index.find(kernel::Part::edge, "box/right+box/top");
    };
    const auto was = put(square(0, 20), 20);
    auto sketch = projected({}, {{"box", "box/right+box/top"}}, shelf);
    const auto now = put(square(2, 30), 30);
    EXPECT_NE(was, now);
    EXPECT_TRUE(attach::refresh(sketch, TOP, shelf.all(), always));
    expect_numbers(sketch.entities[0], {30, 0, 30, 30});
    EXPECT_FALSE(sketch.entities[0].source->lost);
    EXPECT_FALSE(attach::refresh(sketch, TOP, shelf.all(), always)) << "nothing has changed";

    // Two edges with the name: which one is meant cannot be known.
    const auto notch = kernel::extrude({{kernel::Line{{25, 10}, {31, 10}}, kernel::Line{{31, 10}, {31, 20}}, kernel::Line{{31, 20}, {25, 20}}, kernel::Line{{25, 20}, {25, 10}}}, {}, {{0, 0, 5}}}, {0, 0, 1}, 6);
    EXPECT_EQ(put(*kernel::combine(kernel::Boolean::cut, square(0, 30), *notch), 30).size(), 2U);
    EXPECT_TRUE(attach::refresh(sketch, TOP, shelf.all(), always));
    EXPECT_TRUE(sketch.entities[0].source->lost);
    expect_numbers(sketch.entities[0], {30, 0, 30, 30});
    put(square(1, 25), 25); // whole again
    EXPECT_TRUE(attach::refresh(sketch, TOP, shelf.all(), always));
    EXPECT_FALSE(sketch.entities[0].source->lost);
    expect_numbers(sketch.entities[0], {25, 0, 25, 25});
    // Seen along the edge it is a point and no line any longer.
    EXPECT_TRUE(attach::refresh(sketch, {{0, 0, 0}, {1, 0, 0}, {0, -1, 0}}, shelf.all(), always));
    EXPECT_TRUE(sketch.entities[0].source->lost);
    EXPECT_EQ(sketch.entities[0].kind, Kind::line);
}

namespace {

// R-SKT-027: a lost circle of 22 with a drawn one around it, 30 from a drawn edge that is held.
Sketch with_lost_circle(Shelf &shelf) {
    shelf.put("motor", motor(), "Motor");
    Sketch drawn;
    drawn.entities = {fixtures::line("line-1", -30, -40, -30, 40), fixtures::circle("circle-1", 0, 0, 15)};
    rule(drawn, "vertical", {whole("line-1")});
    rule(drawn, "length", {whole("line-1")}, 80);
    rule(drawn, "radius", {whole("circle-1")}, 15);
    auto sketch = projected(drawn, {shelf.circle("motor", 0, 0, 11, 12)}, shelf);
    rule(sketch, "concentric", {whole("circle-1"), whole("circle-2")});
    rule(sketch, "distance", {center("circle-2"), whole("line-1")}, 30);
    rule(sketch, "vertical_distance", {center("circle-2"), fixtures::start("line-1")}, -40);
    EXPECT_EQ(sketch::analyse(sketch).state, sketch::State::defined);
    shelf.bodies.erase("motor");
    EXPECT_TRUE(attach::refresh(sketch, TOP, shelf.all(), always));
    EXPECT_TRUE(sketch.find("circle-2")->source->lost);
    return sketch;
}

} // namespace

// R-SKT-027 TC-2
TEST(projection, a_new_source_keeps_the_rules) {
    Shelf shelf;
    const auto lost = with_lost_circle(shelf);
    shelf.put("other", motor(50, 7, 12), "Other motor");
    const auto made = attach::relink(lost, TOP, "circle-2", shelf.circle("other", 50, 7, 12, 12), shelf.all());
    ASSERT_TRUE(std::holds_alternative<Sketch>(made)) << std::get<std::string>(made);
    const auto &sketch = std::get<Sketch>(made);
    expect_numbers(*sketch.find("circle-2"), {50, 7, 12});
    expect_numbers(*sketch.find("circle-1"), {50, 7, 15});
    expect_numbers(*sketch.find("line-1"), {20, -33, 20, 47});
    EXPECT_EQ(sketch.constraints.size(), lost.constraints.size());
    EXPECT_LT(fixtures::worst_miss(sketch), 1e-6);
    EXPECT_EQ(sketch::analyse(sketch).state, sketch::State::defined);
    EXPECT_EQ(sketch::Names(sketch).of("circle-2"), "Other motor circle 1");

    const auto line = shelf.edges("other", TOP, [](const kernel::Shadow &is, std::uint32_t) { return is.form == kernel::Shadow::Form::line; });
    EXPECT_EQ(std::get<std::string>(attach::relink(lost, TOP, "circle-2", line[0], shelf.all())),
              "The lost edge was a whole circle and this one is a straight line here. Pick a whole circle");
    EXPECT_EQ(std::get<std::string>(attach::relink(lost, TOP, "circle-1", line[0], shelf.all())), "Only a projected edge can get a new source");
}

// R-SKT-027 TC-3
TEST(projection, a_broken_link_leaves_a_locked_shape) {
    Shelf shelf;
    const auto lost = with_lost_circle(shelf);
    const auto made = attach::break_link(lost, {"circle-2"});
    ASSERT_TRUE(std::holds_alternative<Sketch>(made));
    const auto &sketch = std::get<Sketch>(made);
    EXPECT_FALSE(sketch.find("circle-2")->reference);
    EXPECT_FALSE(sketch.find("circle-2")->source);
    expect_numbers(*sketch.find("circle-2"), {0, 0, 11});
    EXPECT_EQ(sketch.constraints.size(), lost.constraints.size() + 1);
    EXPECT_EQ(sketch.constraints.back().type, "lock");
    EXPECT_EQ(sketch::analyse(sketch).state, sketch::State::defined);
    EXPECT_EQ(sketch::solve(sketch).status, sketch::Status::solved);
    EXPECT_EQ(std::get<std::string>(attach::break_link(sketch, {"circle-2"})), "Only a projected edge has a link");
}

// R-SKT-022 TC-3
TEST(projection, a_shape_locked_to_a_projected_hole_follows_it) {
    Shelf shelf;
    shelf.put("motor", motor(), "Motor");
    Sketch drawn;
    drawn.entities = {fixtures::circle("circle-1", 5, -20, 3)};
    rule(drawn, "diameter", {whole("circle-1")}, 6);
    auto sketch = projected(drawn, {shelf.circle("motor", 15.5, -15.5, 1.5)}, shelf);
    auto locked = sketch::lock_position(sketch, {whole("circle-1"), center("circle-2")});
    ASSERT_TRUE(std::holds_alternative<Sketch>(locked));
    sketch = std::get<Sketch>(locked);
    EXPECT_EQ(list(sketch).back(), "Position is locked to Motor hole 1");
    const auto edge = *sketch.find("circle-2")->source;
    shelf.put("motor", motor(5), "Motor");
    ASSERT_EQ(shelf.circle("motor", 20.5, -15.5, 1.5).path, edge.path);
    EXPECT_TRUE(attach::refresh(sketch, TOP, shelf.all(), always));
    expect_numbers(*sketch.find("circle-1"), {10, -20, 3});
}

// Where the rules cannot follow, the projected edge is right and nothing that was drawn is lost.
TEST(projection, rules_that_cannot_follow_stay) {
    Work work;
    work.good(commands::part("Box"));
    work.good(commands::extrude("part-1", 40, 20, 10));
    Sketch drawn;
    drawn.entities = {fixtures::line("line-1", -20, -5, 20, 5)};
    rule(drawn, "length", {whole("line-1")}, std::hypot(40, 10));
    work.good(add_sketch(R"({"plane":"top","offset":0})", drawn));
    work.good(project_edges("[" + box_edge("extrude-1", "line-4/side", "region(line-1,line-2,line-3,line-4)/end") + "," + box_edge("extrude-1", "line-2/side", "region(line-1,line-2,line-3,line-4)/end") + "]"));
    const auto on = [](const char *at, const char *line) {
        return commands::make("add_rule", std::string(R"({"feature":"sketch-1","type":"coincident","items":[{"entity":"line-1","at":")") + at + R"("},{"entity":")" + line + R"("}]})");
    };
    work.good(on("start", "line-2"));
    work.good(on("end", "line-3"));
    const auto before = work.sketch();
    work.good(commands::make("edit_extrude", R"({"feature":"extrude-1","width":90})"));
    const auto after = work.sketch();
    EXPECT_EQ(after.constraints.size(), before.constraints.size());
    EXPECT_EQ(after.find("line-1")->numbers, before.find("line-1")->numbers);
    EXPECT_NEAR(after.find("line-3")->numbers[0], 90, 1e-6);
    EXPECT_FALSE(sketch::unmet(after).empty());
    EXPECT_TRUE(sketch::unmet(before).empty());
    work.good(commands::make("edit_extrude", R"({"feature":"extrude-1","width":40})"));
    EXPECT_LT(fixtures::worst_miss(work.sketch()), 1e-6);
}

// R-SKT-030 C5: a rectangle right across its face is a slot, placed by its width and by its middle from the nearest edge.
TEST(projection, a_slot_across_a_face_is_measured_from_the_edge) {
    Work work;
    work.good(commands::part("Table"));
    work.good(commands::extrude("part-1", 508, 355.6, 19)); // 20 x 14 in
    work.good(add_sketch(top_of("extrude-1")));
    const auto face = std::get<Sketch>(core::sketch_commands::read(work.model(), "sketch-1"));
    EXPECT_TRUE(face.entities.empty());
    const auto slot = [](const std::string &points, const std::string &values) {
        return commands::make("draw_shape", R"({"feature":"sketch-1","shape":"rectangle","across":true,"reach":2,"points":)" + points + R"(,"values":)" + values + "}");
    };
    work.good(slot("[[-200,-177],[-199,178.5]]", "[19.05,63.5]"));
    const auto made = work.sketch();
    const auto source = std::find_if(made.entities.begin(), made.entities.end(), [](const auto &one) { return one.source.has_value(); });
    ASSERT_NE(source, made.entities.end());
    EXPECT_NEAR(source->numbers[0], -254, 1e-6);
    const auto distance = std::find_if(made.constraints.begin(), made.constraints.end(), [](const auto &one) { return one.type == "distance"; });
    ASSERT_NE(distance, made.constraints.end());
    EXPECT_NEAR(*distance->value, 63.5, 1e-9);
    const auto *middle = made.find(distance->refs[1].entity);
    ASSERT_TRUE(middle);
    EXPECT_TRUE(middle->construction);
    EXPECT_NEAR(middle->numbers[0], -190.5, 1e-6);
    std::vector<double> sides;
    for (const auto &one : made.entities)
        if (one.kind == Kind::line && !one.source && !one.construction && std::abs(one.numbers[0] - one.numbers[2]) < 1e-6) {
            sides.push_back((one.numbers[0] + 254) / 25.4);
            EXPECT_NEAR(std::abs(one.numbers[1] - one.numbers[3]), 355.6, 1e-6);
        }
    std::sort(sides.begin(), sides.end());
    ASSERT_EQ(sides.size(), 2U);
    EXPECT_NEAR(sides[0], 2.125, 1e-6);
    EXPECT_NEAR(sides[1], 2.875, 1e-6);

    const auto edges = [&] {
        const auto now = work.sketch();
        return std::count_if(now.entities.begin(), now.entities.end(), [](const auto &one) { return one.source.has_value(); });
    };
    // The same edge again, and a slot the other way; without a typed distance nothing is projected.
    work.good(slot("[[-100,-177],[-90,178]]", "[null,160]"));
    EXPECT_EQ(edges(), 1);
    work.good(slot("[[254,100],[-253,120]]", "[]"));
    EXPECT_EQ(edges(), 1);
    work.good(slot("[[254,100],[-253,120]]", "[10,30]"));
    // The distance is not the last rule: one without a value, for a corner on the slot before, comes after it.
    const auto last = work.sketch();
    const auto typed = std::find_if(last.constraints.rbegin(), last.constraints.rend(), [](const auto &one) { return one.type == "distance"; });
    ASSERT_NE(typed, last.constraints.rend());
    ASSERT_TRUE(typed->value.has_value());
    EXPECT_NEAR(*typed->value, 30, 1e-9);
    EXPECT_EQ(work.run(commands::make("draw_shape", R"({"feature":"sketch-1","shape":"line","across":true,"points":[[0,0],[9,9]]})")), "Only a rectangle can reach across its face");
}

// A projected edge goes as a whole, and cannot be made longer.
TEST(projection, trims_away_whole) {
    Work work;
    work.good(commands::part("Box"));
    work.good(commands::extrude("part-1", 40, 20, 10));
    work.good(add_sketch(top_of("extrude-1")));
    work.good(project_edges(upper_edges("extrude-1")));
    const auto edit = [](const char *tool) {
        return commands::make("edit_sketch", std::string(R"({"feature":"sketch-1","tool":")") + tool + R"(","entities":["line-1"],"points":[[5,-10]],"reach":1})");
    };
    EXPECT_EQ(work.run(edit("extend")), "This comes from outside the sketch and can't be changed here");
    work.good(edit("trim"));
    EXPECT_EQ(work.sketch().entities.size(), 3U);
    EXPECT_FALSE(work.sketch().find("line-1"));
}

// 200 projected edges: what a rebuild, a drag step and a look at the sketch take.
TEST(projection, two_hundred_edges_stay_quick) {
    Shelf shelf;
    const auto plate = [](double hole) {
        kernel::Profile profile{{kernel::Line{{-5, -5}, {205, -5}}, kernel::Line{{205, -5}, {205, 105}}, kernel::Line{{205, 105}, {-5, 105}},
                                 kernel::Line{{-5, 105}, {-5, -5}}},
                                {},
                                {}};
        for (int i = 0; i < 196; ++i)
            profile.holes.push_back(round(i % 20 * 10, i / 20 * 10, hole));
        return solid(profile);
    };
    shelf.put("plate", plate(2), "Plate");
    std::map<std::uint32_t, std::vector<Edge>> around;
    const auto &body = *shelf.bodies["plate"];
    for (std::uint32_t i = 1; i <= body.index.anatomy().edges.size(); ++i)
        for (const auto face : {body.index.anatomy().edges[i - 1].first, body.index.anatomy().edges[i - 1].second})
            if (!body.index.is_seam(i))
                around[face].push_back(body.name_of(kernel::Part::edge, i, "plate").value());
    const auto edges = std::max_element(around.begin(), around.end(), [](const auto &a, const auto &b) { return a.second.size() < b.second.size(); })->second;
    ASSERT_EQ(edges.size(), 200U);
    const auto timed = [](const auto &work) {
        const auto from = std::chrono::steady_clock::now();
        work();
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count();
    };
    Sketch sketch;
    sketch.entities = {fixtures::circle("circle-1", 3, 3, 5), fixtures::line("line-1", 3, 3, 60, 70)};
    const double projecting = timed([&] { sketch = projected(sketch, edges, shelf); });
    ASSERT_EQ(sketch.entities.size(), 202U);
    const std::string nearby = std::find_if(sketch.entities.begin(), sketch.entities.end(), [](const auto &one) { return one.source && one.kind == Kind::circle; })->id;
    rule(sketch, "concentric", {whole("circle-1"), whole(nearby)});
    rule(sketch, "coincident", {fixtures::start("line-1"), center("circle-1")});
    shelf.put("plate", plate(2.5), "Plate");
    const auto before = sketch;
    const double rebuilding = timing::best_within(300, [&] {
        sketch = before;
        return timed([&] { EXPECT_TRUE(attach::refresh(sketch, TOP, shelf.all(), always)); });
    });
    EXPECT_NEAR(sketch.find(nearby)->numbers[2], 2.5, 1e-9);
    sketch::Drag drag(sketch, fixtures::end("line-1"));
    double worst = 0;
    for (int i = 1; i <= 50; ++i) {
        double x = 60 + 0.5 * i;
        worst = std::max(worst, timing::best_within(16, [&] { return timed([&] { drag.to(x += 0.05, 70); }); })); // a further try to a place of its own
    }
    const double looking = timed([&] { EXPECT_EQ(sketch::analyse(sketch).freedoms, 3); });
    const double areas = timed([&] { sketch::regions(sketch); });
    std::cout << "200 projected edges: projecting " << projecting << " ms, rebuild " << rebuilding << " ms, drag step at worst " << worst << " ms, analysis " << looking
              << " ms, regions " << areas << " ms\n";
    if (timing::SLOW_BUILD.empty() && !timing::SIMULATOR) {
        EXPECT_LT(worst, 16);
        EXPECT_LT(rebuilding, 300);
    }
}
