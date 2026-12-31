// Library parts inserted as a reference, a part or a footprint (R-LIB-004), joined to the holes of a face (R-LIB-005), and
// what their footprints cut into the host (R-LIB-006), through the commands that a member's clicks become.
#include "core/exchange/references.h"
#include "core/features/fits.h"
#include "core/json.h"
#include "core/library/insert_commands.h"
#include "core/library/parts_list.h"
#include "hackcad/hc_api.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "../commands.h"
#include "insert_work.h"

namespace {

using namespace insert_work;

} // namespace

// R-LIB-004 TC-1: what each mode puts into the parts list and into a file.
TEST(insert, each_mode_reaches_the_list_and_the_files_it_says) {
    Work work;
    bracket(work);
    EXPECT_EQ(work.insert(gear(), R"("as":"reference",)" + place(120, 0, 0)), "ok");
    EXPECT_EQ(work.insert(gear(), R"("as":"part",)" + place(150, 0, 0)), "ok");
    EXPECT_EQ(work.insert(gear(), R"("as":"footprint","joint":)" + TOP + "," + place(40, 40, 6)), "ok");
    EXPECT_EQ(work.insert(nema17(), R"("as":"part",)" + place(200, 0, 0)), "ok");
    const auto list = core::library_commands::parts_list(work.model());
    EXPECT_EQ(count_of(list, "gear"), 2) << json::write(list);
    EXPECT_EQ(count_of(list, "nema-17"), 1);
    EXPECT_EQ(list.member("rows")->as<Array>()->size(), 3U) << "the bracket is made too";
    auto left = core::exchange::left_out(work.model());
    std::sort(left.begin(), left.end());
    const std::vector<std::string> expected{"library_part-1", "library_part-3", "library_part-4"};
    EXPECT_EQ(left, expected) << "the reference, the footprint and the bought motor stay out of files; the gear inserted as a part goes in";
    EXPECT_NEAR(work.measures("extrude-1").volume, 80 * 80 * 6 - PI * 16 * 6, 0.5) << "one bore of 8 through the bracket";
    EXPECT_EQ(work.footprints().size(), 1U);
}

// R-LIB-004 TC-2: the motor in its own mode, then made a reference; undo brings its holes and its line back together.
TEST(insert, changing_the_mode_adds_and_takes_away_the_cut_in_one_step) {
    Work work;
    bracket(work);
    const double whole = work.measures("extrude-1").volume;
    EXPECT_EQ(work.insert(nema17(), R"("joint":)" + TOP + "," + place(40, 40, 6)), "ok");
    const auto &feature = *work.model().parts.front()->features.back();
    EXPECT_EQ(feature.type, "footprint") << "the motor's suggested mode is Footprint";
    EXPECT_EQ(work.footprints().size(), 1U);
    const double cut = work.measures("extrude-1").volume;
    EXPECT_LT(cut, whole - 100) << "a boss and four holes";
    EXPECT_EQ(count_of(core::library_commands::parts_list(work.model()), "nema-17"), 1);
    EXPECT_EQ(work.edit("library_part-1", R"("as":"reference")"), "ok");
    EXPECT_TRUE(work.footprints().empty());
    EXPECT_NEAR(work.measures("extrude-1").volume, whole, 1e-6);
    EXPECT_EQ(count_of(core::library_commands::parts_list(work.model()), "nema-17"), 0);
    ASSERT_TRUE(work.document.undo());
    EXPECT_EQ(work.footprints().size(), 1U);
    EXPECT_NEAR(work.measures("extrude-1").volume, cut, 1e-6);
    EXPECT_EQ(count_of(core::library_commands::parts_list(work.model()), "nema-17"), 1);
}

