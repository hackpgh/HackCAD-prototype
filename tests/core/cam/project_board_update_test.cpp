// What Update job does with a board of another size or thickness (R-CAM-038, R-CAM-036), and what the posting stops or says after it.
#include "../cabinet_work.h"
#include "../kicad/linked_text.h"
#include "core/cam/height_commands.h"
#include "core/cam/project_board.h"
#include "project_board_work.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace project_board_work;

constexpr const char *TWO_SIDED = R"("width":70,"height":50,"copper":2)";
constexpr double MILL = 1.5875; ///< The bit that cuts the outline.
const json::Object AS_IT_IS{{"openConnections", {true}}};

bool holds_text(const std::vector<std::string> &all, const std::string &wanted) {
    return std::ranges::any_of(all, [&](const std::string &one) { return one.find(wanted) != std::string::npos; });
}
std::string joined(const std::vector<std::string> &all) {
    std::string result;
    for (const auto &one : all)
        result += one + "\n";
    return result;
}
json::Value pin(double x, double y) { return {json::Object{{"x", num(x)}, {"y", num(y)}, {"diameter", num(6.35)}}}; }

/** A board with a part on each side, which stays within 15 mm of the middle. */
struct Small : ProjectBoard {
    explicit Small(const std::string &more = TWO_SIDED) : ProjectBoard(more) {
        part("resistor", 8, 4);
        part("resistor", -8, -4, R"("side":"bottom")");
    }
    void size(double width, double height) { put("set_board", "\"width\":" + std::to_string(width) + ",\"height\":" + std::to_string(height)); }
};

/** Looks at the two pins of a board that is turned over from front to back: in the middle of the blank, and clear of its edge and of the board. */
void expect_good_pins(const cam::Job &job, double width, double height, const std::string &what) {
    const double margin = job.blank.margin;
    const auto &pins = job.setups.at(1).pins;
    ASSERT_EQ(pins.size(), 2U) << what;
    for (const auto &one : pins) {
        const double r = one.diameter / 2;
        EXPECT_NEAR(one.y, margin + height / 2, 0.01) << what;
        EXPECT_GE(std::min(one.x, width + 2 * margin - one.x) - r, 2.999) << what << ", pin at " << one.x;
        EXPECT_GE(std::max(margin - one.x, one.x - (margin + width)) - r, MILL + 0.999) << what << ", pin at " << one.x;
    }
}

/** How deep an operation goes, and how deep the board lies there. */
double lowest(const cam::PlannedSetup &setup, const std::string &name) {
    double low = 0;
    for (const auto &one : setup.operations)
        if (one.name.find(name) != std::string::npos)
            for (const auto &path : one.path.paths)
                for (const auto &move : path->moves)
                    low = std::min(low, move.z);
    return low;
}

} // namespace

// trace: R-CAM-038.C4, R-CAM-036.C2, R-CAM-038.C10, R-CAM-038.C13
// tests: R-CAM-038/TC-5
TEST(project_board_update, pins_stay_out_of_a_board_of_another_size) {
    for (const auto &[width, height] : {std::pair{69.0, 50.0}, {72.0, 50.0}, {80.0, 50.0}, {90.0, 50.0}, {110.0, 50.0}, {40.0, 50.0}, {70.0, 70.0}, {70.0, 30.0}, {90.0, 80.0}, {45.0, 35.0}}) {
        const auto what = std::to_string(width) + " x " + std::to_string(height);
        Small work;
        ASSERT_EQ(work.mill_board(AS_IT_IS), "");
        expect_good_pins(work.job(), 70, 50, "before");
        EXPECT_TRUE(work.job().board_changes.empty());
        work.size(width, height);
        ASSERT_EQ(work.update(AS_IT_IS), "") << what;
        expect_good_pins(work.job(), width, height, what);
        EXPECT_TRUE(holds_text(work.job().board_changes, "drilled for this job before")) << what;
        const auto posting = work.post();
        EXPECT_TRUE(posting.reasons.empty()) << what << reasons_of(posting);
        EXPECT_TRUE(holds_text(posting.notes, "drilled for this job before")) << what << joined(posting.notes);
        // The warning stays when a later change leaves the pins where they are.
        work.put("add_board_hole", R"("x":0,"y":10,"diameter":1.0)");
        const auto pins = work.job().setups[1].pins;
        ASSERT_EQ(work.update(AS_IT_IS), "");
        EXPECT_EQ(work.job().setups[1].pins.front().x, pins.front().x);
        EXPECT_TRUE(holds_text(work.job().board_changes, "drilled for this job before")) << what;
    }
}
// trace: R-CAM-038.C10
// tests: R-CAM-038/TC-5
TEST(project_board_update, pins_that_are_still_right_stay) {
    Small work;
    ASSERT_EQ(work.mill_board(AS_IT_IS), "");
    const auto before = work.job().setups[1].pins;
    work.put("add_board_hole", R"("x":0,"y":10,"diameter":1.0)");
    ASSERT_EQ(work.update(AS_IT_IS), "");
    const auto after = work.job().setups[1].pins;
    ASSERT_EQ(after.size(), before.size());
    for (std::size_t i = 0; i < after.size(); ++i)
        EXPECT_TRUE(after[i].x == before[i].x && after[i].y == before[i].y);
    EXPECT_TRUE(work.job().board_changes.empty()) << joined(work.job().board_changes);
}

