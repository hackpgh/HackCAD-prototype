// What a board of the project is to machining, and how its job stands to it (R-ELEC-016, R-CAM-038).
#include "project_board_work.h"

#include "core/cam/milled_board.h"
#include "core/cam/project_board.h"
#include "core/cam/simulation.h"
#include "core/files.h"

#include <map>
#include <set>

using namespace project_board_work;

namespace {

constexpr const char *HAND = R"("width":60,"height":40,"copper":2)"; ///< A board for positions that were worked out on paper.

std::set<std::string> nets_in(const Copper &copper) {
    std::set<std::string> nets;
    for (const auto &shape : copper)
        nets.insert(shape.net);
    return nets;
}
std::map<std::string, std::size_t> holes_in(const cam::MilledBoard &board) {
    std::map<std::string, std::size_t> holes;
    for (const auto &hole : board.form.holes)
        ++holes[board_files::digits(2 * hole.shape.radius)];
    return holes;
}
/** Whether a shape of one point, a round pad, is there. */
bool has_pad(const Copper &copper, Spot at, double radius) {
    return std::ranges::any_of(copper, [&](const cam::CopperShape &one) {
        const auto &line = one.lines.front();
        return line.size() == 1 && std::hypot(line[0].x - at.x, line[0].y - at.y) < 1e-6 && std::abs(one.radius - radius) < 1e-6;
    });
}
/** Places on a board whose middle is at 0,0 as a setup has them from the near left corner of the blank. */
std::vector<Spot> from_corner(const cam::Program &program, std::size_t setup, const std::vector<Spot> &all) {
    Spot low{1e300, 1e300};
    for (const auto &corner : {program.blank.low, program.blank.high}) {
        const auto at = program.setups.at(setup).frame.in_machine(corner);
        low = {std::min(low.x, at.x), std::min(low.y, at.y)};
    }
    std::vector<Spot> result;
    for (const auto &one : all)
        result.push_back({one.x - low.x, one.y - low.y});
    return result;
}
bool holds(const std::vector<Spot> &all, Spot wanted) {
    return std::ranges::any_of(all, [&](Spot at) { return std::hypot(at.x - wanted.x, at.y - wanted.y) < 0.001; });
}

} // namespace

// trace: R-ELEC-016.TC-1, C1, C3
TEST(project_board, night_light_as_machining_sees_it) {
    const NightLight work;
    const auto source = cam::board_copper(work.model(), "board-1");
    ASSERT_TRUE(source);
    const auto &board = *source->board;
    EXPECT_TRUE(board.top.empty());
    auto nets = nets_in(board.bottom);
    nets.erase(""); // the pads of the Nano that the circuit does not use
    EXPECT_EQ(nets.size(), 6U);
    EXPECT_EQ(holes_in(board), (std::map<std::string, std::size_t>{{board_files::digits(0.9), 8}, {board_files::digits(1), 30}, {board_files::digits(1.2), 2}}));
    EXPECT_NEAR(board.form.shape.width, 70, 1e-9);
    EXPECT_NEAR(board.form.shape.height, 50, 1e-9);
    EXPECT_NEAR(board.form.thickness, 1.6, 1e-9);
    EXPECT_NEAR(board.copper, 0.035, 1e-9);
}

// trace: R-ELEC-016.TC-3, R-CAM-038.TC-1, C1, C3
TEST(project_board, one_click_makes_the_whole_job) {
    NightLight work;
    ASSERT_EQ(work.mill_board(), "");
    EXPECT_EQ(work.job().body, "board-1");
    EXPECT_EQ(work.order(), (std::vector<std::vector<std::string>>{{"Isolation, bottom", "Holes 0.9 mm", "Holes 1 mm", "Holes 1.2 mm", "Outline"}}));
    EXPECT_EQ(work.job().setups[0].flip, "x"); // the copper is on the underside
    EXPECT_EQ(work.told("state"), "current");
    EXPECT_EQ(work.told("job"), "job-1");
    const auto program = work.program();
    EXPECT_EQ(bored_at(program.setups[0], "Holes 0.9").size(), 8U);
    EXPECT_EQ(bored_at(program.setups[0], "Holes 1 mm").size(), 30U);
    EXPECT_EQ(bored_at(program.setups[0], "Holes 1.2").size(), 2U);
    const auto posting = work.post();
    EXPECT_TRUE(posting.reasons.empty()) << reasons_of(posting);
    EXPECT_FALSE(work.milling().member("left"));
}

