// From where the depth of a cut counts (R-CAM-040): what is shown, what is typed and what is listed count from the top of the blank, and a
// project keeps a depth below the top of the part, as it always did.
#include "../hole_parts.h"
#include "core/cam/depth.h"
#include "machined.h"
#include "random_shapes.h"
#include "round_bits.h"
#include "shaped_parts.h"
#include "table_job.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

using namespace cam_work;
using core::Units;
using drawings::hole;
using drawings::plate;
using drawings::THROUGH;

namespace {

const std::vector<Units> UNITS{Units::mm, Units::inch_fractions, Units::inch_decimals};

/** A depth as the panel shows it: with two decimals in mm, with three in inches. */
double as_shown(double depth, Units units) {
    const double one = units == Units::mm ? 1 : INCH, places = units == Units::mm ? 100 : 1000;
    return std::round(depth / one * places) / places * one;
}

/** Everything that a path is: how far it came, what is said about it, and every move. */
std::string all_of(const cam::Toolpath &path) {
    std::string result = path.problem + "|" + std::to_string(path.depth) + "|" + std::to_string(path.layers) + "|" + std::to_string(path.tabs);
    for (const auto &one : path.warnings)
        result += "|" + one;
    for (const auto &one : path.paths)
        for (const auto &move : one->moves)
            for (const double number : {static_cast<double>(move.motion), move.to.x, move.to.y, move.z, move.sweep, move.centre.x, move.centre.y})
                result += " " + std::to_string(number);
    return result;
}

double lowest_of(const cam::Toolpath &path) {
    double lowest = 1e300;
    for (const auto &one : path.paths)
        for (const auto &move : one->moves)
            lowest = std::min(lowest, move.z);
    return lowest;
}

core::Model in_units(const Mill &mill, Units units) {
    auto model = *mill.document().snapshot();
    model.units = units;
    return model;
}

std::optional<double> shown(const Machined &mill, const cam::Operation &one) { return cam::shown_depth(*mill.document().snapshot(), *mill.piece, one, &*mill.work.tools.back().bit); }

std::string type_in(const Machined &mill, cam::Operation &one, double typed, Units units = Units::mm) {
    return cam::settle_depth(in_units(mill, units), *mill.piece, one, typed, &*mill.work.tools.back().bit);
}

std::optional<double> kept(const cam::Operation &one) {
    const auto found = one.settings.find("depth");
    return found == one.settings.end() ? std::nullopt : std::optional(*found->second.as<double>());
}

/** A plate of 100 by 60 mm with a pocket and a hole of 20 mm that both go 6 mm down. */
std::vector<std::string> pocketed() {
    auto steps = shaped(100, 60, 12, {{box(60, 10, 90, 50), -6}});
    steps.push_back(hole("simple", custom(20), deep(6), {{30, 30}}));
    return steps;
}
/** The same in a blank that is 2 mm thicker above it. */
Machined thicker() { return Machined(pocketed(), {.above = 2, .under = 1}); }

} // namespace

// tests: R-CAM-040/TC-1
// trace: R-CAM-040.C1
TEST(depths, the_number_that_is_shown_was_another_cut_before_and_is_the_same_now) {
    auto mill = thicker();
    auto &one = mill.add("pocket", mill.floors(), flat(6));
    const auto path = mill.last();
    ASSERT_EQ(path.problem, "");
    EXPECT_NEAR(shown(mill, one).value(), 8, 1e-6);
    EXPECT_NEAR(path.depth, 8, 1e-6) << "the list has the same number";
    // As it was: the number of the panel went into the project as it is, where a depth counts from the top of the part.
    const auto as_it_was = [&](double typed) {
        auto before = one;
        before.settings.insert_or_assign("depth", num(typed));
        return mill.path(before);
    };
    EXPECT_NEAR(as_it_was(5).depth, 7, 1e-6);
    EXPECT_NE(as_it_was(8).problem, "") << "it asked for 10 mm, and the pocket is 8 mm deep from the top of the blank";
    // As it is.
    EXPECT_EQ(type_in(mill, one, 8), "");
    EXPECT_FALSE(kept(one));
    EXPECT_EQ(all_of(mill.path(one)), all_of(path));
    EXPECT_EQ(type_in(mill, one, 5), "");
    EXPECT_NEAR(kept(one).value(), 3, 1e-9);
    EXPECT_NEAR(mill.path(one).depth, 5, 1e-6);
    EXPECT_NEAR(mill.piece->blank_top - lowest_of(mill.path(one)), 5, 1e-6);
}

