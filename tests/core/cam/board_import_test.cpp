#include "board_milling_work.h"
#include "core/cam/board_layers.h"
#include "core/cam/milled_board.h"

#include <cmath>
#include <string>
#include <variant>
#include <vector>

using namespace board_milling_work;
using board_files::field;
using board_files::file;
using board_files::files;
using board_files::Hole;
using board_files::pad;
using board_files::trace;

namespace {

Layers little_board() { return {.top = Copper{pad({10, 8}, 2), trace({{10, 8}, {30, 8}}, 1)}, .holes = {{{10, 8}, 1}}}; }

cam::ImportedBoard good(const json::Object &args) {
    auto read = cam::import_board(cam::layers_in({args}), core::Units::mm);
    if (const auto *note = std::get_if<cam::LayerNote>(&read))
        throw std::runtime_error(note->layer + ": " + note->text);
    return std::get<cam::ImportedBoard>(std::move(read));
}
cam::LayerNote bad(const json::Object &args) {
    auto read = cam::import_board(cam::layers_in({args}), core::Units::mm);
    if (const auto *note = std::get_if<cam::LayerNote>(&read))
        return *note;
    ADD_FAILURE() << "no refusal";
    return {};
}
std::string notes_of(const cam::ImportedBoard &board) {
    std::string all;
    for (const auto &note : board.notes)
        all += note.layer + ": " + note.text + "\n";
    return all;
}
bool says(const cam::ImportedBoard &board, const std::string &words) { return notes_of(board).find(words) != std::string::npos; }
std::string svg(const std::string &inside) { return R"(<svg xmlns="http://www.w3.org/2000/svg" width="40mm" height="30mm" viewBox="0 0 40 30">)" + inside + "</svg>"; }

/** Whether a point of the board from 0,0 is copper. */
bool copper_at(const Copper &copper, double x, double y) { return random_copper::off(copper, {x - 20, y - 15}) < 0; }

} // namespace

// trace: R-CAM-035.TC-4, C2
TEST(board_import, an_open_outline_is_named_with_its_place) {
    auto board = little_board();
    board.outline = std::vector<board_files::Line>{{{0, 0}, {40, 0}, {40, 30}, {0, 30}, {0, 0.3}}};
    for (const std::string kind : {"svg", "dxf"}) {
        const auto note = bad(files(board, kind));
        EXPECT_EQ(note.layer, "outline");
        EXPECT_NE(note.text.find("0.3 mm"), std::string::npos) << note.text;
        ASSERT_TRUE(note.at);
        EXPECT_NEAR(note.at->x, 0, 0.01);
        BoardMill work;
        const auto said = work.import(files(board, kind));
        EXPECT_EQ(said.rfind("Outline: ", 0), 0U) << said;
        EXPECT_TRUE(work.document().snapshot()->jobs.empty());
    }
}

// trace: R-CAM-035.C2
TEST(board_import, what_nobody_can_mill_is_refused_with_its_layer) {
    auto board = little_board();
    board.outline = std::vector<board_files::Line>{{{0, 0}, {40, 30}, {40, 0}, {0, 30}, {0, 0}}};
    EXPECT_NE(bad(files(board)).text.find("crosses"), std::string::npos) << bad(files(board)).text;
    // Copper over the edge, a hole outside, two outlines, no copper, no outline.
    board = little_board();
    board.top->push_back(trace({{30, 8}, {44, 8}}, 1));
    EXPECT_EQ(bad(files(board)).layer, "top");
    board = little_board();
    board.holes.push_back({{50, 5}, 1});
    EXPECT_EQ(bad(files(board)).layer, "holes");
    auto args = files(little_board());
    args.insert_or_assign("top", file("top.svg", svg("")));
    EXPECT_EQ(bad(args).layer, "top");
    args = files(little_board());
    args.erase("outline");
    EXPECT_EQ(bad(args).layer, "outline");
    args = files(little_board());
    args.erase("top");
    EXPECT_EQ(bad(args).layer, "");
    // A copper area that crosses itself, and a file that is something else.
    args = files(little_board());
    args.insert_or_assign("top", file("top.svg", svg(R"(<path fill="red" d="M5 5L20 20L20 5L5 20Z"/>)")));
    EXPECT_EQ(bad(args).layer, "top");
    args.insert_or_assign("top", file("top.svg", "G21 G90"));
    EXPECT_EQ(bad(args).layer, "top");
    args.insert_or_assign("top", file("top.gbr", "%FSLAX46Y46*%"));
    EXPECT_EQ(bad(args).layer, "top");
}

// trace: R-CAM-035.C1
TEST(board_import, every_unit_gives_the_same_board) {
    const auto one = good(files(little_board())).board;
    EXPECT_NEAR(one.form.shape.width, 40, 1e-6);
    EXPECT_NEAR(one.form.shape.height, 30, 1e-6);
    ASSERT_EQ(one.form.holes.size(), 1U);
    EXPECT_NEAR(one.form.holes[0].shape.core[0].x, -10, 1e-6);
    EXPECT_NEAR(one.form.holes[0].shape.core[0].y, -7, 1e-6);
    for (const auto &[kind, unit] : {std::pair{"svg", "in"}, {"dxf", "mm"}, {"dxf", "in"}}) {
        const auto other = good(files(little_board(), kind, unit)).board;
        EXPECT_NEAR(other.form.shape.width, 40, 0.001) << kind << unit;
        EXPECT_NEAR(other.form.holes[0].shape.radius, 0.5, 0.001) << kind << unit;
        for (double x = 1; x < 40; x += 0.37)
            for (double y = 5; y < 11; y += 0.23)
                if (const double off = random_copper::off(one.top, {x - 20, y - 15}); std::abs(off) > 0.01)
                    EXPECT_EQ(off < 0, copper_at(other.top, x, y)) << kind << unit << x << "," << y;
    }
    // Without a unit HackCAD asks, and takes the answer.
    for (const std::string kind : {"svg", "dxf"}) {
        auto args = files(little_board(), kind, "");
        const auto note = bad(args);
        EXPECT_TRUE(note.needs_unit) << note.text;
        for (auto &[layer, value] : args)
            std::get<json::Object>(value.content).insert_or_assign("unit", text("mm"));
        EXPECT_NEAR(good(args).board.form.shape.width, 40, 0.001) << kind;
        for (auto &[layer, value] : args)
            std::get<json::Object>(value.content).insert_or_assign("unit", text("in"));
        EXPECT_FALSE(bad(args).text.empty()) << kind; // a board of 40 in
    }
}

// trace: R-CAM-035.C1
TEST(board_import, nested_copper_and_areas) {
    // An area with a window, in it a ring, in that a pad: copper, free, copper, free, copper.
    const auto square = [](double from, double to) { return board_files::Line{{from, from}, {to, from}, {to, to}, {from, to}}; };
    Layers board{.top = Copper{field({square(2, 28), square(6, 24)}), field({square(8, 22), square(11, 19)}), pad({15, 15}, 3)}};
    for (const std::string kind : {"svg", "dxf"}) {
        const auto read = good(files(board, kind)).board;
        for (const auto &[at, wanted] : {std::pair{4.0, true}, {7.0, false}, {9.5, true}, {12.0, false}, {14.5, true}})
            EXPECT_EQ(copper_at(read.top, at, 15), wanted) << kind << " " << at;
        const auto net = cam::nets_of(read.top);
        EXPECT_EQ(std::set(net.begin(), net.end()).size(), 3U) << kind;
        BoardMill work;
        ASSERT_EQ(work.import(files(board, kind)), "");
        const auto program = work.program();
        const auto &isolation = program.setups[0].operations[0];
        const auto part = cam::place(*work.document().snapshot(), work.job().body, work.job().blank).part.value();
        const auto copper = moved(*board.top, [&](Spot p) {
            const auto at = program.setups[0].frame.in_machine({part.low.x + p.x, part.low.y + p.y, 0});
            return Spot{at.x, at.y};
        });
        const auto judged = judge(isolation, copper, {0, 1, 2}, 0.1536, 0.04);
        EXPECT_LT(judged.deepest, 0.006) << kind;
        EXPECT_TRUE(judged.joined.empty()) << kind;
    }
    // As some programs save an area with a window: one line that goes in and back out on the same way.
    auto args = files(board);
    args.insert_or_assign("top", file("top.svg", svg(R"(<path fill="red" d="M2 2L28 2L28 28L2 28L2 15L6 15L6 24L24 24L24 6L6 6L6 15L2 15Z"/>)")));
    const auto slit = good(args).board;
    EXPECT_TRUE(copper_at(slit.top, 4, 14.9) && copper_at(slit.top, 4, 15.1) && copper_at(slit.top, 26, 15));
    EXPECT_FALSE(copper_at(slit.top, 15, 15));
}

// trace: R-CAM-036.C3
TEST(board_import, the_bottom_may_be_drawn_from_below) {
    const Layers board{.bottom = Copper{pad({10, 8}, 2), trace({{10, 8}, {10, 25}}, 1)}, .holes = {{{10, 8}, 1}, {{10, 25}, 0.8}, {{12, 20}, 0.8}}};
    const auto above = good(files(board)).board;
    EXPECT_TRUE(copper_at(above.bottom, 10, 20));
    // The same file mirrored, as one that shows the board turned over.
    auto mirrored = board;
    for (auto &shape : *mirrored.bottom)
        for (auto &line : shape.lines)
            for (auto &p : line)
                p.x = 40 - p.x;
    auto args = files(board);
    args.insert_or_assign("bottom", files(mirrored).at("bottom"));
    const auto wrong = good(args);
    EXPECT_TRUE(says(wrong, "other way round")) << notes_of(wrong);
    args.insert_or_assign("bottomFromBelow", json::Value{true});
    const auto below = good(args);
    EXPECT_FALSE(says(below, "way round") || says(below, "cannot tell")) << notes_of(below);
    EXPECT_TRUE(copper_at(below.board.bottom, 10, 20));
    EXPECT_FALSE(copper_at(below.board.bottom, 30, 20));
}

// trace: R-CAM-035.C1
TEST(board_import, a_board_is_kept_in_the_file_and_can_be_undone) {
    BoardMill work;
    ASSERT_EQ(work.import(files(little_board())), "");
    const auto before = work.document().snapshot();
    const auto read = core::read(core::write(*before));
    ASSERT_TRUE(std::holds_alternative<core::Model>(read)) << std::get<core::Refusal>(read).reason;
    const auto &again = std::get<core::Model>(read);
    EXPECT_EQ(core::write(again), core::write(*before));
    const auto body = before->jobs[0]->body;
    ASSERT_TRUE(cam::board_copper(again, body));
    EXPECT_EQ(cam::text_of(*cam::board_copper(again, body)->board), cam::text_of(*cam::board_copper(*before, body)->board));
}

// trace: R-CAM-035.C1
TEST(board_import, what_the_files_hold_before_the_board_is_made) {
    const BoardMill work{};
    const auto shown = work.view("board_import", {json::Object{{"args", {files(little_board())}}}});
    EXPECT_NE(word(shown, "size").find("40 mm"), std::string::npos) << json::write(shown);
    EXPECT_EQ(list(shown, "holes").size(), 1U);
    auto args = files(little_board());
    args.erase("outline");
    EXPECT_EQ(word(*work.view("board_import", {json::Object{{"args", {args}}}}).member("problem"), "layer"), "outline");
}

namespace {

/** The little board with another file for a layer. */
json::Object with(const std::string &layer, const std::string &inside) {
    auto args = files(little_board());
    args.insert_or_assign(layer, file(layer + ".svg", svg(inside)));
    return args;
}
json::Object with_dxf(const std::string &layer, const std::string &entities) {
    auto args = files(little_board(), "dxf");
    args.insert_or_assign(layer, file(layer + ".dxf", "0\nSECTION\n2\nHEADER\n9\n$INSUNITS\n70\n4\n0\nENDSEC\n0\nSECTION\n2\nENTITIES\n" + entities + "0\nENDSEC\n0\nEOF\n"));
    return args;
}

/** The same files with what the member says about the lines of a layer. */
json::Object meant(json::Object args, const std::string &layer, const std::string &lines) {
    auto one = *args.at(layer).as<json::Object>();
    one.insert_or_assign("lines", json::Value{lines});
    args.insert_or_assign(layer, json::Value{std::move(one)});
    return args;
}

const std::string PAD = R"(<circle cx="10" cy="22" r="1"/>)"; // around the hole, which is at 10, 8 from below
const std::string PAD_DXF = "0\nCIRCLE\n8\n0\n10\n10\n20\n8\n40\n1\n";
const std::string HATCH = "0\nHATCH\n8\n0\n10\n0\n20\n0\n91\n1\n10\n20\n20\n10\n10\n24\n20\n10\n10\n24\n20\n14\n";

} // namespace

// trace: R-CAM-035.TC-5, C11
TEST(board_import, filled_shapes_that_are_not_read_refuse_a_copper_layer) {
    const auto hatch = bad(with_dxf("top", PAD_DXF + HATCH));
    EXPECT_EQ(hatch.layer, "top");
    EXPECT_NE(hatch.text.find("HATCH"), std::string::npos) << hatch.text;
    ASSERT_TRUE(hatch.at);
    EXPECT_NEAR(hatch.at->x, 20, 1e-6);
    EXPECT_NEAR(hatch.at->y, 10, 1e-6);
    EXPECT_NE(bad(with_dxf("top", PAD_DXF + "0\nCIRCLE\n8\n0\n10\n20\n20\n8\n40\n1\n210\n1\n230\n0\n")).text.find("not flat"), std::string::npos);
    EXPECT_NE(bad(with_dxf("top", PAD_DXF + "0\nREGION\n8\n0\n")).text.find("REGION"), std::string::npos);
    EXPECT_NE(bad(with_dxf("top", PAD_DXF + "0\nLWPOLYLINE\n8\n0\n10\n20\n20\n8\n40\n1\n41\n2\n10\n30\n20\n8\n")).text.find("not equally wide"), std::string::npos);
    EXPECT_NE(bad(with("top", PAD + R"(<g clip-path='url(#c)'><rect x="20" y="10" width="5" height="5"/></g>)")).text.find("clip path"), std::string::npos);
    EXPECT_NE(bad(with("top", PAD + R"(<rect mask='url(#c)' x="20" y="10" width="5" height="5"/>)")).text.find("mask"), std::string::npos);
    // What is no copper is a note, and so is anything in the other layers.
    const auto point = good(with_dxf("top", PAD_DXF + "0\nDIMENSION\n8\n0\n10\n3\n20\n4\n"));
    EXPECT_TRUE(says(point, "DIMENSION")) << notes_of(point);
    EXPECT_TRUE(says(good(with("top", PAD + R"(<rect opacity="0.5" x="20" y="10" width="5" height="5"/>)")), "transparent"));
    auto args = with_dxf("holes", "0\nCIRCLE\n8\n0\n10\n10\n20\n8\n40\n0.5\n" + HATCH);
    EXPECT_TRUE(says(good(args), "holes: ") && says(good(args), "HATCH")) << notes_of(good(args));
}

// trace: R-CAM-035.C2
TEST(board_import, solids_and_dots_are_copper) {
    const auto solid = good(with_dxf("top", PAD_DXF + "0\nSOLID\n8\n0\n10\n20\n20\n10\n11\n24\n21\n10\n12\n20\n22\n14\n13\n24\n23\n14\n")).board;
    EXPECT_TRUE(copper_at(solid.top, 20.1, 13.9) && copper_at(solid.top, 23.9, 10.1) && copper_at(solid.top, 22, 12));
    EXPECT_FALSE(copper_at(solid.top, 25, 12));
    const auto dots = good(with("top", PAD + R"(<g fill="none" stroke="black" stroke-width="2"><path stroke-linecap="round" d="M20 10h0"/><path stroke-linecap="square" d="M30 10z"/></g>)")).board;
    EXPECT_TRUE(copper_at(dots.top, 20.95, 20) && copper_at(dots.top, 30.95, 20.95));
    EXPECT_FALSE(copper_at(dots.top, 20.9, 20.9));
    // The pads of a layer that has nothing else, and what is transparent is none.
    EXPECT_EQ(good(with("top", R"(<path fill="none" stroke="black" stroke-width="2" stroke-linecap="round" d="M10 22h0M20 10h0"/>)")).board.top.size(), 2U);
    EXPECT_FALSE(copper_at(good(with("top", PAD + R"(<rect fill-opacity="0" x="20" y="10" width="5" height="5"/>)")).board.top, 22, 18));
}

// trace: R-CAM-035.TC-6, C12
TEST(board_import, white_over_copper_is_refused_but_for_drill_marks) {
    const std::string plane = R"(<rect x="2" y="2" width="36" height="26"/>)", mark = R"(<circle cx="10" cy="22" r="0.4" fill="white"/>)";
    for (const std::string white : {R"(<circle cx="20" cy="10" r="2" fill="#fff"/>)", R"(<path d="M15 5v20" stroke="white" stroke-width="0.5"/>)", R"(<rect x="10" y="10" width="5" height="5" fill="white"/>)",
                                    R"(<circle cx="10" cy="22" r="1.5" fill="white"/>)"}) {
        const auto note = bad(with("top", plane + white));
        EXPECT_NE(note.text.find("white"), std::string::npos) << note.text;
        EXPECT_TRUE(note.at) << white;
    }
    // A white line around a shape takes a strip of it away.
    EXPECT_NE(bad(with("top", PAD + R"(<rect x="20" y="10" width="5" height="5" stroke="white" stroke-width="0.5"/>)")).text.find("white"), std::string::npos);
    // White in every spelling: as copper it would fill the gap and join the nets.
    for (const std::string white : {"White", "#FFFfff", "#ffffffff", "rgba(255,255,255,1)", "rgb(255 255 255)"})
        EXPECT_NE(bad(with("top", plane + R"(<circle cx="20" cy="10" r="2" fill=")" + white + R"("/>)")).text.find("white"), std::string::npos) << white;
    // A drill mark, white under copper, and white beside it.
    EXPECT_TRUE(copper_at(good(with("top", plane + mark)).board.top, 10, 8));
    EXPECT_TRUE(copper_at(good(with("top", PAD + R"(<circle cx="20" cy="10" r="1"/><circle cx="20" cy="10" r="0.2" fill="white"/>)")).board.top, 20, 20));
    EXPECT_TRUE(copper_at(good(with("top", R"(<rect width="40" height="30" fill="white"/>)" + PAD)).board.top, 10, 8));
    EXPECT_TRUE(copper_at(good(with("top", PAD + R"(<rect x="20" y="10" width="5" height="5" fill="white"/>)")).board.top, 10, 8));
}

// trace: R-CAM-035.TC-6, C12
TEST(board_import, more_than_one_colour_in_copper_is_said) {
    const std::string gap = R"(<circle cx="20" cy="10" r="1" fill="#002B36"/>)";
    const auto two = good(with("top", PAD + gap));
    EXPECT_TRUE(says(two, "2 colours") && says(two, "#000000") && says(two, "#002b36")) << notes_of(two);
    EXPECT_TRUE(copper_at(two.board.top, 20, 20));
    // A line of another colour round a shape is one of them too, as is a gradient. One colour in two spellings is one, and white is none.
    EXPECT_TRUE(says(good(with("top", R"(<circle cx="10" cy="22" r="2" stroke="red" stroke-width="0.2"/>)")), "2 colours"));
    EXPECT_TRUE(says(good(with("top", PAD + R"(<defs><linearGradient id="l"/></defs><circle cx="20" cy="10" r="1" fill='url(#l)'/>)")), "2 colours"));
    EXPECT_FALSE(says(good(with("top", PAD + R"(<circle cx="20" cy="10" r="1" fill="Black"/><circle cx="30" cy="10" r="1" fill='rgb(0 0 0)'/><circle cx="35" cy="10" r="1" fill="white"/>)")), "colours"));
    EXPECT_NE(bad(with("top", PAD + R"(<circle cx="20" cy="10" r="1" fill='var(--gap)'/>)")).text.find("var(--gap)"), std::string::npos);
}

// trace: R-CAM-035.TC-5, C11
TEST(board_import, rules_and_paths_that_are_not_understood_refuse_a_copper_layer) {
    const std::string sheet = "<style>g path{fill:none;stroke:#000;stroke-width:.5}</style>", broken = R"(<path d="M20 10h5v5h-5z M30 10h5v5 L 7"/>)";
    const auto rule = bad(with("top", sheet + PAD + R"(<g><path d="M10 22h20"/></g>)"));
    EXPECT_EQ(rule.layer, "top");
    EXPECT_NE(rule.text.find("g path"), std::string::npos) << rule.text;
    const auto path = bad(with("top", PAD + broken));
    EXPECT_NE(path.text.find("damaged path"), std::string::npos) << path.text;
    EXPECT_TRUE(path.at);
    // In the holes both are a note.
    auto args = with("holes", sheet + R"(<circle cx="10" cy="22" r="0.5"/><path d="M0 0z oops"/>)");
    const auto holes = good(args);
    EXPECT_TRUE(says(holes, "g path") && says(holes, "damaged path")) << notes_of(holes);
}

// trace: R-CAM-036.TC-4, C10, C11
TEST(board_import, holes_without_copper_are_named_one_by_one) {
    auto board = little_board();
    EXPECT_FALSE(says(good(files(board)), "without copper")) << notes_of(good(files(board)));
    board.bottom = Copper{pad({20, 20}, 2)};
    board.holes = {{{10, 8}, 1}, {{20, 20}, 0.8}, {{5, 25}, 3}, {{35, 25}, 3}};
    const auto read = good(files(board));
    EXPECT_TRUE(says(read, "2 holes are without copper on either side: at 5 mm, 25 mm and 35 mm, 25 mm from")) << notes_of(read);
    // Both sides are made by hand, and no machine joins them.
    EXPECT_TRUE(says(read, "not plated")) << notes_of(read);
    board.bottom.reset();
    EXPECT_FALSE(says(good(files(board)), "not plated"));
}

// trace: R-CAM-035.TC-7, C13
TEST(board_import, a_bottom_that_fits_both_ways_is_to_be_compared) {
    Layers board{.bottom = Copper{pad({10, 8}, 2), pad({30, 8}, 2), trace({{10, 8}, {10, 25}}, 1)}, .holes = {{{10, 8}, 1}, {{30, 8}, 1}}};
    const auto both = good(files(board));
    EXPECT_TRUE(says(both, "cannot tell")) << notes_of(both);
    board.holes.push_back({{10, 25}, 0.8});
    const auto one = good(files(board));
    EXPECT_FALSE(says(one, "cannot tell")) << notes_of(one);
    board.holes.clear();
    EXPECT_TRUE(says(good(files(board)), "cannot tell"));
    // No hole meets it: that is no fit, also with two holes that the top has copper for.
    board.top = Copper{pad({10, 8}, 2), pad({30, 8}, 2)};
    board.bottom = Copper{pad({20, 22}, 2)};
    board.holes = {{{10, 8}, 1}, {{30, 8}, 1}};
    const auto none = good(files(board));
    EXPECT_FALSE(says(none, "both ways")) << notes_of(none);
    EXPECT_TRUE(says(none, "None of the 2 holes is at the bottom copper. Look whether all files belong to the same board.")) << notes_of(none);
}

// trace: R-CAM-036.TC-6, C16
TEST(board_import, the_edge_of_holes_drawn_as_wide_rings_is_chosen) {
    const std::string ring = R"(<circle cx="10" cy="22" r="0.5" fill="none" stroke="black" stroke-width="0.3"/>)";
    const auto asked = bad(with("holes", ring));
    EXPECT_EQ(asked.layer, "holes");
    for (const std::string said : {"at 10 mm, -22 mm", "0.7 mm", "1 mm", "1.3 mm"})
        EXPECT_NE(asked.text.find(said), std::string::npos) << said << " in: " << asked.text;
    ASSERT_TRUE(asked.at);
    EXPECT_NEAR(asked.at->x, 10, 1e-6);
    EXPECT_NEAR(asked.at->y, -22, 1e-6); // as the file has it, y up
    for (const auto &[edge, size] : {std::pair{"inside", 0.7}, {"middle", 1.0}, {"outside", 1.3}}) {
        const auto read = good(meant(with("holes", ring), "holes", edge));
        ASSERT_EQ(read.board.form.holes.size(), 1U);
        EXPECT_NEAR(2 * read.board.form.holes[0].shape.radius, size, 1e-6) << edge;
        EXPECT_TRUE(says(read, "holes: ")) << notes_of(read);
    }
    // A DXF circle as two arcs of a line with a width, and a filled circle with a line around it.
    const std::string arcs = "0\nLWPOLYLINE\n8\n0\n70\n1\n43\n0.3\n10\n9.5\n20\n8\n42\n1\n10\n10.5\n20\n8\n42\n1\n";
    EXPECT_NE(bad(with_dxf("holes", arcs)).text.find("1.3 mm"), std::string::npos);
    EXPECT_NEAR(good(meant(with_dxf("holes", arcs), "holes", "inside")).board.form.holes[0].shape.radius, 0.35, 1e-4);
    EXPECT_NE(bad(with("holes", R"(<circle cx="10" cy="22" r="0.5" stroke="black" stroke-width="0.3"/>)")).text.find("1.3 mm"), std::string::npos);
    // A hole that the line covers is none inside of it.
    EXPECT_NE(bad(meant(with("holes", R"(<circle cx="10" cy="22" r="0.15" fill="none" stroke="black" stroke-width="0.3"/>)"), "holes", "inside")).text.find("nothing is left inside"), std::string::npos);
}

// trace: R-CAM-036.TC-6, C16
TEST(board_import, a_thin_line_around_a_hole_asks_nothing) {
    const auto ring = [](const std::string &width) { return R"(<circle cx="10" cy="22" r="0.5" fill="none" stroke="black" stroke-width=")" + width + R"("/>)"; };
    EXPECT_FALSE(says(good(with("holes", ring("0.05"))), "holes: ")) << notes_of(good(with("holes", ring("0.05"))));
    EXPECT_FALSE(says(good(with("holes", R"(<circle cx="10" cy="22" r="0.5"/>)")), "holes: "));
    EXPECT_FALSE(says(good(with_dxf("holes", "0\nCIRCLE\n8\n0\n10\n10\n20\n8\n40\n0.5\n")), "holes: "));
    // From here on another drill may fit, so it is said which edge was taken.
    const auto said = good(with("holes", ring("0.1")));
    EXPECT_TRUE(says(said, "middle") && says(said, "at 10 mm, -22 mm")) << notes_of(said);
    EXPECT_NEAR(said.board.form.holes[0].shape.radius, 0.5, 1e-6);
}

// trace: R-CAM-036.TC-6, C16
TEST(board_import, what_the_lines_are_is_kept_with_the_board) {
    const auto ring = [](const std::string &radius) { return R"(<circle cx="10" cy="22" r=")" + radius + R"(" fill="none" stroke="black" stroke-width="0.3"/>)"; };
    const auto asks = [](const BoardMill &work, const json::Object &args) { return work.view("board_import", {json::Object{{"args", {args}}}}); };
    BoardMill work;
    const auto asked = asks(work, with("holes", ring("0.5")));
    EXPECT_TRUE(asked.member("problem") && asked.member("problem")->member("needsLines")) << json::write(asked);
    ASSERT_EQ(work.import(meant(with("holes", ring("0.5")), "holes", "inside")), "");
    const auto kept = [](const BoardMill &in) {
        const auto params = in.document().snapshot()->parts.at(0)->features.at(0)->params;
        const auto lines = params.find("lines");
        return lines == params.end() ? std::string() : json::write(lines->second);
    };
    EXPECT_EQ(kept(work), R"({"holes":{"as":"inside","file":"holes.svg"}})");
    // A newer file of the same name is read the same way without a question, and another file is not.
    const auto again = asks(work, with("holes", ring("0.6")));
    EXPECT_FALSE(again.member("problem")) << json::write(again);
    EXPECT_NEAR(*list(again, "holes")[0].member("diameter")->as<double>(), 0.9, 1e-6);
    auto other = with("holes", ring("0.6"));
    other.insert_or_assign("holes", file("others.svg", svg(ring("0.6"))));
    EXPECT_TRUE(asks(work, other).member("problem"));
    // What is chosen now counts more than what was chosen before.
    EXPECT_NEAR(*list(asks(work, meant(with("holes", ring("0.6")), "holes", "outside")), "holes")[0].member("diameter")->as<double>(), 1.5, 1e-6);
    // A board whose files left nothing open keeps nothing, as boards of older projects.
    BoardMill plain;
    ASSERT_EQ(plain.import(files(little_board())), "");
    EXPECT_EQ(kept(plain), "");
}

// trace: R-CAM-035.TC-9, C16
TEST(board_import, copper_of_closed_lines_alone_is_chosen_to_be_traces_or_edges) {
    const std::string rings = R"(<g fill="none" stroke="black" stroke-width="0.15"><path d="M5 20h10v4h-10z"/><path d="M20 5h10v10h-10z"/></g>)";
    const auto asked = bad(with("top", rings));
    EXPECT_EQ(asked.layer, "top");
    EXPECT_TRUE(asked.text.find("0.15 mm") != std::string::npos && asked.text.find("closed") != std::string::npos && asked.text.find("edges") != std::string::npos) << asked.text;
    EXPECT_TRUE(asked.at);
    const auto traces = good(meant(with("top", rings), "top", "traces"));
    EXPECT_TRUE(copper_at(traces.board.top, 20, 20) && !copper_at(traces.board.top, 25, 20));
    EXPECT_TRUE(says(traces, "traces")) << notes_of(traces);
    const auto edges = good(meant(with("top", rings), "top", "edges"));
    EXPECT_TRUE(copper_at(edges.board.top, 20.1, 20) && copper_at(edges.board.top, 25, 20));
    EXPECT_TRUE(says(edges, "edges of copper: 2 areas")) << notes_of(edges);
    EXPECT_FALSE(says(edges, "no width")) << notes_of(edges);
    // The same in a DXF file, from lines that only meet, and on the other side.
    const std::string box = "0\nLWPOLYLINE\n8\n0\n70\n1\n43\n0.15\n10\n5\n20\n5\n10\n15\n20\n5\n10\n15\n20\n12\n10\n5\n20\n12\n";
    EXPECT_NE(bad(with_dxf("top", box)).text.find("edges"), std::string::npos);
    EXPECT_NE(bad(with("top", R"(<g fill="none" stroke="black" stroke-width="0.15"><path d="M5 20h10"/><path d="M15 20v4h-10"/><path d="M5 24v-4"/></g>)")).text.find("edges"), std::string::npos);
    auto args = with("bottom", rings);
    EXPECT_EQ(bad(args).layer, "bottom");
}

// trace: R-CAM-035.TC-9, C16
TEST(board_import, copper_that_can_only_be_traces_asks_nothing) {
    const std::string ring = R"(<path fill="none" stroke="black" stroke-width="0.3" d="M5 20h10v4h-10z"/>)";
    // A line that ends, a filled shape, and rings of pads whose copper reaches their hole.
    for (const auto &more : {std::string(R"(<path stroke="black" stroke-width="0.3" d="M20 5h10"/>)"), PAD})
        EXPECT_FALSE(says(good(with("top", ring + more)), "closed")) << notes_of(good(with("top", ring + more)));
    EXPECT_FALSE(says(good(with("top", R"(<circle cx="10" cy="22" r="0.7" fill="none" stroke="black" stroke-width="0.4"/>)")), "closed"));
    // Wider than a pen: traces, which is said.
    const auto wide = good(with("top", R"(<path fill="none" stroke="black" stroke-width="1" d="M5 20h10v4h-10z"/>)"));
    EXPECT_TRUE(says(wide, "read as a trace, 1 mm wide")) << notes_of(wide);
    // Without a width there is nothing to choose.
    EXPECT_TRUE(says(good(with("top", R"(<path fill="none" stroke="black" stroke-width="0.05" d="M5 20h10v4h-10z"/>)")), "no width"));
}

// trace: R-CAM-035.TC-10, C11
TEST(board_import, what_may_change_a_width_refuses_a_copper_layer) {
    const auto why = [](const std::string &inside) { return bad(with("top", PAD + inside)).text; };
    const auto fixed = why(R"(<path fill="none" stroke="black" stroke-width="2" vector-effect="non-scaling-stroke" d="M20 10h10"/>)");
    EXPECT_NE(fixed.find("non-scaling-stroke"), std::string::npos) << fixed;
    EXPECT_NE(fixed.find("at 20 mm, -10 mm"), std::string::npos) << fixed;
    const auto stretched = why(R"x(<g transform="scale(2 1)"><path fill="none" stroke="black" stroke-width="1" d="M10 10h5"/></g>)x");
    EXPECT_NE(stretched.find("stretch"), std::string::npos) << stretched;
    EXPECT_NE(why(R"x(<path fill="none" stroke="black" stroke-width="1" transform="skewX(30)" d="M10 10h5"/>)x").find("stretch"), std::string::npos);
    const std::string block = "0\nSECTION\n2\nBLOCKS\n0\nBLOCK\n2\nA\n10\n0\n20\n0\n0\nLWPOLYLINE\n8\n0\n43\n1\n10\n0\n20\n0\n10\n5\n20\n0\n0\nENDBLK\n0\nENDSEC\n";
    auto args = with_dxf("top", "");
    args.insert_or_assign("top", file("top.dxf", "0\nSECTION\n2\nHEADER\n9\n$INSUNITS\n70\n4\n0\nENDSEC\n" + block + "0\nSECTION\n2\nENTITIES\n" + PAD_DXF + "0\nINSERT\n8\n0\n2\nA\n10\n20\n20\n10\n41\n2\n42\n1\n0\nENDSEC\n0\nEOF\n"));
    EXPECT_NE(bad(args).text.find("stretch"), std::string::npos);
    args.insert_or_assign("top", file("top.svg", R"(<?xml version="1.0"?><?xml-stylesheet href="board.css"?>)" + svg(PAD)));
    EXPECT_NE(bad(args).text.find("xml-stylesheet"), std::string::npos);
    // The same scale both ways, a turn, and a fixed width where nothing is scaled are read as they are drawn.
    const auto plain = good(with("top", PAD + R"x(<path fill="none" stroke="black" stroke-width="1" transform="rotate(30) scale(2)" d="M10 0h5"/>)x"));
    EXPECT_FALSE(says(plain, "stretch")) << notes_of(plain);
    EXPECT_FALSE(says(good(with("top", PAD + R"(<path stroke="none" vector-effect="non-scaling-stroke" d="M20 10h10v5z"/>)")), "non-scaling-stroke"));
    // For the size of a hole such a line counts too.
    EXPECT_NE(bad(with("holes", R"(<circle cx="10" cy="22" r="0.5" fill="none" stroke="black" stroke-width="1" vector-effect="non-scaling-stroke"/>)")).text.find("at 10 mm, -22 mm"), std::string::npos);
}

// trace: R-CAM-035.TC-10, C11, C12
TEST(board_import, hidden_things_texts_and_colours_of_files_are_said) {
    const auto hidden = good(with_dxf("top", PAD_DXF + "0\nCIRCLE\n8\n0\n60\n1\n10\n20\n20\n12\n40\n1\n"));
    EXPECT_TRUE(says(hidden, "top: Not read in the file of the top copper: hidden CIRCLE at 20 mm, 12 mm")) << notes_of(hidden);
    EXPECT_FALSE(copper_at(hidden.board.top, 20, 12));
    const auto two = good(with_dxf("top", "0\nCIRCLE\n8\n0\n62\n1\n10\n10\n20\n8\n40\n1\n0\nCIRCLE\n8\n0\n420\n255\n10\n20\n20\n8\n40\n1\n"));
    EXPECT_TRUE(says(two, "2 colours")) << notes_of(two); // also of edges without a width
    const auto solid = [](const std::string &colour, int x) {
        const auto n = [](int v) { return std::to_string(v) + "\n"; };
        return "0\nSOLID\n8\n0\n" + colour + "10\n" + n(x) + "20\n10\n11\n" + n(x + 2) + "21\n10\n12\n" + n(x) + "22\n14\n13\n" + n(x + 2) + "23\n14\n";
    };
    const auto colours = good(with_dxf("top", PAD_DXF + solid("62\n1\n", 15) + solid("420\n255\n", 20) + solid("62\n1\n", 25)));
    EXPECT_TRUE(says(colours, "2 colours") && says(colours, "colour 1") && says(colours, "#0000ff")) << notes_of(colours);
    EXPECT_FALSE(says(good(with_dxf("top", PAD_DXF + solid("", 15) + solid("62\n256\n", 20))), "colours"));
    // Texts of the holes and the outline.
    const auto holes = good(with("holes", R"(<circle cx="10" cy="22" r="0.5"/><text x="3" y="3">drill</text>)"));
    EXPECT_TRUE(says(holes, "holes: 1 text is left out")) << notes_of(holes);
    const auto outline = good(with("outline", R"(<rect width="40" height="30" fill="none" stroke="black" stroke-width="0.05"/><text x="3" y="3">a</text><text x="3" y="9">b</text>)"));
    EXPECT_TRUE(says(outline, "outline: 2 texts are left out")) << notes_of(outline);
}

// trace: R-CAM-035.TC-10, C11
TEST(board_import, an_important_style_wins_over_a_later_one) {
    // Without its priority the rule would lose to the style of the element, and the field would be copper.
    const auto one = good(with("top", "<style>.gap{fill:none !important}</style>" + PAD + R"(<rect class="gap" style="fill:black" x="20" y="10" width="5" height="5"/>)"));
    EXPECT_FALSE(copper_at(one.board.top, 22, 18)) << notes_of(one);
    const auto width = good(with("top", "<style>.w{stroke-width:2!important}</style>" + PAD + R"(<path class="w" fill="none" stroke="black" style="stroke-width:0.5" d="M20 10h10"/>)"));
    EXPECT_TRUE(copper_at(width.board.top, 25, 20.9));
}
