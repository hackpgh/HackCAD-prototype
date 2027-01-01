// R-ELEC-020 to R-ELEC-022: a board from KiCad in a project, read again, and copied.
#include "core/electronics/carrier.h"
#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"
#include "core/electronics/placed.h"
#include "core/eval/evaluator.h"
#include "core/eval/plan.h"
#include "core/files.h"
#include "core/kernel/history.h"
#include "core/kicad/linked_work.h"
#include "core/step_text.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <variant>

namespace {

using namespace core::electronics;
using kicad_board::pocket_arcade;
using linked_work::Arcade;
using linked_work::changed;
using linked_work::kicad;

const Layout &layout(const core::Model &model, std::size_t at) { return *model.layouts.at(at); }

// TC-1 of R-ELEC-020, C4: the connector at the edge is a port, the one inside is none.
TEST(LinkedBoard, a_connector_at_the_edge_is_a_port) {
    const Arcade arcade;
    std::map<std::string, std::vector<PlacedPort>> ports;
    for (const auto &part : placed_parts(arcade.link()))
        ports[part.part] = part.ports;
    ASSERT_EQ(ports.at("J1").size(), 1u);
    EXPECT_NEAR(ports.at("J1")[0].out.y, 1, 1e-6);
    EXPECT_TRUE(ports.at("J2").empty());
    EXPECT_TRUE(ports.at("U1").empty());
}

// R-ELEC-026, R-ELEC-027: a case takes the board as it came from KiCad. Its screws go through the mounting holes of the file, parts without a
// 3D model have no height that anyone knows, and parts of the circuit that are called the same are not meant.
TEST(LinkedBoard, a_case_knows_its_holes_and_what_is_only_estimated) {
    Arcade arcade;
    arcade.act("add_electronic_part", R"({"library":"something-else","prefix":"U","pins":[{"number":"1"}]})");
    const auto model = arcade.model();
    const auto read = carrier_of(model, model.parts[0]->features[0]->id);
    const auto *carrier = std::get_if<Carrier>(&read);
    ASSERT_TRUE(carrier) << std::get<core::Refusal>(read).reason;
    const auto link = arcade.link();
    ASSERT_EQ(carrier->holes.size(), 4u);
    for (std::size_t i = 0; i < 4; ++i) {
        EXPECT_NEAR(carrier->holes[i].core.front().x, link.holes[i].at.x, 1e-6);
        EXPECT_NEAR(carrier->holes[i].core.front().y, link.holes[i].at.y, 1e-6);
        EXPECT_NEAR(carrier->holes[i].radius, 1.6, 1e-6);
    }
    ASSERT_EQ(carrier->bodies.size(), link.parts.size());
    for (const auto &part : link.parts) {
        EXPECT_TRUE(part.estimated) << part.name; // the test board has no 3D models
        EXPECT_TRUE(std::ranges::find(carrier->unknown, part.name) != carrier->unknown.end()) << part.name;
        const auto body = std::ranges::find(carrier->bodies, part.name, &CarrierBody::id);
        ASSERT_TRUE(body != carrier->bodies.end()) << part.name;
        EXPECT_FALSE(body->height) << part.name;
        EXPECT_EQ(body->library, "") << part.name;
    }
    EXPECT_NEAR(carrier->above, link.thickness + ESTIMATED_HEIGHT, 1e-6); // the room stays
    ASSERT_EQ(carrier->ports.size(), 1u);
    EXPECT_TRUE(carrier->ports[0].id.starts_with("J1/"));
    EXPECT_FALSE(carrier->ports[0].up); // so the case lists it without an opening

    arcade.act("add_board_enclosure", R"({"board":")" + carrier->feature + "\"}");
    EXPECT_NE(arcade.refused("place_from_case", R"({"layout":"layout-1","part":"J1","opening":{"feature":"board_enclosure-1","path":"x"}})").find("linked_read_only"), std::string::npos);
}

