// A jumper on a board that is milled (R-ELEC-018 C7): its two holes are drilled and the copper around them stays whole.
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "project_board_work.h"

namespace {

using namespace project_board_work;

/** The night light with a jumper in place of its first trace of a net. */
struct Jumped : NightLight {
    std::string trace_of(const std::string &net) const {
        for (const auto &one : board_work::list(board("board"), "traces"))
            if (board_work::text(one, "net") == net)
                return board_work::text(one, "id");
        return "";
    }
    void jump() {
        const auto named = R"("trace":")" + trace_of("net-4") + "\"";
        const auto found = board("jumper_plan", named);
        ASSERT_EQ(board_work::text(found, "problem"), "");
        put("make_jumper", named + R"(,"jumper":)" + json::write(*found.member("jumper")) + R"(,"change":)" + json::write(*found.member("change")));
        ASSERT_TRUE(board_work::list(board("board_check"), "errors").empty());
        ASSERT_TRUE(board_work::list(board("board_check"), "unrouted").empty());
    }
    std::vector<Spot> pads() const {
        std::vector<Spot> result;
        for (const auto &one : model().layouts.front()->board.jumpers)
            for (const auto &at : {one.from, one.to})
                result.push_back({at.x, at.y});
        return result;
    }
};

/** How near the middle of the bit comes to a place while it cuts. */
double nearest_cut(const cam::Planned &operation, Spot to) {
    double least = 1e9;
    for (const auto &path : operation.path.paths) {
        const cam::Move *last = nullptr;
        for (const auto &move : path->moves) {
            if (last && last->z < 0 && move.z < 0)
                for (int i = 0; i <= 200; ++i) { // so many places of a line or an arc that the nearest is known to some hundredths
                    const double t = i / 200.0, turn = move.sweep * t, dx = last->to.x - move.centre.x, dy = last->to.y - move.centre.y;
                    const Spot at = move.sweep == 0 ? Spot{std::lerp(last->to.x, move.to.x, t), std::lerp(last->to.y, move.to.y, t)}
                                                    : Spot{move.centre.x + dx * std::cos(turn) - dy * std::sin(turn), move.centre.y + dx * std::sin(turn) + dy * std::cos(turn)};
                    least = std::min(least, std::hypot(to.x - at.x, to.y - at.y));
                }
            last = &move;
        }
    }
    return least;
}

/** The places of the pads in the first setup, whose copper is on the underside: y runs the other way, from the near left corner. */
std::vector<Spot> in_setup(const Jumped &work) {
    std::vector<Spot> result;
    for (const auto &at : work.pads())
        result.push_back({at.x, -at.y});
    return result;
}

} // namespace

// trace: R-ELEC-018.C7, R-ELEC-016.C1, C3
TEST(board_jumper, is_drilled_and_its_copper_stays) {
    Jumped work;
    work.jump();
    const auto source = cam::board_copper(work.model(), "board-1");
    ASSERT_TRUE(source);
    for (const auto &at : work.pads())
        EXPECT_EQ(std::ranges::count_if(source->board->bottom,
                                        [&](const cam::CopperShape &one) {
                                            const auto &line = one.lines.front();
                                            return line.size() == 1 && std::hypot(line[0].x - at.x, line[0].y - at.y) < 1e-6 && std::abs(one.radius - 1) < 1e-6;
                                        }),
                  1);
    ASSERT_EQ(work.mill_board(), "");
    EXPECT_EQ(work.told("state"), "current");
    const auto program = work.program();
    const auto drilled = bored_at(program.setups[0], "Holes 0.9");
    ASSERT_EQ(drilled.size(), 10U);
    const auto &isolation = program.setups[0].operations.front();
    ASSERT_EQ(isolation.path.problem, "");
    // The setup has its zero at a corner of the blank: the hole of a resistor tells where the middle of the board is.
    const auto one = work.pad("R1", "1"), other = work.pad("D1", "1");
    const auto shift = [&]() -> Spot {
        for (const auto &a : drilled)
            for (const auto &b : drilled)
                if (std::abs(b.x - a.x - (other.x - one.x)) < 1e-3 && std::abs(b.y - a.y + other.y - one.y) < 1e-3)
                    return {a.x - one.x, a.y + one.y};
        ADD_FAILURE() << "the holes of the parts are not there";
        return {0, 0};
    }();
    for (const auto &pad : in_setup(work)) {
        const Spot at{pad.x + shift.x, pad.y + shift.y};
        EXPECT_TRUE(std::ranges::any_of(drilled, [&](Spot hole) { return std::hypot(hole.x - at.x, hole.y - at.y) < 0.001; })) << at.x << ", " << at.y;
        const double cut = nearest_cut(isolation, at);
        EXPECT_GE(cut, 1.05) << "the bit takes copper of the ring"; // 1 mm of ring and half of the tip of 0.1 mm
        EXPECT_LE(cut, 1.3) << "nothing is cut around the ring";
    }
    const auto posting = work.post();
    EXPECT_TRUE(posting.reasons.empty()) << reasons_of(posting);
}

