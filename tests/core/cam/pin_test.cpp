// The pins that bring the blank back to its place after it was turned over (R-CAM-017).
#include "../hole_parts.h"
#include "core/cam/turn.h"
#include "one_cut.h"
#include "random_shapes.h"
#include "round_bits.h"
#include "setups.h"
#include "table_job.h"
#include "turned_work.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

using namespace cam_work;

namespace {

json::Value pin(double x, double y, double diameter = 6.35) { return {json::Object{{"x", num(x)}, {"y", num(y)}, {"diameter", num(diameter)}}}; }
json::Value pins(json::Array all) { return {std::move(all)}; }

/** The router table with a job from its shape and a second setup. */
struct TwoSided : RouterTable {
    std::string turn(json::Object more = {{"diameter", num(6.35)}}, const std::string &flip = "x") {
        if (document().snapshot()->jobs.empty())
            EXPECT_EQ(add_job("extrude-1", shapeoko(), from_model()), "");
        more.insert_or_assign("job", text("job-1"));
        more.insert_or_assign("flip", text(flip));
        return refused("add_setup", std::move(more));
    }
    json::Value setup(std::size_t at) const { return shown({shapeoko()}).member("setups")->as<json::Array>()->at(at); }
    json::Value turned(std::size_t at = 1) const { return *setup(at).member("turn"); }
    json::Value asked(json::Object more) const {
        more.emplace("job", text("job-1"));
        return read("setup_turn", {std::move(more)});
    }
    double placed_top() const {
        const auto &job = *document().snapshot()->jobs.front();
        return cam::place(*document().snapshot(), job.body, job.blank).blank->high.z;
    }
    std::string post() const { return word(*shown({shapeoko()}).member("refusals"), "post"); }
};

} // namespace

// trace: R-CAM-017.TC-1, C1, C2, C4, C7
TEST(pins, a_router_table_gets_two_in_its_margin_and_its_outline_last) {
    TwoSided table;
    ASSERT_EQ(table.add_job("extrude-1", shapeoko(), from_model()), "");
    table.good("add_operation", {{"setup", text("setup-1")}, {"type", text("contour")}, {"geometry", {json::Array{side_of("extrude-1", 1), side_of("extrude-1", 2), side_of("extrude-1", 3), side_of("extrude-1", 4)}}}});
    const auto outline = table.job().setups[0].operations.back().id;
    ASSERT_EQ(table.turn(), "");
    const auto &b = table.job().setups[1];
    ASSERT_EQ(b.pins.size(), 2U);
    for (std::size_t i = 0; i < 2; ++i) {
        EXPECT_NEAR(b.pins[i].x, (i ? 20.75 : 0.25) * INCH, 1e-6);
        EXPECT_NEAR(b.pins[i].y, 7.5 * INCH, 1e-6);
        EXPECT_NEAR(*list(table.turned(), "pins")[i].member("off")->as<double>(), 0, 1e-6);
    }
    EXPECT_EQ(word(table.turned(), "check"), "Pin holes line up");
    EXPECT_FALSE(table.turned().member("problem"));
    EXPECT_EQ(word(table.turned(), "pinLength"), "Cut the pins to 0.61 in or shorter. A longer one stands in the way of the bit."); // 6 mm and 3/8 in
    EXPECT_EQ(word(list(table.turned(), "pins")[0], "place"), "1/4 in from the left edge");
    EXPECT_EQ(word(list(table.turned(), "pins")[1], "place"), "1/4 in from the right edge");
    EXPECT_EQ(table.job().setups[0].operations.front().type, "pin_holes");
    EXPECT_EQ(b.operations.back().id, outline) << "the outline waits for the last setup";

    const auto drilling = table.id_of("pin_holes");
    ASSERT_EQ(table.refused("change_operation", with_bit(drilling, drill(6.35), cutting(at_speed(3000)))), "");
    const auto cut = list(table.paths(0), "operations")[0];
    EXPECT_EQ(word(cut, "problem"), "");
    // The table lies with its middle on the zero of the model; the lines are given where the model is.
    double lowest = 0;
    const double top_of_table = table.placed_top();
    each_point(cut, [&](double in_x, double in_y, double in_z) {
        const double x = in_x + 266.7, y = in_y + 190.5;
        lowest = std::min(lowest, in_z - top_of_table);
        EXPECT_LT(std::min(std::hypot(x - 6.35, y - 190.5), std::hypot(x - 20.75 * INCH, y - 190.5)), 1e-3);
    });
    EXPECT_NEAR(lowest, -25.05, 1e-3);

}