// TC-3 of R-ELEC-020: the board is in the project, with a body for each part, and cannot be edited.
TEST(LinkedBoard, the_board_is_in_the_project_and_cannot_be_edited) {
    Arcade arcade;
    const auto model = arcade.model();
    ASSERT_EQ(model.parts.size(), 1u);
    EXPECT_EQ(model.parts[0]->name, "pocket-arcade");
    EXPECT_EQ(model.parts[0]->features.size(), 13u);
    EXPECT_EQ(model.parts[0]->features[0]->name, "Board (linked)");
    eval::Cache cache;
    const auto built = *eval::evaluate(eval::plan_of(model), {.cache = cache});
    EXPECT_EQ(built.bodies.size(), 13u);
    for (const auto &body : built.bodies)
        EXPECT_EQ(body.failed, "");

    for (const auto &[type, args] : std::map<std::string, std::string>{
             {"place_on_board", R"({"layout":"layout-1","part":"U1","x":4,"y":0})"},
             {"take_off_board", R"({"layout":"layout-1","part":"U1"})"},
             {"add_trace", R"({"layout":"layout-1","layer":"top","points":[[0,0],[5,0]]})"},
             {"add_via", R"({"layout":"layout-1","net":"net-1","x":0,"y":0})"},
             {"add_board_hole", R"({"layout":"layout-1","x":0,"y":0,"diameter":3})"},
             {"delete_feature", R"({"feature":")" + arcade.part("U1").id + R"("})"},
         })
        EXPECT_TRUE(arcade.refused(type, args).starts_with("linked_read_only")) << type << ": " << arcade.refused(type, args);
    EXPECT_EQ(arcade.model().parts[0]->features.size(), 13u);
    arcade.act("delete_feature", R"({"feature":"board-1"})");
    EXPECT_TRUE(arcade.model().layouts.empty());
}

// How far to the right the opening at J1 reaches in a wall of 30 x 60 x 3 mm that J1 is cut from.
double opening(const Arcade &arcade) {
    eval::Cache cache;
    const auto built = *eval::evaluate(eval::plan_of(arcade.model()), {.cache = cache});
    const auto *wall = built.body("extrude-1");
    if (!wall || !wall->solid || !wall->failed.empty())
        throw std::runtime_error("the wall is not built");
    double open = 1, closed = 20;
    while (closed - open > 1e-4) {
        const double x = (open + closed) / 2;
        const auto away = kernel::distance_to(wall->solid->shape, {x, 42, 2.5});
        if (!away)
            throw std::runtime_error("the wall cannot be measured");
        (*away > 1e-6 ? open : closed) = x;
    }
    return open;
}

struct Case : Arcade {
    std::string joint;
    explicit Case(const std::string &file) : Arcade(file) {
        mate_work::run(*this, commands::extrude("part-1", 30, 60, 3));
        act("add_combine", R"({"part":"part-1","body":"extrude-1","others":[")" + part("J1").id + R"("],"operation":"cut","keep":true})");
        const auto post = box("Post", 5, 5, 20);
        const auto board = place("part-1"), stands = place(post);
        joint = join("revolute", in_hole(board, "H2"), edge(stands, "line-1", "line-2"));
    }
    // The app settles the joints by itself when shapes have changed.
    void reload_and_settle(const std::string &file) {
        reload(file);
        act("settle_mates", "{}");
    }
    std::string problem() const { return assembly_work::text_of(shown(joint), "problem"); }
    std::string in_hole(const std::string &board, const std::string &name) const {
        return R"({"place":")" + board + R"(","on":"face","name":{"feature":"board-1","path":"board-1/)" + hole(name).id + R"(/side"}})";
    }
};

TEST(LinkedBoard, what_was_built_on_the_board_follows_it) {
    auto board = pocket_arcade();
    Case work(kicad(board));
    ASSERT_EQ(work.problem(), "");
    const double before = opening(work);
    const auto j1 = work.part("J1").id, u3 = work.part("U3").id, h2 = work.hole("H2").id;
    EXPECT_NEAR(before, 4.5, 0.01);

    board.part("J1").x += 4;
    board.part("U3").x += 4;
    board.holes.push_back({"H5", 100, 100, 3.2});
    work.reload_and_settle(kicad(board));
    const auto link = work.link();
    EXPECT_EQ(changed(link, "connector", "moved"), 1u);
    EXPECT_EQ(changed(link, "part", "moved"), 1u);
    EXPECT_EQ(changed(link, "hole", "added"), 1u);
    EXPECT_EQ(link.changes.size(), 3u);
    EXPECT_EQ(work.part("J1").id, j1);
    EXPECT_EQ(work.part("U3").id, u3);
    EXPECT_EQ(work.hole("H2").id, h2);
    EXPECT_NEAR(opening(work) - before, 4, 0.01);
    EXPECT_EQ(work.problem(), "");

    const auto revision = work.document().revision();
    EXPECT_TRUE(work.again(kicad(board)).starts_with("unchanged"));
    EXPECT_EQ(work.document().revision(), revision);
}

// A part with another designator and another place is still the same part: KiCad's identifier says so.
TEST(LinkedBoard, a_part_keeps_its_id_under_another_name) {
    auto board = pocket_arcade();
    Arcade arcade(kicad(board));
    const auto id = arcade.part("SW2").id;
    auto text = board.text();
    const auto at = text.find("\"SW2\"", text.find("part-SW2"));
    text.replace(at, 5, "\"SW9\"");
    arcade.reload(linked_work::packed(linked_work::board_in(read_kicad("b", text, linked_work::NO_MODELS)), "/boards/pocket-arcade.kicad_pcb"));
    EXPECT_EQ(arcade.part("SW9").id, id);
}

