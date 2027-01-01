// R-ELEC-020: the board file of KiCad. The places that are expected here were worked out on paper, not with the reader.
#include "core/electronics/board_shape.h"
#include "core/electronics/kicad_read.h"
#include "core/electronics/linked.h"
#include "core/kicad/kicad_board.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <string>
#include <variant>

namespace {

using namespace core::electronics;
using kicad_board::Board;
using kicad_board::pocket_arcade;

const FindModel NO_MODELS = [](const std::string &) { return core::Refusal{"model_missing"}; };

Linked read_board(const std::string &text) {
    auto result = read_kicad("board.kicad_pcb", text, NO_MODELS);
    if (const auto *refused = std::get_if<core::Refusal>(&result))
        ADD_FAILURE() << refused->reason;
    else
        return std::get<BoardRead>(std::move(result)).link;
    return {};
}
std::string refusal(const std::string &text) {
    const auto result = read_kicad("board.kicad_pcb", text, NO_MODELS);
    const auto *refused = std::get_if<core::Refusal>(&result);
    return refused ? refused->reason : "was read";
}
const LinkedPart &part(const Linked &link, const std::string &name) {
    for (const auto &one : link.parts)
        if (one.name == name)
            return one;
    throw std::runtime_error("no part " + name);
}
bool has(const Linked &link, const std::string &words) {
    return std::ranges::any_of(link.left_out, [&](const LeftOut &one) { return sentence(one, link).find(words) != std::string::npos; });
}
std::string all_left_out(const Linked &link) {
    std::string text;
    for (const auto &one : link.left_out)
        text += sentence(one, link) + "\n";
    return text;
}
#define AT(point, px, py)                                                                                                                                                                              \
    EXPECT_NEAR((point).x, px, 0.01);                                                                                                                                                                  \
    EXPECT_NEAR((point).y, py, 0.01)

// TC-1, C1, C2 and C4.
class Majors : public testing::TestWithParam<int> {};
INSTANTIATE_TEST_SUITE_P(KicadRead, Majors, testing::Values(9, 10));

TEST_P(Majors, the_sample_board_is_read) {
    const auto link = read_board(pocket_arcade(GetParam()).text());
    EXPECT_EQ(link.major, GetParam());
    EXPECT_NEAR(link.width, 220, 0.01);
    EXPECT_NEAR(link.height, 88, 0.01);
    EXPECT_NEAR(link.thickness, 1.6, 1e-9);
    EXPECT_EQ(link.copper, 2);
    EXPECT_EQ(link.outer.rim.line.size(), 4u);

    ASSERT_EQ(link.holes.size(), 4u);
    const std::map<std::string, kernel::Point2> holes = {{"H1", {-104, 38}}, {"H2", {104, 38}}, {"H3", {-104, -38}}, {"H4", {104, -38}}};
    for (const auto &hole : link.holes) {
        SCOPED_TRACE(hole.name);
        AT(hole.at, holes.at(hole.name).x, holes.at(hole.name).y);
        AT(hole.to, hole.at.x, hole.at.y);
        EXPECT_NEAR(hole.diameter, 3.2, 1e-9);
    }

    ASSERT_EQ(link.parts.size(), 12u);
    const std::map<std::string, kernel::Point2> places = {{"U1", {0, 0}},    {"U2", {50, 24}},    {"U3", {-50, 14}}, {"J1", {0, 41}},    {"J2", {-60, -21}}, {"R1", {-30, -6}},
                                                          {"R2", {-30, -16}}, {"C1", {-40, 22}}, {"C2", {60, 14}},  {"D1", {-20, -11}}, {"SW1", {80, -6}},  {"SW2", {80, -21}}};
    for (const auto &one : link.parts) {
        SCOPED_TRACE(one.name);
        AT(one.at, places.at(one.name).x, places.at(one.name).y);
        EXPECT_EQ(one.top, one.name != "U2" && one.name != "C2");
        EXPECT_TRUE(one.estimated);
        EXPECT_EQ(one.height, 2);
    }
    EXPECT_EQ(part(link, "U3").value, "DRV8833");
    EXPECT_NEAR(part(link, "U3").rotation, 90, 1e-9);
    EXPECT_NEAR(part(link, "J1").rotation, 180, 1e-9);
    EXPECT_TRUE(part(link, "J1").connector);
    EXPECT_FALSE(part(link, "U1").connector);

    EXPECT_EQ(link.tracks.size(), 40u);
    EXPECT_EQ(link.vias.size(), 1u);
    AT(link.vias[0].at, -98, -34);
    EXPECT_EQ(link.tracks[0].net, "GND");
    EXPECT_EQ(link.tracks[1].net, "+3V3");
    const auto &pads = part(link, "J2").pads;
    ASSERT_EQ(pads.size(), 2u);
    EXPECT_EQ(pads[1].net, "/Power/BAT");
}

TEST(KicadRead, an_older_or_newer_file_is_refused_with_its_version) {
    EXPECT_EQ(refusal(pocket_arcade(8).text()), "kicad_version_not_supported: This file was saved by KiCad 8. HackCAD reads KiCad 9 and 10.");
    EXPECT_EQ(refusal(pocket_arcade(7).text()), "kicad_version_not_supported: This file was saved by KiCad 7. HackCAD reads KiCad 9 and 10.");
    auto board = pocket_arcade();
    board.version = "20270101";
    EXPECT_NE(refusal(board.text()).find("newer than 10"), std::string::npos);
    board.version = "20171130";
    EXPECT_NE(refusal(board.text()).find("KiCad 6 or older"), std::string::npos);
}

// Where a pad is on the board: what on_board() says for a part that was put there by hand with the same numbers.
kernel::Point2 pad_at(const LinkedPart &one, const std::string &number) {
    for (const auto &pad : one.pads)
        if (pad.number == number) {
            const double turn = one.rotation * 3.14159265358979323846 / 180, x = one.top ? pad.at.x : -pad.at.x;
            return {one.at.x + x * std::cos(turn) - pad.at.y * std::sin(turn), one.at.y + x * std::sin(turn) + pad.at.y * std::cos(turn)};
        }
    throw std::runtime_error("no pad " + number);
}

TEST(KicadRead, pads_of_turned_parts_and_of_parts_on_the_back) {
    const auto link = read_board(pocket_arcade().text());
    // U1 is not turned: pad 1 is at 141.11, 68.92 in the file.
    AT(pad_at(part(link, "U1"), "1"), -8.89, 5.08);
    // U3 by 90 degrees: -2.7, -1.905 becomes -1.905, 2.7 with y down, so 98.095, 62.7.
    AT(pad_at(part(link, "U3"), "1"), -51.905, 11.3);
    AT(pad_at(part(link, "U3"), "8"), -51.905, 16.7);
    // J1 by 180: its pads at y 2.5 look at the edge, 30.5 in the file.
    AT(pad_at(part(link, "J1"), "1"), 3, 43.5);
    // U2 on the back by 45: -1, 0.95 becomes (-1 + 0.95) / sqrt 2, (0.95 + 1) / sqrt 2 = -0.0354, 1.3789 with y down.
    AT(pad_at(part(link, "U2"), "1"), 50 - 0.0354, 24 - 1.3789);
    AT(pad_at(part(link, "U2"), "3"), 50 + 0.7071, 24 + 0.7071);
    // C2 on the back by 30: 0.95, 0 becomes 0.8227, -0.475 with y down.
    AT(pad_at(part(link, "C2"), "2"), 60 + 0.8227, 14 + 0.475);
    for (const auto &one : link.parts) // each pad is turned as its part
        for (const auto &pad : one.pads)
            EXPECT_NEAR(std::remainder(pad.turn, 180), 0, 1e-6) << one.name;
}

TEST(KicadRead, a_pad_with_its_own_angle_and_a_hole_off_its_middle) {
    auto board = pocket_arcade();
    // The angle of a pad is that on the board: 120 in a part at 90 is 30 in the part. The hole stays where the pad is, and the copper
    // moves by 1, 0 turned with the pad.
    board.part("U3").more = "(pad \"9\" thru_hole oval (at 0 0 120) (size 3 2) (drill 1 (offset 1 0)) (layers \"*.Cu\"))";
    const auto link = read_board(board.text());
    const auto &pad = part(link, "U3").pads.back();
    EXPECT_EQ(pad.number, "9");
    EXPECT_NEAR(pad.turn, 30, 1e-9);
    AT(pad.hole_at, 0, 0);
    AT(pad.at, 0.8660, 0.5);
}

TEST(KicadRead, outlines_of_every_kind_of_piece) {
    auto board = pocket_arcade();
    // A slotted corner: the pieces in any order and direction, with an arc at one corner.
    board.edges = {"(gr_arc (start 260 108) (mid 257.071068 115.071068) (end 250 118) (stroke (width 0.1) (type default)) (layer \"Edge.Cuts\") (uuid \"corner\"))",
                   kicad_board::line(40, 30, 40, 118, "left"), kicad_board::line(260, 30, 260, 108, "right"), kicad_board::line(250, 118, 40, 118, "bottom"), kicad_board::line(260, 30, 40, 30, "top"),
                   "(gr_rect (start 60 50) (end 80 60) (stroke (width 0.1) (type default)) (fill no) (layer \"Edge.Cuts\") (uuid \"window\"))",
                   "(gr_circle (center 70 90) (end 75 90) (stroke (width 0.1) (type default)) (fill no) (layer \"Edge.Cuts\") (uuid \"circle\"))"};
    const auto link = read_board(board.text());
    EXPECT_EQ(link.outer.rim.line.size(), 5u);
    EXPECT_TRUE(std::ranges::find(link.outer.keys, "corner") != link.outer.keys.end());
    ASSERT_EQ(link.cut_outs.size(), 1u);
    ASSERT_EQ(link.holes.size(), 5u);
    AT(link.holes.back().at, -80, -16);
    EXPECT_NEAR(link.holes.back().diameter, 10, 1e-9);
    EXPECT_TRUE(link.left_out.empty() || !has(link, "outline")) << all_left_out(link);
}

TEST(KicadRead, an_outline_with_a_gap_is_refused_with_its_place) {
    auto board = pocket_arcade();
    board.edges[1] = kicad_board::line(260, 117, 260, 30, "edge-right");
    const auto said = refusal(board.text());
    EXPECT_NE(said.find("x 260, y 11"), std::string::npos) << said;
    board.edges.clear();
    EXPECT_NE(refusal(board.text()).find("Edge.Cuts"), std::string::npos) << refusal(board.text());
}

TEST(KicadRead, what_is_not_read_is_named) {
    auto board = pocket_arcade();
    board.edges.push_back(kicad_board::line(100, 100, 110, 100, "loose"));
    board.edges.push_back("(gr_text \"CUT\" (at 120 100 0) (layer \"Edge.Cuts\") (uuid \"words\"))");
    board.more = {"(zone (net \"GND\") (layer \"F.Cu\"))",
                  "(zone (net \"GND\") (layer \"B.Cu\"))",
                  "(gr_line (start 1 1) (end 2 2) (layer \"User.77\"))",
                  "(segment (start 50 50) (end 60 60) (width 0.2) (layer \"In1.Cu\") (net \"GND\"))",
                  "(via blind (at 55 55) (size 0.6) (drill 0.3) (layers \"F.Cu\" \"In1.Cu\") (net \"GND\"))",
                  "(hologram (at 1 1))",
                  "(footprint \"Logo:Fish\" (layer \"F.SilkS\") (uuid \"fish\") (at 70 70) (property \"Reference\" \"LOGO\"))"};
    board.copper = 4;
    const auto link = read_board(board.text());
    EXPECT_EQ(link.copper, 4);
    for (const auto *words : {"not closed", "x 110, y 100 mm", "gr_text on the outline layer", "2 copper areas", "layer User.77", "inner layer", "A via that does not go", "\"hologram\"", "LOGO was left out at x 70, y 70 mm"})
        EXPECT_TRUE(has(link, words)) << words << "\n" << all_left_out(link);
}

// A large board: hundreds of parts whose models are not on this computer do not push the other things out of the list.
TEST(KicadRead, missing_models_come_last_in_the_list) {
    auto board = pocket_arcade();
    const auto sample = board.part("C1");
    for (int i = 0; i < 300; ++i) {
        board.parts.push_back(sample);
        board.parts.back().name = "C" + std::to_string(100 + i);
        board.parts.back().model = "${KICAD10_3DMODEL_DIR}/none.step";
    }
    board.edges.push_back(kicad_board::line(100, 100, 110, 100, "loose"));
    board.more = {"(zone (net \"GND\") (layer \"F.Cu\"))", "(segment (start 50 50) (end 60 60) (width 0.2) (layer \"In1.Cu\") (net \"GND\"))", "(hologram (at 1 1))"};
    board.copper = 4;
    const auto link = read_board(board.text());
    ASSERT_EQ(link.left_out.size(), MOST_LEFT_OUT + 1);
    for (const auto *words : {"not closed", "One copper area", "inner layer", "\"hologram\""})
        EXPECT_TRUE(has(link, words)) << words;
    EXPECT_EQ(link.left_out.front().kind.find("model"), std::string::npos);
    EXPECT_EQ(link.left_out.back().kind, "more");
}

// The text of a large board: 82 MB and 11.6 million entries were seen in one of 2025.
TEST(KicadRead, a_board_of_twelve_million_entries_is_read) {
    auto board = pocket_arcade();
    std::string area = "(zone (net \"GND\") (layer \"F.Cu\") (filled_polygon (pts";
    for (int i = 0; i < 2'000'000; ++i)
        area += "(a 1 2 3 4)";
    board.more = {area + ")))"};
    const auto link = read_board(board.text());
    EXPECT_EQ(link.parts.size(), 12u);
    EXPECT_TRUE(has(link, "One copper area"));
}

TEST(KicadRead, holes_without_a_mounting_footprint) {
    auto board = pocket_arcade();
    // A slot of 6 x 3 standing on end in a footprint at 90 degrees lies along x on the board.
    board.more.push_back("(footprint \"Own:Slot\" (layer \"F.Cu\") (uuid \"slot\") (at 150 100 90) (property \"Reference\" \"REF**\") (pad \"\" np_thru_hole oval (at 0 0 90) (size 3 6) (drill oval 3 6) "
                         "(layers \"*.Cu\")))");
    const auto link = read_board(board.text());
    ASSERT_EQ(link.holes.size(), 5u);
    const auto &slot = link.holes.back();
    EXPECT_EQ(slot.name, "");
    EXPECT_NEAR(slot.diameter, 3, 1e-9);
    EXPECT_NEAR(std::abs(slot.at.x - slot.to.x), 3, 0.01);
    EXPECT_NEAR(slot.at.y, -26, 0.01);
    EXPECT_NEAR(slot.to.y, -26, 0.01);
    EXPECT_EQ(link.parts.size(), 12u);
}

TEST(KicadRead, two_parts_with_one_name) {
    auto board = pocket_arcade();
    board.part("R2").name = "R1";
    const auto link = read_board(board.text());
    EXPECT_EQ(part(link, "R1").key, "part-R1");
    EXPECT_EQ(part(link, "R1 (2)").key, "") << "two with one identifier cannot be told apart";
}

// C8: every cut of the file is refused with a line, or read where only the end is missing that means nothing.
TEST(KicadRead, a_file_that_was_cut_off_is_refused_with_a_line) {
    const auto text = pocket_arcade().text();
    for (std::size_t i = 1; i < 40; ++i) {
        const auto said = refusal(text.substr(0, text.size() * i / 40));
        EXPECT_TRUE(said.starts_with("Line ")) << said;
    }
    EXPECT_TRUE(refusal("").starts_with("Line 1")) << refusal("");
    EXPECT_TRUE(refusal("(footprint \"x\")").starts_with("Line 1"));
}

TEST(KicadRead, damaged_files_neither_hang_nor_crash) {
    const auto text = pocket_arcade().text();
    unsigned long seed = 117;
    const auto next = [&seed](std::size_t most) {
        seed = seed * 1103515245UL + 12345UL;
        return std::size_t(seed >> 16U) % most;
    };
    const std::string strange = "()\"\\ \n-.e9\xff\x01";
    for (int i = 0; i < 300; ++i) {
        auto damaged = text;
        for (int k = 0; k < 5; ++k)
            damaged[next(damaged.size())] = strange[next(strange.size())];
        const auto result = read_kicad("board.kicad_pcb", damaged, NO_MODELS);
        if (const auto *refused = std::get_if<core::Refusal>(&result)) {
            EXPECT_FALSE(refused->reason.empty());
        }
    }
}

TEST(KicadRead, numbers_that_cannot_be_are_refused_with_their_line) {
    for (const auto *number : {"1e400", "nan", "inf", "99999999999", "0x10", "--3", ""}) {
        auto board = pocket_arcade();
        board.more = {"(segment (start " + std::string(number) + " 3) (end 4 5) (width 0.2) (layer \"F.Cu\"))"};
        EXPECT_TRUE(refusal(board.text()).starts_with("Line ")) << number << ": " << refusal(board.text());
    }
    auto deep = std::string("(kicad_pcb (version 20260206) ");
    for (int i = 0; i < 100000; ++i)
        deep += "(a ";
    EXPECT_TRUE(refusal(deep).starts_with("Line 1")) << refusal(deep).substr(0, 200);
}

TEST(KicadRead, reading_can_be_stopped) {
    const auto result = read_kicad("board.kicad_pcb", pocket_arcade().text(), NO_MODELS, [](double) { return true; });
    ASSERT_TRUE(std::holds_alternative<core::Refusal>(result));
    EXPECT_EQ(std::get<core::Refusal>(result).reason, "");
}

TEST(KicadRead, what_is_written_is_read_again) {
    const auto link = read_board(pocket_arcade().text());
    const auto again = linked_of(to_json(link));
    ASSERT_TRUE(std::holds_alternative<Linked>(again));
    EXPECT_EQ(json::write(to_json(std::get<Linked>(again))), json::write(to_json(link)));
}

} // namespace