// trace: R-CAM-017.TC-2, C5, C6
TEST(pins, one_that_misses_its_hole_is_named_and_stops_posting) {
    TwoSided table;
    const double x = 0.25 * INCH, far_side = 20.75 * INCH;
    ASSERT_EQ(table.turn({{"pins", pins({pin(x, 7 * INCH), pin(far_side, 7.5 * INCH)})}}), "");
    EXPECT_EQ(word(table.turned(), "check"), "Pin 1 lands 1.0 in from its hole");
    EXPECT_EQ(word(table.turned(), "problem"), "Pin 1 lands 1.0 in from its hole");
    EXPECT_NEAR(*list(table.turned(), "pins")[0].member("off")->as<double>(), INCH, 1e-6);
    EXPECT_NE(table.post().find("Setup B: Pin 1 lands 1.0 in from its hole"), std::string::npos) << table.post();
    // The same as the button of the panel.
    ASSERT_EQ(table.refused("change_setup", {{"setup", text("setup-2")}, {"diameter", num(6.35)}}), "");
    EXPECT_EQ(word(table.turned(), "check"), "Pin holes line up");
    EXPECT_EQ(table.post().find("Pin"), std::string::npos) << table.post();
    // 0.05 mm is allowed: a pin that is 0.024 mm beside the axis lands 0.048 mm away, one with 0.026 mm lands 0.052 mm away.
    for (const auto &[aside, good] : {std::pair{0.024, true}, std::pair{0.026, false}}) {
        ASSERT_EQ(table.refused("change_setup", {{"setup", text("setup-2")}, {"pins", pins({pin(x, 190.5 + aside), pin(far_side, 190.5)})}}), "");
        EXPECT_EQ(word(table.turned(), "check") == "Pin holes line up", good) << aside;
    }
}

// trace: R-CAM-017.TC-3, C3
TEST(pins, a_margin_that_is_too_narrow_is_refused_with_the_one_it_takes) {
    TwoSided table;
    params_fixtures::run(table, commands::make("set_units", R"({"units":"mm"})"));
    ASSERT_EQ(table.add_job("extrude-1", shapeoko(), {{"blank", margin(10)}}), "");
    EXPECT_EQ(table.turn(), "The margin must be at least 12.35 mm for these pins.");
    EXPECT_EQ(table.job().setups.size(), 1U);
    const auto plan = table.asked({{"flip", text("x")}, {"diameter", num(6.35)}});
    EXPECT_EQ(word(plan, "refused"), "The margin must be at least 12.35 mm for these pins.");
    EXPECT_NEAR(*plan.member("margin")->as<double>(), 12.35, 1e-9);
    ASSERT_EQ(table.turn({{"diameter", num(6.35)}, {"margin", num(12.35)}}), "");
    EXPECT_NEAR(table.job().blank.margin, 12.35, 1e-9);
    EXPECT_NEAR(table.job().setups[1].pins[0].x, 6.175, 1e-6);
    EXPECT_EQ(word(table.turned(), "check"), "Pin holes line up");
    EXPECT_EQ(table.job().setups[0].operations.size(), 1U);
    table.undo();
    EXPECT_NEAR(table.job().blank.margin, 10, 1e-9) << "one step, the margin with it";
}

// trace: R-CAM-017.TC-4, C1
TEST(pins, what_is_on_the_left_is_on_the_right_after_a_turn_over_the_left_edge) {
    auto steps = shaped(100, 60, 20, {});
    steps.push_back(drawings::hole("simple", custom(9), drawings::THROUGH, {{30, 20}}));
    Several mill(steps, {.margin = 0});
    mill.turn("y");
    for (const std::size_t i : {0U, 1U}) {
        mill.go(i);
        mill.add("drill", mill.round(), drill(9), cutting(at_speed(2000)));
        const auto path = mill.last();
        ASSERT_EQ(path.problem, "");
        const auto &at = path.paths.front()->moves.back().to;
        EXPECT_NEAR(at.x, i ? 70 : 30, 1e-6);
        EXPECT_NEAR(at.y, 20, 1e-6);
    }
}

