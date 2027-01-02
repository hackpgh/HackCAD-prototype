/**
 * @file
 * Reading SVG and DXF drawings (R-FEAT-027).
 */
#include "core/artwork/drawing.h"

#include "core/cutting/writers.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string>

namespace {

using namespace core::artwork;

Drawing good(std::string_view name, const std::string &text) {
    auto read = read_drawing(name, text);
    if (const auto *why = std::get_if<core::Refusal>(&read)) {
        ADD_FAILURE() << why->reason;
        return {};
    }
    return std::get<Drawing>(std::move(read));
}
std::string refused(std::string_view name, const std::string &text) {
    const auto read = read_drawing(name, text);
    const auto *why = std::get_if<core::Refusal>(&read);
    return why ? why->reason : "";
}
std::string svg(const std::string &inside, const std::string &attributes = "") { return "<svg xmlns=\"http://www.w3.org/2000/svg\" " + attributes + ">" + inside + "</svg>"; }
/** Entities in inches unless another unit is given. */
std::string dxf(const std::string &entities, const std::string &units = "1", const std::string &blocks = "") {
    return "0\nSECTION\n2\nHEADER\n9\n$INSUNITS\n70\n" + units + "\n0\nENDSEC\n0\nSECTION\n2\nBLOCKS\n" + blocks + "0\nENDSEC\n0\nSECTION\n2\nENTITIES\n" + entities +
           "0\nENDSEC\n0\nEOF\n";
}
std::string line(double x1, double y1, double x2, double y2) {
    const auto n = [](double v) { return std::to_string(v) + "\n"; };
    return "0\nLINE\n8\n0\n10\n" + n(x1) + "20\n" + n(y1) + "11\n" + n(x2) + "21\n" + n(y2);
}
Box all_of(const Drawing &drawing) {
    auto box = box_of(shapes_of(drawing, false));
    for (const auto &open : drawing.open)
        box.add(box_of(open));
    return box;
}

/** R-FEAT-027 TC-1, the drawing: 400 units are 4.167 in and a circle stays one. */
TEST(Drawing, an_svg_without_units_has_96_to_the_inch) {
    const auto compass = good("Compass.SVG", svg(R"(<path d="M200 0 L230 170 L400 200 L230 230 L200 400 L170 230 L0 200 L170 170z"/><circle cx="200" cy="200" r="10" fill="none" stroke="red"/>)",
                                                 R"(viewBox="0 0 400 400")"));
    EXPECT_FALSE(compass.has_units);
    const auto box = all_of(compass);
    EXPECT_NEAR(box.width() / 25.4, 4.1667, 0.0001);
    EXPECT_NEAR(box.height() / 25.4, 4.1667, 0.0001);
    ASSERT_EQ(compass.loops.size(), 1U);
    ASSERT_TRUE(std::holds_alternative<kernel::Circle>(compass.loops[0].at(0)));
    EXPECT_NEAR(std::get<kernel::Circle>(compass.loops[0][0]).radius, 10 * 25.4 / 96, 1e-12);
    EXPECT_NEAR(all_of(good("a.svg", svg(R"(<rect width="50" height="20"/>)", R"(width="50mm" height="20mm" viewBox="0 0 50 20")"))).width(), 50, 1e-9);
}

TEST(Drawing, svg_shapes_paths_and_transforms) {
    // An arc of an ellipse is exact: the area of a half with radii 20 and 10, in units.
    const double unit = 25.4 / 96;
    const auto half = good("a.svg", svg(R"(<path d="M0 0a20,10 0 0140 0z"/>)"));
    EXPECT_NEAR(area_of(shapes_of(half, false)) / (unit * unit), std::numbers::pi * 100, 0.05);
    EXPECT_NEAR(all_of(half).height() / unit, 10, 1e-6);
    EXPECT_NEAR(all_of(half).high.y, 10 * unit, 1e-6); // up is up
    // Relative and smooth commands, one after the other without a letter.
    const auto smooth = good("a.svg", svg(R"(<path fill="none" stroke="#000" d="m10,10 10,0q5 0 5 5t5 5c0 5-5 5-5 10s5 5 5 10h-20V10"/>)"));
    EXPECT_EQ(counted(smooth, false).closed, 1U);
    // Groups turn and move what is in them, and a copy is drawn where it is used.
    const auto moved = good("a.svg", svg(R"x(<defs><g id="g"><rect id="r" width="10" height="4"/></g></defs><g transform="translate(100 0) rotate(90)"><use href="#g" x="5"/></g><use xlink:href="#r"/>)x"));
    EXPECT_EQ(moved.filled.size(), 2U);
    EXPECT_NEAR(all_of(moved).width() / unit, 100, 1e-9);
    EXPECT_NEAR(all_of(moved).low.y / unit, -15, 1e-9);
    // The ring of a rule and the ring of directions.
    const std::string ring = "M0 0h30v30h-30zM10 10h10v10h-10z";
    EXPECT_NEAR(area_of(shapes_of(good("a.svg", svg("<path d='" + ring + "'/>")), false)) / (unit * unit), 900, 1e-6);
    EXPECT_NEAR(area_of(shapes_of(good("a.svg", svg("<path style='fill-rule:evenodd' d='" + ring + "'/>")), false)) / (unit * unit), 800, 1e-6);
    // What a browser does not show is not there.
    const auto classes = good("a.svg", svg("<style>.a{fill:none}.b,.c{display:none}</style><path fill='none' d='M0 0h24v24H0z'/><path class='c' d='M0 0h9v9H0z'/>"
                                           "<path class='a' stroke='red' d='M0 0h5v5'/><rect width='3' height='3'/>"));
    EXPECT_EQ(classes.filled.size(), 1U);
    EXPECT_EQ(classes.open.size(), 1U);
    EXPECT_EQ(classes.loops.size(), 0U);
}

TEST(Drawing, dxf_entities) {
    const auto area = [](const std::string &entities) { return std::abs(area_of(shapes_of(good("a.dxf", dxf(entities, "4")), false))); };
    EXPECT_NEAR(area("0\nCIRCLE\n10\n5\n20\n5\n40\n3\n"), std::numbers::pi * 9, 1e-9);
    EXPECT_NEAR(area("0\nELLIPSE\n10\n0\n20\n0\n11\n4\n21\n0\n40\n0.5\n41\n0\n42\n6.283185307179586\n"), std::numbers::pi * 8, 0.002);
    // A slot 10 long with round ends of radius 2.
    EXPECT_NEAR(area("0\nLWPOLYLINE\n90\n4\n70\n1\n10\n0\n20\n0\n10\n10\n20\n0\n42\n1\n10\n10\n20\n4\n10\n0\n20\n4\n42\n1\n"), 40 + std::numbers::pi * 4, 1e-6);
    EXPECT_NEAR(area("0\nPOLYLINE\n66\n1\n70\n1\n0\nVERTEX\n10\n0\n20\n0\n0\nVERTEX\n10\n6\n20\n0\n0\nVERTEX\n10\n0\n20\n6\n0\nSEQEND\n"), 18, 1e-9);
    // Arcs and lines of their own meet; a half disc of radius 5.
    EXPECT_NEAR(area("0\nARC\n10\n0\n20\n0\n40\n5\n50\n0\n51\n180\n" + line(-5, 0, 5, 0)), std::numbers::pi * 12.5, 1e-6);
    // A circle as a weighted curve of the second degree, exactly round.
    const std::string disc = "0\nSPLINE\n70\n12\n71\n2\n40\n0\n40\n0\n40\n0\n40\n1\n40\n1\n40\n2\n40\n2\n40\n3\n40\n3\n40\n4\n40\n4\n40\n4\n"
                             "10\n1\n20\n0\n41\n1\n10\n1\n20\n1\n41\n0.7071067811865476\n10\n0\n20\n1\n41\n1\n10\n-1\n20\n1\n41\n0.7071067811865476\n10\n-1\n20\n0\n41\n1\n"
                             "10\n-1\n20\n-1\n41\n0.7071067811865476\n10\n0\n20\n-1\n41\n1\n10\n1\n20\n-1\n41\n0.7071067811865476\n10\n1\n20\n0\n41\n1\n";
    const auto round = good("a.dxf", dxf(disc, "4"));
    ASSERT_EQ(round.loops.size(), 1U);
    for (const auto &point : points_of(round.loops[0], 9))
        EXPECT_NEAR(std::hypot(point.x, point.y), 1, 1e-12);
    // A block twice, once from below and larger.
    const std::string block = "0\nBLOCK\n2\nB\n10\n1\n20\n0\n" + line(1, 0, 3, 0) + line(3, 0, 1, 2) + line(1, 2, 1, 0) + "0\nENDBLK\n";
    const auto blocks = good("a.dxf", dxf("0\nINSERT\n2\nB\n10\n0\n20\n0\n0\nINSERT\n2\nB\n10\n10\n20\n0\n41\n2\n42\n2\n230\n-1\n", "4", block));
    EXPECT_NEAR(area_of(shapes_of(blocks, false)), 2 + 8, 1e-9);
    EXPECT_NEAR(all_of(blocks).low.x, -14, 1e-9);
    // Hidden, on paper, and text.
    EXPECT_EQ(refused("a.dxf", dxf("0\nCIRCLE\n67\n1\n40\n3\n0\nCIRCLE\n60\n1\n40\n3\n0\nTEXT\n1\nHi\n")), "This file has no outlines that HackCAD reads. It has CIRCLE on a paper layout, hidden CIRCLE. Show it, or move it to the model space, in the program that made it.");
    EXPECT_EQ(refused("a.dxf", dxf("0\nTEXT\n1\nHi\n")), "This file has no outlines, only text. Turn the text into paths in the program that made it.");
    EXPECT_FALSE(good("a.dxf", dxf("0\nCIRCLE\n40\n3\n", "0")).has_units);
}

/** R-FEAT-027 TC-2: 14 closed outlines, one gap of 0.005 mm and one of 2 mm. */
TEST(Drawing, open_outlines_are_counted_and_small_gaps_closed) {
    std::string entities;
    for (int i = 0; i < 14; ++i)
        entities += line(i * 10, 0, i * 10 + 5, 0) + line(i * 10 + 5, 5, i * 10 + 5, 0) + line(i * 10 + 5, 5, i * 10, 0);
    entities += line(0, 20, 5, 20) + line(5, 20, 5, 25) + line(5, 25, 0.005, 20);
    entities += line(20, 20, 25, 20) + line(25, 20, 25, 25) + line(25, 25, 20, 22);
    const auto drawing = good("a.dxf", dxf(entities, "4"));
    const auto before = counted(drawing, false);
    EXPECT_EQ(before.closed, 14U);
    ASSERT_EQ(before.open.size(), 2U);
    std::vector<double> gaps;
    for (const auto &[a, b] : before.open)
        gaps.push_back(std::hypot(a.x - b.x, a.y - b.y));
    std::ranges::sort(gaps);
    EXPECT_NEAR(gaps[0], 0.005, 1e-9);
    EXPECT_NEAR(gaps[1], 2, 1e-9);
    EXPECT_EQ(shapes_of(drawing, false).size(), 14U);
    const auto after = counted(drawing, true);
    EXPECT_EQ(after.closed, 15U);
    EXPECT_EQ(after.open.size(), 1U);
    EXPECT_EQ(shapes_of(drawing, true).size(), 15U);
    // Kept and read back it is the same drawing.
    const auto text = kept_text(drawing);
    const auto again = drawing_from(text);
    ASSERT_TRUE(again);
    EXPECT_EQ(kept_text(*again), text);
    EXPECT_EQ(counted(*again, true).closed, 15U);
}

/** R-FEAT-027 TC-3: scripts and links do nothing; an empty and a very large file are refused. */
TEST(Drawing, scripts_links_and_faulty_files) {
    const auto quiet = good("a.svg", "<?xml version='1.0'?><!DOCTYPE svg [<!ENTITY x SYSTEM 'file:///etc/passwd'>]>" +
                                         svg("<script>while(true){}</script><image href='https://example.com/a.png' width='9' height='9'/>"
                                             "<use href='https://example.com/b.svg#c'/><rect width='9' height='9'/>&x;"));
    EXPECT_EQ(quiet.filled.size(), 1U);
    EXPECT_EQ(refused("a.svg", svg("")), "This file has no outlines: it is empty, or has only pictures.");
    EXPECT_EQ(refused("a.svg", std::string(60'000'000, ' ')), "This file is too large: HackCAD reads drawings up to 50 MB.");
    EXPECT_EQ(refused("a.svg", ""), "This is not an SVG file, or it is damaged.");
    EXPECT_EQ(refused("a.svg", "<svg><g><rect width='9' height='9'/>"), "This SVG file is damaged: it ends too early.");
    EXPECT_EQ(refused("a.dxf", "hello\nyou\n"), "This is not a DXF file, or it is damaged.");
    EXPECT_NE(refused("a.dxf", dxf(line(0, 0, 1, 1)).substr(0, 120)), "");
    EXPECT_NE(refused("a.png", "x"), "");
    EXPECT_NE(refused("a.svg", svg("<rect width='1e300' height='9'/>")), "");
    // Copies of copies, groups in groups, and more curves than can be cut.
    std::string copies = "<rect id='a0' width='1' height='1'/>";
    for (int i = 1; i < 8; ++i) {
        copies += "<g id='a" + std::to_string(i) + "'>";
        for (int j = 0; j < 20; ++j)
            copies += "<use href='#a" + std::to_string(i - 1) + "' x='" + std::to_string(j) + "'/>";
        copies += "</g>";
    }
    EXPECT_NE(refused("a.svg", svg(copies)), "");
    EXPECT_NE(refused("a.svg", svg("<g id='a'><use href='#a'/></g>")), "");
    std::string deep;
    for (int i = 0; i < 100'000; ++i)
        deep += "<g>";
    EXPECT_NE(refused("a.svg", "<svg>" + deep), "");
    std::string many = "<path d='M0 0";
    for (int i = 0; i < 100'100; ++i)
        many += "h1v1";
    EXPECT_EQ(refused("a.svg", svg(many + "'/>")), "This drawing is too large: HackCAD reads up to 100,000 lines and curves.");
    const std::string itself = "0\nBLOCK\n2\nB\n0\nINSERT\n2\nB\n0\nENDBLK\n";
    EXPECT_NE(refused("a.dxf", dxf("0\nINSERT\n2\nB\n", "4", itself)), "");
    EXPECT_NE(refused("a.dxf", dxf("0\nINSERT\n2\nB\n70\n30000\n71\n30000\n", "4", "0\nBLOCK\n2\nB\n" + line(0, 0, 1, 1) + "0\nENDBLK\n")), "");
    EXPECT_NE(refused("a.dxf", dxf("0\nSPLINE\n71\n3\n10\n0\n20\n0\n40\n1\n")), "");
}

/** Bytes of every kind in a good file: read or refused, never worse. */
TEST(Drawing, damaged_bytes_do_no_harm) {
    const std::string first = svg("<g transform='rotate(4)'><path d='M0 0a20,10 0 0140 0c1 2 3 4 5 6z'/><rect rx='2' width='9' height='9'/></g>");
    const std::string second = dxf(line(0, 0, 1, 1) + "0\nLWPOLYLINE\n70\n1\n10\n0\n20\n0\n42\n1\n10\n10\n20\n0\n");
    unsigned seed = 7;
    for (int i = 0; i < 6000; ++i) {
        const bool is_svg = i % 2;
        auto text = is_svg ? first : second;
        for (int j = 0; j < 3; ++j) {
            seed = seed * 1103515245U + 12345U;
            text[(seed >> 8) % text.size()] = static_cast<char>((seed >> 16) & 0xFF);
        }
        const auto read = read_drawing(is_svg ? "a.svg" : "a.dxf", text);
        if (const auto *drawing = std::get_if<Drawing>(&read))
            EXPECT_TRUE(drawing_from(kept_text(*drawing)));
    }
}

constexpr const char *TOO_FAR = "This file has numbers that are too large to be a drawing.";
constexpr const char *TOO_MUCH_WORK = "This drawing takes too long to read: its style sheet is too large, or it repeats its parts too often.";

std::string repeated(const std::string &text, int times) {
    std::string all;
    for (int i = 0; i < times; ++i)
        all += text;
    return all;
}

/** R-FEAT-027 TC-5: every number of a curve counts, also those that its box does not show. */
TEST(Drawing, numbers_that_are_not_finite_are_refused) {
    EXPECT_EQ(refused("a.svg", svg("<path d='M0 0q1-1e308 1 2 2 2z'/>")), TOO_FAR);
    EXPECT_EQ(refused("a.svg", svg("<path fill='none' stroke='red' d='M0 0c1 1 1e308 1 2 2'/>", "viewBox='0 0 1 1' width='99' height='99'")), TOO_FAR);
    EXPECT_EQ(refused("a.svg", svg("<g transform='scale(1e200)'><path transform='scale(1e200 0)' d='M0 0L1 1L2 0z'/></g>")), TOO_FAR);
    EXPECT_EQ(refused("a.svg", svg("<path d='M0 0a1e200 1e-200 0 0 1 5 5z'/>")), TOO_FAR);
    const std::string spline = "0\nSPLINE\n71\n2\n40\n0\n40\n0\n40\n0\n40\n1\n40\n1\n40\n1\n10\n0\n20\n0\n41\n1\n10\n1\n20\n5\n41\n";
    const std::string end = "\n10\n2\n20\n0\n41\n1\n";
    EXPECT_EQ(refused("a.dxf", dxf(spline + "1" + end, "4")), "");
    EXPECT_EQ(refused("a.dxf", dxf(spline + "1e308" + end, "4")), TOO_FAR);
    EXPECT_EQ(refused("a.dxf", dxf("0\nLINE\n10\n0\n20\n0\n11\n5\n21\n1e308\n", "6")), TOO_FAR);
    EXPECT_EQ(refused("a.dxf", dxf("0\nELLIPSE\n10\n0\n20\n0\n11\n1e308\n21\n1e308\n40\n1e308\n")), TOO_FAR);
    // One that is as good as 0 is no reason to refuse a file.
    const auto tiny = good("a.dxf", dxf("0\nLINE\n10\n1e-310\n20\n0\n11\n5\n21\n0\n", "4"));
    EXPECT_TRUE(drawing_from(kept_text(tiny)));
}

/** R-FEAT-027 TC-5: absurd numbers anywhere in a file, by a fixed seed: it is refused, or what is kept can be read back. */
TEST(Drawing, absurd_numbers_are_refused_or_can_be_read_back) {
    const std::string first = svg("<g transform='translate(1 2) rotate(4) scale(2 3) skewX(5) matrix(1 2 3 4 5 6)'><path d='M0 0 A20 10 5 0 1 40 0 C1 2 3 4 5 6 S7 8 9 9 Q1 2 3 4 T5 5 H7 V8z'/>"
                                  "<rect rx='2' x='1' width='9' height='9'/><ellipse cx='4' cy='5' rx='3' ry='2'/><polyline fill='none' stroke='red' points='0,0 4,5 9,3'/></g>",
                                  "viewBox='0 0 40 40' width='50mm' height='60mm'");
    const std::string second = dxf(line(0, 0, 1, 1) + "0\nLWPOLYLINE\n70\n1\n10\n0\n20\n0\n42\n1\n10\n10\n20\n0\n0\nARC\n10\n1\n20\n2\n40\n3\n50\n4\n51\n95\n"
                                                      "0\nELLIPSE\n10\n1\n20\n2\n11\n3\n21\n4\n40\n0.5\n41\n1\n42\n2\n0\nCIRCLE\n10\n4\n20\n4\n40\n2\n"
                                                      "0\nSPLINE\n71\n2\n40\n0\n40\n0\n40\n0\n40\n1\n40\n1\n40\n1\n10\n0\n20\n0\n41\n1\n10\n1\n20\n5\n41\n2\n10\n2\n20\n0\n41\n1\n"
                                                      "0\nSPLINE\n11\n0\n21\n0\n11\n4\n21\n2\n11\n8\n21\n0\n0\nINSERT\n2\nB\n10\n3\n20\n4\n41\n2\n42\n3\n50\n30\n",
                                   "4", "0\nBLOCK\n2\nB\n10\n1\n20\n0\n" + line(1, 0, 3, 0) + "0\nARC\n10\n1\n20\n2\n40\n3\n50\n4\n51\n95\n0\nENDBLK\n");
    const std::array<std::string, 10> absurd{"1e308", "-1e308", "1e200", "-1e155", "1e100", "1e-155", "1e-308", "1e-320", "999999", "0"};
    unsigned seed = 381;
    const auto any = [&](std::size_t most) {
        seed = seed * 1103515245U + 12345U;
        return (seed >> 8) % most;
    };
    int read_back = 0;
    for (int i = 0; i < 800; ++i) {
        const bool is_svg = i % 2;
        auto text = is_svg ? first : second;
        for (std::size_t j = 0, count = 1 + any(2); j < count; ++j) {
            auto from = text.find_first_of("0123456789", any(text.size()));
            if (from == std::string::npos)
                continue;
            while (from > 0 && text[from - 1] >= '0' && text[from - 1] <= '9')
                --from;
            const auto end = std::min(text.find_first_not_of("0123456789.", from), text.size());
            text.replace(from, end - from, absurd.at(any(absurd.size())));
        }
        const auto read = read_drawing(is_svg ? "a.svg" : "a.dxf", text);
        if (const auto *drawing = std::get_if<Drawing>(&read)) {
            EXPECT_TRUE(drawing_from(kept_text(*drawing))) << "variant " << i;
            ++read_back;
        }
    }
    EXPECT_GT(read_back, 100);
}

/** R-FEAT-027 TC-6: a small file that asks for much work is refused, whichever way it does so. */
TEST(Drawing, work_for_styles_and_copies_has_one_limit) {
    // Many rules for one class, and many elements that have it.
    EXPECT_EQ(refused("a.svg", svg("<style>" + repeated(".a{fill:none}", 19'000) + "</style>" + repeated("<path class='a' d='M0 0h1'/>", 20'000))), TOO_MUCH_WORK);
    // One element alone.
    EXPECT_EQ(refused("a.svg", svg("<style>" + repeated(".a{fill:none}", 19'000) + "</style><path class='" + repeated("a ", 20'000) + "' d='M0 0h1v1z'/>")), TOO_MUCH_WORK);
    // An element with a long attribute, or a long comment, that is copied again and again.
    const auto copied = [](const std::string &inside) { return svg("<defs><g id='a'>" + inside + "</g></defs>" + repeated("<use href='#a'/>", 20'000)); };
    const std::string shape = "<path d='M0 0h1v1z'/>";
    EXPECT_EQ(refused("a.svg", copied("<g transform='" + repeated("scale(1)", 20'000) + "'>" + shape + "</g>")), TOO_MUCH_WORK);
    EXPECT_EQ(refused("a.svg", copied("<g style='" + repeated("fill:red;", 20'000) + "'>" + shape + "</g>")), TOO_MUCH_WORK);
    EXPECT_EQ(refused("a.svg", "<svg><style>.b{fill:none}</style>" + copied("<g class='" + repeated("a ", 20'000) + "'>" + shape + "</g>").substr(5)), TOO_MUCH_WORK);
    EXPECT_EQ(refused("a.svg", copied("<!--" + std::string(200'000, 'x') + "-->" + shape)), TOO_MUCH_WORK);
    EXPECT_EQ(refused("a.svg", copied("<path d='" + repeated("M0 0", 50'000) + "'/>")), TOO_MUCH_WORK);
}

/** R-FEAT-027 TC-6: styles as Illustrator and Inkscape write them, in a drawing as large as they come, stay well under the limit. */
TEST(Drawing, large_drawings_with_ordinary_styles_are_read) {
    std::string classes, shapes, inkscape;
    for (int i = 0; i < 500; ++i)
        classes += ".st" + std::to_string(i) + "{fill:#1D1D1B;stroke:#FFFFFF;stroke-width:0.25;stroke-linecap:round;stroke-linejoin:round;stroke-miterlimit:10;}\n";
    for (int i = 0; i < 20'000; ++i) {
        const auto d = "' d='M" + std::to_string(i % 200) + "," + std::to_string(i / 200) + "h0.5v0.5h-0.5z'/>\n";
        shapes += "<path class='st0 st" + std::to_string(i % 500) + d;
        inkscape += "<path id='path" + std::to_string(i) +
                    "' style='color:#000000;fill:#ffcc00;fill-opacity:1;fill-rule:evenodd;stroke:#000000;stroke-width:0.26458332px;stroke-linecap:butt;stroke-linejoin:miter;"
                    "stroke-opacity:1;display:inline;overflow:visible;visibility:visible;opacity:1;marker:none;enable-background:accumulate" + d;
    }
    EXPECT_EQ(good("a.svg", svg("<style type='text/css'>\n" + classes + "</style>" + shapes)).filled.size(), 20'000U);
    EXPECT_EQ(good("a.svg", svg(inkscape)).filled.size(), 20'000U);
    // One part, used very often.
    EXPECT_EQ(good("a.svg", svg("<style>.a{fill:red}</style><defs><circle id='a' class='a' r='1'/></defs>" + repeated("<use href='#a'/>", 50'000))).filled.size(), 50'000U);
}


/** The kinds that were not read, as `HATCH (2)*`, where the star says that they may be an area. */
std::string kinds(const std::vector<Unread> &unread) {
    std::string all;
    for (const auto &one : unread)
        all += (all.empty() ? "" : ", ") + named(one) + (one.area ? "*" : "");
    return all;
}
Painted painted(std::string_view name, const std::string &text) {
    auto read = read_painted(name, text);
    if (const auto *why = std::get_if<core::Refusal>(&read)) {
        ADD_FAILURE() << why->reason;
        return {};
    }
    return std::get<Painted>(std::move(read));
}

/** R-FEAT-027 TC-7, C11: what a DXF file has and HackCAD does not read is named with its place. */
TEST(Drawing, dxf_names_what_it_does_not_read) {
    const std::string hatch = "0\nHATCH\n8\n0\n10\n0\n20\n0\n2\nSOLID\n91\n1\n92\n2\n93\n3\n10\n5\n20\n6\n10\n8\n20\n6\n10\n8\n20\n9\n";
    const auto read = good("a.dxf", dxf(line(0, 0, 4, 0) + hatch + hatch + "0\nPOINT\n8\n0\n10\n3\n20\n4\n0\nDIMENSION\n8\n0\n10\n1\n20\n1\n", "4"));
    EXPECT_EQ(kinds(read.unread), "HATCH (2)*, POINT, DIMENSION");
    ASSERT_FALSE(read.unread.empty());
    ASSERT_TRUE(read.unread[0].at);
    EXPECT_NEAR(read.unread[0].at->x, 5, 1e-9);
    EXPECT_NEAR(read.unread[0].at->y, 6, 1e-9);
    // What is in space, a mesh, and a block that is not there.
    EXPECT_EQ(kinds(good("a.dxf", dxf(line(0, 0, 4, 0) + "0\nCIRCLE\n8\n0\n10\n1\n20\n1\n40\n2\n210\n1\n230\n0\n")).unread), "CIRCLE that is not flat*");
    EXPECT_EQ(kinds(good("a.dxf", dxf(line(0, 0, 4, 0) + "0\nELLIPSE\n8\n0\n10\n1\n20\n1\n11\n2\n21\n0\n40\n0.5\n210\n1\n230\n0\n")).unread), "ELLIPSE that is not flat*");
    EXPECT_EQ(kinds(good("a.dxf", dxf(line(0, 0, 4, 0) + "0\nPOLYLINE\n8\n0\n70\n64\n0\nVERTEX\n8\n0\n10\n7\n20\n1\n0\nVERTEX\n8\n0\n10\n8\n20\n1\n0\nSEQEND\n")).unread), "POLYLINE as a mesh*");
    EXPECT_EQ(kinds(good("a.dxf", dxf(line(0, 0, 4, 0) + "0\nINSERT\n8\n0\n2\nGONE\n10\n1\n20\n1\n")).unread), "INSERT of a missing block*");
    // In a block it is named where the block stands, and as hidden when the file does not show it.
    const auto block = good("a.dxf", dxf(line(0, 0, 4, 0) + "0\nINSERT\n8\n0\n2\nB\n10\n10\n20\n20\n", "4", "0\nBLOCK\n2\nB\n10\n0\n20\n0\n" + hatch + "0\nENDBLK\n"));
    ASSERT_EQ(kinds(block.unread), "HATCH*");
    EXPECT_NEAR(block.unread[0].at->x, 15, 1e-9);
    EXPECT_EQ(kinds(good("a.dxf", dxf(line(0, 0, 4, 0) + "0\nHATCH\n60\n1\n10\n0\n20\n0\n0\nVIEWPORT\n10\n0\n20\n0\n")).unread), "hidden HATCH");
    // A file with nothing else says so.
    EXPECT_NE(refused("a.dxf", dxf(hatch)).find("HATCH"), std::string::npos) << refused("a.dxf", dxf(hatch));
}

/** R-FEAT-027 TC-7, C11: a SOLID goes 1, 2, 4, 3, and is a triangle when its last two corners are one. */
TEST(Drawing, dxf_solids_are_filled_shapes) {
    const std::string square = "8\n0\n10\n1\n20\n1\n11\n4\n21\n1\n12\n1\n22\n3\n13\n4\n23\n3\n";
    for (const std::string kind : {"SOLID", "TRACE"}) {
        const auto read = good("a.dxf", dxf("0\n" + kind + "\n" + square, "4"));
        ASSERT_EQ(read.filled.size(), 1U) << kind;
        EXPECT_NEAR(area_of(read.filled), 6, 1e-9);
        EXPECT_EQ(kinds(read.unread), "");
    }
    EXPECT_NEAR(area_of(good("a.dxf", dxf("0\nSOLID\n8\n0\n10\n0\n20\n0\n11\n4\n21\n0\n12\n0\n22\n2\n", "4")).filled), 4, 1e-9);
    EXPECT_NEAR(all_of(good("a.dxf", dxf("0\nSOLID\n210\n0\n220\n0\n230\n-1\n" + square, "4"))).low.x, -4, 1e-9);
}

TEST(Drawing, dxf_lines_of_an_uneven_width_say_so) {
    const auto one = [](const std::string &widths) { return painted("a.dxf", dxf("0\nLWPOLYLINE\n8\n0\n10\n0\n20\n0\n" + widths + "10\n5\n20\n0\n", "4")).inks.at(0); };
    EXPECT_EQ(one("40\n1\n41\n2\n").line, Ink::Line::changing);
    EXPECT_EQ(one("40\n1\n41\n1\n").line, Ink::Line::even);
    EXPECT_NEAR(one("40\n1\n41\n1\n").width, 1, 1e-9);
    EXPECT_EQ(one("").line, Ink::Line::even);
}

/** Lines without length: their ends alone are seen. */
TEST(Drawing, svg_dots_are_the_ends_of_their_line) {
    const std::string size = R"(width="50mm" height="50mm" viewBox="0 0 50 50")";
    const std::string lines = R"(" fill="none" stroke="black" stroke-width="2")";
    for (const std::string &shape : {R"(<path d="M10 10h0)" + lines + "%/>", R"(<path d="M10 10z)" + lines + "%/>", R"(<path d="M10 10L10 10L10 10)" + lines + "%/>",
                                     R"(<line x1="10" y1="10" x2="10" y2="10)" + lines + "%/>", R"(<polyline points="10,10 10,10)" + lines + "%/>"}) {
        const auto read = [&](const std::string &cap) {
            auto text = shape;
            return painted("a.svg", svg(text.replace(text.find('%'), 1, cap.empty() ? "" : " stroke-linecap=\"" + cap + "\""), size)).inks;
        };
        const auto round = read("round"), square = read("square");
        ASSERT_EQ(round.size(), 1U) << shape;
        ASSERT_EQ(square.size(), 1U) << shape;
        EXPECT_TRUE(round[0].filled && round[0].dot);
        const auto &circle = std::get<kernel::Circle>(round[0].lines.at(0).at(0));
        EXPECT_NEAR(circle.radius, 1, 1e-9);
        EXPECT_NEAR(circle.centre.x, 10, 1e-9);
        EXPECT_NEAR(circle.centre.y, all_of(good("a.svg", svg(R"(<rect x="0" y="10" width="1" height="1"/>)", size))).high.y, 1e-9);
        EXPECT_NEAR(box_of(square[0].lines.at(0)).width(), 2, 1e-9);
        EXPECT_NEAR(box_of(square[0].lines.at(0)).height(), 2, 1e-9);
        EXPECT_TRUE(read("").empty()) << shape;
    }
    // Only to move the pen draws nothing.
    EXPECT_TRUE(painted("a.svg", svg(R"(<path d="M10 10M20 20" stroke="black" stroke-linecap="round"/>)")).inks.empty());
    // Square ends turn with the element, and a drawing that wants outlines hears of its dots.
    const auto turned = good("a.svg", svg(R"x(<path d="M0 0h9"/><rect width="4" height="4"/><path transform="rotate(45)" d="M10 10h0" stroke="black" stroke-width="2" stroke-linecap="square"/>)x", size));
    EXPECT_EQ(turned.filled.size(), 1U);
    EXPECT_EQ(kinds(turned.unread), "dot");
}

/** What is not to be seen is not there, whichever way the file says so. */
TEST(Drawing, svg_what_is_transparent_is_not_drawn) {
    const std::string shape = "d='M0 0h4v4h-4z'";
    for (const std::string gone : {"fill-opacity='0'", "fill-opacity='0%'", "style='fill-opacity:0.0'", "opacity='0%'", "fill='#ff000000'", "fill='#f000'", "fill='rgba(255,0,0,0)'", "fill='rgb(255 0 0 / 0%)'",
                                   "stroke-opacity='0' fill='none' stroke='red'", "visibility='hidden'", "visibility='collapse'", "display='none'"})
        EXPECT_TRUE(painted("a.svg", svg("<path " + gone + " " + shape + "/>")).inks.empty()) << gone;
    EXPECT_TRUE(painted("a.svg", svg("<g fill-opacity='0'><path " + shape + "/></g>")).inks.empty());
    EXPECT_EQ(painted("a.svg", svg("<g fill-opacity='0'><path fill-opacity='1' " + shape + "/></g>")).inks.size(), 1U);
    const auto line = painted("a.svg", svg("<path fill-opacity='0' stroke='red' " + shape + "/>")).inks;
    ASSERT_EQ(line.size(), 1U);
    EXPECT_FALSE(line[0].filled);
    for (const std::string half : {"opacity='0.5'", "fill-opacity='50%'", "fill='#ff000080'"}) {
        const auto inks = painted("a.svg", svg("<path " + half + " " + shape + "/>")).inks;
        ASSERT_EQ(inks.size(), 1U) << half;
        EXPECT_TRUE(inks[0].faint) << half;
    }
    EXPECT_FALSE(painted("a.svg", svg("<path opacity='1' fill='#ff0000ff' " + shape + "/>")).inks.at(0).faint);
}

/** R-FEAT-027 TC-7, C11: the same for an SVG file. */
TEST(Drawing, svg_names_what_it_does_not_read) {
    const std::string size = R"(width="50mm" height="50mm" viewBox="0 0 50 50")", shape = "<rect x='5' y='5' width='4' height='4'/>";
    const std::string defs = "<defs><clipPath id='c'><rect width='1' height='1'/></clipPath><pattern id='p'/><linearGradient id='l'/></defs>";
    const auto said = [&](const std::string &inside) { return kinds(good("a.svg", svg(defs + shape + inside, size)).unread); };
    EXPECT_EQ(said(""), "");
    EXPECT_EQ(said("<g clip-path='url(#c)'>" + shape + shape + "</g>"), "clip path (2)*");
    EXPECT_EQ(said("<g style='clip-path:url(#c)'><g clip-path='none'>" + shape + "</g></g>"), "clip path*");
    EXPECT_EQ(said("<g clip-path='none' mask='none' style='marker:none;filter:none;stroke-dasharray:none'>" + shape + "</g>"), "");
    EXPECT_EQ(said("<path mask='url(#m)' d='M0 0h1v1z'/>"), "mask*");
    EXPECT_EQ(said("<path fill='url(#p)' d='M0 0h1v1z'/>"), "pattern*");
    EXPECT_EQ(said("<path fill='url(#l)' d='M0 0h1v1z'/>"), "");
    EXPECT_EQ(said("<path marker-end='url(#m)' d='M0 0h1v1z'/>"), "marker*");
    EXPECT_EQ(said("<path stroke-dasharray='3 2' stroke='red' d='M0 0h1v1z'/>"), "dashed line*");
    EXPECT_EQ(said("<image x='10' y='20' width='5' height='5'/><image display='none'/>"), "image*");
    EXPECT_EQ(said("<use href='#gone'/><use href='other.svg#a'/>"), "copy of something outside the file (2)*");
    EXPECT_EQ(said("<foreignObject><p/></foreignObject>"), "foreignObject");
    EXPECT_EQ(said("<style>g .a, .b > .c{fill:none} @font-face{src:x} .d:hover{cursor:help}</style>"), R"(rule of a style sheet "g .a"*, rule of a style sheet ".b > .c"*)");
    // Whatever keeps a rule from being understood, its selector is named, and the rules beside it count.
    for (const std::string selector : {"g path", "*", ":root", "[d]", "path.a", "g&gt;path", "@media print"})
        EXPECT_EQ(said("<style>" + selector + "{stroke:#000}</style>"), "rule of a style sheet \"" + selector + "\"*");
    EXPECT_EQ(said("<style>path{/* a line */ fill:none}</style>"), "rule of a style sheet \"path\"*");
    EXPECT_EQ(said("<style>@import url(a.css);</style>"), "@import*");
    EXPECT_EQ(said("<style>" + repeated(".a{}", 20'000) + "path{fill:none}</style>"), "rules of style sheets after the first 20,000*");
    EXPECT_EQ(said("<style>.a{fill:none} path{fill:none</style>"), "damaged style sheet*");
    EXPECT_EQ(said("<style>/* g path */ .a, path, #b {fill:none}\n@font-face{src:x} /* end */</style>"), "");
    // A long one is cut, and letters that are no letters of a selector do no harm.
    EXPECT_LT(said("<style>" + std::string(5000, 'a') + " b\xff\xfe{fill:none}</style>").size(), 120U);
    const auto image = good("a.svg", svg(shape + "<image x='10' y='20' width='5' height='5'/>", size));
    ASSERT_TRUE(!image.unread.empty() && image.unread[0].at);
    EXPECT_NEAR(image.unread[0].at->x, 10, 1e-9);
    EXPECT_NEAR(image.unread[0].at->y - all_of(image).high.y, -15, 1e-9);
}

/** R-FEAT-027 TC-7, C11: a path ends at its first mistake, and the rest of it is not lost in silence. */
TEST(Drawing, svg_damaged_paths_are_named) {
    const std::string size = R"(width="50mm" height="50mm" viewBox="0 0 50 50")", shape = "<rect x='5' y='5' width='4' height='4'/>";
    const auto said = [&](const std::string &inside) { return kinds(good("a.svg", svg(shape + inside, size)).unread); };
    for (const std::string d : {"M0 0h4v4z M9 9h4v4x", "M0 0h4v4 L 7", "M0 0h4v4h 3 oops", "M0 0h4 a1 1 0 2 0 3 3", "L 10 10 L 20 0", "0 0 h4v4z", "M0 0h4v4z 5 5"})
        EXPECT_EQ(said("<path d='" + d + "'/>"), "damaged path*") << d;
    EXPECT_EQ(said("<polyline points='0,0 4,0 4,4 7'/><polygon points='0,0 4,0 a 4,4'/>"), "damaged path (2)*");
    for (const std::string d : {"", " ", "none", "M0 0h4v4z", "M0,0 4,0 4,4z m1 1 2 0 0 2z ", "M10 10M20 20"})
        EXPECT_EQ(said("<path d='" + d + "'/><polygon points='0,0 4,0 4,4 '/>"), "") << d;
    // What is not painted is not missed.
    EXPECT_EQ(said("<path fill='none' d='M0 0h4 oops'/><path display='none' d='M0 0h4 oops'/>"), "");
    const auto damaged = good("a.svg", svg(shape + "<path d='M10 20h5v5 L 7'/>", size));
    ASSERT_TRUE(!damaged.unread.empty() && damaged.unread[0].at);
    EXPECT_NEAR(damaged.unread[0].at->x, 15, 1e-9);
}

/** White is white in every spelling, and a colour that is not understood is named. */
TEST(Drawing, svg_colours_are_compared_by_their_value) {
    const std::string shape = " d='M0 0h4v4h-4z'/>";
    const auto is_paper = [&](const std::string &attributes) {
        const auto all = painted("a.svg", svg("<path " + attributes + shape));
        EXPECT_EQ(kinds(all.unread), "") << attributes;
        return all.inks.size() == 1 && all.inks[0].paper;
    };
    for (const std::string white : {"white", "White", "#fff", "#FfF", "#ffff", "#FFFfff", "#ffffffff", "rgb(255,255,255)", "RGB(255 255 255)", "rgb( 100% , 100% , 100% )", "rgba(255,255,255,1)", "rgb(255 255 255 / 100%)",
                                    "hsl(0, 0%, 100%)", "hsla(120deg 50% 100% / 1)", "#ffffff icc-color(a, 1)"}) {
        EXPECT_TRUE(is_paper("fill='" + white + "'")) << white;
        EXPECT_TRUE(is_paper("fill='none' stroke='" + white + "'")) << white;
        EXPECT_TRUE(is_paper("style='fill: " + white + " !important'")) << white;
    }
    EXPECT_TRUE(is_paper("color='#FFF' fill='currentColor'"));
    for (const std::string other : {"black", "Red", "#000", "#fffffe", "rgb(0,0,0)", "rgb(255,255,0)", "hsl(0,100%,50%)", "currentColor", "LightGoldenrodYellow"})
        EXPECT_FALSE(is_paper("fill='" + other + "'")) << other;
    for (const std::string none : {"none", "None", "transparent"})
        EXPECT_TRUE(painted("a.svg", svg("<path fill='" + none + "'" + shape)).inks.empty()) << none;
    for (const std::string odd : {"var(--x)", "lab(100% 0 0)", "#ff", "#ggg", "whitish", "rgb(255,255)", "context-fill"})
        EXPECT_EQ(kinds(painted("a.svg", svg("<path fill='" + odd + "'" + shape)).unread), "colour \"" + odd + "\"*") << odd;
}

// trace: R-FEAT-027.TC-8, C11
TEST(Drawing, dxf_hidden_things_are_counted) {
    const auto kinds_in = [](const std::string &entities, const std::string &tables = "") { return kinds(good("a.dxf", tables + dxf(line(0, 0, 1, 0) + entities, "4")).unread); };
    EXPECT_EQ(kinds_in("0\nCIRCLE\n8\n0\n60\n1\n10\n3\n20\n4\n40\n1\n0\nCIRCLE\n8\n0\n60\n1\n10\n3\n20\n4\n40\n1\n0\nHATCH\n60\n1\n"), "hidden CIRCLE (2), hidden HATCH");
    EXPECT_EQ(kinds_in("0\nCIRCLE\n8\n0\n67\n1\n10\n3\n20\n4\n40\n1\n0\nVIEWPORT\n67\n1\n"), "CIRCLE on a paper layout");
    const std::string tables = "0\nSECTION\n2\nTABLES\n0\nLAYER\n2\noff\n70\n0\n62\n-3\n0\nLAYER\n70\n1\n2\ncold\n62\n3\n0\nENDTAB\n0\nENDSEC\n";
    const std::string poly = "0\nPOLYLINE\n8\ncold\n66\n1\n0\nVERTEX\n8\ncold\n10\n0\n20\n0\n0\nVERTEX\n8\ncold\n10\n6\n20\n0\n0\nSEQEND\n8\ncold\n";
    EXPECT_EQ(kinds_in("0\nCIRCLE\n8\noff\n10\n3\n20\n4\n40\n1\n" + poly, tables), "hidden CIRCLE, hidden POLYLINE");
    // A table without an end keeps its last layer too.
    EXPECT_EQ(kinds_in("0\nCIRCLE\n8\noff\n10\n3\n20\n4\n40\n1\n", "0\nSECTION\n2\nTABLES\n0\nLAYER\n2\noff\n62\n-3\n"), "hidden CIRCLE");
    // The marks of dimensions that no program prints stay unsaid.
    EXPECT_EQ(kinds_in("0\nPOINT\n8\nDEFPOINTS\n10\n3\n20\n4\n"), "");
    const auto place = good("a.dxf", dxf(line(0, 0, 1, 0) + "0\nCIRCLE\n8\n0\n60\n1\n10\n3\n20\n4\n40\n1\n", "4")).unread;
    ASSERT_TRUE(place.size() == 1 && place[0].at);
    EXPECT_NEAR(place[0].at->x, 3, 1e-9);
    EXPECT_NEAR(place[0].at->y, 4, 1e-9);
}

// trace: R-FEAT-027.TC-8, C11
TEST(Drawing, svg_important_styles_win_and_style_sheets_outside_are_named) {
    const auto count = [](const std::string &text) { return good("a.svg", svg(text + "<rect width='3' height='3'/>")).filled.size(); };
    const std::string path = R"(d="M0 0h9v9H0z"/>)";
    EXPECT_EQ(count("<style>.a{fill:none!important}</style><path class='a' style='fill:red' " + path), 1U);
    EXPECT_EQ(count("<style>.a{fill:none ! important}#b{fill:red}</style><path class='a' id='b' " + path), 1U);
    // The more exact of two that are important, and a style that is important itself.
    EXPECT_EQ(count("<style>.a{fill:none!important}#b{fill:red!important}</style><path class='a' id='b' " + path), 2U);
    EXPECT_EQ(count("<style>.a{fill:none!important}</style><path class='a' style='fill:red !important' " + path), 2U);
    // It holds for its own element, and not for what is in it.
    EXPECT_EQ(count("<style>.a{fill:none!important}</style><g class='a'><path style='fill:red' " + path + "</g>"), 2U);
    EXPECT_EQ(count("<style>.a{display:none!important}</style><path class='a' style='display:inline' " + path), 1U);
    EXPECT_EQ(count("<style>.a{display:none}#b{display:inline}</style><path class='a' id='b' " + path), 2U);
    const std::string sheet = "<?xml-stylesheet type='text/css' href='a.css'?>", drawing = svg("<rect width='3' height='3'/>");
    EXPECT_EQ(kinds(good("a.svg", "<?xml version='1.0'?>\n" + sheet + drawing).unread), "xml-stylesheet*");
    EXPECT_EQ(kinds(good("a.svg", "<?xml version='1.0'?><!-- " + sheet + " -->" + drawing).unread), "");
}

} // namespace
