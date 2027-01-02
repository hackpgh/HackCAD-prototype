// What parts are called: R-HIST-004 TC-1 to TC-6. Golden names are in corpus_test.cpp.
#include "steps.h"

#include "core/artwork/outlines.h"
#include "core/carving/depths.h"
#include "core/electronics/board_form.h"
#include "core/electronics/cutouts.h"
#include "core/electronics/enclosure.h"
#include "core/electronics/mounting_plate.h"
#include "core/eval/key.h"
#include "core/kernel/motion.h"
#include "core/library/part.h"
#include "core/naming/scheme.h"
#include "core/naming/words.h"

#include <algorithm>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

using kernel::Part;
using kernel::Vec3;
using naming::Index;

namespace {

const std::string TOP = steps::cap("extrude-1", "end"), BOTTOM = steps::cap("extrude-1", "start");

std::string side(int line, const std::string &step = "extrude-1") { return step + "/line-" + std::to_string(line) + "/side"; }

eval::Step plate(double width = 80, double thickness = 10) { return steps::outline(1, steps::rectangle(0, 0, width, 40), 0, thickness); }

// The centre of each face by all names of the face.
std::map<std::string, Vec3> places(const Index &index) {
    std::vector<std::uint32_t> numbers;
    for (std::uint32_t i = 1; i <= index.count(Part::face); ++i)
        numbers.push_back(i);
    const auto looks = *kernel::looks(index.shape(), Part::face, numbers);
    std::map<std::string, Vec3> all;
    for (const auto i : numbers) {
        std::string names;
        for (const auto &name : index.faces()[i - 1])
            names += (names.empty() ? "" : " | ") + name;
        EXPECT_TRUE(all.emplace(names, looks[i - 1].centre).second) << names << " twice";
    }
    return all;
}

void expect_places(const std::map<std::string, Vec3> &is, const std::map<std::string, Vec3> &wanted) {
    ASSERT_EQ(is.size(), wanted.size());
    for (const auto &[name, place] : wanted) {
        ASSERT_TRUE(is.contains(name)) << name;
        EXPECT_NEAR(is.at(name).x, place.x, 1e-6) << name;
        EXPECT_NEAR(is.at(name).y, place.y, 1e-6) << name;
        EXPECT_NEAR(is.at(name).z, place.z, 1e-6) << name;
    }
}

std::set<std::string> names_of(const Index &index, Part part) {
    std::set<std::string> all;
    for (std::uint32_t i = 1; i <= index.count(part); ++i)
        all.insert(index.path(part, i));
    return all;
}

Index built(const std::vector<eval::Step> &all) {
    eval::Cache cache;
    const auto body = steps::build(all, cache);
    for (const auto &step : body.steps)
        EXPECT_TRUE(step.state == eval::State::built || step.state == eval::State::suppressed)
            << step.name << ": " << eval::name(step.state) << " " << (step.failure ? step.failure->reason : step.check);
    return steps::index_of(body);
}

/** A disc magnet of the library as a step of `type`, its seat at the middle of the plate's top. */
eval::Step magnet(const std::string &type, int number) {
    auto step = steps::picking(type, number, {});
    step.data = std::make_shared<const std::string>(library::find_part(library::builtin_library(), "disc-magnet")->text);
    step.references = {{"part", "disc-magnet"}, {"size", "6 × 2 mm"}, {"data", eval::text_of(eval::sha256(*step.data))}};
    const std::vector<double> at{1, 0, 0, 0, 1, 0, 0, 0, 1, 40, 20, 10};
    for (std::size_t i = 0; i < at.size(); ++i)
        step.values["at" + std::to_string(i)] = at[i];
    return step;
}

/** The long holes of a motor whose seat is below the middle of the plate (#109). */
eval::Step motor_holes() {
    auto step = steps::picking("gear_mount", 2, {});
    step.data = std::make_shared<const std::string>(library::find_part(library::builtin_library(), "stepper-motor-nema-14")->text);
    step.references = {{"part", "stepper-motor-nema-14"}, {"size", "28 mm long"}, {"data", eval::text_of(eval::sha256(*step.data))}};
    step.values = {{"depth", 10}, {"movement", 1.5}, {"slot", 30}};
    const std::vector<double> at{1, 0, 0, 0, -1, 0, 0, 0, -1, 40, 20, 0};
    for (std::size_t i = 0; i < at.size(); ++i)
        step.values["at" + std::to_string(i)] = at[i];
    return step;
}

/** A circuit board of 80 x 40 with a mounting hole (#116). */
eval::Step circuit_board() {
    auto step = steps::picking("board", 1, {});
    const auto form = core::electronics::typed_form(80, 40, 3, 1.6, {{"drill-1", {10, 10}, 3.2}});
    step.references["form"] = core::electronics::solid_text(std::get<core::electronics::BoardForm>(form));
    return step;
}

/** The same board, typed from measurements. */
eval::Step typed_board() {
    auto step = circuit_board();
    step.id = "reference_board-1";
    step.type = "reference_board";
    step.values = {{"at0", 1}, {"at4", 1}, {"at8", 1}};
    return step;
}

/** The same board, milled from imported layers (#100). */
eval::Step milled_board() {
    auto step = typed_board();
    step.id = "milled_board-1";
    step.type = "milled_board";
    return step;
}

/** A plate with a standoff that has a hole for its insert, and a corner support beside a board without holes. */
eval::Step mounting_plate() {
    using features::joint::Piece;
    auto step = steps::picking("mounting_plate", 1, {});
    step.values = {{"x", 40}, {"y", 20}, {"z", 0}, {"length", 80}, {"width", 40}, {"thickness", 3}};
    const kernel::Vec3 across{1, 0, 0}, along{0, 1, 0};
    step.references["add"] = core::electronics::pieces_text({{.part = "a/standoff-1", .from = {20, 20, 3}, .to = {20, 20, 8}, .u = across, .v = along, .wide = 7, .high = 7, .round = true},
                                                             {.part = "b/corner-1", .from = {50, 20, 3}, .to = {50, 20, 9}, .u = across, .v = along, .wide = 4, .high = 4}});
    step.references["cut"] = core::electronics::pieces_text({{.part = "a/hole-1", .from = {20, 20, 4}, .to = {20, 20, 8}, .u = across, .v = along, .wide = 3.5, .high = 3.5, .round = true},
                                                             {.part = "b/board", .from = {51, 21, 8}, .to = {51, 21, 12}, .u = across, .v = along, .wide = 4, .high = 4}});
    return step;
}

/** The base of a case for that board, with a standoff and a notch in its wall; or its lid, with a post and a hole for a screw (#122). */
eval::Step enclosure(bool lid) {
    using features::joint::Piece;
    auto step = steps::picking(lid ? core::electronics::BOARD_ENCLOSURE_LID : core::electronics::BOARD_ENCLOSURE, 1, {});
    const auto form = core::electronics::typed_form(80, 40, 3, 1.6, {});
    step.references["outline"] = json::write(core::electronics::rim_json(std::get<core::electronics::BoardForm>(form).shape.outer));
    step.values = {{"at0", 1}, {"at4", 1}, {"at8", 1}, {"wall", 2}, {"clearance", 1}, {"floor", -5}, {"top", 12}, {"slip", 0.2}, {"lip", lid ? 1.8 : 0}};
    const kernel::Vec3 across{1, 0, 0}, along{0, 1, 0};
    const double from = lid ? 12 : -7, to = lid ? 14 : 0;
    step.references["add"] = core::electronics::pieces_text({{.part = "stand-1", .from = {10, 10, from}, .to = {10, 10, to}, .u = across, .v = along, .wide = 7, .high = 7, .round = true}});
    step.references["cut"] = core::electronics::pieces_text({{.part = "bore-1", .from = {10, 10, from + 1}, .to = {10, 10, to + 1}, .u = across, .v = along, .wide = 3.5, .high = 3.5, .round = true}});
    step.references["notches"] = core::electronics::pieces_text({{.part = "notch-usb", .from = {38, 0, 4}, .to = {45, 0, 4}, .u = {0, 1, 0}, .v = {0, 0, 1}, .wide = 12, .high = 6, .round = true}});
    return step;
}

/** Openings in the plate for a button and a cross, with their chamfers (#122). */
eval::Step openings() {
    auto step = steps::picking(core::electronics::BOARD_CUTOUTS, 2, {});
    step.references["body"] = "extrude-1";
    core::electronics::Cutouts all;
    all.controls = {{.cap = {.size = 6}, .id = "S1", .name = "A", .at = {10, 10}},
                    {.cap = {.shape = core::electronics::CapShape::cross, .size = 14, .arm = 5}, .id = "S2", .name = "Menu", .at = {30, 20}, .turn = 30}};
    step.references["openings"] = core::electronics::cutouts_text(all);
    step.values = {{"at0", 1}, {"at4", 1}, {"at8", 1}, {"at11", -5}};
    return step;
}

/** A push button on the bottom of a board. */
eval::Step button() {
    auto step = steps::picking("board_component", 1, {});
    step.data = std::make_shared<const std::string>(library::find_part(library::builtin_library(), "tactile-button")->text);
    step.references = {{"part", "tactile-button"}, {"side", "bottom"}, {"data", eval::text_of(eval::sha256(*step.data))}};
    step.values = {{"x", 10}, {"y", 5}, {"z", 0}, {"rotation", 90}};
    return step;
}

} // namespace