// trace: R-CAM-017.TC-6, C9, C10
TEST(pins, a_place_that_somebody_types_has_to_leave_material_unless_it_is_in_the_part) {
    TwoSided table;
    const double y = 7.5 * INCH, far_side = 20.75 * INCH;
    const auto with = [&](double x, double other = 6.35) { return table.turn({{"pins", pins({pin(x, y), pin(far_side, y, other)})}}); };
    EXPECT_EQ(with(-5), "Pin 1 does not lie in the blank.");
    EXPECT_EQ(with(5), "The hole of pin 1 is too near to the edge of the blank. Leave at least 0.118 in between them.");
    EXPECT_EQ(with(7), "The hole of pin 1 is too near to the part. Leave at least 0.118 in between them.");
    EXPECT_EQ(with(6.35, 8), "All pins of a job are drilled with one bit. Give them the same diameter.");
    ASSERT_EQ(with(5 * INCH), "");
    EXPECT_EQ(word(table.turned(), "check"), "Pin holes line up");
    ASSERT_EQ(table.refused("change_setup", {{"setup", text("setup-2")}, {"pins", pins({pin(2 * INCH, 7.5 * INCH), pin(19 * INCH, 7.5 * INCH)})}}), "");
    const auto notes = list(table.turned(), "notes");
    ASSERT_EQ(notes.size(), 2U);
    EXPECT_EQ(*notes[0].as<std::string>(), "Pin 1 stands in the part. Its hole stays there.");
    EXPECT_EQ(word(table.turned(), "check"), "Pin holes line up");
}

// trace: R-CAM-017.C5, C6
TEST(pins, a_turn_without_two_pins_is_not_ready) {
    TwoSided table;
    ASSERT_EQ(table.turn({}), "");
    EXPECT_EQ(word(table.turned(), "problem"), "No pins hold the blank in its place after the turn. Add two.");
    ASSERT_EQ(table.refused("change_setup", {{"setup", text("setup-2")}, {"pins", pins({pin(6.35, 190.5)})}}), "");
    EXPECT_EQ(word(table.turned(), "problem"), "One pin does not keep the blank from turning. Add a second one.");
    EXPECT_FALSE(table.turned(0).member("check"));
    // Without a turn nothing has to be brought back.
    ASSERT_EQ(table.refused("change_setup", {{"setup", text("setup-2")}, {"flip", text("none")}, {"pins", pins({})}}), "");
    EXPECT_FALSE(table.turned().member("check"));
    EXPECT_NE(table.job().setups[0].operations.front().type, "pin_holes") << "nothing is left to drill";
}

// trace: R-CAM-017.C2
TEST(pins, they_stay_at_their_place_of_the_blank_when_the_zero_moves) {
    TwoSided table;
    ASSERT_EQ(table.turn(), "");
    for (const std::string place : {"back_right", "center", "left"}) {
        table.good("change_job", {{"job", text("job-1")}, {"zero", zero("top", place)}});
        EXPECT_EQ(word(table.turned(), "check"), "Pin holes line up") << place;
        EXPECT_NEAR(*list(table.turned(), "pins")[0].member("edge")->as<double>(), 6.35, 1e-6) << place;
    }
    table.good("change_job", {{"job", text("job-1")}, {"blank", margin(30)}});
    EXPECT_EQ(word(table.turned(), "check"), "Pin holes line up");
}