// tests: R-CAM-040/TC-3
// trace: R-CAM-040.C4
TEST(depths, a_project_that_was_made_before_keeps_how_deep_it_cuts_into_the_part) {
    for (const double above : {0.0, 2.0, 4.5}) {
        Machined mill(pocketed(), {.above = above});
        for (const char *type : {"pocket", "bore"}) {
            auto &one = mill.add(type, type == std::string("bore") ? mill.round() : mill.floors(), flat(6), cutting({{"depth", num(4)}}));
            const auto path = mill.last();
            ASSERT_EQ(path.problem, "");
            EXPECT_NEAR(mill.piece->top - lowest_of(path), 4, 1e-6) << type;
            EXPECT_NEAR(shown(mill, one).value(), 4 + above, 1e-6) << type;
        }
    }
    // The blank gets thicker after a depth was typed: the pocket stays as deep in the part, and the number says so.
    auto mill = thicker();
    auto one = mill.add("pocket", mill.floors(), flat(6));
    ASSERT_EQ(type_in(mill, one, 5), "");
    mill.lay({.above = 7});
    mill.add("pocket", mill.floors(), flat(6), one.settings);
    EXPECT_NEAR(mill.piece->top - lowest_of(mill.last()), 3, 1e-6);
    EXPECT_NEAR(mill.last().depth, 10, 1e-6);
}

// tests: R-CAM-040/TC-4
// trace: R-CAM-040.C5
TEST(depths, what_cannot_be_is_refused_in_words_that_name_the_top_of_the_blank) {
    auto mill = thicker();
    auto one = mill.add("pocket", mill.floors(), flat(6));
    ASSERT_EQ(type_in(mill, one, 1.5), "");
    EXPECT_EQ(mill.path(one).problem, "At this depth the bit does not reach the part. Type how deep it goes from the top of the blank.");
    auto &bore = mill.add("bore", mill.round(), flat(6));
    ASSERT_EQ(type_in(mill, bore, 1.5), "");
    EXPECT_EQ(mill.last().problem, "At this depth the bit does not reach the hole. It begins 2 mm below the top of the blank.");
    ASSERT_EQ(type_in(mill, bore, 9), "");
    EXPECT_EQ(mill.last().problem, "The hole is only 8 mm deep from the top of the blank. Deeper the bit would cut into what has to stay.");
    // The part ends 14 mm and the blank 15 mm below the top of the blank, and what goes through ends 0.5 mm lower.
    const auto walls = mill.faces([&](std::uint32_t face) { return mill.piece->faces[face - 1].form == kernel::Form::flat && mill.piece->facing(face) == 0 && mill.piece->heights(face).first < mill.piece->bottom + 0.01; });
    auto edge = mill.add("contour", walls, flat(6));
    EXPECT_NEAR(shown(mill, edge).value(), 15.5, 1e-6);
    for (const double typed : {14.5, 20.0}) {
        EXPECT_EQ(type_in(mill, edge, typed), "This cut goes through the part, and the bit ends 15.5 mm below the top of the blank. Type that, or less than 14 mm to stay in the part.");
        EXPECT_FALSE(kept(edge));
    }
    for (const double typed : {14.0, 15.0, 15.5}) {
        EXPECT_EQ(type_in(mill, edge, typed), "");
        EXPECT_NEAR(mill.path(edge).depth, 15.5, 1e-6);
    }

    Machined sunk(plate({hole("countersink", R"("custom","diameter":4,"head":8,"sinkAngle":90)", THROUGH, {{50, 30}})}, 100, 60, 12), {.above = 1});
    auto &cone = sunk.add("countersink", sunk.round(kernel::Form::cone), round_bit("countersink", 12, 20, 90));
    const double deepest = shown(sunk, cone).value();
    EXPECT_NE(type_in(sunk, cone, deepest + 1).find("follows from the screw head"), std::string::npos);
    EXPECT_EQ(type_in(sunk, cone, as_shown(deepest, Units::mm)), "");
    EXPECT_FALSE(kept(cone));
}

// tests: R-CAM-040/TC-5
// trace: R-CAM-040.C1
TEST(depths, facing_counts_what_it_takes_off_and_may_leave_some) {
    Machined mill(plate({}, 100, 60, 10), {.margin = 0, .above = 3});
    auto &one = mill.add("face", {}, flat(12.7), cutting({{"stepover", num(60)}}));
    EXPECT_NEAR(shown(mill, one).value(), 3, 1e-6);
    EXPECT_NEAR(mill.last().depth, 3, 1e-6);
    ASSERT_EQ(type_in(mill, one, 2), "");
    EXPECT_NEAR(kept(one).value(), -1, 1e-9);
    const auto path = mill.last();
    ASSERT_EQ(path.problem, "");
    EXPECT_NEAR(path.depth, 2, 1e-6);
    EXPECT_NEAR(mill.piece->blank_top - lowest_of(path), 2, 1e-6);
}