// R-LIB-004 TC-3: a setting given by a parameter of the project follows it; a locked one is refused.
TEST(insert, settings_follow_parameters_and_locked_ones_are_refused) {
    Work work;
    work.good(commands::make("add_parameter", R"({"name":"rail_len","formula":"600 mm","kind":"length"})"));
    EXPECT_EQ(work.insert(rail(), R"("settings":{"length":"rail_len"})"), "ok");
    const auto first = work.measures("library_part-1");
    EXPECT_NEAR(first.high.z - first.low.z, 600, 1e-6);
    work.good(commands::make("edit_parameter", R"({"parameter":"parameter-1","formula":"750 mm"})"));
    const auto then = work.measures("library_part-1");
    EXPECT_NEAR(then.high.z - then.low.z, 750, 1e-6);
    EXPECT_EQ(work.edit("library_part-1", R"("settings":{"s":"25 mm"})"), "The setting s of 2040 rail is locked.");
    EXPECT_EQ(work.insert(rail(), R"("settings":{"s":"25 mm"})"), "The setting s of 2040 rail is locked.");
}

// R-LIB-005 TC-1 (the ranking): a bracket with the motor's holes and one more M3 hole 20 mm away.
TEST(insert, the_joint_that_fills_the_most_holes_comes_first) {
    std::unique_ptr<hc_context, decltype(&hc_destroy)> context(hc_create(), &hc_destroy);
    ASSERT_EQ(hc_new(context.get()), HC_OK) << hc_last_error();
    const auto execute = [&](const std::string &command) { EXPECT_EQ(hc_execute(context.get(), command.c_str(), nullptr), HC_OK) << hc_last_error(); };
    execute(commands::part("Bracket"));
    execute(commands::extrude("part-1", 80, 80, 6));
    execute(hole(22, R"({"x":40,"y":40})"));
    execute(hole(3.4, R"({"x":55.5,"y":55.5},{"x":24.5,"y":55.5},{"x":24.5,"y":24.5},{"x":55.5,"y":24.5},{"x":75.5,"y":55.5})"));
    execute(commands::make("insert_part", R"({"file":)" + json::write(text(nema17())) + R"(,"into":"part-1",)" + place(30, 30, 6) + "}"));
    ASSERT_EQ(hc_wait_rebuild(context.get(), 30000), HC_OK) << hc_last_error();
    const auto query = [&](const std::string &view, const std::string &args) {
        const char *answer = nullptr;
        EXPECT_EQ(hc_query(context.get(), view.c_str(), args.c_str(), &answer), HC_OK) << hc_last_error();
        return json::parse(answer ? answer : "").value_or(Value{});
    };
    int top = 0;
    for (int face = 1; face <= 20 && top == 0; ++face) {
        const auto name = query("face_name", R"({"body":"extrude-1","face":)" + std::to_string(face) + "}");
        const auto *path = name.member("face") ? name.member("face")->member("path") : nullptr;
        if (path && path->as<std::string>()->ends_with("/end"))
            top = face;
    }
    ASSERT_NE(top, 0);
    const auto found = query("part_matches", R"({"feature":"library_part-1","body":"extrude-1","face":)" + std::to_string(top) +
                                                 R"(,"at":[42,41,6],"reach":24})");
    const auto *proposals = found.member("proposals") ? found.member("proposals")->as<Array>() : nullptr;
    ASSERT_TRUE(proposals && proposals->size() >= 3) << json::write(found);
    const auto &best = proposals->at(0);
    EXPECT_EQ(*best.member("matches")->as<double>(), 5);
    EXPECT_EQ(*best.member("of")->as<double>(), 5);
    EXPECT_EQ(*best.member("turn")->as<double>(), 0);
    EXPECT_EQ(*proposals->at(1).member("matches")->as<double>(), 5);
    EXPECT_EQ(*proposals->at(1).member("turn")->as<double>(), 90) << "Tab: the next one is the motor turned a quarter";
    EXPECT_EQ(*proposals->back().member("matches")->as<double>(), 0) << "the last one seats it where it was dropped";
    // Enter: the joint becomes the part's
    const auto &joint = *best.member("joint");
    execute(commands::make("edit_part", R"({"feature":"library_part-1","joint":)" + json::write(joint) + R"(,"at":)" +
                                            json::write(*best.member("at")) + "}"));
    ASSERT_EQ(hc_wait_rebuild(context.get(), 30000), HC_OK) << hc_last_error();
    const auto parts = query("inserted_parts", "{}");
    const auto &inserted = parts.member("parts")->as<Array>()->front();
    EXPECT_EQ(*inserted.member("joint")->member("hole")->as<std::string>(), "hole-1/point-1/bore");
}

