// Cutting files without the kernel: contours, gaps, kerf, profiles, and the DXF and SVG text read back (R-XCH-010 to R-XCH-013).
#include "core/cutting/layout.h"
#include "core/cutting/profile.h"
#include "core/cutting/sources.h"
#include "core/cutting/writers.h"
#include "core/json.h"
#include "core/sketch/sketch.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <numbers>
#include <set>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "cutting_readers.h"

namespace {

using namespace core::cutting;
constexpr double PI = std::numbers::pi;

// Four lines around a rectangle, counter-clockwise from its lower left corner.
std::vector<Piece> rectangle(double x, double y, double width, double height, const std::string &name) {
    const Point a{x, y}, b{x + width, y}, c{x + width, y + height}, d{x, y + height};
    return {line(a, b, name + "-1"), line(b, c, name + "-2"), line(c, d, name + "-3"), line(d, a, name + "-4")};
}

void add(std::vector<Piece> &to, const std::vector<Piece> &more) { to.insert(to.end(), more.begin(), more.end()); }

// The plate of R-XCH-010 TC-1: 100 × 60 with corners of radius 5 and two holes of 6 mm.
std::vector<Piece> plate() {
    return {line({5, 0}, {95, 0}, "plate-1"),     arc({95, 5}, 5, -PI / 2, PI / 2, "plate-2"), line({100, 5}, {100, 55}, "plate-3"),
            arc({95, 55}, 5, 0, PI / 2, "plate-4"), line({95, 60}, {5, 60}, "plate-5"),       arc({5, 55}, 5, PI / 2, PI / 2, "plate-6"),
            line({0, 55}, {0, 5}, "plate-7"),       arc({5, 5}, 5, PI, PI / 2, "plate-8"),    arc({20, 30}, 3, 0, 2 * PI, "hole-1"),
            arc({80, 30}, 3, 0, 2 * PI, "hole-2")};
}

// An L-shaped recess, such as an engraved letter.
std::vector<Piece> letter(double x, double y) {
    const std::vector<Point> at{{x, y}, {x + 6, y}, {x + 6, y + 2}, {x + 2, y + 2}, {x + 2, y + 10}, {x, y + 10}};
    std::vector<Piece> out;
    for (std::size_t i = 0; i < at.size(); ++i)
        out.push_back(line(at[i], at[(i + 1) % at.size()], "letter-" + std::to_string(i)));
    return out;
}

const CutProfile &profile(const std::string &id) {
    static const auto all = make_cut_profiles({});
    const auto *found = find_cut_profile(all, id);
    if (!found)
        throw std::runtime_error("no profile " + id);
    return *found;
}

std::vector<Operation> operations_of(const Flat &flat) {
    std::vector<Operation> result;
    for (std::size_t i = 0; i < flat.contours.size(); ++i)
        result.push_back(proposed(flat, i));
    return result;
}

Laid laid_of(const Flat &flat, const std::vector<Operation> &operations, double kerf = 0) {
    return lay_out(flat, operations, check(flat, operations, kerf));
}

std::size_t named(const Flat &flat, const std::string &name) {
    for (std::size_t i = 0; i < flat.contours.size(); ++i)
        if (flat.contours[i].name == name)
            return i;
    throw std::runtime_error("no contour " + name);
}

double distance_to(Point p, const std::vector<Point> &polyline) {
    double best = std::numeric_limits<double>::infinity();
    for (std::size_t i = 1; i < polyline.size(); ++i) {
        const Point a = polyline[i - 1], way = polyline[i] - a;
        const double length = dot(way, way);
        const double t = length > 0 ? std::clamp(dot(p - a, way) / length, 0.0, 1.0) : 0;
        best = std::min(best, apart(p, a + way * t));
    }
    return best;
}

} // namespace