// TC-2 of R-ELEC-021, C6: what was built on a removed part fails with its name; the rest still builds, and all is well when it is back.
TEST(LinkedBoard, what_lost_its_part_names_it) {
    const auto whole = pocket_arcade();
    Case work(kicad(whole));
    const double before = opening(work);
    const auto j1 = work.part("J1").id;
    auto less = whole;
    std::erase_if(less.parts, [](const auto &one) { return one.name == "J1"; });
    std::erase_if(less.holes, [](const auto &one) { return one.name == "H2"; });
    work.reload_and_settle(kicad(less));
    EXPECT_EQ(changed(work.link(), "connector", "removed"), 1u);
    EXPECT_EQ(changed(work.link(), "hole", "removed"), 1u);
    eval::Cache cache;
    const auto built = *eval::evaluate(eval::plan_of(work.model()), {.cache = cache});
    std::string why;
    for (const auto &body : built.bodies)
        for (const auto &step : body.steps)
            if (step.failure) {
                EXPECT_EQ(step.id, "combine-1");
                why += step.failure->reason;
            }
    EXPECT_NE(why.find("J1"), std::string::npos) << why;
    const auto problem = work.problem();
    EXPECT_NE(problem.find("H2"), std::string::npos) << problem;

    work.reload_and_settle(kicad(whole));
    EXPECT_EQ(work.part("J1").id, j1);
    EXPECT_NEAR(opening(work), before, 1e-3);
    EXPECT_EQ(work.problem(), "");
}

kernel::StepOut body(const std::string &name, const kernel::Shape &shape) { return {.part = name, .name = name, .colour = {}, .shape = shape, .source = {}, .at = {}}; }

// 100 x 70 x 1.6 with holes of 3.2 mm, and parts of 10 x 8 x 3.
std::string step_file(const std::vector<kernel::Point2> &holes, const std::map<std::string, kernel::Point2> &parts) {
    const auto block = [](double x, double y, double z, const kernel::Vec3 &low) {
        return step_text::moved(step_text::made(kernel::extrude({.outer = {kernel::Line{{0, 0}, {x, 0}}, kernel::Line{{x, 0}, {x, y}}, kernel::Line{{x, y}, {0, y}}, kernel::Line{{0, y}, {0, 0}}},
                                                                 .holes = {},
                                                                 .plane = {}},
                                                                {0, 0, 1}, z)),
                                kernel::shifted(low));
    };
    auto plate = block(100, 70, 1.6, {0, 0, 0});
    for (const auto &at : holes)
        plate = step_text::made(kernel::combine(kernel::Boolean::cut, plate, step_text::moved(step_text::cylinder(1.6, 4), kernel::shifted({at.x, at.y, -1}))));
    std::vector<kernel::StepOut> bodies{body("PCB", plate)};
    for (const auto &[name, at] : parts)
        bodies.push_back(body(name, block(10, 8, 3, {at.x, at.y, 1.6})));
    return step_text::written(bodies);
}

// TC-1 of R-ELEC-021 with STEP files, C3: by kind and place, for they have no identifiers.
TEST(LinkedBoard, holes_of_a_step_file_keep_their_ids) {
    const std::vector<kernel::Point2> corners{{5, 5}, {95, 5}, {5, 65}, {95, 65}};
    Arcade arcade(linked_work::step(step_file(corners, {{"J1", {40, 60}}, {"U3", {20, 20}}})));
    std::map<std::string, kernel::Point2> before;
    for (const auto &hole : arcade.link().holes)
        before.emplace(hole.id, hole.at);
    ASSERT_EQ(before.size(), 4u);
    const auto j1 = arcade.part("J1").id;
    auto more = corners;
    more.insert(more.begin(), {50, 20});
    arcade.reload(linked_work::step(step_file(more, {{"J1", {44, 60}}, {"U3", {24, 20}}})));
    const auto link = arcade.link();
    ASSERT_EQ(link.holes.size(), 5u);
    std::size_t kept = 0;
    for (const auto &hole : link.holes)
        if (const auto was = before.find(hole.id); was != before.end()) {
            ++kept;
            EXPECT_NEAR(hole.at.x, was->second.x, 0.01);
            EXPECT_NEAR(hole.at.y, was->second.y, 0.01);
        }
    EXPECT_EQ(kept, 4u);
    EXPECT_EQ(arcade.part("J1").id, j1);
    EXPECT_EQ(changed(link, "hole", "added"), 1u);
    EXPECT_EQ(changed(link, "part", "moved") + changed(link, "connector", "moved"), 2u);
}