// trace: R-CAM-038.TC-1, C2, C3
TEST(project_board, asks_for_the_machine_unless_one_is_marked) {
    const NightLight work;
    auto plain = known_machine(), marked = known_machine(), other = known_machine();
    marked.id = "marked";
    marked.name = "Marked";
    other.id = "other";
    other.name = "Other";
    auto view = work.state({plain, other});
    EXPECT_FALSE(view.member("machine"));
    EXPECT_EQ(list(view, "choices").size(), 2U);
    marked.circuit_boards = true;
    view = work.state({plain, marked});
    ASSERT_TRUE(view.member("machine"));
    EXPECT_EQ(*view.member("machine")->member("id")->as<std::string>(), "marked");
    EXPECT_FALSE(view.member("choices"));
    other.circuit_boards = true;
    view = work.state({plain, marked, other});
    EXPECT_FALSE(view.member("machine"));
    EXPECT_EQ(list(view, "choices").size(), 2U);
}

// trace: R-ELEC-016.C6, R-ELEC-016.TC-3
TEST(project_board, errors_and_open_connections_stop_it) {
    NightLight open(false);
    EXPECT_NE(open.mill_board().find("not connected"), std::string::npos) << open.mill_board();
    EXPECT_TRUE(open.model().jobs.empty());
    EXPECT_EQ(open.mill_board({{"openConnections", {true}}}), "");
    EXPECT_EQ(open.model().jobs.size(), 1U);

    NightLight wrong;
    // A screw hole that cuts into a pad.
    const auto pad = wrong.pad("D1", "1");
    wrong.put("add_board_hole", "\"x\":" + std::to_string(pad.x) + ",\"y\":" + std::to_string(pad.y + 2) + ",\"diameter\":3.2");
    ASSERT_FALSE(board_work::list(wrong.board("board_check"), "errors").empty());
    EXPECT_NE(wrong.mill_board({{"openConnections", {true}}}).find("design check"), std::string::npos);
    EXPECT_TRUE(wrong.model().jobs.empty());
}

// trace: R-ELEC-016.TC-2, C2, R-CAM-036.C2
// The numbers are worked out by hand: 60 x 40 with its middle at 0,0. Under a turn front to back x stays and y runs the other way.
TEST(project_board, both_sides_lie_where_paper_says) {
    ProjectBoard work(HAND);
    work.part("resistor", 10, 8);                          // pins at 4.92 and 15.08
    work.part("resistor", -12, -5, R"("side":"bottom")"); // from below: pin 1 is the right one from above
    work.put("add_board_hole", R"("x":-20,"y":12,"diameter":3.2)");
    for (const auto *pins : {R"("from":"R1.1","to":"R2.1")", R"("from":"R1.2","to":"R2.2")"})
        work.act("connect_pins", pins);
    work.via("R1.1", {4.92, 16});
    work.via("R1.2", {15.08, -14});
    work.trace("top", {{4.92, 8}, {4.92, 16}});
    work.trace("bottom", {{15.08, 8}, {15.08, -14}});
    const auto source = cam::board_copper(work.model(), "board-1");
    ASSERT_TRUE(source);
    // The pad at X 15.08 is at X 15.08 on the underside too: nothing is mirrored before the job (C2).
    EXPECT_TRUE(has_pad(source->board->bottom, {15.08, 8}, 0.9)) << source->board->bottom.size();
    EXPECT_NEAR(work.pad("R2", "1").x, -6.92, 1e-6);
    ASSERT_EQ(work.mill_board({{"openConnections", {true}}}), "");
    const auto program = work.program();
    ASSERT_EQ(program.setups.size(), 2U);
    ASSERT_EQ(work.job().setups[1].flip, "x");
    const double margin = work.job().blank.margin;
    EXPECT_GE(margin, 12.35);
    const auto big = from_corner(program, 1, bored_at(program.setups[1], "3.2"));
    ASSERT_EQ(big.size(), 1U);
    EXPECT_TRUE(holds(big, {margin + 10, margin + 8})) << big[0].x - margin << " " << big[0].y - margin;
    const auto pins = from_corner(program, 1, bored_at(program.setups[1], "0.9"));
    EXPECT_EQ(pins.size(), 6U); // and the two vias, at Y 16 and -14
    for (const Spot one : {Spot{34.92, 12}, {45.08, 12}, {12.92, 25}, {23.08, 25}, {34.92, 4}, {45.08, 34}})
        EXPECT_TRUE(holds(pins, {margin + one.x, margin + one.y})) << one.x << " " << one.y;
    // The groove beside each trace: on the top away from the front, on the underside after the turn as well, 22 mm the other way.
    const auto reaches = [&](std::size_t setup, Spot at, bool wanted) {
        double nearest = 1e300;
        for (const auto &one : program.setups[setup].operations)
            if (one.type == cam::ISOLATE)
                along_cuts(one, 0.05, [&](Spot p, double) {
                    const auto here = from_corner(program, setup, {p})[0];
                    nearest = std::min(nearest, std::hypot(here.x - margin - at.x, here.y - margin - at.y));
                });
        EXPECT_EQ(nearest < 1, wanted) << setup << ": " << at.x << " " << at.y << " nearest " << nearest;
    };
    reaches(0, {34.92, 32}, true);  // on the trace of the top, at 20 + 12
    reaches(0, {45.08, 17}, false); // and not on that of the underside, at 20 - 3
    reaches(1, {45.08, 23}, true);  // 20 + 3
    reaches(1, {34.92, 8}, false);  // 20 - 12
}