// R-HIST-004 TC-1
TEST(names, of_a_simple_part) {
    const auto index = built({plate()});
    expect_places(places(index), {{side(1), {40, 0, 5}}, {side(2), {80, 20, 5}}, {side(3), {40, 40, 5}}, {side(4), {0, 20, 5}},
                                  {BOTTOM, {40, 20, 0}}, {TOP, {40, 20, 10}}});
    const auto edges = names_of(index, Part::edge), corners = names_of(index, Part::corner);
    EXPECT_EQ(edges.size(), 12u);
    EXPECT_EQ(corners.size(), 8u);
    for (const auto &edge : edges)
        EXPECT_EQ(naming::split(edge).size(), 2u) << edge;
    for (const auto &corner : corners)
        EXPECT_EQ(naming::split(corner).size(), 3u) << corner;
    EXPECT_TRUE(edges.contains(naming::join({TOP, side(3)})));
    // The extrude that HackCAD has gives the same names to the same box.
    const auto real = built({{"extrude-1", "Extrude 1", "extrude", {{"width", 80}, {"depth", 40}, {"distance", 10}}, {}}});
    expect_places(places(real), places(index));
}

// R-HIST-004 TC-2
TEST(names, survive_edits_renames_and_reordering) {
    const auto vertical = naming::join({side(1), side(2)});
    const auto round = naming::made_from("fillet-2", vertical, "round");
    const auto part = [&](double width) {
        return std::vector{plate(width), steps::picking("fillet", 2, {steps::edge(side(1), side(2))}, 2), steps::hole(3, 20, 20, 10, 3, 4)};
    };
    const auto first = places(built(part(80)));
    ASSERT_EQ(first.size(), 9u);
    ASSERT_TRUE(first.contains(round));
    EXPECT_TRUE(first.contains("hole-3/point-1/bore"));
    EXPECT_TRUE(first.contains("hole-3/point-1/bottom"));

    const auto wide = places(built(part(120)));
    ASSERT_EQ(wide.size(), first.size());
    for (const auto &[name, place] : first)
        ASSERT_TRUE(wide.contains(name)) << name;
    EXPECT_NEAR(wide.at(side(2)).x, 120, 1e-6);
    EXPECT_NEAR(wide.at(round).x - first.at(round).x, 40, 1e-6);
    EXPECT_NEAR(wide.at("hole-3/point-1/bore").x, 20, 1e-6);

    auto renamed = part(80);
    renamed[0].name = "Base";
    expect_places(places(built(renamed)), first);
    auto moved = part(80);
    std::swap(moved[1], moved[2]);
    expect_places(places(built(moved)), first);
    for (const auto order : {kernel::Order::reversed, kernel::Order::shuffled}) {
        const steps::Reordered other(order);
        expect_places(places(built(part(80))), first);
        expect_places(places(built(moved)), first);
    }
}