// trace: R-CAM-017.TC-5, C8
TEST(pins, the_bit_of_the_outline_does_not_go_through_one) {
    TwoSided table;
    ASSERT_EQ(table.turn(), "");
    table.good("add_model_operations", {{"setup", text("setup-2")}});
    const auto outline = table.id_of("contour", 1);
    ASSERT_EQ(table.refused("change_operation", with_bit(outline, flat(6.35), cutting({{"tabs", tabs(4, 6, 2)}}))), "");
    const auto of_outline = [&] {
        const auto paths = table.paths(1);
        for (const auto &one : list(paths, "operations"))
            if (word(one, "id") == outline)
                return one;
        return json::Value{};
    };
    EXPECT_EQ(word(of_outline(), "problem"), "The bit would hit pin 1. Make the margin of the blank at least 0.658 in and put the pins in anew, or take a narrower bit.");
    const auto turned = table.turned();
    const auto &notes = list(turned, "notes");
    ASSERT_EQ(notes.size(), 1U);
    EXPECT_EQ(*notes[0].as<std::string>(), "The bit that cuts the outline is 1/4 in wide and would hit pin 1 and pin 2. It keeps clear with a margin of 0.658 in, or take a narrower bit.");
    const double needed = *turned.member("margin")->as<double>();
    ASSERT_EQ(table.refused("change_setup", {{"setup", text("setup-2")}, {"diameter", num(6.35)}, {"margin", num(needed)}}), "");
    EXPECT_EQ(word(of_outline(), "problem"), "");
    EXPECT_TRUE(list(table.turned(), "notes").empty());
}

namespace {

struct RandomPins : testing::TestWithParam<unsigned> {};

} // namespace

