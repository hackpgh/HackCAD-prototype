// What several cuts of the setups before leave together, and what is said when that is not certain (R-CAM-040 C6, C9).
#include "core/cam/remaining.h"
#include "one_cut.h"
#include "setups.h"

#include <algorithm>
#include <chrono>
#include <string>
#include <utility>
#include <vector>

using namespace cam_work;

namespace {

/** 60 by 40 by 10 mm with grooves across it, so that its top is as many strips, 3 mm below the top of the blank and 2 mm above its underside. */
struct Strips : Several {
    explicit Strips(int count, Lies lies = {.margin = 2, .above = 3, .under = 2}, double lower = 0) : Several(grooved(count, lower), lies) {}

    static std::vector<std::string> grooved(int count, double lower) {
        std::vector<std::pair<std::vector<core::cutting::Point>, double>> grooves;
        for (int i = 1; i < count; ++i)
            grooves.push_back({box(60.0 * i / count - 2, -1, 60.0 * i / count + 2, 41), -1});
        if (lower > 0)
            grooves.push_back({box(-1, -1, 28, 41), -lower});
        return shaped(60, 40, 10, grooves);
    }

    /** One of the strips, from the left. */
    json::Array strip(int number) const {
        std::vector<std::pair<double, std::uint32_t>> all;
        for (std::uint32_t face = 1; face <= piece->faces.size(); ++face)
            if (const auto room = piece->facing(face) == 1 ? cam::pocket_room(*piece, {.faces = {face}, .edges = {}}, 3, {}) : cam::Room{}; !room.floors.empty()) {
                const auto &where = room.floors[0].middles.at(0);
                if (std::abs(where.x - middle().x) > 0 || number >= 0)
                    all.emplace_back(where.x, face);
            }
        std::erase_if(all, [&](const auto &one) { return std::abs(piece->heights(one.second).first - (piece->top - 1)) < 0.01; }); // the grooves
        std::ranges::sort(all);
        const auto wanted = all.at(static_cast<std::size_t>(number)).second;
        return faces([&](std::uint32_t face) { return face == wanted; });
    }
    cam::Operation &clear(int number, const std::string &name) {
        auto &one = add("pocket", strip(number), flat(6));
        one.name = name;
        return one;
    }

    cam::Remaining left() const { return cam::remaining(*document().snapshot(), work, whole(), work.setups[at]); }
    double thick() const { return left().blank.size().z; }
    std::vector<std::string> notes() const { return cam::notes_of(*document().snapshot(), work, whole(), work.setups[at]); }
};

const std::vector<std::string> FLIPS{"none", "x", "y"};

} // namespace

// trace: R-CAM-040/TC-14
TEST(setups_together, two_pockets_that_clear_the_face_count_like_one_facing) {
    const auto lowest = [](bool facing, const std::string &flip, bool on_top) {
        Strips mill(2, {.margin = 2, .above = 3, .under = 2, .zero_on_top = on_top});
        if (facing) {
            mill.add("face", {}, flat(12));
        } else {
            mill.clear(0, "Left");
            mill.clear(1, "Right");
        }
        mill.turn(flip);
        EXPECT_NEAR(mill.thick(), 12, 1e-6);
        EXPECT_FALSE(mill.left().doubt);
        mill.add("contour", mill.walls(), flat(6));
        const auto path = mill.last();
        EXPECT_EQ(path.problem, "");
        double result = 0;
        for (const auto &one : path.paths)
            for (const auto &move : one->moves)
                result = std::min(result, mill.piece->frame.origin.z + (flip == "none" ? move.z : -move.z) - (flip == "none" ? 0 : 2 * mill.piece->frame.origin.z));
        return std::pair{result, path.depth};
    };
    for (const auto &flip : FLIPS)
        for (const bool on_top : {true, false}) {
            SCOPED_TRACE(flip);
            EXPECT_EQ(lowest(false, flip, on_top), lowest(true, flip, on_top));
        }
}

// trace: R-CAM-040/TC-14
TEST(setups_together, the_note_names_all_that_it_takes) {
    Strips mill(2);
    mill.clear(0, "Left");
    mill.clear(1, "Right");
    mill.turn("x");
    ASSERT_EQ(mill.notes().size(), 1U);
    EXPECT_EQ(mill.notes()[0], "Cut first what comes before: Left in setup A and Right in setup A together take 3 mm off the blank. This setup counts on the 12 mm that are left.");
}