// R-XCH-012 C1, C2; R-XCH-013 C4
TEST(cutting, closed_contours_are_outlines_and_holes) {
    auto pieces = plate();
    add(pieces, letter(40, 20));
    const auto flat = arrange(pieces, {"letter-0", "letter-1", "letter-2", "letter-3", "letter-4", "letter-5"});
    ASSERT_EQ(flat.contours.size(), 4U);
    EXPECT_TRUE(flat.gaps.empty());
    const auto &outline = flat.contours[named(flat, "Outline")];
    EXPECT_EQ(outline.role, Role::outline);
    EXPECT_GT(area(ring_of(outline)), 0);
    for (const auto *name : {"Hole 1", "Hole 2", "Engraving 1"}) {
        const auto i = named(flat, name);
        EXPECT_TRUE(flat.contours[i].closed);
        EXPECT_LT(area(ring_of(flat.contours[i])), 0) << name;
    }
    EXPECT_EQ(proposed(flat, named(flat, "Outline")), Operation::cut);
    EXPECT_EQ(proposed(flat, named(flat, "Hole 1")), Operation::cut);
    EXPECT_EQ(proposed(flat, named(flat, "Engraving 1")), Operation::engrave);
    // The keys follow the lines, not the order of the pieces.
    auto turned = pieces;
    std::reverse(turned.begin(), turned.end());
    EXPECT_EQ(arrange(turned).contours[0].key, arrange(pieces).contours[0].key);
}

// R-XCH-012 TC-1, as far as the core goes: the questions are those of the shell's test
TEST(cutting, gaps_are_found_and_closed_on_a_copy) {
    std::vector<Piece> pieces;
    const double gaps[] = {0.0008, 0.008, 0.4, 0};
    for (int i = 0; i < 4; ++i) {
        auto square = rectangle(i * 60.0, 0, 50, 50, "square" + std::to_string(i));
        square.back().to.y += gaps[i]; // the last line stops short of the first corner
        add(pieces, square);
    }
    const auto flat = arrange(pieces);
    const auto checked = check(flat, operations_of(flat), 0);
    EXPECT_EQ(checked.closed, 2);
    EXPECT_EQ(checked.open, 2);
    ASSERT_EQ(checked.gaps.size(), 2U);
    EXPECT_NEAR(checked.gaps[0].size, 0.008, 1e-9);
    EXPECT_NEAR(checked.gaps[1].size, 0.4, 1e-9);
    EXPECT_EQ(proposed(flat, checked.gaps[0].first), Operation::cut);

    const auto closed = close_gaps(flat, {0}); // "Leave it" for the 0.4 mm gap
    const auto after = check(closed, operations_of(closed), 0);
    EXPECT_EQ(after.closed, 3);
    EXPECT_EQ(after.open, 1);
    EXPECT_EQ(after.gaps.size(), 1U);
    EXPECT_EQ(check(flat, operations_of(flat), 0).closed, 2); // the contours that were taken stay as they were (C8)
    // A contour that is left out counts for nothing.
    auto out = operations_of(flat);
    out[flat.gaps[1].first] = Operation::leave_out;
    const auto without = check(flat, out, 0);
    EXPECT_EQ(without.open, 1);
    EXPECT_EQ(without.gaps.size(), 1U);
}

// R-XCH-012 TC-2
TEST(cutting, kerf_moves_outlines_out_and_holes_in) {
    auto pieces = rectangle(0, 0, 100, 60, "plate");
    pieces.push_back(arc({30, 30}, 3, 0, 2 * PI, "hole"));
    pieces.push_back(line({60, 20}, {90, 20}, "mark"));
    const auto flat = arrange(pieces);
    const auto operations = operations_of(flat);
    EXPECT_EQ(operations[named(flat, "Line 1")], Operation::engrave);
    const auto laid = laid_of(flat, operations, 0.2);
    EXPECT_NEAR(laid.width, 100.2, 1e-9);
    EXPECT_NEAR(laid.height, 60.2, 1e-9);
    bool hole = false, mark = false;
    for (const auto &contour : laid.contours)
        for (const auto &piece : contour.pieces) {
            if (piece.source == "hole") {
                hole = true;
                EXPECT_NEAR(piece.radius * 2, 5.8, 1e-9);
                EXPECT_NEAR(piece.centre.x, 30.1, 1e-9);
            }
            if (piece.source == "mark") { // where it was on the part, which starts 0.1 further out now
                mark = true;
                EXPECT_NEAR(std::min(piece.from.x, piece.to.x), 60.1, 1e-9);
                EXPECT_NEAR(piece.from.y, 20.1, 1e-9);
                EXPECT_NEAR(apart(piece.from, piece.to), 30, 1e-9);
            }
        }
    EXPECT_TRUE(hole);
    EXPECT_TRUE(mark);
}

