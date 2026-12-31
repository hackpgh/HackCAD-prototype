// A side of a job as a drawing for other software (R-CAM-019), read back with readers that share nothing with the writers.
#include "../cutting_readers.h"
#include "core/cam/side_export.h"
#include "core/cam/turn.h"
#include "core/cutting/contours.h"
#include "core/cutting/writers.h"
#include "one_cut.h"
#include "round_bits.h"
#include "setups.h"
#include "table_job.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <set>
#include <string>
#include <vector>

using namespace cam_work;

namespace {

struct Exported : RouterTable {
    Exported() {
        EXPECT_EQ(add_job("extrude-1", shapeoko(), from_model()), "");
        good("add_setup", {{"job", text("job-1")}, {"flip", text("x")}, {"diameter", num(6.35)}});
        good("add_model_operations", {{"setup", text("setup-2")}});
    }
    json::Value side(const std::string &setup, const std::string &format) const { return read("side_export", {json::Object{{"job", text("job-1")}, {"setup", text(setup)}, {"format", text(format)}}}); }
};

std::set<std::string> layers_of(const readers::Dxf &file) {
    std::set<std::string> result;
    for (const auto &one : file.entities)
        result.insert(one.text(8));
    return result;
}

} // namespace

// trace: R-CAM-019.TC-1, C1, C2, C3
TEST(side_export, both_sides_of_a_router_table_have_a_layer_for_every_depth) {
    const Exported table;
    const auto top = table.side("setup-1", "dxf"), under = table.side("setup-2", "dxf");
    ASSERT_FALSE(top.member("refused")) << word(top, "refused");
    ASSERT_FALSE(under.member("refused")) << word(under, "refused");
    const auto a = readers::read_dxf(word(top, "text")), b = readers::read_dxf(word(under, "text"));
    EXPECT_TRUE(a.problems.empty()) << a.problems.front();
    EXPECT_TRUE(b.problems.empty()) << b.problems.front();
    EXPECT_TRUE(layers_of(a).contains("POCKET-9.525MM"));
    EXPECT_TRUE(layers_of(a).contains("PINS"));
    EXPECT_FALSE(layers_of(a).contains("0"));
    EXPECT_EQ(layers_of(b), (std::set<std::string>{"OUTLINE-THROUGH", "PINS", "POCKET-9.525MM"}));
    for (const auto *file : {&a, &b}) {
        EXPECT_EQ(file->header.at("$INSUNITS").front(), "4");
        for (const auto &one : file->polylines)
            EXPECT_TRUE(one.closed) << one.layer;
        std::vector<std::pair<double, double>> pins;
        for (const auto &one : file->entities)
            if (one.type == "CIRCLE" && one.text(8) == "PINS")
                pins.emplace_back(one.number(10), one.number(20));
        std::ranges::sort(pins);
        ASSERT_EQ(pins.size(), 2U);
        EXPECT_NEAR(pins[0].first, 6.35, 1e-4);
        EXPECT_NEAR(pins[1].first, 20.75 * INCH, 1e-4);
        EXPECT_NEAR(pins[0].second, 190.5, 1e-4);
    }
    // The recess, from the zero of B: its middle at 10.5 and 7.5 in, 7 in wide.
    int recesses = 0;
    for (const auto &one : b.entities)
        if (one.text(8) == "POCKET-9.525MM" && one.type == "CIRCLE") {
            ++recesses;
            EXPECT_NEAR(one.number(10), 266.7, 1e-3);
            EXPECT_NEAR(one.number(20), 190.5, 1e-3);
        }
    EXPECT_GE(recesses, 1);
    // SVG has the same layers, as groups that Inkscape shows as layers.
    const auto drawing = word(table.side("setup-1", "svg"), "text");
    for (const auto &name : layers_of(a))
        EXPECT_NE(drawing.find("\"" + name + "\""), std::string::npos) << name;
}