// Everything that is copper comes along: pads on both sides, pads of parts below, traces, vias (R-ELEC-016 C1).
TEST(project_board, every_piece_of_copper_is_there) {
    ProjectBoard work(HAND);
    work.part("resistor", 10, 8);
    work.part("resistor", -12, -5, R"("side":"bottom")");
    EXPECT_EQ(work.asked("connect_pins", R"("from":"R1.1","to":"R2.1")"), "");
    work.via("R1.1", {0, 2});
    work.trace("top", {{4.92, 8}, {4.92, 2}, {0, 2}});
    work.trace("bottom", {{0, 2}, {-6.92, -5}});
    const auto source = cam::board_copper(work.model(), "board-1");
    ASSERT_TRUE(source);
    for (const auto *side : {&source->board->top, &source->board->bottom}) {
        EXPECT_EQ(std::ranges::count_if(*side, [](const auto &shape) { return shape.lines.front().size() == 1; }), 5); // 4 pads and the via
        EXPECT_TRUE(std::ranges::any_of(*side, [](const auto &shape) { return shape.lines.front().size() > 1; })); // and the trace
        for (const Spot one : {Spot{4.92, 8}, {15.08, 8}, {-6.92, -5}, {-17.08, -5}})
            EXPECT_TRUE(std::ranges::any_of(*side, [&](const auto &shape) { return shape.lines.front().size() == 1 && std::hypot(shape.lines.front()[0].x - one.x, shape.lines.front()[0].y - one.y) < 1e-6; })) << one.x;
    }
    EXPECT_EQ(nets_in(source->board->top), nets_in(source->board->bottom));
    EXPECT_EQ(source->board->form.holes.size(), 5U);
}