// R-XCH-012 TC-3
TEST(cutting, a_slot_narrower_than_the_cut_and_a_duplicate_are_found) {
    auto pieces = rectangle(0, 0, 100, 60, "plate");
    add(pieces, rectangle(20, 20, 10, 0.15, "slot"));
    const auto flat = arrange(pieces);
    auto operations = operations_of(flat);
    const auto checked = check(flat, operations, 0.2);
    ASSERT_EQ(checked.troubles.size(), 1U);
    EXPECT_EQ(flat.contours[checked.troubles[0].contour].name, "Hole 1");
    EXPECT_NEAR(checked.troubles[0].width, 0.15, 0.005);
    EXPECT_TRUE(check(flat, operations, 0.1).troubles.empty());
    operations[named(flat, "Hole 1")] = Operation::leave_out;
    EXPECT_TRUE(check(flat, operations, 0.2).troubles.empty());

    auto twice = rectangle(0, 0, 100, 60, "plate");
    twice.push_back(arc({30, 30}, 3, 0, 2 * PI, "a"));
    twice.push_back(arc({30, 30}, 3, PI, 2 * PI, "b"));
    twice.push_back(line({50, 10}, {50, 50}, "crossing"));
    twice.push_back(line({40, 30}, {60, 30}, "crossed"));
    const auto both = arrange(twice);
    const auto found = check(both, operations_of(both), 0).overlaps;
    EXPECT_EQ(found.duplicates.size(), 1U);
    EXPECT_EQ(found.crossings.size(), 1U);
}

// R-XCH-010 C7 and TC-2
TEST(cutting, a_sketch_gives_its_curves_and_no_helping_lines) {
    const auto params = json::parse(R"({"entities":[
        {"id":"point-1","kind":"point","position":[0,0]},
        {"id":"point-2","kind":"point","position":[20,15]},
        {"id":"point-3","kind":"point","position":[40,0]},
        {"id":"spline-1","kind":"spline","points":["point-1","point-2","point-3"]},
        {"id":"ellipse-1","kind":"ellipse","center":[70,20],"focus":[78,20],"minorRadius":5},
        {"id":"circle-1","kind":"circle","center":[20,0],"radius":30,"construction":true},
        {"id":"line-1","kind":"line","start":[0,-10],"end":[40,-10],"reference":true}],"constraints":[]})");
    ASSERT_TRUE(params);
    const auto read = sketch::from_json(*params->as<json::Object>());
    ASSERT_TRUE(std::holds_alternative<sketch::Sketch>(read)) << std::get<std::string>(read);
    const auto pieces = sketch_pieces(std::get<sketch::Sketch>(read));
    for (const auto &piece : pieces)
        EXPECT_TRUE(piece.source == "spline-1" || piece.source == "ellipse-1") << piece.source;
    const auto flat = arrange(pieces);
    ASSERT_EQ(flat.contours.size(), 2U);
    const auto laid = laid_of(flat, operations_of(flat));

    const auto curves = readers::read_dxf(dxf_text(laid, profile("plain"), DxfVersion::r2000, false));
    EXPECT_TRUE(curves.problems.empty()) << curves.problems.front();
    int splines = 0, ellipses = 0;
    for (const auto &entity : curves.entities) {
        splines += entity.type == "SPLINE";
        ellipses += entity.type == "ELLIPSE";
        EXPECT_TRUE(entity.type == "SPLINE" || entity.type == "ELLIPSE") << entity.type;
    }
    EXPECT_EQ(splines, 1);
    EXPECT_EQ(ellipses, 1);

    // As polylines, within 0.01 mm of the true curves, in both versions.
    std::vector<std::vector<Point>> truth;
    for (const auto &contour : laid.contours)
        for (const auto &piece : contour.pieces)
            truth.push_back(points(piece, 0.0002));
    for (const auto version : {DxfVersion::r2000, DxfVersion::r12}) {
        const auto lines = readers::read_dxf(dxf_text(laid, profile("plain"), version, true));
        EXPECT_TRUE(lines.problems.empty()) << lines.problems.front();
        EXPECT_EQ(lines.header.at("$ACADVER").front(), version == DxfVersion::r12 ? "AC1009" : "AC1015");
        EXPECT_EQ(lines.polylines.size(), 2U);
        for (const auto &entity : lines.entities)
            EXPECT_EQ(entity.type, "POLYLINE");
        double worst = 0;
        const auto off = [&](Point p) {
            double nearest = std::numeric_limits<double>::infinity();
            for (const auto &curve : truth)
                nearest = std::min(nearest, distance_to(p, curve));
            worst = std::max(worst, nearest);
        };
        for (const auto &polyline : lines.polylines) {
            const auto &at = polyline.points;
            for (std::size_t i = 0; i < at.size(); ++i) {
                off({at[i].first, at[i].second});
                if (i + 1 < at.size() || polyline.closed) {
                    const auto &next = at[(i + 1) % at.size()];
                    off({(at[i].first + next.first) / 2, (at[i].second + next.second) / 2});
                }
            }
        }
        EXPECT_LE(worst, 0.01);
    }
}