// R-LIB-005 TC-3: the joined motor follows its hole and the face it sits on.
TEST(insert, a_joined_part_follows_its_hole_and_face) {
    Work work;
    bracket(work);
    work.good(hole(22, R"({"x":40,"y":40})"));
    const std::string joint = R"({"body":"extrude-1","face":")" + REGION + R"(/end","hole":"hole-1/point-1/bore","cut":1})";
    EXPECT_EQ(work.insert(nema17(), R"("as":"part","joint":)" + joint), "ok");
    auto motor = work.measures("library_part-1");
    EXPECT_NEAR((motor.low.x + motor.high.x) / 2, 40, 1e-6);
    EXPECT_NEAR((motor.low.y + motor.high.y) / 2, 40, 1e-6);
    EXPECT_NEAR(motor.high.z, 6, 1e-6) << "its seat on the top";
    work.good(commands::make("edit_hole", R"({"feature":"hole-1","positions":[{"x":50,"y":40}]})"));
    work.good(commands::distance("extrude-1", 8));
    motor = work.measures("library_part-1");
    EXPECT_NEAR((motor.low.x + motor.high.x) / 2, 50, 1e-6);
    EXPECT_NEAR(motor.high.z, 8, 1e-6);
}

// R-LIB-006 TC-1: holes the plate has already are not cut twice; the cut moves with the part and goes with it; one step.
TEST(insert, a_footprint_cuts_only_what_the_host_lacks_and_goes_with_its_part) {
    Work work;
    bracket(work);
    work.good(hole(22.5, R"({"x":40,"y":40})"));
    const double bored = work.measures("extrude-1").volume;
    const std::string joint = R"({"body":"extrude-1","face":")" + REGION + R"(/end","hole":"hole-1/point-1/bore","cut":1})";
    EXPECT_EQ(work.insert(nema17(), R"("joint":)" + joint), "ok");
    EXPECT_EQ(work.step_name(), "Footprint · NEMA 17");
    const double screws = PI * 1.7 * 1.7 * 6;
    EXPECT_NEAR(bored - work.measures("extrude-1").volume, 4 * screws, 0.5) << "four screw holes, no second bore";
    EXPECT_EQ(work.edit("library_part-1", R"("move":[10,0,0])"), "ok");
    EXPECT_FALSE(work.first_material("extrude-1", 50, 40, 7)) << "the old bore stays";
    EXPECT_NEAR(*work.first_material("extrude-1", 40 + 10 + 10.5, 40, 7), 1 + 2, 1e-6) << "the boss is cut where the motor is now";
    EXPECT_FALSE(work.first_material("extrude-1", 65.5, 55.5, 7)) << "a screw hole where the motor is now";
    EXPECT_NEAR(*work.first_material("extrude-1", 55.5, 55.5, 7), 1, 1e-6) << "none where it was";
    work.good(commands::make("delete_feature", R"({"feature":"library_part-1"})"));
    EXPECT_TRUE(work.footprints().empty());
    EXPECT_NEAR(work.measures("extrude-1").volume, bored, 1e-6) << "only the first bore";
}