// trace: R-ELEC-016.TC-2, C8, R-CAM-038.C5
TEST(project_board, a_changed_board_makes_the_job_out_of_date) {
    NightLight work;
    ASSERT_EQ(work.mill_board(), "");
    const auto before = work.job();
    cam::Proof proof;
    {
        auto held = before;
        const auto machine = known_machine();
        const auto left = cam::blanks_of(work.model(), held, cam::place(work.model(), held.body, held.blank), &cam::never_stop);
        held.setups[0].holding.confirmed = cam::grip_of(work.model(), held, 0, left[0]).key;
        proof = prove(work.model(), held, machine);
    }
    EXPECT_TRUE(work.post(&proof).reasons.empty()) << reasons_of(work.post(&proof));
    const auto key = [&] {
        const auto machine = known_machine();
        return cam::key_of(work.model(), work.job(), &machine, &cam::never_stop);
    };
    const auto first = key();

    // What is not milled leaves it as it is: a value, and how high a part is.
    work.act("set_part_value", R"("part":"R1","value":"330")");
    work.put("place_on_board", R"("part":"R1","x":-25,"y":-8,"height":4)");
    EXPECT_EQ(work.told("state"), "current");
    EXPECT_EQ(key(), first);

    work.part("LDR1", -20, -18.1);
    EXPECT_EQ(work.told("state"), "out_of_date");
    EXPECT_NE(key(), first);
    expect_refused(work.post(&proof), "job_out_of_date", "older than the board");
    expect_refused(work.post(), "job_out_of_date"); // a new simulation does not help
    EXPECT_EQ(board_work::text(work.milling(), "state"), "out_of_date");
    EXPECT_EQ(work.job(), before); // nothing was changed behind somebody's back

    EXPECT_TRUE(work.undo());
    EXPECT_EQ(work.told("state"), "current");
    EXPECT_TRUE(work.post(&proof).reasons.empty());
    EXPECT_TRUE(work.redo());
    EXPECT_EQ(work.told("state"), "out_of_date");
}

// Each of these is milled, so each makes the job out of date (R-ELEC-016 C1, C8).
TEST(project_board, everything_that_is_milled_counts) {
    const std::vector<std::pair<std::string, std::string>> changes{
        {"set_board", R"("width":71)"}, {"set_board", R"("thickness":1.5)"}, {"set_board", R"("corner":3)"}, {"add_board_hole", R"("x":30,"y":-20,"diameter":2)"},
        {"set_board_rules", R"("width":0.7)"}, {"set_board_rules", R"("bit":{"kind":"v","angle":30,"tip":0.1,"depth":0.1})"}};
    for (const auto &[type, args] : changes) {
        SCOPED_TRACE(type + args);
        NightLight work;
        ASSERT_EQ(work.mill_board(), "");
        work.put(type, args);
        EXPECT_EQ(work.told("state"), "out_of_date");
        expect_refused(work.post(), "job_out_of_date");
    }
}

// trace: R-CAM-038.TC-4, C6, C7
TEST(project_board, a_deleted_board_keeps_its_job_but_never_posts) {
    NightLight work;
    ASSERT_EQ(work.mill_board(), "");
    work.act("delete_part", R"("part":"part-1")");
    ASSERT_EQ(work.model().jobs.size(), 1U);
    EXPECT_EQ(work.job().setups[0].operations.size(), 5U);
    const auto view = work.milling();
    EXPECT_EQ(board_work::text(view, "state"), "gone");
    EXPECT_NE(board_work::text(view, "stateText").find("Choose another board"), std::string::npos);
    expect_refused(work.post(), "board_gone", "Choose another board");
    EXPECT_TRUE(work.undo());
    EXPECT_EQ(work.told("state"), "current");

    // Another board takes its place, and the settings of the job stay.
    work.change(work.operation("Isolation").id, {{"passes", num(4)}});
    work.act("delete_part", R"("part":"part-1")");
    work.act("add_layout", R"("type":"milled","width":40,"height":30,"copper":1)");
    const auto other = work.model().layouts.back()->id;
    // The job can be looked at for the other board before it goes there: with its own machine, and not as a job of that board.
    const auto looked = work.view("mill_board", {json::Object{{"layout", text(other)}, {"job", text(work.job().id)}}});
    EXPECT_EQ(board_work::text(looked, "state"), "out_of_date");
    EXPECT_NE(board_work::text(looked, "stateText").find("not for this board yet"), std::string::npos);
    EXPECT_EQ(board_work::text(*looked.member("machine"), "id"), work.job().machine.id);
    EXPECT_EQ(board_work::text(work.view("mill_board", {json::Object{{"layout", text(other)}}}), "state"), "none");
    const auto jobs = work.view("jobs", {json::Object{}});
    const auto source = *board_work::list(jobs, "jobs").at(0).member("board");
    EXPECT_EQ(board_work::text(source, "state"), "gone");
    ASSERT_EQ(board_work::list(source, "others").size(), 1U);
    EXPECT_EQ(board_work::text(board_work::list(source, "others")[0], "id"), other);
    work.act("place_on_board", R"("layout":")" + other + R"(","part":"R1","x":0,"y":0)");
    EXPECT_EQ(work.update({{"layout", text(other)}, {"openConnections", {true}}}), "");
    EXPECT_EQ(board_work::text(work.milling(), "state"), "current");
    EXPECT_EQ(*work.operation("Isolation").settings.at("passes").as<double>(), 4);
    EXPECT_EQ(work.order(), (std::vector<std::vector<std::string>>{{"Isolation, bottom", "Holes 0.9 mm", "Outline"}}));
    EXPECT_EQ(bored_at(work.program().setups[0], "0.9").size(), 2U);
}