// R-HIST-004 TC-3 (a)
TEST(names, of_a_divided_face) {
    const auto index = built({plate(), steps::outline(2, steps::rectangle(30, -5, 10, 50), 5, 10, "cut")});
    const auto pieces = index.find(Part::face, TOP);
    ASSERT_EQ(pieces.size(), 2u);
    const auto has = [&](std::uint32_t piece, const std::string &name) {
        const auto around = index.neighbours(Part::face, piece);
        return std::count(around.begin(), around.end(), name) > 0;
    };
    const auto left = has(pieces[0], side(4)) ? pieces[0] : pieces[1], right = pieces[0] + pieces[1] - left;
    EXPECT_TRUE(has(left, side(4)) && !has(left, side(2)));
    EXPECT_TRUE(has(right, side(2)) && !has(right, side(4)));
    EXPECT_EQ(*index.full_path(Part::face, left), TOP) << "told apart without a number";
    EXPECT_EQ(index.find(Part::face, steps::cap("extrude-2", "start")).size(), 1u) << "the floor of the slot, from the tool";
}

// R-HIST-004 TC-3 (b)
TEST(names, of_merged_faces) {
    const auto index = built({plate(), steps::outline(2, steps::rectangle(80, 0, 20, 30), 0, 15, "join")});
    const auto by_first = index.find(Part::face, side(1)), by_second = index.find(Part::face, side(1, "extrude-2"));
    ASSERT_EQ(by_first.size(), 1u);
    EXPECT_EQ(by_first, by_second);
    const auto edge = naming::join({side(1), BOTTOM}), same = naming::join({side(1, "extrude-2"), steps::cap("extrude-2", "start")});
    ASSERT_EQ(index.find(Part::edge, edge).size(), 1u);
    EXPECT_EQ(index.find(Part::edge, edge), index.find(Part::edge, same));
}