// trace: R-CAM-040/TC-14
TEST(setups_together, cuts_of_different_setups_count_together) {
    Strips mill(2);
    mill.clear(0, "Left");
    mill.turn("none");
    EXPECT_NEAR(mill.left().blank.high.z, mill.whole().high.z, 1e-9);
    mill.clear(1, "Right");
    mill.turn("x");
    EXPECT_NEAR(mill.thick(), 12, 1e-6);
    EXPECT_FALSE(mill.left().doubt);
    ASSERT_EQ(mill.left().taken.size(), 1U);
    EXPECT_EQ(mill.left().taken[0].setup, "B");
    EXPECT_EQ(mill.left().taken[0].with, std::vector<std::string>{"Left in setup A"});
}

// trace: R-CAM-040/TC-15
TEST(setups_together, the_highest_that_is_left_counts_for_two_depths) {
    // The left half of the part lies 6 mm lower than the right one.
    Strips mill(1, {.margin = 2, .above = 3, .under = 2}, 6);
    mill.add("pocket", mill.floors(), flat(6)).name = "Low";
    mill.add("pocket", mill.faces([&](std::uint32_t face) { return mill.piece->facing(face) == 1 && mill.piece->heights(face).first > mill.piece->top - 0.01; }), flat(6)).name = "High";
    mill.turn("none");
    EXPECT_NEAR(mill.thick(), 12, 1e-6);
    EXPECT_FALSE(mill.left().doubt);
    // The zero is at the front left, where the lower one was cut.
    ASSERT_EQ(mill.notes().size(), 2U);
    EXPECT_EQ(mill.notes()[1], "The zero is on the top of the blank, and Low in setup A cuts the blank away there. Choose another place for the zero, or put it at the underside.");
    // Turned over it lies on the higher half, which is the part itself.
    mill.work.setups[1].flip = "x";
    EXPECT_NEAR(mill.thick(), 12, 1e-6);
    EXPECT_FALSE(mill.left().doubt);
}

// trace: R-CAM-040/TC-16
TEST(setups_together, a_rest_at_one_edge_is_not_certain) {
    Strips mill(3);
    mill.clear(0, "Left");
    mill.clear(1, "Middle");
    mill.turn("x");
    ASSERT_TRUE(mill.left().doubt);
    EXPECT_NEAR(mill.left().doubt->least, 12, 1e-6);
    EXPECT_NEAR(mill.left().doubt->most, 15, 1e-6);
    EXPECT_NEAR(mill.thick(), 12, 1e-6) << "with the zero on top the table may be that near";
    ASSERT_EQ(mill.notes().size(), 1U);
    EXPECT_EQ(mill.notes()[0], "How thick the blank is now is not certain: only a narrow rest or one edge of its underside is still that high, and it may not lie flat on it. This setup counts on 12 mm, and it may be up to 15 mm. Measure it before you cut.");
    mill.work.zero = {.top = false};
    EXPECT_NEAR(mill.thick(), 15, 1e-6) << "with the zero at the underside a thinner blank only gets shallower cuts";
    EXPECT_TRUE(mill.notes()[0].ends_with("This setup counts on 15 mm, and it may be only 12 mm. Measure it before you cut.")) << mill.notes()[0];
    // Not turned over, it lies on the same side as before, and all moves keep over the rest.
    mill.work.setups[1].flip = "none";
    EXPECT_FALSE(mill.left().doubt);
    EXPECT_NEAR(mill.thick(), 15, 1e-6);
}

// trace: R-CAM-040/TC-16
TEST(setups_together, a_frame_that_stands_all_round_carries_the_blank) {
    Strips mill(2, {.margin = 10, .above = 3, .under = 2});
    mill.clear(0, "Left");
    mill.clear(1, "Right");
    mill.turn("x");
    EXPECT_NEAR(mill.thick(), 15, 1e-6);
    EXPECT_FALSE(mill.left().doubt);
    EXPECT_TRUE(mill.notes().empty());
}

// trace: R-CAM-040/TC-16
TEST(setups_together, a_part_that_was_cut_loose_is_thinner_than_its_frame) {
    Strips mill(2, {.margin = 10, .above = 3, .under = 2});
    mill.clear(0, "Left");
    mill.clear(1, "Right");
    mill.add("contour", mill.walls(), flat(6), cutting({{"tabs", tabs(0, 6, 2)}})).name = "Outline";
    mill.turn("x");
    const auto left = mill.left();
    ASSERT_TRUE(left.doubt);
    EXPECT_NEAR(left.doubt->least, 12, 1e-6);
    EXPECT_NEAR(left.doubt->most, 15, 1e-6);
    EXPECT_EQ(left.doubt->why, "Outline in setup A cuts the part loose, and it is thinner than what is round it");
}