// R-LIB-006 TC-2: a T-track let into a table top 4 in from its front edge.
TEST(insert, a_t_track_is_let_in_flush_with_the_slip_fit) {
    Work work;
    constexpr double INCH = 25.4;
    work.good(commands::part("Table"));
    work.good(commands::extrude("part-1", 24 * INCH, 20 * INCH, 0.75 * INCH));
    const auto &track = builtin("t-track");
    // turned a quarter, so that it runs along the front edge
    const std::string at = R"("at":[0,-1,0,1,0,0,0,0,1,)" + std::to_string(12 * INCH) + "," + std::to_string(4 * INCH) + "," +
                           std::to_string(0.75 * INCH) + "]";
    EXPECT_EQ(work.insert(file_text(track), R"("joint":)" + TOP + "," + at), "ok");
    const double gap = features::gap_of(work.model(), work.model().parts.front().get(), features::Fit::slip).value;
    const double top = 0.75 * INCH, x = 12 * INCH + 50, half = (0.75 * INCH + 2 * gap) / 2, centre = 4 * INCH;
    EXPECT_NEAR(*work.first_material("extrude-1", x, centre, top + 1), 1 + 0.375 * INCH + gap, 1e-6) << "as deep as the track and its fit";
    EXPECT_NEAR(*work.first_material("extrude-1", x, centre + half - 0.02, top + 1), 1 + 0.375 * INCH + gap, 1e-6);
    EXPECT_NEAR(*work.first_material("extrude-1", x, centre + half + 0.02, top + 1), 1, 1e-6) << "as wide as the track and its fit";
    EXPECT_NEAR(*work.first_material("extrude-1", x, centre - half + 0.02, top + 1), 1 + 0.375 * INCH + gap, 1e-6);
    EXPECT_NEAR(*work.first_material("extrude-1", x, centre - half - 0.02, top + 1), 1, 1e-6);
    const auto bar = work.measures("library_part-1");
    EXPECT_NEAR(bar.high.z, top, 0.1) << "level with the top";
    EXPECT_NEAR((bar.low.y + bar.high.y) / 2, 4 * INCH, 1e-3) << "its centre line 4.000 in from the front edge";
    EXPECT_NEAR(bar.high.x - bar.low.x, 24 * INCH, 1e-6);
}

// R-LIB-006 TC-3: a magnet pressed into the bottom of a foot, with the printer's press fit, cuts the foot only.
TEST(insert, a_magnet_pocket_has_the_press_fit_and_cuts_only_its_body) {
    Work work;
    work.good(commands::part("Foot"));
    work.good(commands::extrude("part-1", 20, 20, 10)); // the body below
    work.good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":10},"entities":[],"constraints":[]})"));
    work.good(commands::make("draw_shape", R"({"feature":"sketch-1","shape":"rectangle","points":[[0,0],[20,20]]})"));
    const auto region = work.region("sketch-1");
    work.good(commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":[")" + region + R"("],"distance":10})"));
    work.good(commands::make("set_printer", R"({"printer":{"id":"P1","name":"MK4","values":{"press":0.05}}})"));
    const double foot = work.measures("extrude-2").volume, below = work.measures("extrude-1").volume;
    ASSERT_NEAR(work.measures("extrude-2").low.z, 10, 1e-6) << "the foot stands on the other body";
    const std::string bottom = R"j({"body":"extrude-2","face":"extrude-2/region(line-1,line-2,line-3,line-4)/start"})j";
    EXPECT_EQ(work.insert(builtin("disc-magnet").text, R"("joint":)" + bottom + "," + place(10, 10, 10)), "ok");
    const double pocket = PI * (5.95 / 2) * (5.95 / 2) * 2;
    EXPECT_NEAR(foot - work.measures("extrude-2").volume, pocket, 1e-3) << "Ø5.95 × 2 in the foot";
    EXPECT_NEAR(work.measures("extrude-1").volume, below, 1e-6) << "nothing in the body it does not touch";
    EXPECT_EQ(work.edit("library_part-1", place(0, 10, 10)), "ok");
    EXPECT_NEAR(foot - work.measures("extrude-2").volume, pocket / 2, 1e-3) << "half outside: cut where there is material";
    EXPECT_EQ(work.edit("library_part-1", place(-10, 10, 10)), "ok");
    const auto report = work.body("extrude-2");
    ASSERT_TRUE(report.solid);
    EXPECT_EQ(report.solid->check, "1 hole misses the part.");
    EXPECT_NEAR(kernel::measure(report.solid->shape)->volume, foot, 1e-6);
    EXPECT_TRUE(work.body("library_part-1").solid) << "the magnet stays";
}