// R-HIST-004 C8 and C3: where two round holes meet are two edges between the same faces, with the same names around them.
TEST(names, of_parts_that_nothing_tells_apart_have_a_number_by_place) {
    const auto bore = [](int number, double x) { return steps::outline(number, steps::circle(x, 20, 8), -1, 12, "cut"); };
    const auto edge = naming::join({"extrude-2/circle-1/side", "extrude-3/circle-1/side"});
    for (const auto order : {kernel::Order::kernel, kernel::Order::reversed, kernel::Order::shuffled}) {
        const steps::Reordered other(order);
        const auto index = built({plate(), bore(2, 35), bore(3, 45)});
        const auto both = index.find(Part::edge, edge);
        ASSERT_EQ(both.size(), 2u);
        for (const auto one : both) {
            const bool front = kernel::looks(index.shape(), Part::edge, {one})->front().centre.y < 20;
            EXPECT_EQ(*index.full_path(Part::edge, one), edge + (front ? "#1" : "#2"));
        }
        EXPECT_TRUE(index.find(Part::edge, edge + "#1").empty()) << "a number is never enough to find a part";
        std::set<std::string> all;
        for (std::uint32_t i = 1; i <= index.count(Part::corner); ++i)
            EXPECT_TRUE(all.insert(*index.full_path(Part::corner, i)).second) << *index.full_path(Part::corner, i);
    }
}

// R-HIST-004 TC-4
TEST(names, of_copies) {
    const auto row = [](double nx) { return built({plate(), steps::pattern(2, nx, 2, 100, 60)}); };
    const auto three = places(row(3)), four = places(row(4));
    EXPECT_EQ(three.size(), 36u);
    EXPECT_EQ(four.size(), 48u);
    const std::string copy = "pattern-2/2,1/";
    for (const auto &name : {side(1), side(2), side(3), side(4), TOP, BOTTOM}) {
        ASSERT_TRUE(three.contains(copy + name)) << name;
        ASSERT_TRUE(four.contains(copy + name)) << name;
        EXPECT_NEAR(three.at(copy + name).x - three.at(name).x, 100, 1e-6);
        EXPECT_NEAR(three.at(copy + name).x, four.at(copy + name).x, 1e-6);
    }
}

/** A step that puts a triangle of 20 onto the top of the plate. */
eval::Step drawn(const char *type, const std::map<std::string, double> &values) {
    auto step = steps::picking(type, 2, {steps::face(TOP)});
    kernel::Profile triangle;
    triangle.outer = {kernel::Line{{0, 0}, {20, 0}}, kernel::Line{{20, 0}, {10, 20}}, kernel::Line{{10, 20}, {0, 0}}};
    step.data = std::make_shared<const std::string>(json::write(core::artwork::shapes_json({triangle})));
    step.references["source"] = "text";
    step.references["data"] = eval::text_of(eval::sha256(*step.data));
    step.values = {{"height", 1}};
    for (const auto &[name, value] : values)
        step.values[name] = value;
    return step;
}