// trace: R-CAM-040/TC-17
TEST(setups_together, a_cut_without_a_path_is_not_counted_on) {
    for (const bool no_bit : {true, false}) {
        Strips mill(2);
        mill.clear(0, "Left");
        mill.clear(1, "Right");
        if (no_bit)
            mill.work.setups[0].operations[1].tool.clear();
        else
            mill.work.tools[1].bit = flat(6, 1); // too short
        mill.turn("x");
        const auto left = mill.left();
        ASSERT_TRUE(left.doubt);
        EXPECT_NEAR(left.doubt->least, 12, 1e-6);
        EXPECT_NEAR(left.doubt->most, 15, 1e-6);
        EXPECT_TRUE(left.taken.empty());
        EXPECT_NEAR(left.blank.size().z, 12, 1e-6);
        mill.work.setups[0].operations[1].on = false;
        EXPECT_NEAR(mill.left().doubt.value().most, 15, 1e-6) << "the other half stands at one edge";
    }
    Strips mill(2);
    mill.add("face", {}, flat(12)).tool.clear();
    mill.turn("x");
    EXPECT_EQ(mill.left().doubt.value().why, "face in setup A has no bit yet");
    mill.work.setups[0].operations[0].on = false;
    EXPECT_FALSE(mill.left().doubt);
}

// trace: R-CAM-040/TC-17
TEST(setups_together, what_was_not_certain_once_stays_so) {
    Strips mill(3, {.margin = 2, .above = 3, .under = 2, .zero_on_top = false});
    mill.clear(0, "Left");
    mill.clear(1, "Middle");
    mill.turn("x");
    mill.add("face", {}, flat(12)).name = "Under";
    mill.turn("none");
    const auto left = mill.left();
    ASSERT_TRUE(left.doubt) << "the facing may have come out 3 mm less deep";
    EXPECT_NEAR(left.doubt->most, left.doubt->least + 2, 1e-6);
    EXPECT_EQ(left.doubt->why, "it was not certain in a setup before either");
}

// trace: R-CAM-040/TC-18
TEST(setups_together, a_zero_where_cuts_from_both_sides_meet_is_said) {
    // The outline from below ends 5 mm under the top of the blank, and the pocket in the left half goes 9 mm deep.
    Strips mill(1, {.margin = 3, .above = 3, .under = 2, .flip = "x"}, 6);
    mill.add("contour", mill.faces([&](std::uint32_t face) { return mill.piece->facing(face) == 0 && mill.piece->heights(face).second > mill.piece->top - 0.01; }), flat(6), cutting({{"depth", num(8)}}));
    ASSERT_EQ(mill.last().problem, "");
    mill.turn("none");
    EXPECT_TRUE(mill.notes().empty());
    mill.add("pocket", mill.floors(), flat(6)).name = "Low";
    ASSERT_EQ(mill.last().problem, "");
    for (const auto &[flip, name] : {std::pair<std::string, std::string>{"none", "Low in setup B"}, {"x", "contour in setup A"}}) {
        mill.turn(flip);
        EXPECT_EQ(mill.notes().back(), "The zero is on the top of the blank, and " + name + " cuts the blank away there. Choose another place for the zero, or put it at the underside.");
    }
}

// trace: R-CAM-040/TC-18
TEST(setups_together, a_zero_at_the_very_edge_of_a_cut_is_said) {
    Strips mill(1, {.margin = 3, .above = 3, .under = 2});
    mill.add("face", {}, flat(12));
    mill.add("contour", mill.walls(), flat(6));
    mill.turn("none");
    const auto top = mill.whole().size().z;
    mill.work.zero.at = {3.5, 20, top};
    EXPECT_EQ(mill.notes().size(), 1U) << "only that the facing comes first";
    mill.work.zero.at = {3.05, 20, top}; // the probe would hang half over it
    ASSERT_EQ(mill.notes().size(), 2U);
    EXPECT_EQ(mill.notes()[1], "The zero is on the top of the blank, and the setups before may cut the blank away there. Choose another place for the zero, or put it at the underside.");
}

// trace: R-CAM-040/TC-19
TEST(setups_together, a_large_blank_with_many_cuts_is_quick) {
    Strips mill(8, {.margin = 2, .above = 3, .under = 2});
    for (int i = 0; i < 8; ++i)
        mill.clear(i, "Strip " + std::to_string(i + 1));
    mill.turn("x");
    for (const std::string when : {"first", "again"}) { // the paths are kept
        const auto start = std::chrono::steady_clock::now();
        EXPECT_NEAR(mill.thick(), 12, 1e-6);
        const std::chrono::duration<double> took = std::chrono::steady_clock::now() - start;
        RecordProperty("seconds_" + when, std::to_string(took.count()));
        EXPECT_LT(took.count(), 5);
    }
    EXPECT_TRUE(mill.notes().at(0).starts_with("Cut first what comes before: Strip 1 in setup A, Strip 2 in setup A, Strip 3 in setup A and 5 more cuts together take 3 mm off the blank.")) << mill.notes()[0];
}