// trace: R-ELEC-018.C7, R-CAM-038.C2, C4
TEST(board_jumper, makes_the_job_out_of_date_until_it_is_updated) {
    Jumped work;
    ASSERT_EQ(work.mill_board(), "");
    work.jump();
    EXPECT_EQ(work.told("state"), "out_of_date");
    EXPECT_TRUE(work.post().files.empty());
    ASSERT_EQ(work.update(), "");
    EXPECT_EQ(work.told("state"), "current");
    EXPECT_EQ(bored_at(work.program().setups[0], "Holes 0.9").size(), 10U);
    // The holes of a resistor have its name, so the job takes them anew; the sizes of holes and rings are milled.
    work.put("add_jumper", R"("net":"net-4","x":22,"y":-20)");
    EXPECT_EQ(json::write(*work.board("board_check").member("errors")), "[]");
    ASSERT_EQ(work.update(), "");
    EXPECT_EQ(bored_at(work.program().setups[0], "Holes 0.9").size(), 12U);
    work.put("change_jumper", R"("jumper":"J2","part":"resistor")");
    EXPECT_EQ(work.told("state"), "out_of_date");
    ASSERT_EQ(work.update(), "");
    EXPECT_EQ(bored_at(work.program().setups[0], "Holes 0.9").size(), 12U);
    work.put("change_jumper", R"("jumper":"R3","size":1.9)");
    EXPECT_EQ(work.told("state"), "out_of_date");
    ASSERT_EQ(work.update(), "");
    work.put("change_jumper", R"("jumper":"R3","drill":1)");
    EXPECT_EQ(work.told("state"), "out_of_date");
    ASSERT_EQ(work.update(), "");
    EXPECT_EQ(bored_at(work.program().setups[0], "Holes 1 mm").size(), 32U);
    work.put("delete_board_items", R"("items":["R3"])");
    EXPECT_EQ(work.told("state"), "out_of_date");
}

// trace: R-ELEC-018.C7, R-CAM-036.C9
TEST(board_jumper, a_hole_that_cuts_into_its_ring_holds_the_files_back) {
    Jumped work;
    work.put("add_jumper", R"("net":"net-4","x":22,"y":-20)");
    work.put("add_jumper", R"("net":"net-6","x":22,"y":-22.5)"); // rings of 2 mm, half a millimetre apart
    ASSERT_EQ(work.mill_board(), "");
    EXPECT_TRUE(work.post().reasons.empty()) << reasons_of(work.post());
    // Marks for the same holes, added by hand, with a drill that is wider than the ring and its gap.
    const auto holes = work.operation("Holes 0.9");
    work.good("add_operation", {{"setup", text(work.job().setups[0].id)}, {"type", text("spot")}, {"geometry", {holes.geometry}}});
    auto bit = drill(3.2);
    bit.angle = 118;
    work.good("change_operation", {{"operation", text(std::ranges::find(work.job().setups[0].operations, "spot", &cam::Operation::type)->id)}, {"tool", text(bit.id)}, {"bit", cam::library_json(bit)}, {"settings", {json::Object{{"depth", num(0.2)}, {"plungeFeed", num(100)}, {"depthPerPass", num(0.2)}}}}});
    const auto posting = work.post();
    EXPECT_TRUE(posting.files.empty());
    EXPECT_NE(reasons_of(posting).find("cuts into copper"), std::string::npos) << reasons_of(posting);
}