// The night light of the review, whose pin 2 was drilled through the board.
TEST(project_board_update, a_wider_night_light_gets_new_pins) {
    NightLight work(true, TWO_SIDED);
    ASSERT_EQ(work.mill_board(), "");
    work.put("set_board", R"("width":90)");
    ASSERT_EQ(work.update(), "");
    expect_good_pins(work.job(), 90, 50, "90 wide");
    EXPECT_NE(json::write(work.view("jobs", {json::Object{}})).find("Do not use pin holes that were drilled for this job before"), std::string::npos);
}

// trace: R-CAM-038.C6, R-CAM-038.C10
// tests: R-CAM-038/TC-5
TEST(project_board_update, a_moved_board_and_another_board_get_good_pins) {
    Small work;
    work.outline({{-35.0, -25.0, 35.0, 25.0}}, "2");
    ASSERT_EQ(work.mill_board(AS_IT_IS), "");
    // The same outline farther right and back, and wider.
    work.outline({{-20.0, -20.0, 65.0, 30.0}}, "2");
    ASSERT_EQ(work.update(AS_IT_IS), "");
    expect_good_pins(work.job(), 85, 50, "moved");

    const auto body = work.model().layouts.front()->id;
    work.act("add_layout", R"("type":"milled","width":100,"height":40,"copper":2)");
    const auto other = work.model().layouts.back()->id;
    ASSERT_NE(other, body);
    work.act("place_on_board", R"("layout":")" + other + R"(","part":"R1","x":0,"y":0)");
    work.act("place_on_board", R"("layout":")" + other + R"(","part":"R2","x":10,"y":8,"side":"bottom")");
    auto wanted = AS_IT_IS;
    wanted.emplace("layout", text(other));
    ASSERT_EQ(work.update(wanted), "");
    expect_good_pins(work.job(), 100, 40, "another board");
    EXPECT_TRUE(holds_text(work.job().board_changes, "drilled for this job before"));
    const auto posting = work.post();
    EXPECT_TRUE(posting.reasons.empty()) << reasons_of(posting);
}

// trace: R-CAM-038.C5
TEST(project_board_update, pins_made_anew_from_the_start_are_told_too) {
    Small work;
    ASSERT_EQ(work.mill_board(AS_IT_IS), "");
    work.size(90, 50);
    auto wanted = AS_IT_IS;
    wanted.emplace("again", json::Value{true});
    ASSERT_EQ(work.update(wanted), "");
    expect_good_pins(work.job(), 90, 50, "anew");
    EXPECT_TRUE(holds_text(work.job().board_changes, "drilled for this job before"));
}
// trace: R-CAM-038.C11
// tests: R-CAM-038/TC-5
TEST(project_board_update, a_blank_without_room_for_pins_refuses_the_update) {
    Small work;
    ASSERT_EQ(work.mill_board(AS_IT_IS), "");
    // A piece of a sheet, as large as the blank was.
    auto stock = *cabinet_work::sheet("plywood-3-4").as<json::Object>();
    auto actual = *stock.at("actual").as<json::Object>();
    actual.insert_or_assign("thickness", num(1.6));
    stock.insert_or_assign("actual", json::Value{std::move(actual)});
    const json::Value piece{json::Object{{"kind", text("item")}, {"item", json::Value{std::move(stock)}}, {"alongX", num(94.7)}, {"alongY", num(74.7)}}};
    ASSERT_EQ(work.refused("change_job", {{"job", text(work.job().id)}, {"blank", piece}}), "");
    const auto before = json::write(cam::to_json(work.job()));
    work.size(90, 50);
    const auto refused = work.update(AS_IT_IS);
    EXPECT_NE(refused.find("larger blank"), std::string::npos) << refused;
    EXPECT_EQ(json::write(cam::to_json(work.job())), before);
    // A board that is thicker than the piece is no better.
    work.size(70, 50);
    work.put("set_board", R"("thickness":2.4)");
    EXPECT_NE(work.update(AS_IT_IS), "");
}