// TC-1 of R-ELEC-022.
TEST(LinkedBoard, a_copy_has_everything_and_can_be_edited) {
    auto board = pocket_arcade();
    Arcade arcade(kicad(board));
    const auto before = arcade.model();
    arcade.act("copy_linked_board", R"({"layout":"layout-1"})");
    const auto model = arcade.model();
    ASSERT_EQ(model.layouts.size(), 2u);
    const auto &copy = layout(model, 1);
    EXPECT_EQ(copy.board.link, nullptr);
    EXPECT_NE(layout(model, 0).board.link, nullptr);
    EXPECT_EQ(copy.placements.size(), 12u);
    EXPECT_EQ(copy.board.traces.size(), 40u);
    EXPECT_EQ(copy.board.vias.size(), 1u);
    EXPECT_EQ(copy.board.holes.size(), 4u);
    EXPECT_NEAR(copy.width, 220, 1e-6);
    EXPECT_EQ(connections(*model.netlist), 22u);
    EXPECT_EQ(model.parts[1]->name, "pocket-arcade (copy)");
    eval::Cache cache;
    const auto built = *eval::evaluate(eval::plan_of(model), {.cache = cache});
    EXPECT_EQ(built.bodies.size(), 26u);
    for (const auto &one : built.bodies)
        EXPECT_EQ(one.failed, "") << one.id;

    // Each pad lies where it lies on the linked board, on the same net.
    const auto linked = placed_parts(model, layout(model, 0)), copied = placed_parts(model, copy);
    for (const auto &part : linked) {
        const auto twin = std::ranges::find(copied, part.part, &PlacedPart::part);
        ASSERT_NE(twin, copied.end()) << part.part;
        ASSERT_EQ(twin->pads.size(), part.pads.size()) << part.part;
        for (std::size_t i = 0; i < part.pads.size(); ++i) {
            EXPECT_EQ(twin->pads[i].pin, part.pads[i].pin);
            kernel::Point2 one{}, other{};
            const auto middle = [](const Flat &flat) {
                kernel::Point2 sum{};
                for (const auto &point : flat.core)
                    sum = {sum.x + point.x / double(flat.core.size()), sum.y + point.y / double(flat.core.size())};
                return sum;
            };
            one = middle(part.pads[i].copper);
            other = middle(twin->pads[i].copper);
            EXPECT_NEAR(one.x, other.x, 0.01) << part.part << "." << part.pads[i].pin;
            EXPECT_NEAR(one.y, other.y, 0.01) << part.part << "." << part.pads[i].pin;
        }
    }

    arcade.act("place_on_board", R"({"layout":"layout-2","part":"U3","x":-40,"y":14})");
    board.part("U1").x += 5;
    const auto kept = layout(arcade.model(), 1);
    arcade.reload(kicad(board));
    EXPECT_NEAR(arcade.part("U1").at.x, 5, 0.01);
    for (std::size_t i = 0; i < kept.placements.size(); ++i)
        EXPECT_EQ(layout(arcade.model(), 1).placements[i].spot->at.x, kept.placements[i].spot->at.x);
    for (int i = 0; i < 3; ++i)
        arcade.undo();
    EXPECT_EQ(arcade.model().layouts.size(), before.layouts.size());
    EXPECT_EQ(arcade.model().parts.size(), before.parts.size());
}

TEST(LinkedBoard, a_copy_of_a_step_board_has_no_nets) {
    Arcade arcade(linked_work::step(step_file({{5, 5}, {95, 65}}, {{"J1", {40, 60}}, {"U3", {20, 20}}, {"C1", {70, 20}}})));
    arcade.act("copy_linked_board", R"({"layout":"layout-1"})");
    const auto model = arcade.model();
    const auto &copy = layout(model, 1);
    EXPECT_EQ(copy.placements.size(), 3u);
    EXPECT_EQ(copy.board.holes.size(), 2u);
    EXPECT_TRUE(copy.board.traces.empty());
    EXPECT_TRUE(model.netlist->nets.empty());
}

// TC-2 of R-ELEC-022.
TEST(LinkedBoard, a_board_of_four_layers_is_not_copied) {
    auto board = pocket_arcade();
    board.copper = 4;
    Arcade arcade(kicad(board));
    const auto revision = arcade.document().revision();
    const auto why = arcade.refused("copy_linked_board", R"({"layout":"layout-1"})");
    EXPECT_TRUE(why.starts_with("too_many_layers")) << why;
    EXPECT_NE(why.find('4'), std::string::npos) << why;
    EXPECT_EQ(arcade.document().revision(), revision);
}

} // namespace