namespace {

struct RandomDepths : testing::TestWithParam<unsigned> {};

} // namespace

// tests: R-CAM-040/TC-2
// trace: R-CAM-040.C1, R-CAM-040.C3
TEST_P(RandomDepths, typing_the_number_that_is_shown_changes_nothing) {
    random_shapes::Source random(GetParam());
    int typed_before = 0;
    std::set<std::string> ready;
    for (int part = 0; part < 3; ++part) {
        const double high = random.from(5, 25), wide = random.from(3, 14), down = random.from(2, high * 0.7);
        const bool cone = random.below(3) == 0, through = random.below(2) == 0;
        const std::string size = cone ? R"("custom","diameter":)" + std::to_string(wide) + R"(,"head":)" + std::to_string(wide + 2) + R"(,"sinkAngle":90)" : custom(wide);
        const auto thicker_by = [&] { return random.below(3) ? random.from(0, 5) : 0.0; };
        Lies lies{.margin = random.from(0, 10)};
        lies.above = thicker_by();
        lies.under = thicker_by();
        lies.flip = std::vector<std::string>{"none", "none", "x", "y"}[static_cast<std::size_t>(random.below(4))];
        lies.zero_on_top = random.below(2) == 0;
        const bool below = lies.flip != "none";
        const double row = below ? -20 : 20; // on the underside y counts the other way
        auto steps = shaped(80, 40, high, {{box(5, 31, 75, 38), -random.from(0.5, high * 0.7)}}, below);
        steps.push_back(hole(cone ? "countersink" : "simple", size, through ? THROUGH : deep(down), {{random.from(15, 28), row}, {random.from(45, 62), row}}, below ? drawings::ON_UNDERSIDE : drawings::ON_TOP));
        Machined mill(steps, lies);
        mill.tapping = true;
        EXPECT_NEAR(cam::part_below(*mill.piece), below ? lies.under : lies.above, 1e-6);
        const auto walls = mill.faces([&](std::uint32_t face) { return mill.piece->faces[face - 1].form == kernel::Form::flat && mill.piece->facing(face) == 0; });
        const auto bores = mill.round(), cones = mill.round(kernel::Form::cone), floors = mill.floors();
        const auto v_bit = round_bit("v_bit", random.from(3, 13), 30, random.from(30, 120));
        const auto end = flat(random.from(1, wide * 0.9), 60);
        struct Kind {
            const char *type;
            json::Array geometry;
            cam::Bit bit;
            json::Object need = {};
        };
        const std::vector<Kind> kinds{
            {"pocket", floors, flat(random.from(1, 6), 60)}, {"contour", walls, end}, {"outline", walls, end}, {"face", {}, flat(12)}, {"drill", bores, drill(wide, 60)}, {"peck_drill", bores, drill(wide, 60)},
            {"spot", bores, v_bit}, {"bore", bores, end}, {"tap", bores, tap(wide, 1)}, {"countersink", cones, round_bit("countersink", 20, 30, 90)},
            {"v_carve", floors, v_bit}, {"engrave", floors, v_bit, {{"line", num(random.from(0.6, 3))}}}};
        for (const auto &[type, geometry, bit, need] : kinds) {
            if (geometry.empty() && type != std::string("face"))
                continue;
            for (const Units units : UNITS) {
                auto settings = cutting({{"depthPerPass", num(random.from(1, 5))}});
                if (random.below(3) == 0)
                    settings.emplace("below", num(random.from(0, 3)));
                if (random.below(2)) {
                    settings.emplace("depth", num(random.from(type == std::string("face") ? -cam::part_below(*mill.piece) : 0.1, high)));
                    ++typed_before;
                }
                auto &one = mill.add(type, geometry, bit, settings, need);
                SCOPED_TRACE(std::string(type) + ", " + lies.flip + ", " + std::to_string(lies.above) + " above, " + std::to_string(lies.under) + " under, units " + std::to_string(static_cast<int>(units)));
                const auto deepest = shown(mill, one);
                if (!deepest)
                    continue;
                const auto before = mill.last();
                auto after = one;
                ASSERT_EQ(type_in(mill, after, as_shown(*deepest, units), units), "") << *deepest;
                EXPECT_EQ(all_of(mill.path(after)), all_of(before));
                if (before.progress != cam::Progress::ready)
                    continue;
                ready.insert(type);
                // A pointed bit that cannot cut straight down goes round and round and stays 0.05 mm beside the middle, so it ends a little higher.
                const double higher = 1e-6 + (type == std::string("spot") || type == std::string("countersink") ? 0.051 / std::tan(*bit.angle * std::numbers::pi / 360) : 0);
                const auto expect_at = [&](const cam::Toolpath &path, double depth, double off) {
                    const double real = mill.piece->blank_top - lowest_of(path);
                    EXPECT_LE(real, depth + off);
                    EXPECT_GE(real, depth - off - higher);
                };
                expect_at(before, before.depth, 1e-6); // the list says how deep the bit really goes
                if (type == std::string("v_carve"))
                    EXPECT_LE(before.depth, *deepest + 1e-6);
                else
                    EXPECT_NEAR(before.depth, *deepest, 1e-6) << "the panel and the list have one number";
                // Another number is as deep as it says, or it is refused; where the part or the blank ends it means through.
                auto other = one;
                const double typed = as_shown(random.from(type == std::string("face") ? 0.1 : cam::part_below(*mill.piece) + 0.1, *deepest), units), step = units == Units::mm ? 0.0051 : 0.0128;
                if (!type_in(mill, other, typed, units).empty())
                    continue;
                const auto ends = [&](double z) { return std::abs(mill.piece->blank_top - z - typed) <= step; };
                if (const auto path = mill.path(other); path.progress == cam::Progress::ready && type != std::string("v_carve") && !ends(mill.piece->bottom) && !ends(mill.piece->blank_bottom))
                    expect_at(path, typed, step);
            }
        }
    }
    RecordProperty("ready", static_cast<int>(ready.size()));
    RecordProperty("typed_before", typed_before);
    EXPECT_GE(ready.size(), 8U) << "kinds of cuts that had a path";
}