// trace: R-CAM-036.C7, R-CAM-038.C14
// tests: R-CAM-038/TC-5
TEST(project_board_update, a_pin_in_the_board_is_never_posted) {
    Small work;
    ASSERT_EQ(work.mill_board(AS_IT_IS), "");
    const double middle = work.job().blank.margin + 25;
    // Typed by hand, straight into the board and through none of its copper.
    ASSERT_EQ(work.refused("change_setup", {{"setup", text(work.job().setups[1].id)}, {"pins", {json::Array{pin(25, middle), pin(work.job().blank.margin + 60, middle)}}}}), "");
    const auto posting = work.post();
    EXPECT_TRUE(posting.files.empty());
    EXPECT_NE(reasons_of(posting).find("pin 1 goes through the board"), std::string::npos) << reasons_of(posting);
}

// trace: R-CAM-038.C4, R-CAM-036.C7, R-CAM-038.C12, R-CAM-038.C13
// tests: R-CAM-038/TC-6
TEST(project_board_update, what_went_through_goes_through_a_board_of_another_thickness) {
    for (const double thickness : {2.4, 0.8}) {
        NightLight work;
        ASSERT_EQ(work.mill_board(), "");
        for (const char *name : {"Holes 0.9", "Outline"})
            work.change(work.operation(name).id, {{"depth", num(1.6)}});
        // This one never went through, and that stays as it was typed.
        work.change(work.operation("Holes 1 mm").id, {{"depth", num(0.6)}});
        work.put("set_board", "\"thickness\":" + std::to_string(thickness));
        ASSERT_EQ(work.update(), "");
        const auto program = work.program();
        for (const char *name : {"Holes 0.9", "Outline"}) {
            EXPECT_LE(lowest(program.setups[0], name), -thickness) << name;
            EXPECT_GE(lowest(program.setups[0], name), -thickness - 0.9) << name;
            EXPECT_TRUE(holds_text(work.job().board_changes, work.operation(name).name + " goes through the board again")) << joined(work.job().board_changes);
        }
        EXPECT_NEAR(lowest(program.setups[0], "Holes 1 mm"), -0.6, 1e-6);
        EXPECT_GE(program.setups[0].operations.back().path.tabs, 2);
        const auto posting = work.post();
        EXPECT_TRUE(posting.reasons.empty()) << reasons_of(posting);
        EXPECT_TRUE(holds_text(posting.notes, "does not go through")) << joined(posting.notes);
        EXPECT_TRUE(holds_text(posting.notes, "0.6 mm deep")) << joined(posting.notes);
        EXPECT_FALSE(holds_text(posting.notes, "Outline: ")) << joined(posting.notes);
    }
}
// trace: R-CAM-036.C14
// tests: R-CAM-036/TC-5
TEST(project_board_update, a_typed_depth_that_is_too_small_is_told_before_the_files) {
    NightLight work;
    ASSERT_EQ(work.mill_board(), "");
    EXPECT_FALSE(holds_text(work.post().notes, "does not go through"));
    work.change(work.operation("Outline").id, {{"depth", num(1)}});
    work.change(work.operation("Holes 0.9").id, {{"depth", num(1)}});
    const auto notes = work.post().notes;
    EXPECT_TRUE(holds_text(notes, "Outline: The cut goes only 1 mm deep, and the board is 1.6 mm thick")) << joined(notes);
    EXPECT_TRUE(holds_text(notes, "Holes 0.9 mm: ")) << joined(notes);
}

