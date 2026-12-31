// Both sides of a blank on registration pins, as the simulation sees them (R-CAM-017, R-CAM-020).
#include "core/cam/turn.h"
#include "one_cut.h"
#include "random_shapes.h"
#include "round_bits.h"
#include "simulated.h"
#include "turned_work.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace cam_work;

constexpr double PIN = 6;

/** A plate with a pocket on top; its outline is cut in the second setup, on two pins. */
struct OnPins : Simulated {
    explicit OnPins(Lies lies = {.margin = 18}, const std::string &to = "x", double height = 12, double wide = 3, double diameter = PIN)
        : Simulated(shaped(60, 40, height, {{box(10, 10, 40, 30), -height / 3}}), lies) {
        if (lies.flip == "none")
            add("pocket", floors(), flat(6));
        turn(to);
        if (to == "none")
            add("pocket", floors(), flat(6));
        add("contour", walls(), flat(wide), cutting({{"tabs", tabs(4, 6, height / 4)}}));
        const auto made = cam::new_pins(*document().snapshot(), work, 1, diameter);
        EXPECT_EQ(made.problem, "");
        work.setups[1].pins = made.pins;
        go(0);
        add("pin_holes", {}, drill(diameter, 60), cutting(at_speed(3000)));
    }
};

/** The operation of a type in a setup of a program. */
cam::Planned &planned(cam::Program &program, std::size_t setup, const std::string &type) {
    auto &all = program.setups.at(setup).operations;
    const auto found = std::ranges::find(all, type, &cam::Planned::type);
    EXPECT_NE(found, all.end());
    return *found;
}

/** A cut straight down beside a place, so many mm from it to the right, to a height. */
std::shared_ptr<const cam::Path> plunge(const cam::Program &program, core::cutting::Point at, double z) {
    const double safe = program.setups[1].frame.in_machine({0, 0, program.setups[1].frame.z.z < 0 ? program.blank.low.z : program.blank.high.z}).z + 5;
    return moves({{.motion = cam::Motion::rapid, .to = at, .z = safe}, {.motion = cam::Motion::plunge, .to = at, .z = z}, {.motion = cam::Motion::rapid, .to = at, .z = safe}});
}


std::vector<cam::Finding> named(const cam::Simulation &result, Trouble kind, const std::string &what) {
    auto found = of_kind(result, kind);
    std::erase_if(found, [&](const cam::Finding &one) { return one.what != what; });
    return found;
}

} // namespace

// trace: R-CAM-020.C16, R-CAM-017.C2
TEST(simulated_pins, a_bit_beside_a_pin_is_found_at_the_height_the_pin_has) {
    OnPins mill;
    auto program = mill.program();
    expect_clean(cam::simulate(program));
    ASSERT_EQ(program.setups[0].obstacles.size(), 0U) << "while the holes are drilled no pin stands there";
    ASSERT_EQ(program.setups[1].obstacles.size(), 2U);
    mill.go(1);
    const auto pin = mill.work.setups[1].pins[0];
    const double board = mill.piece->blank_bottom, half = mill.whole().size().z / 2;
    struct Case {
        double gap, above; ///< Of the edge of the bit from the pin, and of its tip above the top of the pin.
        bool hit;
    };
    // The side of the hole is cut by it as well, which is no part. By hand: 1 mm from the side, 1 mm above.
    for (const auto &one : {Case{0.5, -1, true}, Case{1.05, -1, false}, Case{-3, 0.5, true}, Case{-3, 1.1, false}, Case{-3, -1, true}}) {
        auto changed = program;
        auto &outline = planned(changed, 1, "contour");
        // To the outside of the blank, away from the part.
        const double side = pin.x < 30 + mill.piece->around.low.x ? -1 : 1;
        outline.path.paths.push_back(plunge(changed, {pin.x + side * (pin.diameter / 2 + 1.5 + one.gap), pin.y}, board + half + one.above));
        const auto result = cam::simulate(changed);
        const auto found = named(result, Trouble::clamp, "pin 1");
        EXPECT_EQ(found.size(), one.hit ? 1U : 0U) << one.gap << " beside, " << one.above << " above\n" << all_of(result);
        if (one.hit && !found.empty())
            EXPECT_NE(found[0].text.find("pin 1"), std::string::npos) << found[0].text;
    }
}