// R-XCH-010 TC-1, the file from the lines: the kernel's face is in cutting_files_test.cpp
TEST(cutting, a_plate_in_both_dxf_versions) {
    auto pieces = plate();
    pieces.push_back(line({30, 50}, {70, 50}, "mark"));
    const auto flat = arrange(pieces);
    const auto laid = laid_of(flat, operations_of(flat));
    for (const auto version : {DxfVersion::r2000, DxfVersion::r12}) {
        const auto text = dxf_text(laid, profile("plain"), version, false);
        const auto dxf = readers::read_dxf(text);
        ASSERT_TRUE(dxf.problems.empty()) << dxf.problems.front();
        EXPECT_EQ(dxf.header.at("$ACADVER").front(), version == DxfVersion::r12 ? "AC1009" : "AC1015");
        EXPECT_EQ(dxf.header.at("$INSUNITS").front(), "4");
        EXPECT_EQ(dxf.header.at("$EXTMIN"), (std::vector<std::string>{"0", "0", "0"}));
        EXPECT_EQ(dxf.header.at("$EXTMAX"), (std::vector<std::string>{"100", "60", "0"}));
        EXPECT_EQ(dxf.count("CUT", "LINE"), 4);
        EXPECT_EQ(dxf.count("CUT", "ARC"), 4);
        EXPECT_EQ(dxf.count("CUT", "CIRCLE"), 2);
        EXPECT_EQ(dxf.count("ENGRAVE", "LINE"), 1);
        EXPECT_EQ(dxf.entities.size(), 11U);
        EXPECT_NE(text.find("\r\n"), std::string::npos);
        for (const auto z : dxf.zs)
            EXPECT_EQ(z, 0);
    }
}

// R-XCH-011 TC-1
TEST(cutting, a_plate_as_svg) {
    auto pieces = plate();
    add(pieces, letter(40, 20));
    const auto flat = arrange(pieces, {"letter-0", "letter-1", "letter-2", "letter-3", "letter-4", "letter-5"});
    const auto text = svg_text(laid_of(flat, operations_of(flat)), profile("hackpgh-laser"));
    const auto svg = readers::XmlReader(text).read();
    EXPECT_EQ(svg.name, "svg");
    EXPECT_EQ(svg.at("xmlns"), "http://www.w3.org/2000/svg");
    EXPECT_EQ(svg.at("width"), "100mm");
    EXPECT_EQ(svg.at("height"), "60mm");
    EXPECT_EQ(svg.at("viewBox"), "0 0 100 60");
    const auto circles = svg.all("circle");
    ASSERT_EQ(circles.size(), 2U);
    for (const auto *circle : circles)
        EXPECT_EQ(circle->at("r"), "3");
    EXPECT_TRUE(svg.all("text").empty());
    const auto paths = svg.all("path");
    ASSERT_EQ(paths.size(), 2U);
    const auto outline = readers::read_path(paths[0]->at("d"));
    EXPECT_EQ(std::count_if(outline.begin(), outline.end(), [](const auto &c) { return c.letter == 'M'; }), 1);
    EXPECT_EQ(std::count_if(outline.begin(), outline.end(), [](const auto &c) { return c.letter == 'A'; }), 4);
    EXPECT_EQ(outline.back().letter, 'Z');
    for (const auto &command : outline)
        if (command.letter == 'A') {
            EXPECT_EQ(command.numbers[0], 5);
            EXPECT_EQ(command.numbers[4], 0); // counter-clockwise with y up is the sweep 0 of y down
        }
}