// trace: R-CAM-019.TC-2, C4, C5
TEST(side_export, an_outline_with_a_gap_is_not_written) {
    using core::cutting::line;
    core::cutting::Laid laid;
    const auto open = [&](double gap) {
        return core::cam::add_outlines(laid, "Pocket 2", "POCKET-3MM", {line({10, 10}, {40, 10}), line({40, 10}, {40, 30}), line({40, 30}, {10, 30}), line({10, 30}, {10, 10 + gap})}, core::Units::mm);
    };
    const auto said = open(0.2);
    EXPECT_EQ(said.rfind("Pocket 2: its outline is open by 0.2 mm at 10 mm to the right and 10", 0), 0U) << said;
    EXPECT_TRUE(laid.contours.empty());
    EXPECT_NE(open(0.0015), "");
    EXPECT_EQ(open(0.0005), "");
    EXPECT_EQ(laid.contours.size(), 1U);
}

// trace: R-CAM-019.C1, C3
TEST(side_export, places_and_mirroring_follow_the_paths_of_the_side) {
    auto steps = shaped(60, 40, 12, {{box(6, 8, 20, 16), -4}});
    steps.push_back(drawings::hole("simple", custom(7), drawings::THROUGH, {{50, 9}}));
    // With 2 mm of blank under the part, a hole through the part ends in the blank when it is cut from above.
    for (const std::string flip : {"none", "x", "y"})
        for (const std::string place : {"front_left", "center", "back_right"}) {
            SCOPED_TRACE(flip + " " + place);
            Several mill(steps, {.margin = 13, .under = 2, .flip = flip, .right = 9, .back = 4});
            mill.work.zero.place = place;
            mill.go(0);
            mill.add("drill", mill.round(), drill(7), cutting(at_speed(2000)));
            if (flip == "none")
                mill.add("pocket", mill.floors(), flat(3));
            mill.add("contour", mill.walls(), flat(3));
            const auto drawing = cam::side_drawing(*mill.document().snapshot(), mill.work, mill.work.setups[0], *mill.piece);
            ASSERT_EQ(drawing.problem, "");
            const auto file = readers::read_dxf(core::cutting::dxf_text(drawing.laid, {}, core::cutting::DxfVersion::r2000, true));
            EXPECT_TRUE(file.problems.empty()) << file.problems.front();
            EXPECT_EQ(layers_of(file), flip == "none" ? (std::set<std::string>{"DRILL-12MM", "OUTLINE-THROUGH", "POCKET-4MM"}) : (std::set<std::string>{"DRILL-THROUGH", "OUTLINE-THROUGH"}));
            const auto drilled = mill.path(mill.work.setups[0].operations[0]);
            const auto at = drilled.paths.front()->moves.back().to;
            for (const auto &one : file.entities)
                if (one.type == "CIRCLE") {
                    EXPECT_NEAR(one.number(10), at.x, 1e-4);
                    EXPECT_NEAR(one.number(20), at.y, 1e-4);
                    EXPECT_NEAR(one.number(40), 3.5, 1e-4);
                }
            // The finished size, not the way of the bit.
            for (const auto &one : file.polylines)
                if (one.layer == "OUTLINE-THROUGH") {
                    const auto [low, high] = std::ranges::minmax(one.points, {}, &std::pair<double, double>::first);
                    EXPECT_NEAR(high.first - low.first, 60, 1e-4);
                }
        }
}

TEST(side_export, a_side_with_nothing_on_it_or_a_setup_that_is_gone_is_refused) {
    RouterTable table;
    ASSERT_EQ(table.add_job("extrude-1"), "");
    const auto ask = [&](const char *setup) { return word(table.read("side_export", {json::Object{{"job", text("job-1")}, {"setup", text(setup)}, {"format", text("dxf")}}}), "refused"); };
    EXPECT_EQ(ask("setup-1"), "Setup A cuts nothing yet. Add an operation first.");
    EXPECT_EQ(ask("setup-9"), "This setup is not there any more.");
}