// trace: R-CAM-017.C1, C2, C4, C5
TEST_P(RandomPins, the_holes_come_to_the_pins_and_no_cut_does) {
    random_shapes::Source random(GetParam());
    int refused = 0, cut = 0;
    for (int round = 0; round < 3; ++round) {
        const double height = random.from(9, 14), diameter = std::vector<double>{4, 5, 6.35}[static_cast<std::size_t>(random.below(3))];
        const Lies lies{.margin = random.from(diameter + 6, 22), .above = random.below(2) ? 0.0 : random.from(1, 3), .under = random.below(2) ? 0.0 : random.from(1, 3),
                        .flip = turned_work::FLIPS[static_cast<std::size_t>(random.below(3))], .zero_on_top = random.below(2) == 0, .right = random.below(2) ? 0.0 : random.from(2, 15), .back = random.below(2) ? 0.0 : random.from(2, 15)};
        Several mill(shaped(50, 40, height, {}), lies);
        mill.work.zero.place = turned_work::PLACES[static_cast<std::size_t>(random.below(9))];
        const auto size = mill.whole().size();
        if (random.below(3) == 0)
            mill.work.zero.at = {random.from(1, size.x - 1), random.from(1, size.y - 1), random.below(2) ? size.z : 0};
        const auto to = turned_work::FLIPS[static_cast<std::size_t>(random.below(3))];
        mill.turn(to);
        const char around = turned_work::told(cam::turn_sentence(mill.work, 1));
        SCOPED_TRACE("round " + std::to_string(round) + ": " + lies.flip + " to " + to + ", zero " + mill.work.zero.place);
        const auto model = mill.document().snapshot();
        if (!around)
            continue;
        auto made = cam::new_pins(*model, mill.work, 1, diameter);
        ASSERT_EQ(made.problem, "");
        ASSERT_EQ(made.pins.size(), 2U);
        auto &own = mill.work.setups[1].pins;
        own = made.pins;
        const auto was = turned_work::pose_of(lies.flip), is = turned_work::half_a_turn(was, around);
        const auto placed = cam::place(*model, mill.work.body, mill.work.blank);
        // One is moved somewhere at random: how far it lands from a pin is worked out on the table, with the blank in both hands.
        if (random.below(3) == 0) {
            auto moved = own;
            moved[0].x += random.from(-3, 3);
            moved[0].y += random.from(-3, 3);
            mill.work.setups[1].pins = moved;
            const auto check = cam::check_pins(*model, mill.work, 1, placed, nullptr);
            const auto table_of = [&](const cam::Pin &one) { // a pin stands in the table; its hole is drilled there through the blank in A
                const auto low = cam::footprint_of(mill.whole(), mill.work.zero, mill.work.setups[1].flip).low;
                return turned_work::Vec{one.x - low.x, one.y - low.y, 0};
            };
            for (std::size_t i = 0; i < 2; ++i) {
                const auto stands = table_of(moved[i]);
                // The point of the model that is over the pin while the hole is drilled, and where it is after the turn.
                const turned_work::Vec in_model{was.x > 0 ? mill.whole().low.x + stands[0] : mill.whole().high.x - stands[0], was.y > 0 ? mill.whole().low.y + stands[1] : mill.whole().high.y - stands[1], mill.whole().low.z};
                const auto lands = turned_work::on_table(mill.whole(), is, in_model);
                double least = 1e9;
                for (const auto &other : moved)
                    least = std::min(least, std::hypot(lands[0] - table_of(other)[0], lands[1] - table_of(other)[1]));
                EXPECT_NEAR(check.off.at(i), least, 1e-6);
            }
            EXPECT_EQ(check.problem.empty(), std::ranges::all_of(check.off, [](double one) { return one <= 0.05; }));
            own = made.pins;
        }
        const auto check = cam::check_pins(*model, mill.work, 1, placed, nullptr);
        EXPECT_EQ(check.problem, "");
        // The holes are drilled, the blank is turned as the member turns it, and what is left of it is looked at where the pins stand.
        Sheet sheet(mill.whole());
        mill.go(0);
        mill.add("pin_holes", {}, drill(diameter, 60), cutting(at_speed(3000)));
        const auto holes = mill.last();
        ASSERT_EQ(holes.problem, "");
        auto left = sheet.lying(mill.piece->frame);
        const auto seen = sweep(left, holes, milled::End::flat(diameter / 2));
        EXPECT_LT(seen.rapid, 1e-6);
        EXPECT_NEAR(seen.lowest, mill.piece->blank_bottom - 6, 1e-6);
        for (auto &one : left.heights) // the board under the blank is not part of it
            one = one < mill.piece->blank_bottom + 1e-6 ? Sheet::GONE : one;
        sheet.take(mill.piece->frame, left);
        for (std::size_t i = 0; i < sheet.up.size(); ++i)
            if (sheet.up[i] < sheet.box.low.z || sheet.down[i] > sheet.box.high.z)
                sheet.up[i] = sheet.down[i] = 0;
        mill.go(1);
        const auto turned = sheet.lying(mill.piece->frame);
        for (const auto &one : own) {
            const auto [all, none] = gone_around(turned, {one.x, one.y}, diameter / 2 - 0.4);
            EXPECT_TRUE(all && !none) << "no hole where the pin stands";
            const auto part_low = mill.piece->frame.in_machine(placed.part->low), part_high = mill.piece->frame.in_machine(placed.part->high);
            const double x = std::max({std::min(part_low.x, part_high.x) - one.x, one.x - std::max(part_low.x, part_high.x), 0.0}), y = std::max({std::min(part_low.y, part_high.y) - one.y, one.y - std::max(part_low.y, part_high.y), 0.0});
            EXPECT_GE(std::hypot(x, y), diameter / 2 + 3 - 1e-6) << "too near to the part";
        }
        // What is cut around the part afterwards does not touch a pin, or is refused because of one.
        const double width = std::vector<double>{3, 6}[static_cast<std::size_t>(random.below(2))];
        for (const std::size_t setup : {1U, 0U}) {
            mill.go(setup);
            mill.add("contour", mill.walls(), flat(width), cutting());
            const auto path = mill.last();
            if (!path.problem.empty()) {
                EXPECT_TRUE(path.problem.starts_with("The bit would hit pin ")) << path.problem;
                EXPECT_LT(lies.margin, width + diameter + 5) << "there was room";
                ++refused;
                continue;
            }
            const double upper = mill.piece->blank_bottom + size.z / 2 - 1e-6;
            for (const auto &hole : cam::holes_in(mill.work, setup, mill.whole()))
                for (const auto &one : path.paths)
                    milled::walk(*one, 0.2, [&](const cam::Move &move, core::cutting::Point p, double z) {
                        if (move.motion != cam::Motion::rapid && z < upper)
                            EXPECT_GE(std::hypot(p.x - hole.at.x, p.y - hole.at.y), (diameter + width) / 2 + 1 - 1e-3) << "a pin is hit";
                    });
            ++cut;
        }
    }
    RecordProperty("refused", refused);
    RecordProperty("cut", cut);
}

INSTANTIATE_TEST_SUITE_P(blanks, RandomPins, testing::Range(1U, 25U));