TEST(project_board, saved_and_opened_it_knows_its_state) {
    NightLight work;
    ASSERT_EQ(work.mill_board(), "");
    const auto opened = [](const core::Model &model) {
        auto read = core::open_bytes(core::pack(model, nullptr), "board.hackcad");
        EXPECT_TRUE(std::holds_alternative<core::Project>(read));
        return std::get<core::Project>(std::move(read)).model;
    };
    const auto state = [](const core::Model &model) { return cam::board_state(model, *model.jobs.at(0)); };
    EXPECT_EQ(state(opened(work.model())), cam::BoardState::current);
    work.part("LDR1", -20, -18.1);
    EXPECT_EQ(state(opened(work.model())), cam::BoardState::out_of_date);
}

// trace: R-CAM-038.TC-2, C4, C5, R-ELEC-016.C9
TEST(project_board, update_job_keeps_what_was_set) {
    NightLight work;
    ASSERT_EQ(work.mill_board(), "");
    EXPECT_NE(work.update().find("up to date"), std::string::npos);
    work.change(work.operation("Isolation").id, {{"passes", num(4)}});
    work.change(work.operation("Holes 1 mm").id, {{"feed", num(123)}});
    work.change(work.operation("Outline").id, {{"tabs", {json::Object{{"count", num(3)}, {"width", num(3)}, {"height", num(0.5)}}}}});
    const auto before = work.job();
    const auto old_holes = work.operation("Holes 0.9");
    const auto drilled = bored_at(work.program().setups[0], "Holes 0.9");

    const auto id = board_work::text(board_work::list(work.board("board"), "traces")[0], "id");
    work.put("change_trace", R"("trace":")" + id + R"(","width":0.5)");
    work.put("add_board_hole", R"("x":30,"y":-20,"diameter":1.0)");
    EXPECT_EQ(work.told("state"), "out_of_date");
    ASSERT_EQ(work.update(), "");
    EXPECT_EQ(work.told("state"), "current");
    EXPECT_EQ(work.job().id, before.id);
    EXPECT_EQ(work.job().setups.size(), 1U);
    EXPECT_EQ(work.job().setups[0].operations.size(), before.setups[0].operations.size());
    EXPECT_EQ(*work.operation("Isolation").settings.at("passes").as<double>(), 4);
    EXPECT_EQ(*work.operation("Holes 1 mm").settings.at("feed").as<double>(), 123);
    EXPECT_EQ(*work.operation("Outline").settings.at("tabs").member("count")->as<double>(), 3);
    EXPECT_EQ(json::write(cam::to_json(work.operation("Holes 0.9"))), json::write(cam::to_json(old_holes)));
    const auto program = work.program();
    EXPECT_EQ(bored_at(program.setups[0], "Holes 1 mm").size(), 31U);
    const auto again = bored_at(program.setups[0], "Holes 0.9");
    ASSERT_EQ(again.size(), drilled.size());
    for (const auto &one : drilled)
        EXPECT_TRUE(holds(again, one));
}