// R-HIST-004 TC-5. A new type of step needs its small part here.
TEST(names, every_step_names_every_face) {
    const auto round = steps::edge(side(1), side(2));
    const std::map<std::string, std::vector<eval::Step>> parts{
        {"extrude", {{"extrude-1", "Extrude 1", "extrude", {{"width", 80}, {"depth", 40}, {"distance", 10}}, {}}}},
        {"stock_cut", {{"stock_cut-1", "Cut from stock 1", "stock_cut", {{"length", 80}, {"width", 40}, {"thickness", 18}, {"angle", 30}}, {}}}},
        {"stock_bar", {{"stock_bar-1", "Square tube 1", "stock_bar", {{"length", 80}, {"width", 40}, {"thickness", 40}, {"wall", 3}}, {{"form", "square_tube"}}}}},
        {"glue_up", {{"glue_up-1", "Panel from boards 1", "glue_up", {{"length", 80}, {"width", 40}, {"thickness", 18}, {"angle", 30}}, {}}}},
        // The parts of a cabinet and its drawers (#77) are boards that stand as their role says; the slides are two boxes of one body.
        {"cabinet", {{"cabinet-1", "Cabinet 1", "cabinet", {{"length", 80}, {"width", 40}, {"thickness", 18}}, {{"along", "z"}, {"up", "x"}}}}},
        {"panel", {{"panel-1", "Top", "panel", {{"length", 80}, {"width", 40}, {"thickness", 18}}, {{"along", "x"}, {"up", "z"}}}}},
        {"drawers", {{"drawers-1", "Drawers 1", "drawers", {{"length", 80}, {"width", 40}, {"thickness", 18}}, {{"along", "x"}, {"up", "y"}}}}},
        {"slides", {{"slides-1", "Slides 1", "slides", {{"length", 80}, {"width", 40}, {"thickness", 12}, {"x2", 100}}, {{"along", "y"}, {"up", "x"}}}}},
        {"outline", {plate(), steps::outline(2, steps::rounded(10, 10, 20, 20, 4), 5, 10, "join", {steps::circle(20, 20, 2)})}},
        {"hole", {plate(), steps::hole(2, 20, 20, 10, 3, 4)}},
        {"fillet", {plate(), steps::picking("fillet", 2, {round, steps::edge(side(1), TOP), steps::edge(side(2), TOP)}, 2)}},
        {"chamfer", {plate(), steps::picking("chamfer", 2, {round, steps::edge(side(1), TOP), steps::edge(side(2), TOP)}, 2)}},
        {"pattern", {plate(), steps::pattern(2, 2, 2, 80, 60)}},
        {"user", {plate(), steps::picking("user", 2, {steps::face(TOP)})}},
        {"revolve", {steps::revolve(1, steps::rectangle(0, 0, 10, 20), 90), steps::revolve(2, steps::circle(10, 10, 4), 360, "join")}},
        {"sweep", {plate(), steps::sweep(2, 4, {{"line-1", 10, 20}, {"arc-1", 50, 20, {57.07106781186548, 22.928932188134524}}, {"", 60, 30}}, 10, "join")}},
        {"loft", {steps::loft(1, {{steps::rectangle(-10, -10, 20, 20), 0}, {steps::circle(0, 0, 10), 30}})}},
        {"mirror", {plate(), steps::hole(2, 20, 20, 10, 3, 4), [] {
             auto mirrored = steps::picking("mirror", 3, {});
             mirrored.repeats = {"hole-2"};
             mirrored.references = {{"plane", "right"}};
             mirrored.values = {{"offset", 40}};
             return mirrored;
         }()}},
        // A combine with no other body leaves the body as it was; its names when it joins one are in mirror_test.
        {"combine", {plate(), [] {
             auto combined = steps::picking("combine", 2, {});
             combined.references = {{"operation", "join"}};
             return combined;
         }()}},
        {"idler_end", {plate(), steps::hole(2, 40, 20, 10, 11, 10), steps::hole(3, 24.5, 4.5, 10, 1.6, 10),
                       steps::hole(4, 55.5, 4.5, 10, 1.6, 10), steps::hole(5, 24.5, 35.5, 10, 1.6, 10),
                       steps::hole(6, 55.5, 35.5, 10, 1.6, 10), steps::picking("idler_end", 7, {})}},
        // A shell open at the top, and a draft of one side from the top plane (#41); their names are in shell_test and draft_test.
        {"shell", {plate(), [] {
             auto hollowed = steps::picking("shell", 2, {steps::face(TOP)});
             hollowed.values = {{"wall", 2}};
             return hollowed;
         }()}},
        {"draft", {plate(), [] {
             auto leaned = steps::picking("draft", 2, {steps::face(side(1))});
             leaned.references = {{"faces", "1"}, {"pull", "top"}};
             leaned.values = {{"angle", 2}};
             return leaned;
         }()}},
        // The back half of a plate split in the middle with two pins, and the lip of a closed shell split at half its height
        // (#44); the front halves, the groove and the names both halves keep are in split_test.
        {"split", {plate(), [] {
             auto halved = steps::picking("split", 2, {});
             halved.references = {{"plane", "right"}, {"side", "back"}};
             halved.values = {{"offset", 40}, {"clearance", 0.2}, {"pinDiameter", 4}, {"pinLength", 5}, {"pins", 2}};
             return halved;
         }()}},
        {"lip", {plate(), [] {
             auto hollowed = steps::picking("shell", 2, {});
             hollowed.values = {{"wall", 2}};
             return hollowed;
         }(), [] {
             auto lip = steps::picking("lip", 3, {});
             lip.references = {{"plane", "top"}, {"side", "lip"}};
             lip.values = {{"offset", 5}, {"wall", 2}, {"clearance", 0.2}, {"nozzle", 0.4}};
             return lip;
         }()}},
        // A socket in the top of the plate for a block of a body before it, and a test piece of the plate's slip fit (#45); the
        // block is the first body of the socket's part, built below. Their names are in fit_test.
        {"socket", {plate(), [] {
             auto pocket = steps::picking("socket", 3, {steps::face(TOP)});
             pocket.references = {{"body", "extrude-1"}, {"holds", "extrude-2"}, {"fit", "slip"}};
             pocket.values = {{"gap", 0.1}, {"depth", 5}};
             pocket.uses = {"extrude-2"};
             return pocket;
         }()}},
        {"fit_piece", {plate(), [] {
             auto piece = steps::picking("fit_piece", 2, {});
             piece.references = {{"body", "extrude-1"}, {"holds", "extrude-1"}, {"fit", "slip"}};
             piece.values = {{"gap", 0.1}, {"index", 0}};
             return piece;
         }()}},
        // A square groove round two top edges of the plate that meet at a corner (#47); its names are in edge_profile_test.
        {"edge_profile", {plate(), steps::edge_profile(2, steps::rectangle(0, 0, 2, 2), {naming::join({side(1), TOP}), naming::join({side(2), TOP})})}},
        {"push_pull", {plate(), [] {
             auto pushed = steps::picking("push_pull", 2, {steps::face(TOP, naming::Takes::several)});
             pushed.values = {{"distance", 3}};
             return pushed;
         }()}},
        // The catches of two snap fits in a plate shelled open at the top, a hinge to a block beside the plate and a spring to
        // a block above it (#136); the block is the other body, built below. The hooks' names and the rest are in flex_test.
        {"snap_fit", {plate(), [] {
             auto hollowed = steps::picking("shell", 2, {steps::face(TOP)});
             hollowed.values = {{"wall", 2}};
             return hollowed;
         }(), [] {
             auto catches = steps::picking("snap_fit", 3, {});
             catches.references = {{"side", "catch"}};
             catches.values = {{"number", 2}, {"width", 8}, {"thickness", 1.6}, {"overlap", 0.3}, {"clearance", 0.2}, {"nozzle", 0.4}, {"strain", 2}};
             return catches;
         }()}},
        {"living_hinge", {plate(), [] {
             auto hinge = steps::picking("living_hinge", 2, {});
             hinge.values = {{"thickness", 0.5}, {"nozzle", 0.4}};
             hinge.uses = {"extrude-2"};
             return hinge;
         }()}},
        {"spring", {plate(), [] {
             auto spring = steps::picking("spring", 2, {});
             spring.references = {{"direction", "-z"}, {"shown", "released"}};
             spring.values = {{"turns", 4}, {"travel", 10}, {"thickness", 0.8}, {"clearance", 0.4}, {"nozzle", 0.4}, {"width", 10}};
             spring.uses = {"extrude-2"};
             return spring;
         }()}},
        // The tenon of a rail that ends on a post (#76); the names of the mortise and of the other joints are in joint_test.
        {"joint", {plate(), [] {
             auto tenon = steps::picking("joint", 3, {});
             tenon.references = {{"kind", "tenon"}, {"side", "second"}, {"first", "extrude-2"}, {"second", "extrude-1"}, {"body", "extrude-1"}};
             tenon.values = {{"length", 15}, {"shoulder", 4}};
             tenon.uses = {"extrude-2"};
             return tenon;
         }()}},
        // A leg of 40 from a square blank, square down to 10 and round below (#79).
        {"turning", {steps::outline(1, steps::rectangle(-10, -10, 20, 20), -40, 40), [] {
             auto turned = steps::revolve(2, steps::rectangle(0, -40, 8, 30), 360, "intersect");
             turned.type = "turning";
             turned.id = "turning-2";
             turned.values = {{"side", 20}, {"square", 10}};
             return turned;
         }()}},
        // The diffuser of a round window in a thin plate, a body of its own (#137); the plate is the other body, built below.
        // Its faces by an opening of another shape are in diffuser_test.
        {"diffuser", {[] {
             auto filled = steps::picking("diffuser", 1, {});
             filled.references = {{"edgeBody", "extrude-2"},
                                  {"edge", naming::join({"extrude-2/circle-1/side", steps::cap("extrude-2", "end")})},
                                  {"material", "Translucent white"}};
             filled.values = {{"thickness", 1.2}, {"inset", 0.2}};
             filled.uses = {"extrude-2"};
             return filled;
         }()}},
        // A triangle engraved into the top of the plate, and as the pocket of an inlay (#80); the insert is in inlay_test.
        {"artwork", {plate(), drawn("artwork", {{"depth", 1}})}},
        {"inlay", {plate(), drawn("inlay", {{"depth", 3}, {"gap", 0.127}, {"bit", 3.175}})}},
        // A ramp carved down from the origin, a body of its own (#98).
        {"carved_relief", {[] {
             core::carving::Depths ramp{.columns = 5, .rows = 4, .samples = {}, .across = 5, .down = 4};
             for (std::size_t i = 0; i < 20; ++i)
                 ramp.samples.push_back(static_cast<std::uint16_t>(i % 5 * 16'000));
             auto carved = steps::picking("carved_relief", 1, {});
             carved.data = std::make_shared<const std::string>(core::carving::kept_text(ramp));
             carved.references = {{"data", eval::text_of(eval::sha256(*carved.data))}, {"high", "white"}};
             carved.values = {{"width", 40}, {"depth", 5}, {"base", 2}};
             return carved;
         }()}},
        // A block that came from a file (#53); that its names stay is in import_test.
        {"import", {[] {
             eval::Cache cache;
             auto imported = steps::picking("import", 1, {});
             imported.data = std::make_shared<const std::string>(*kernel::shape_text(steps::build({plate()}, cache).solid->shape));
             imported.references = {{"kind", "shape"}, {"data", eval::text_of(eval::sha256(*imported.data))}};
             return imported;
         }()}},
        // A disc magnet from the library (#56), a body of its own, and its footprint pressed into the top of the plate; the names
        // of the part's own faces are in insert_test.
        {"library_part", {magnet("library_part", 1)}},
        {"footprint", {plate(), magnet("footprint", 2)}},
        {"footprint_copies", {plate(), magnet("footprint_copies", 2)}},
        // A circuit board and a part on it (#116); their names after a change are in board_test.
        {"board", {circuit_board()}},
        {"board_component", {button()}},
        {"reference_board", {typed_board()}},
        {"milled_board", {milled_board()}},
        {"mounting_plate", {mounting_plate()}},
        {"board_enclosure", {enclosure(false)}},
        {"board_enclosure_lid", {enclosure(true)}},
        {"board_cutouts", {plate(), openings()}},
        // A printed gear with the bore for a flat shaft, and the holes for its motor (#109).
        {"gear", {[] {
             auto gear = steps::picking("gear", 1, {});
             gear.values = {{"module", 1}, {"teeth", 20}, {"angle", 20}, {"width", 8}, {"backlash", 0.22}, {"bore", 5}, {"flat", 4.5}};
             return gear;
         }()}},
        {"gear_mount", {plate(), motor_holes()}},
        // The cut that the shape of another part goes into, from the sketch of a joint (#106); the shape itself is made as an extrude.
        {"interface", {plate(), [] {
             auto cut = steps::revolve(2, steps::rectangle(20, 10, 20, 20), 360);
             cut.type = "interface";
             cut.id = "interface-2";
             cut.references["operation"] = "cut";
             cut.references["plane"] = R"({"normal":[0,0,1],"origin":[0,0,10],"x":[1,0,0]})";
             cut.references["reverse"] = "yes";
             cut.values = {{"depth", 5}, {"grow", 0.2}};
             return cut;
         }()}},
    };
    // The other body of a step that uses one, built before the plate.
    const std::map<std::string, eval::Step> others{{"socket", steps::outline(2, steps::rectangle(30, 10, 20, 20), 5, 10)},
                                                   {"living_hinge", steps::outline(2, steps::rectangle(85, 0, 40, 40), 0, 10)},
                                                   {"spring", steps::outline(2, steps::rectangle(25, 10, 30, 20), 40, 5)},
                                                   {"joint", steps::outline(2, steps::rectangle(80, 0, 40, 40), -40, 80)},
                                                   {"diffuser", steps::outline(2, steps::rectangle(0, 0, 60, 40), 0, 2, "new", {steps::circle(30, 20, 8)})}};
    for (const auto &[type, code] : steps::types()) {
        if (type == "teststep")
            continue;
        ASSERT_TRUE(parts.contains(type)) << "Give the type " << type << " a small part in this test.";
        eval::Cache cache;
        auto body = steps::build(parts.at(type), cache);
        if (const auto found = others.find(type); found != others.end()) {
            const eval::How how{cache, steps::types()};
            const auto both = eval::evaluate({{{"extrude-2", "part-1", {found->second}}, {"extrude-1", "part-1", parts.at(type)}}}, how);
            ASSERT_TRUE(both);
            body = both->bodies.back();
        }
        ASSERT_TRUE(body.up_to_date) << type << ": " << (body.steps.back().failure ? body.steps.back().failure->reason : "");
        EXPECT_EQ(body.steps.back().unnamed, 0u) << type;
        for (const auto &face : body.solid->faces) {
            EXPECT_FALSE(face.empty()) << type;
            for (const auto &name : face)
                EXPECT_FALSE(naming::is_weak(name)) << type << " " << name;
        }
    }
    // A step that forgets a face. The shell writes the count into the log (rebuild_test).
    auto faulty = steps::picking("teststep", 1, {});
    eval::Cache cache;
    const auto body = steps::build({plate(), faulty}, cache);
    ASSERT_TRUE(body.up_to_date);
    EXPECT_EQ(body.steps.back().unnamed, 1u);
    EXPECT_EQ(steps::index_of(body).find(Part::face, "teststep-1/unnamed#1").size(), 1u);
}

// Part + mount (R-ASM-007): what a mount adds to the plate and takes away.
TEST(names, of_a_mount) {
    auto mount = magnet("footprint", 2);
    auto file = *json::parse(*mount.data);
    std::get<json::Object>(file.content)["mount"] = *json::parse(
        R"({"name":"Cup","add":[{"shape":"cylinder","diameter":"12 mm","top":"4 mm","depth":"4 mm","x":"0 mm","y":"0 mm"}],)"
        R"("cut":[{"shape":"cylinder","diameter":"6 mm","top":"4 mm","depth":"4 mm","x":"0 mm","y":"0 mm"}]})");
    mount.data = std::make_shared<const std::string>(json::write(file));
    mount.references["data"] = eval::text_of(eval::sha256(*mount.data));
    mount.references["mount"] = "yes";
    const auto all = names_of(built({plate(), mount}), Part::face);
    EXPECT_EQ(std::ranges::count_if(all, [](const std::string &name) { return name.find("footprint-2/") != std::string::npos; }), 5);
    EXPECT_TRUE(std::ranges::none_of(all, [](const std::string &name) { return naming::is_weak(name); }));
}

// A corner of three fillets, and names of names that do not grow without end.
TEST(names, of_rounded_edges_and_corners) {
    const auto three = built({plate(), steps::picking("fillet", 2, {steps::edge(side(1), side(2)), steps::edge(side(1), TOP), steps::edge(side(2), TOP)}, 2)});
    const auto all = names_of(three, Part::face);
    EXPECT_EQ(all.size(), 10u);
    EXPECT_TRUE(all.contains("fillet-2/(" + naming::join({side(1), side(2), TOP}) + ")/corner"));
    std::string name = TOP;
    for (int i = 2; i < 40; ++i)
        name = naming::made_from("fillet-" + std::to_string(i), naming::join({name, side(1)}), "round");
    EXPECT_LT(name.size(), 400u);
}

// R-HIST-004 TC-6: a later rule, with a migration. The file is in files_test.cpp.
TEST(names, stored_ones_follow_a_new_rule) {
    auto scheme = naming::current_scheme();
    const auto now = scheme.version();
    scheme.upgrades.push_back([](const std::string &path) {
        const auto at = path.rfind("/side");
        return at == std::string::npos ? path : path.substr(0, at) + "/wall";
    });
    auto edge = *json::parse(R"({"list":[{"feature":"extrude-1","path":"extrude-1/line-2/side+extrude-1/line-3/side",
        "seen":{"neighbours":["extrude-1/line-1/side"]}}],"path":"/a/side"})");
    naming::upgrade_names(edge, now, scheme);
    EXPECT_EQ(json::write(edge), json::write(*json::parse(R"({"list":[{"feature":"extrude-1",
        "path":"extrude-1/line-2/wall+extrude-1/line-3/wall","seen":{"neighbours":["extrude-1/line-1/wall"]}}],"path":"/a/side"})")))
        << "a path of a file is no name";
    const auto same = json::write(edge);
    naming::upgrade_names(edge, scheme.version(), scheme);
    EXPECT_EQ(json::write(edge), same);
}

// R-HIST-006 C3
TEST(names, in_words) {
    EXPECT_EQ(naming::words(Part::face, TOP), "Top face");
    EXPECT_EQ(naming::words(Part::face, side(3)), "Side 3");
    EXPECT_EQ(naming::words(Part::edge, naming::join({side(3), TOP})), "Edge between Top face and Side 3");
    EXPECT_EQ(naming::words(Part::corner, naming::join({side(3), side(4), TOP})), "Corner of Top face, Side 3 and Side 4");
    EXPECT_EQ(naming::words(Part::face, "pattern-9/2,1/" + side(3)), "Side 3 of copy 2,1");
    EXPECT_EQ(naming::words(Part::face, naming::made_from("fillet-2", naming::join({side(1), TOP}), "round")), "Rounded edge");
    EXPECT_EQ(naming::words(Part::face, "extrude-1/unnamed#2"), "Face without a name");
    EXPECT_EQ(naming::words_for_step("extrude-3"), "Extrude 3");
}