// A blind hole of a job that gets a thinner board is a hole through it now, and the member hears of it.
TEST(project_board_update, a_blind_hole_in_a_thinner_board_is_told) {
    NightLight work;
    ASSERT_EQ(work.mill_board(), "");
    work.change(work.operation("Holes 1 mm").id, {{"depth", num(1)}});
    work.put("set_board", R"("thickness":0.8)");
    ASSERT_EQ(work.update(), "");
    EXPECT_TRUE(holds_text(work.job().board_changes, "Holes 1 mm goes through the board now")) << joined(work.job().board_changes);
    const auto posting = work.post();
    EXPECT_TRUE(posting.reasons.empty()) << reasons_of(posting);
}

// trace: R-CAM-011.C6
TEST(project_board_update, tabs_as_high_as_a_thinner_board_become_lower) {
    NightLight work;
    ASSERT_EQ(work.mill_board(), "");
    work.change(work.operation("Outline").id, {{"tabs", {json::Object{{"count", num(3)}, {"width", num(3)}, {"height", num(1)}}}}});
    work.put("set_board", R"("thickness":0.8)");
    ASSERT_EQ(work.update(), "");
    const auto &tabs = work.operation("Outline").settings.at("tabs");
    EXPECT_EQ(*tabs.member("count")->as<double>(), 3);
    EXPECT_NEAR(*tabs.member("height")->as<double>(), 0.4, 1e-9);
    EXPECT_TRUE(holds_text(work.job().board_changes, "tabs of Outline")) << joined(work.job().board_changes);
    const auto posting = work.post();
    EXPECT_TRUE(posting.reasons.empty()) << reasons_of(posting);
}

// trace: R-CAM-037.C12, R-CAM-037.C11
// tests: R-CAM-037/TC-4
TEST(project_board_update, heights_are_measured_again_after_a_change_of_the_board) {
    const auto machine = known_machine();
    for (const auto *change : {R"("thickness":0.8)", R"("width":75)"}) {
        NightLight work;
        ASSERT_EQ(work.mill_board(), "");
        const auto setup = json::Value{work.job().setups.at(0).id};
        const json::Value machines{json::Array{cam::to_json(machine)}};
        ASSERT_EQ(work.refused("change_height_map", {{"setup", setup}, {"on", {true}}}), "");
        const auto view = cam::height_views().front().read(work, json::Value{json::Object{{"setup", setup}, {"machines", machines}}});
        json::Array points;
        for (std::size_t i = 1; i <= cam_work::list(view, "points").size(); ++i)
            points.push_back(json::Value{json::Object{{"point", num(static_cast<double>(i))}, {"z", num(0.05)}}});
        ASSERT_EQ(work.refused("set_heights", {{"setup", setup}, {"area", *view.member("area")}, {"place", *view.member("place")}, {"columns", *view.member("columns")}, {"rows", *view.member("rows")}, {"machines", machines}, {"points", {std::move(points)}}}), "");
        ASSERT_TRUE(work.job().setups.at(0).height_map.complete()) << change;

        work.put("set_board", change);
        ASSERT_EQ(work.update(), "");
        const auto &map = work.job().setups.at(0).height_map;
        EXPECT_TRUE(map.on) << change; // so there is no G-code before somebody measures again or turns it off
        EXPECT_EQ(map.count(), 0U) << change;
        EXPECT_NE(map.dropped.find("Measure the points again"), std::string::npos) << map.dropped;
        EXPECT_NE(reasons_of(work.post()).find("height"), std::string::npos) << reasons_of(work.post());
    }
}