// trace: R-CAM-020.C16
TEST(simulated_pins, a_corner_of_the_box_around_a_pin_is_not_the_pin) {
    OnPins mill;
    auto program = mill.program();
    mill.go(1);
    const auto pin = mill.work.setups[1].pins[0];
    // Diagonally beside it: 1.2 mm from the round pin, and into the square around it.
    const double away = (pin.diameter / 2 + 1.5 + 1.2) / std::sqrt(2.0);
    planned(program, 1, "contour").path.paths.push_back(plunge(program, {pin.x - away, pin.y - away}, mill.piece->blank_bottom + 1));
    EXPECT_TRUE(named(cam::simulate(program), Trouble::clamp, "pin 1").empty());
}

// trace: R-CAM-020.C16
TEST(simulated_pins, a_holder_over_a_pin_is_found) {
    OnPins mill;
    auto program = mill.program();
    mill.go(1);
    const auto pin = mill.work.setups[1].pins[0];
    auto &outline = planned(program, 1, "contour");
    // The bit passes at the side; the holder is wide and stands low.
    const double side = pin.x < 30 + mill.piece->around.low.x ? -1 : 1;
    outline.path.paths.push_back(plunge(program, {pin.x + side * (pin.diameter / 2 + 1.5 + 2), pin.y}, mill.piece->blank_bottom + 0.5));
    EXPECT_TRUE(named(cam::simulate(program), Trouble::clamp, "pin 1").empty());
    outline.bit.reach = outline.bit.cutting_length = 4;
    const auto found = named(cam::simulate(program), Trouble::clamp, "pin 1");
    ASSERT_FALSE(found.empty());
    EXPECT_TRUE(std::ranges::any_of(found, [](const cam::Finding &one) { return one.section == cam::Section::holder; }));
}

// trace: R-CAM-020.C15, R-CAM-017.C4
TEST(simulated_pins, holes_go_into_the_board_as_deep_as_intended_and_no_deeper) {
    OnPins mill;
    const auto program = mill.program();
    expect_clean(cam::simulate(program));
    const auto deeper = [&](std::size_t setup, const std::string &type, double by) {
        auto changed = program;
        auto &operation = planned(changed, setup, type);
        double lowest = 1e9;
        for (const auto &path : operation.path.paths)
            for (const auto &move : path->moves)
                lowest = std::min(lowest, move.z);
        change_paths(operation, [&](cam::Path &path) {
            for (auto &move : path.moves)
                move.z = by < 0 ? std::max(move.z, lowest - by) : move.z < lowest + 1e-6 ? lowest - by : move.z;
        });
        return cam::simulate(changed);
    };
    const auto holes = deeper(0, "pin_holes", 2);
    const auto found = named(holes, Trouble::gouge, "board");
    ASSERT_EQ(found.size(), 2U) << "one for each hole: " << all_of(holes);
    EXPECT_NEAR(found[0].size, 2, 1e-6);
    EXPECT_NE(found[0].text.find("2 mm deeper into the board than intended"), std::string::npos) << found[0].text;
    const auto outline = deeper(1, "contour", 3);
    ASSERT_EQ(named(outline, Trouble::gouge, "board").size(), 1U) << all_of(outline);
    // By hand: the point of a 6 mm drill is 1.8 mm high, so 4.2 mm less than 6 mm still open the whole width of the hole. With less a pin could not go in.
    EXPECT_TRUE(of_kind(deeper(0, "pin_holes", -4), Trouble::uncut).empty());
    EXPECT_EQ(of_kind(deeper(0, "pin_holes", -4.5), Trouble::uncut).size(), 2U);
}

// trace: R-CAM-017.C2
TEST(simulated_pins, a_pin_that_was_put_into_the_part_is_told_and_is_no_mistake) {
    OnPins mill;
    auto pins = mill.work.setups[1].pins;
    // Both on the line of the turn, in the middle of the rim of the part beside its pocket.
    mill.go(1);
    const auto part_low = mill.piece->frame.in_machine(cam::place(*mill.document().snapshot(), mill.work.body, mill.work.blank).part->low);
    pins[1].x = part_low.x + 50;
    mill.work.setups[1].pins = pins;
    const auto program = mill.program();
    const auto result = cam::simulate(program);
    expect_clean(result);
    EXPECT_NE(texts_of(result.notes).find("Pin 2 stands in the part. Its hole stays there."), std::string::npos) << texts_of(result.notes);
}