// A hole that is gone, one of a new size and one that changed its size: each ends in the right operation.
TEST(project_board, update_job_sorts_the_holes) {
    NightLight work;
    work.put("add_board_hole", R"("x":30,"y":-20,"diameter":3.2)");
    ASSERT_EQ(work.mill_board(), "");
    ASSERT_EQ(bored_at(work.program().setups[0], "3.2").size(), 1U);
    const auto hole = work.model().layouts.front()->board.holes.front().id;
    work.put("change_board_hole", R"("hole":")" + hole + R"(","diameter":2.0)");
    ASSERT_EQ(work.update(), "");
    const auto program = work.program();
    EXPECT_TRUE(bored_at(program.setups[0], "3.2").empty());
    EXPECT_EQ(bored_at(program.setups[0], "Holes 2 mm").size(), 1U);
    EXPECT_DOUBLE_EQ(*work.operation("Holes 2 mm").need.at("hole").as<double>(), 2);
    EXPECT_FALSE(work.milling().member("left")) << json::write(work.milling());
    // And taken away again.
    work.put("delete_board_items", R"("items":[")" + hole + R"("])");
    ASSERT_EQ(work.update(), "");
    EXPECT_EQ(work.order()[0].size(), 5U);
}

// The copper gets a second side: the job would need another setup, so it says so and is made anew only when asked (R-ELEC-016 C9).
TEST(project_board, a_new_side_needs_the_job_anew) {
    NightLight work;
    ASSERT_EQ(work.mill_board(), "");
    work.put("set_board", R"("copper":2)");
    EXPECT_NE(work.told("anew"), "");
    EXPECT_NE(work.update().find("anew"), std::string::npos);
    ASSERT_EQ(work.update({{"again", {true}}}), "");
    EXPECT_EQ(work.model().jobs.size(), 1U);
    EXPECT_EQ(work.job().id, "job-1");
    EXPECT_EQ(work.job().setups.size(), 2U);
    EXPECT_EQ(work.told("state"), "current");
}

// trace: R-CAM-038.TC-3, C8, C9, V1, R-ELEC-016.C5
TEST(project_board, one_file_for_each_side) {
    NightLight work(true, R"("width":70,"height":50,"copper":2)");
    ASSERT_EQ(work.mill_board(), "");
    auto held = work.job();
    auto machine = known_machine();
    machine.bitsetter = true;
    const auto left = cam::blanks_of(work.model(), held, cam::place(work.model(), held.body, held.blank), &cam::never_stop);
    for (std::size_t i = 0; i < held.setups.size(); ++i)
        held.setups[i].holding.confirmed = cam::grip_of(work.model(), held, i, left[i]).key;
    auto proof = prove(work.model(), held, machine);
    const auto posting = cam::post(work.model(), held, {machine}, &proof, {.written = {.project = "Board", .date = "2026-12-31", .version = "0.1"}}, &cam::never_stop);
    EXPECT_TRUE(posting.reasons.empty()) << reasons_of(posting);
    EXPECT_EQ(posting.files.size(), 2U);
    auto bare = machine;
    bare.travel[0].reset();
    proof = prove(work.model(), held, bare);
    EXPECT_FALSE(proof.key.empty());
    expect_refused(cam::post(work.model(), held, {bare}, &proof, {}, &cam::never_stop), "machine_not_ready");
}