// trace: R-CAM-036.C5, R-CAM-011.C2, R-CAM-036.C13
// tests: R-CAM-036/TC-5
TEST(project_board_update, a_small_cut_out_gets_the_tabs_that_fit) {
    for (const double size : {3.0, 4.0, 5.0, 6.0}) {
        const auto what = std::to_string(size);
        ProjectBoard work(R"("width":60,"height":40,"copper":1)");
        work.outline({{-40.0, -30.0, 40.0, 30.0}, {-30.0, -10.0, -30.0 + size, -10.0 + size}});
        work.part("resistor", 10, 8);
        ASSERT_EQ(work.mill_board(AS_IT_IS), "");
        const auto posting = work.post();
        EXPECT_TRUE(posting.reasons.empty()) << what << reasons_of(posting);
        EXPECT_FALSE(posting.files.empty());
        const auto program = work.program();
        const auto &opening = program.setups[0].operations[2];
        ASSERT_NE(opening.name.find("Opening"), std::string::npos);
        EXPECT_EQ(program.setups[0].operations.back().path.tabs, 4);
        // Where nothing holds the piece inside, it is said with its place.
        EXPECT_EQ(opening.path.tabs == 0 && size > 3.5, holds_text(posting.notes, "no room for tabs")) << what << joined(posting.notes);
        if (opening.path.tabs == 0 && size > 3.5)
            EXPECT_TRUE(holds_text(posting.notes, "The piece at ")) << joined(posting.notes);
        // Four tabs that somebody typed are still four or nothing.
        if (size == 4) {
            EXPECT_NE(work.refused("change_operation", {{"operation", text(opening.id)}, {"settings", {json::Object{{"tabs", {json::Object{{"count", num(4)}, {"width", num(2)}, {"height", num(0.5)}}}}}}}}).find("do not fit"), std::string::npos);
        }
    }
}

// trace: R-CAM-036.C9, R-CAM-036.C15
// tests: R-CAM-036/TC-5
TEST(project_board_update, holes_wait_while_nobody_knows_where_the_copper_is) {
    NightLight work;
    ASSERT_EQ(work.mill_board(), "");
    const auto face = json::write(*work.operation("Outline").geometry.front().member("face"));
    ASSERT_EQ(work.refused("change_operation", {{"operation", text(work.operation("Isolation").id)}, {"on", {false}}}), "");
    EXPECT_TRUE(work.post().reasons.empty());
    work.act("add_push_pull", R"("faces":[)" + face + R"(],"distance":1)");
    const auto posting = work.post();
    EXPECT_TRUE(posting.files.empty());
    EXPECT_NE(reasons_of(posting).find("Nobody knows whether this cuts into copper"), std::string::npos) << reasons_of(posting);
    EXPECT_TRUE(holds_text({reasons_of(posting)}, "copper"));
}

// trace: R-ELEC-016.C10
// tests: R-ELEC-016/TC-5
TEST(project_board_update, a_board_linked_from_kicad_is_never_milled_as_if_it_had_no_copper) {
    BoardMill work;
    ASSERT_EQ(params_fixtures::refusal(work, commands::make("link_board", R"({"file":)" + linked_work::kicad(kicad_board::pocket_arcade()) + "}")), "");
    const auto model = work.document().snapshot();
    const auto body = cam::body_of_layout(*model, "layout-1");
    ASSERT_NE(body, "");
    EXPECT_NE(work.refused("mill_board", BoardMill::with_job({{"layout", text("layout-1")}}, work.bits)).find("does not know its copper"), std::string::npos);
    EXPECT_NE(work.refused("add_board_job", *BoardMill::with_job({}, work.bits, {{"body", text(body)}}).at("job").as<json::Object>()).find("does not know its copper"), std::string::npos);
    EXPECT_TRUE(work.document().snapshot()->jobs.empty());
    // An ordinary job of its body can be made and looked at, but gives no file.
    ASSERT_EQ(work.add_job(body, known_machine()), "");
    EXPECT_EQ(cam::board_state(*work.document().snapshot(), work.job()), cam::BoardState::none);
    const auto posting = work.post();
    EXPECT_TRUE(posting.files.empty());
    EXPECT_NE(reasons_of(posting).find("does not know its copper"), std::string::npos) << reasons_of(posting);
    EXPECT_EQ(reasons_of(posting).find("Update the job"), std::string::npos) << reasons_of(posting);
    // Another board cannot be swapped for it either.
    NightLight other;
    ASSERT_EQ(other.mill_board(), "");
    ASSERT_EQ(params_fixtures::refusal(other, commands::make("link_board", R"({"file":)" + linked_work::kicad(kicad_board::pocket_arcade()) + "}")), "");
    EXPECT_NE(other.update({{"layout", text("layout-2")}}).find("does not know its copper"), std::string::npos);
    EXPECT_TRUE(other.post().reasons.empty()) << reasons_of(other.post());
}