// R-XCH-011 TC-2
TEST(cutting, svg_groups_take_the_colours_of_the_profile) {
    auto pieces = rectangle(0, 0, 100, 60, "plate");
    pieces.push_back(line({10, 50}, {90, 50}, "fold"));
    add(pieces, letter(40, 20));
    const auto flat = arrange(pieces, {"letter-0", "letter-1", "letter-2", "letter-3", "letter-4", "letter-5"});
    auto operations = operations_of(flat);
    operations[named(flat, "Line 1")] = Operation::score;
    const auto &laser = profile("hackpgh-laser");
    const auto svg = readers::XmlReader(svg_text(laid_of(flat, operations), laser)).read();
    const auto groups = svg.all("g");
    ASSERT_EQ(groups.size(), 3U);
    EXPECT_EQ(groups[0]->at("id"), "CUT");
    EXPECT_EQ(groups[1]->at("id"), "SCORE");
    EXPECT_EQ(groups[2]->at("id"), "ENGRAVE");
    for (int i = 0; i < 2; ++i) {
        const auto &layer = i == 0 ? laser.cut : laser.score;
        EXPECT_EQ(groups[i]->at("stroke"), layer.colour);
        EXPECT_EQ(groups[i]->at("fill"), "none");
        EXPECT_EQ(groups[i]->at("stroke-width"), decimal(layer.width));
        EXPECT_EQ(groups[i]->children.size(), 1U);
    }
    EXPECT_EQ(groups[2]->at("fill"), laser.engrave.colour);
    EXPECT_EQ(groups[2]->at("stroke"), "none");
    EXPECT_EQ(groups[2]->all("path").size(), 1U);
}

// R-XCH-013 C1 to C3 and TC-1
TEST(cutting, profiles_name_and_colour_the_layers) {
    auto pieces = rectangle(0, 0, 200, 80, "panel");
    for (int i = 0; i < 5; ++i)
        pieces.push_back(arc({20.0 + i * 40, 20}, 2, 0, 2 * PI, "hole-" + std::to_string(i)));
    for (int i = 0; i < 3; ++i) {
        auto label = letter(20.0 + i * 60, 50);
        for (auto &piece : label)
            piece.source = "label" + std::to_string(i) + "-" + piece.source;
        add(pieces, label);
    }
    std::set<std::string> engraved;
    for (const auto &piece : pieces)
        if (piece.source.starts_with("label"))
            engraved.insert(piece.source);
    const auto flat = arrange(pieces, engraved);
    const auto laid = laid_of(flat, operations_of(flat));

    const auto made = make_cut_profiles(
        {{.name = "c00.json",
          .text = std::string(R"({"id":"space-laser","name":"Space laser","format":"dxf","kerf":0.1,"layers":{
              "cut":{"name":"C00","colour":"#FF0000","width":0.01},"score":{"name":"C01","colour":"#0000FF","width":0.01},
              "engrave":{"name":"C02","colour":"#000000","width":0.01}}})")},
         {.name = "broken.json", .text = std::string(R"({"id":"broken"})")}});
    ASSERT_EQ(made.profiles.size(), 3U);
    EXPECT_EQ(made.profiles[0].id, "hackpgh-laser");
    EXPECT_EQ(made.faulty.size(), 1U);
    const auto *space = find_cut_profile(made, "space-laser");
    ASSERT_NE(space, nullptr);
    EXPECT_TRUE(space->space);

    struct Expected {
        const CutProfile *profile;
        std::string cut, engrave;
        int cut_colour, engrave_colour;
    };
    for (const auto &expected : {Expected{&profile("hackpgh-laser"), "CUT", "ENGRAVE", 1, 7}, Expected{&profile("plain"), "CUT", "ENGRAVE", 7, 7},
                                 Expected{space, "C00", "C02", 1, 7}}) {
        const auto dxf = readers::read_dxf(dxf_text(laid, *expected.profile, DxfVersion::r2000, false));
        ASSERT_TRUE(dxf.problems.empty()) << dxf.problems.front();
        EXPECT_EQ(dxf.count(expected.cut, "LINE"), 4) << expected.profile->name;
        EXPECT_EQ(dxf.count(expected.cut, "CIRCLE"), 5);
        EXPECT_EQ(dxf.count(expected.engrave, "LINE"), 18);
        EXPECT_EQ(std::atoi(dxf.layer(expected.cut)->text(62).c_str()), expected.cut_colour);
        EXPECT_EQ(std::atoi(dxf.layer(expected.engrave)->text(62).c_str()), expected.engrave_colour);
        EXPECT_EQ(dxf.layer(expected.profile->score.name), nullptr); // only the layers that are used
    }
}

TEST(cutting, numbers_are_written_alike_everywhere) {
    EXPECT_EQ(decimal(0), "0");
    EXPECT_EQ(decimal(-0.0000001), "0");
    EXPECT_EQ(decimal(100.2), "100.2");
    EXPECT_EQ(decimal(-3.25), "-3.25");
    EXPECT_EQ(decimal(1.0 / 3), "0.333333");
}