// trace: R-CAM-020.C14
TEST(simulated_pins, what_nobody_can_tell_names_the_pins_only_where_it_is_true) {
    OnPins mill;
    const auto good = texts_of(cam::simulate(mill.program()).unknown);
    EXPECT_NE(good.find("The pins count as standing in the lower half of the blank. Cut the pins to 12 mm or shorter."), std::string::npos) << good;
    EXPECT_EQ(good.find("exactly in its place"), std::string::npos) << good;
    mill.work.setups[1].pins.clear();
    std::erase_if(mill.work.setups[0].operations, [](const cam::Operation &one) { return one.type == "pin_holes"; });
    const auto without = texts_of(cam::simulate(mill.program()).unknown);
    EXPECT_NE(without.find("nobody can tell whether it does. No pins hold the blank in its place after the turn. Add two."), std::string::npos) << without;
    EXPECT_EQ(without.find("The pins count"), std::string::npos) << without;
}

// trace: R-CAM-017.C2
TEST(simulated_pins, pins_stay_when_the_blank_does) {
    OnPins mill;
    mill.turn("x");
    const auto still = cam::standing_pins(mill.work, 2);
    ASSERT_EQ(still.size(), 2U);
    EXPECT_NEAR(still[0].at.x, mill.work.setups[1].pins[0].x, 1e-9);
    mill.turn("none");
    EXPECT_TRUE(cam::standing_pins(mill.work, 3).empty());
    EXPECT_TRUE(cam::standing_pins(mill.work, 0).empty());
}

// trace: R-CAM-017.C2, R-CAM-020.C16
TEST(simulated_pins, in_a_thin_blank_the_paths_and_the_simulation_agree) {
    OnPins thin({.margin = 18}, "x", 3);
    expect_clean(cam::simulate(thin.program()));
}

namespace {
struct RandomTurns : testing::TestWithParam<unsigned> {};
} // namespace

// trace: R-CAM-017.C1, R-CAM-017.C2, R-CAM-017.C4, R-CAM-020.C1, R-CAM-020.C16
TEST_P(RandomTurns, both_sides_are_what_a_sweep_of_the_bit_leaves) {
    random_shapes::Source random(GetParam());
    const auto from = turned_work::FLIPS[GetParam() % 3], to = turned_work::FLIPS[(GetParam() + 1 + GetParam() / 3 % 2) % 3];
    const double diameter = random.below(2) ? 4 : 6;
    OnPins mill({.margin = random.from(diameter + 8, 20), .above = random.below(2) ? 0.0 : random.from(1, 3), .under = random.below(2) ? 0.0 : random.from(1, 3), .flip = from, .zero_on_top = random.below(2) == 0,
                 .right = random.below(2) ? 0.0 : random.from(2, 15), .back = random.below(2) ? 0.0 : random.from(2, 15)},
                to, random.from(9, 14), 3, diameter);
    mill.work.setups[1].pins.clear();
    mill.work.zero.place = turned_work::PLACES[static_cast<std::size_t>(random.below(9))];
    const auto made = cam::new_pins(*mill.document().snapshot(), mill.work, 1, diameter);
    ASSERT_EQ(made.problem, "");
    mill.work.setups[1].pins = made.pins;
    SCOPED_TRACE(from + " to " + to + ", zero " + mill.work.zero.place);
    const auto program = mill.program();
    ASSERT_EQ(program.setups.size(), 2U);
    const auto result = cam::simulate(program);
    expect_clean(result);
    expect_same_left(program, result);
    // The pins of the simulation stand where the drilled holes come to.
    const auto turned = swept(program).lying(program.setups[1].frame);
    ASSERT_EQ(program.setups[1].obstacles.size(), 2U);
    for (const auto &one : program.setups[1].obstacles) {
        const auto [all, none] = gone_around(turned, {(one.box.low.x + one.box.high.x) / 2, (one.box.low.y + one.box.high.y) / 2}, diameter / 2 - 0.4);
        EXPECT_TRUE(all && !none) << one.name;
    }
}

INSTANTIATE_TEST_SUITE_P(blanks, RandomTurns, testing::Range(1U, 25U));