// trace: R-ELEC-016.TC-4, C7
TEST(project_board, narrow_gaps_are_marked_on_the_board) {
    ProjectBoard work(R"("width":60,"height":40,"copper":1)");
    work.bits = {tipped("blunt", 60, 0.285), drill(0.9), mill(1.5875)}; // cuts 0.285 + 2 * 0.1 * tan 30 = 0.40
    work.part("resistor", 10, 8);
    work.part("resistor", 10, -8);
    work.part("resistor", -15.08, 12); // pins at -20.16 and -10
    work.act("connect_pins", R"("from":"R1.1","to":"R3.2")");
    work.act("connect_pins", R"("from":"R2.1","to":"R3.1")");
    ASSERT_EQ(work.mill_board({{"openConnections", {true}}}), "");
    EXPECT_TRUE(list(work.state(), "gaps").empty());
    // Two traces that come too near to each other afterwards: 0.28 mm at -10,1 and nowhere else.
    work.trace("bottom", {{4.92, 8}, {4.92, 1.64}, {-10, 1.64}, {-10, 12}}, R"("width":1)");
    work.trace("bottom", {{4.92, -8}, {-10, -8}, {-10, 0.36}, {-20.16, 0.36}, {-20.16, 12}}, R"("width":1)");
    const auto view = work.state();
    const auto gaps = list(view, "gaps");
    ASSERT_EQ(gaps.size(), 1U) << json::write(view);
    EXPECT_NEAR(board_work::number(gaps[0], "width"), 0.28, 0.001);
    EXPECT_NEAR(board_work::number(gaps[0], "needed"), 0.40, 0.001);
    EXPECT_NEAR(board_work::number(*gaps[0].member("at"), "x"), -10, 0.01);
    EXPECT_NEAR(board_work::number(*gaps[0].member("at"), "y"), 1, 0.01);
    EXPECT_FALSE(*gaps[0].member("top")->as<bool>());
    EXPECT_EQ(board_work::text(gaps[0], "text"), "0.28 mm gap, the bit needs 0.4 mm");
    // The job has it at the same place, and no file comes of it.
    const auto in_job = list(list(work.milling(), "isolations")[0], "gaps");
    ASSERT_EQ(in_job.size(), 1U);
    EXPECT_NEAR(board_work::number(*in_job[0].member("at"), "x"), -10, 0.01);
    EXPECT_NEAR(board_work::number(*in_job[0].member("at"), "y"), 1, 0.01);
    expect_refused(work.post(), "copper");
    // Moved away, the mark goes with it.
    const auto id = board_work::text(board_work::list(work.board("board"), "traces")[1], "id");
    work.put("delete_board_items", R"("items":[")" + id + R"("])");
    EXPECT_TRUE(list(work.state(), "gaps").empty());
}

// What no operation makes is named with its place, whoever took it out.
TEST(project_board, what_is_left_out_is_named) {
    NightLight work;
    work.put("add_board_hole", R"("x":30,"y":-20,"diameter":3.2)");
    ASSERT_EQ(work.mill_board(), "");
    EXPECT_FALSE(work.milling().member("left"));
    work.good("change_operation", {{"operation", text(work.operation("3.2").id)}, {"on", {false}}});
    const auto left = list(work.milling(), "left");
    ASSERT_EQ(left.size(), 1U);
    EXPECT_NE(board_work::text(left[0], "text").find("3.2 mm"), std::string::npos);
    const auto place = cam::place(work.model(), "board-1", work.job().blank).part.value();
    EXPECT_NEAR(board_work::number(*left[0].member("at"), "x"), place.low.x + 65, 1e-6);
    EXPECT_NEAR(board_work::number(*left[0].member("at"), "y"), place.low.y + 5, 1e-6);
}

// A cut-out of an outline from a sketch is held by tabs and cut after the holes, before the outline (#441).
TEST(project_board, a_cut_out_is_held_and_comes_after_the_holes) {
    ProjectBoard work(HAND);
    work.outline({{-40.0, -30.0, 40.0, 30.0}, {-30.0, -10.0, -10.0, 10.0}});
    work.part("resistor", 10, 8);
    ASSERT_EQ(work.mill_board({{"openConnections", {true}}}), "");
    ASSERT_EQ(work.order()[0].size(), 4U) << work.order()[0].back();
    EXPECT_EQ(work.order()[0][1], "Holes 0.9 mm");
    const auto &opening = work.job().setups[0].operations[2];
    EXPECT_NE(opening.name.find("Opening"), std::string::npos);
    EXPECT_EQ(work.order()[0][3], "Outline");
    const auto program = work.program();
    EXPECT_GE(program.setups[0].operations[2].path.tabs, 2);
    EXPECT_FALSE(work.milling().member("left")) << json::write(work.milling());
    const auto posting = work.post();
    EXPECT_TRUE(posting.reasons.empty()) << reasons_of(posting);
}

// A job of an older file, without the state it was made for, has to be brought up to date first.
TEST(project_board, a_job_that_says_nothing_about_its_board_is_out_of_date) {
    NightLight work;
    ASSERT_EQ(work.mill_board(), "");
    auto model = work.model();
    auto job = *model.jobs.front();
    job.board_revision.clear();
    EXPECT_EQ(cam::board_state(model, job), cam::BoardState::out_of_date);
}