INSTANTIATE_TEST_SUITE_P(parts, RandomDepths, testing::Range(1U, 13U));

namespace {

/** A board that is cut out of a larger one, in one of the units. */
struct InABoard : OneCut {
    explicit InABoard(const char *units) {
        params_fixtures::run(*this, commands::make("set_units", std::string(R"({"units":")") + units + R"("})"));
    }
    double listed() const { return *path().member("depth")->as<double>(); }
    json::Value asked() const { return read("bit_choice", {json::Object{{"operation", text(operation)}}}); }
};

} // namespace

// tests: R-CAM-040/TC-2, R-CAM-040/TC-3
// trace: R-CAM-040.C3, R-CAM-040.C4
TEST(depths, the_commands_and_the_views_have_the_same_number) {
    for (const auto *units : {"mm", "in_fractions", "in_decimals"}) {
        SCOPED_TRACE(units);
        InABoard mill(units);
        const auto part = mill.board("Part", {0, 0, 0}, {10, 6, 0.5});
        const auto blank = mill.board("Blank", {-1, -1, -0.125}, {12, 8, 0.75}); // 1/8 in more above and below
        ASSERT_EQ(mill.add_job(part, shapeoko(), {{"blank", {json::Object{{"kind", text("body")}, {"body", text(blank)}}}}}), "");
        mill.good("add_operation", {{"setup", text("setup-1")}, {"type", text("contour")}, {"geometry", {json::Array{side_of(part, 1), side_of(part, 2), side_of(part, 3), side_of(part, 4)}}}});
        mill.operation = mill.job().setups[0].operations[0].id;
        ASSERT_EQ(mill.refused("change_operation", with_bit(mill.operation, flat(6, 40), cutting())), "");
        const auto depth_of = [&](const char *name) { return *mill.asked().member("depth")->member(name)->as<double>(); };
        EXPECT_NEAR(depth_of("partBelow"), 3.175, 1e-6);
        EXPECT_NEAR(depth_of("shown"), mill.listed(), 1e-6);
        const auto type_in = [&](double typed) { return mill.refused("change_operation", {{"operation", text(mill.operation)}, {"depthFromBlank", num(typed)}}); };
        ASSERT_EQ(type_in(10), "");
        EXPECT_NEAR(*mill.job().setups[0].operations[0].settings.at("depth").as<double>(), 10 - 3.175, 1e-6);
        EXPECT_NEAR(mill.listed(), 10, 1e-6);
        EXPECT_NEAR(depth_of("shown"), 10, 1e-6);
        const auto before = json::write(mill.path());
        EXPECT_EQ(type_in(as_shown(10, mill.document().snapshot()->units == Units::mm ? Units::mm : Units::inch_decimals)), "Nothing of this is different.");
        EXPECT_EQ(json::write(mill.path()), before);
    }
}
