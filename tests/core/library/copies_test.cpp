// Library parts repeated by a pattern or a mirror (R-LIB-015): the holes of each copy in every body that it touches, and the
// copies in the parts list.
#include "core/exchange/references.h"
#include "core/files.h"
#include "core/json.h"
#include "core/library/insert_commands.h"
#include "core/library/parts_list.h"
#include "core/schema.h"
#include "core/stock/cut_list.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "insert_work.h"

namespace {

using namespace insert_work;

std::string pattern(const std::string &more, const std::string &body = "library_part-1") {
    return commands::make("add_pattern", R"({"part":"part-1","items":"body","body":")" + body + R"(","kind":"linear",)" + more + "}");
}
std::string grid(int count1, double spacing1, int count2, double spacing2) {
    return R"("direction1":[1,0,0],"count1":)" + std::to_string(count1) + R"(,"spacing1":)" + std::to_string(spacing1) +
           R"(,"direction2":[0,1,0],"count2":)" + std::to_string(count2) + R"(,"spacing2":)" + std::to_string(spacing2);
}
std::string along_x(int count, double spacing) {
    return R"("direction1":[1,0,0],"count1":)" + std::to_string(count) + R"(,"spacing1":)" + std::to_string(spacing);
}
std::string change(const std::string &feature, const std::string &more) {
    return commands::make("edit_pattern", R"({"feature":")" + feature + "\"," + more + "}");
}
double count(const Work &work, const std::string &part) { return count_of(core::library_commands::parts_list(work.model()), part); }

// Two blocks of 41.5 mm at the 42 mm of the bins' cells, side by side and apart: the feet of a 2 x 1 bin that are not joined yet.
void feet(Work &work) {
    work.good(commands::part("Bin"));
    work.good(commands::extrude("part-1", 41.5, 41.5, 5));
    work.good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[],"constraints":[]})"));
    work.good(commands::make("draw_shape", R"({"feature":"sketch-1","shape":"rectangle","points":[[42,0],[83.5,41.5]]})"));
    work.good(commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":[")" + work.region("sketch-1") + R"("],"distance":5})"));
}
const std::string BOTTOM = R"({"body":"extrude-1","face":")" + REGION + R"(/start"})";
const double POCKET = PI * (5.95 / 2) * (5.95 / 2) * 2;

std::string mirror(const std::string &body, double offset) {
    return commands::make("add_mirror", R"({"part":"part-1","items":"body","body":")" + body + R"(","plane":{"plane":"right","offset":)" +
                                            std::to_string(offset) + "}}");
}
std::string keep_linked(const std::string &feature, bool on) {
    return commands::make("edit_mirror", R"({"feature":")" + feature + R"(","keepLinked":)" + (on ? "true}" : "false}"));
}
std::string gone(const std::string &feature) { return commands::make("delete_feature", R"({"feature":")" + feature + "\"}"); }

// A bracket with a NEMA 17 motor at 20 from its left and a mirrored one at 60.
void two_motors(Work &work) {
    bracket(work);
    ASSERT_EQ(work.insert(nema17(), R"("joint":)" + TOP + "," + place(20, 40, 6)), "ok");
    work.good(mirror("library_part-1", 40));
}
// Whether the bracket has the holes of a motor at (x, y): the boss, 2 deep, and the screw holes, which go through.
bool holes_at(const Work &work, double x, double y) {
    const auto boss = work.first_material("extrude-1", x + 10.5, y, 7);
    return boss && std::abs(*boss - 3) < 1e-6 && !work.first_material("extrude-1", x + 15.5, y + 15.5, 7) &&
           !work.first_material("extrude-1", x - 15.5, y - 15.5, 7);
}

// The lengths of a part in the parts list with how many there are of each, such as "300x2 500x1".
std::string lengths(const Work &work, const std::string &part) {
    std::string all;
    for (const auto &row : listed(work, part))
        all += (all.empty() ? "" : " ") + std::to_string(std::lround(row.length)) + "x" + std::to_string(std::lround(row.count));
    return all;
}
// The same of the cut list, which measures the bodies.
std::string sawn(const Work &work) {
    std::vector<std::string> rows;
    for (const auto &group : stock::grouped(stock::pieces_of(work.model()).all, false))
        for (const auto &row : group.rows)
            rows.push_back(std::to_string(std::lround(row.size.length)) + "x" + std::to_string(row.count));
    std::sort(rows.begin(), rows.end());
    std::string all;
    for (const auto &row : rows)
        all += (all.empty() ? "" : " ") + row;
    return all;
}
std::string rail_of(const std::string &settings, double y) { return R"("into":"part-1","settings":{)" + settings + "}," + place(0, y, 0); }

void press_fit(Work &work) { work.good(commands::make("set_printer", R"({"printer":{"id":"P1","name":"MK4","values":{"press":0.05}}})")); }

} // namespace

// R-LIB-015 TC-2: one magnet in the first foot, repeated 2 x 2 and then 2 x 1: a pattern of a pattern, into both feet.
TEST(copies, a_pattern_of_a_pattern_cuts_every_body_that_a_copy_touches) {
    Work work;
    feet(work);
    press_fit(work);
    const double first = work.measures("extrude-1").volume, second = work.measures("extrude-2").volume;
    ASSERT_EQ(work.insert(builtin("disc-magnet").text, R"("joint":)" + BOTTOM + "," + place(20.75 - 13, 20.75 - 13, 0)), "ok");
    ASSERT_NEAR(first - work.measures("extrude-1").volume, POCKET, 1e-3);
    work.good(pattern(grid(2, 26, 2, 26)));
    EXPECT_NEAR(first - work.measures("extrude-1").volume, 4 * POCKET, 4e-3);
    EXPECT_NEAR(work.measures("extrude-2").volume, second, 1e-6) << "no copy touches the second foot yet";
    EXPECT_EQ(count(work, "disc-magnet"), 4);
    work.good(pattern(along_x(2, 42)));
    EXPECT_NEAR(first - work.measures("extrude-1").volume, 4 * POCKET, 4e-3);
    EXPECT_NEAR(second - work.measures("extrude-2").volume, 4 * POCKET, 4e-3);
    for (const double x : {7.75, 33.75, 49.75, 75.75})
        for (const double y : {7.75, 33.75})
            EXPECT_NEAR(*work.first_material(x < 42 ? "extrude-1" : "extrude-2", x, y, 6), 1, 1e-6) << "closed at the top";
    EXPECT_EQ(count(work, "disc-magnet"), 8);
    EXPECT_TRUE(work.body("extrude-1").solid->check.empty()) << work.body("extrude-1").solid->check;
    EXPECT_TRUE(work.body("extrude-2").solid->check.empty()) << work.body("extrude-2").solid->check;
}

// R-LIB-015 C1, C3: a mirrored motor cuts its holes on the other side, also into another body, and is one more in the list.
TEST(copies, a_mirrored_part_cuts_its_holes_and_is_counted) {
    Work work;
    feet(work);
    const double first = work.measures("extrude-1").volume, second = work.measures("extrude-2").volume;
    ASSERT_EQ(work.insert(builtin("disc-magnet").text, R"("joint":)" + BOTTOM + "," + place(10, 10, 0)), "ok");
    const double pocket = first - work.measures("extrude-1").volume;
    ASSERT_GT(pocket, 50);
    work.good(commands::make("add_mirror", R"({"part":"part-1","items":"body","body":"library_part-1","plane":{"plane":"right","offset":41.75}})"));
    EXPECT_NEAR(first - work.measures("extrude-1").volume, pocket, 1e-6);
    EXPECT_NEAR(second - work.measures("extrude-2").volume, pocket, 1e-3);
    EXPECT_EQ(count(work, "disc-magnet"), 2);
    const auto left = core::exchange::left_out(work.model());
    EXPECT_NE(std::find(left.begin(), left.end(), "mirror-1"), left.end()) << "a mirrored bought part is no more exported than its original";
    work.good(pattern(R"("direction1":[0,1,0],"count1":2,"spacing1":20)", "mirror-1"));
    EXPECT_NEAR(second - work.measures("extrude-2").volume, 2 * pocket, 2e-3) << "a pattern of the mirrored part";
    EXPECT_EQ(count(work, "disc-magnet"), 3);
}

// A mirror about the middle or a face of the very body that the copy is cut into does not wait for itself.
TEST(copies, a_mirror_about_its_host_cuts_the_host) {
    for (const std::string about : {R"("midPlane":{"body":"extrude-1","axis":"x"})", R"("plane":{"plane":"right","offset":20.75})"}) {
        SCOPED_TRACE(about);
        Work work;
        feet(work);
        const double whole = work.measures("extrude-1").volume;
        ASSERT_EQ(work.insert(builtin("disc-magnet").text, R"("joint":)" + BOTTOM + "," + place(10, 10, 0)), "ok");
        const double pocket = whole - work.measures("extrude-1").volume;
        work.good(commands::make("add_mirror", R"({"part":"part-1","items":"body","body":"library_part-1",)" + about + "}"));
        EXPECT_NEAR(whole - work.measures("extrude-1").volume, 2 * pocket, 2e-3);
        const auto up = kernel::crossings(work.shape("extrude-1"), {31.5, 10, 0}, {0, 0, 1});
        ASSERT_TRUE(up && !up->empty());
        EXPECT_NEAR(up->front(), 2, 1e-6) << "the copy's pocket, 10 from the other side";
    }
}

// The part is repeated first and made a Footprint afterwards: its holes come at every copy all the same.
TEST(copies, a_footprint_added_after_the_pattern_has_every_copy) {
    Work work;
    feet(work);
    const double first = work.measures("extrude-1").volume, second = work.measures("extrude-2").volume;
    ASSERT_EQ(work.insert(builtin("disc-magnet").text, R"("as":"part","joint":)" + BOTTOM + "," + place(10, 10, 0)), "ok");
    work.good(pattern(along_x(2, 42)));
    EXPECT_NEAR(work.measures("extrude-1").volume, first, 1e-6) << "a Part cuts nothing";
    EXPECT_EQ(count(work, "disc-magnet"), 2);
    EXPECT_EQ(work.edit("library_part-1", R"("as":"footprint")"), "ok");
    const double pocket = first - work.measures("extrude-1").volume;
    EXPECT_GT(pocket, 50);
    EXPECT_NEAR(second - work.measures("extrude-2").volume, pocket, 1e-3);
}

// R-LIB-015 C4: holes come, move and go with the count and the spacing, with none at all, and with a pattern fitted evenly.
TEST(copies, holes_follow_the_pattern) {
    Work work;
    bracket(work);
    const double whole = work.measures("extrude-1").volume;
    ASSERT_EQ(work.insert(nema17(), R"("settings":{},"joint":)" + TOP + "," + place(20, 40, 6)), "ok");
    const double holes = whole - work.measures("extrude-1").volume;
    ASSERT_GT(holes, 100);
    work.good(pattern(along_x(2, 40)));
    EXPECT_GT(whole - work.measures("extrude-1").volume, 1.7 * holes);
    EXPECT_NEAR(*work.first_material("extrude-1", 60, 40 + 10.5, 7), 1 + 2, 1e-6) << "the second boss";
    work.good(change("pattern-1", R"("spacing1":36)"));
    EXPECT_NEAR(*work.first_material("extrude-1", 56 + 10.5, 40, 7), 1 + 2, 1e-6);
    EXPECT_NEAR(*work.first_material("extrude-1", 60 + 10.7, 40, 7), 1, 1e-6) << "no longer where it was";
    work.good(change("pattern-1", R"("count1":1)"));
    EXPECT_NEAR(whole - work.measures("extrude-1").volume, holes, 1e-6);
    EXPECT_EQ(count(work, "nema-17"), 1);
    work.good(change("pattern-1", R"("count1":0)"));
    EXPECT_NEAR(work.measures("extrude-1").volume, whole, 1e-6) << "no motor, no hole";
    EXPECT_EQ(count(work, "nema-17"), 0);
    work.good(change("pattern-1", R"("count1":2,"fit1":true,"length1":88,"from1":-4)"));
    const auto motor = work.body("library_part-1");
    ASSERT_TRUE(motor.solid && motor.solid->copies) << (motor.steps.back().failure ? motor.steps.back().failure->reason : motor.failed);
    ASSERT_EQ(motor.solid->copies->size(), 2U);
    for (const auto &copy : *motor.solid->copies)
        EXPECT_NEAR(*work.first_material("extrude-1", kernel::applied(copy.at, {0, 0, 0}).x, 40 + 10.5, 7), 1 + 2, 1e-6) << "a boss at each";
    work.good(commands::make("delete_feature", R"({"feature":"pattern-1"})"));
    EXPECT_NEAR(whole - work.measures("extrude-1").volume, holes, 1e-6);
}

// A copy that is switched off has no hole and is not counted.
TEST(copies, a_copy_that_is_switched_off_has_no_hole) {
    Work work;
    feet(work);
    const double first = work.measures("extrude-1").volume;
    ASSERT_EQ(work.insert(builtin("disc-magnet").text, R"("joint":)" + BOTTOM + "," + place(8, 8, 0)), "ok");
    const double pocket = first - work.measures("extrude-1").volume;
    work.good(pattern(grid(2, 26, 2, 26)));
    work.good(change("pattern-1", R"("skip":["2,2"])"));
    EXPECT_NEAR(first - work.measures("extrude-1").volume, 3 * pocket, 3e-3);
    EXPECT_EQ(count(work, "disc-magnet"), 3);
    work.good(commands::make("suppress_steps", R"({"features":["pattern-1"],"suppressed":true})"));
    EXPECT_NEAR(first - work.measures("extrude-1").volume, pocket, 1e-6);
    EXPECT_EQ(count(work, "disc-magnet"), 1);
}

// Reading the steps by their ID gets the step of the pattern, never the holes that it adds to another body.
TEST(copies, the_step_of_the_pattern_is_the_one_on_its_body) {
    Work work;
    feet(work);
    ASSERT_EQ(work.insert(builtin("disc-magnet").text, R"("joint":)" + BOTTOM + "," + place(8, 8, 0)), "ok");
    work.good(pattern(along_x(2, 42)));
    const auto plan = eval::plan_of(work.model());
    std::vector<std::string> on;
    for (const auto &body : plan.bodies)
        for (const auto &step : body.steps)
            if (step.id == "pattern-1")
                on.push_back(body.id + (eval::is_added(step) ? " added" : ""));
    EXPECT_EQ(on, (std::vector<std::string>{"extrude-1 added", "extrude-2 added", "library_part-1"}));
    const auto only = eval::plan_of(work.model(), "extrude-2");
    EXPECT_NE(eval::body_in(only, "library_part-1"), nullptr) << "the body alone takes its holes from the copies of the part";
}

// R-LIB-015 TC-3: a mirrored motor keeps its holes and its place in the list without its link, until it is deleted.
TEST(copies, an_unlinked_mirror_keeps_its_holes_and_is_counted) {
    Work work;
    two_motors(work);
    const auto state = [](const Work &of) {
        return std::vector<double>{of.measures("extrude-1").volume, count(of, "nema-17"), double(holes_at(of, 20, 40)), double(holes_at(of, 20, 42)),
                                   double(holes_at(of, 60, 40)), double(holes_at(of, 60, 42))};
    };
    const auto same = [](const std::vector<double> &is, const std::vector<double> &was) {
        ASSERT_EQ(is.size(), was.size());
        for (std::size_t i = 0; i < is.size(); ++i)
            EXPECT_NEAR(is[i], was[i], 1e-3) << i;
    };
    std::vector<std::vector<double>> states{state(work)};
    EXPECT_EQ(count(work, "nema-17"), 2);
    ASSERT_TRUE(holes_at(work, 20, 40) && holes_at(work, 60, 40));

    work.good(keep_linked("mirror-1", false));
    states.push_back(state(work));
    same(states[1], states[0]);
    const auto left = core::exchange::left_out(work.model());
    EXPECT_NE(std::find(left.begin(), left.end(), "mirror-1"), left.end()) << "still bought, so not exported";

    EXPECT_EQ(work.edit("library_part-1", R"("move":[0,2,0])"), "ok");
    states.push_back(state(work));
    EXPECT_TRUE(holes_at(work, 20, 42) && !holes_at(work, 20, 40)) << "the original's holes move";
    EXPECT_TRUE(holes_at(work, 60, 40) && !holes_at(work, 60, 42)) << "the copy's stay";
    EXPECT_EQ(count(work, "nema-17"), 2);

    const auto opened = core::open_bytes(core::pack(work.model(), nullptr), "motors.hackcad");
    ASSERT_TRUE(std::holds_alternative<core::Project>(opened));
    Work again;
    again.document = core::Document{std::get<core::Project>(opened).model, core::builtin_commands()};
    same(state(again), states[2]);

    work.good(gone("mirror-1"));
    EXPECT_TRUE(holes_at(work, 20, 42));
    EXPECT_FALSE(holes_at(work, 60, 40));
    EXPECT_EQ(count(work, "nema-17"), 1);
    for (std::size_t i = states.size(); i-- > 0;) {
        ASSERT_TRUE(work.document.undo());
        SCOPED_TRACE("undone to state " + std::to_string(i));
        same(state(work), states[i]);
    }
}

// R-LIB-015 C5: an unlinked copy needs nothing of the original: its size, its mode or that it is there; linked again it follows.
TEST(copies, an_unlinked_mirror_does_not_need_its_original) {
    Work work;
    two_motors(work);
    work.good(keep_linked("mirror-1", false));
    EXPECT_EQ(work.edit("library_part-1", R"("as":"part")"), "ok");
    EXPECT_FALSE(holes_at(work, 20, 40));
    EXPECT_TRUE(holes_at(work, 60, 40));
    EXPECT_EQ(count(work, "nema-17"), 2);
    work.good(keep_linked("mirror-1", true));
    EXPECT_FALSE(holes_at(work, 60, 40)) << "as the original, which is a Part now";
    ASSERT_TRUE(work.document.undo());
    work.good(gone("library_part-1"));
    EXPECT_TRUE(holes_at(work, 60, 40));
    EXPECT_EQ(count(work, "nema-17"), 1);
}

// R-LIB-015 C5 with the other ways to repeat a part: a pattern of the copy before and after, a mirror of the copy, a mirror of a
// circular pattern.
TEST(copies, an_unlinked_mirror_can_be_repeated) {
    const std::string round = R"({"part":"part-1","items":"body","body":"library_part-1","kind":"circular","count":4,)"
                              R"("axis":{"origin":[15,20.75,0],"direction":[0,0,1]}})";
    const std::string up = pattern(R"("direction1":[0,1,0],"count1":2,"spacing1":20)", "mirror-1");
    const std::string across = commands::make("add_mirror", R"({"part":"part-1","items":"body","body":"mirror-1","plane":{"plane":"front","offset":20.75}})");
    struct Case {
        std::string name;
        std::vector<std::string> before, after;
        double in_second, listed;
    };
    for (const auto &one : std::vector<Case>{{"the copy alone", {}, {}, 1, 2},
                                             {"a pattern of the unlinked copy", {}, {up}, 2, 3},
                                             {"a pattern of the copy, which then loses its link", {up}, {}, 2, 3},
                                             {"a mirror of the unlinked copy", {}, {across}, 2, 3},
                                             {"a mirror of the copy, which then loses its link", {across}, {}, 2, 3},
                                             {"a mirror of a circular pattern", {commands::make("add_pattern", round)}, {}, 4, 8}}) {
        SCOPED_TRACE(one.name);
        Work work;
        feet(work);
        const double first = work.measures("extrude-1").volume, second = work.measures("extrude-2").volume;
        ASSERT_EQ(work.insert(builtin("disc-magnet").text, R"("joint":)" + BOTTOM + "," + place(8, 10, 0)), "ok");
        const double pocket = first - work.measures("extrude-1").volume;
        ASSERT_GT(pocket, 50);
        work.good(mirror("library_part-1", 41.75));
        for (const auto &command : one.before)
            work.good(command);
        const double copy = work.measures("mirror-1").volume;
        work.good(keep_linked("mirror-1", false));
        EXPECT_NEAR(work.measures("mirror-1").volume, copy, 1e-6) << "a pattern on it is not made twice";
        for (const auto &command : one.after)
            work.good(command);
        EXPECT_NEAR(second - work.measures("extrude-2").volume, one.in_second * pocket, 5e-3);
        EXPECT_EQ(count(work, "disc-magnet"), one.listed);
        work.good(gone("library_part-1"));
        EXPECT_NEAR(work.measures("extrude-1").volume, first, 1e-6) << "the original's holes go with it";
        EXPECT_NEAR(second - work.measures("extrude-2").volume, one.in_second * pocket, 5e-3) << "the copy's stay";
    }
}

// R-LIB-015 TC-4: rails of 300 and 500 mm are two lines, and a rail counts with those of its length however that was written.
TEST(copies, each_length_is_a_line_of_the_parts_list) {
    Work work;
    const auto &rail = builtin("v-slot-2040").text;
    work.good(commands::part("Frame"));
    work.good(commands::make("add_parameter", R"({"name":"side","formula":"300 mm","kind":"length"})"));
    ASSERT_EQ(work.insert(rail, rail_of(R"("length":"300 mm")", 0)), "ok");
    ASSERT_EQ(work.insert(rail, rail_of(R"("length":"500 mm")", 100)), "ok");
    EXPECT_EQ(lengths(work, "v-slot-2040"), "300x1 500x1");
    ASSERT_EQ(work.insert(rail, rail_of(R"("length":"30 cm")", 200)), "ok");
    ASSERT_EQ(work.insert(rail, rail_of(R"("length":"side")", 300)), "ok");
    ASSERT_EQ(work.insert(rail, rail_of("", 400)), "ok"); // 500 mm is the length of the size
    EXPECT_EQ(lengths(work, "v-slot-2040"), "300x3 500x2");
    ASSERT_EQ(work.insert(rail, rail_of(R"("length":"300 mm","depth":"25 mm")", 500)), "ok");
    EXPECT_EQ(lengths(work, "v-slot-2040"), "300x4 500x2") << "how deep its screws go into the host changes nothing on the rail";
    EXPECT_EQ(sawn(work), "300x4 500x2") << "the cut list says the same";
    work.good(commands::make("edit_parameter", R"({"parameter":"parameter-1","formula":"400 mm"})"));
    EXPECT_EQ(lengths(work, "v-slot-2040"), "300x3 400x1 500x2");
    EXPECT_EQ(sawn(work), "300x3 400x1 500x2");
    const auto list = core::library_commands::parts_list(work.model());
    EXPECT_EQ(schema::check(list, *schema::definition("view:parts_list")).value_or(""), "") << json::write(list);
}

// R-LIB-015 TC-4: the copies of a pattern, a mirror and an unlinked mirror go to the line of their length.
TEST(copies, copies_count_in_the_line_of_their_length) {
    Work work;
    const auto &rail = builtin("v-slot-2040").text;
    work.good(commands::part("Frame"));
    ASSERT_EQ(work.insert(rail, rail_of(R"("length":"300 mm")", 0)), "ok");
    ASSERT_EQ(work.insert(rail, rail_of(R"("length":"500 mm")", 100)), "ok");
    work.good(pattern(along_x(3, 50)));
    EXPECT_EQ(lengths(work, "v-slot-2040"), "300x3 500x1");
    work.good(mirror("library_part-2", 200));
    EXPECT_EQ(lengths(work, "v-slot-2040"), "300x3 500x2");
    EXPECT_EQ(sawn(work), "300x3 500x2");
    work.good(keep_linked("mirror-1", false));
    EXPECT_EQ(lengths(work, "v-slot-2040"), "300x3 500x2");
    EXPECT_EQ(work.edit("library_part-2", R"("settings":{"length":"400 mm"})"), "ok");
    EXPECT_EQ(lengths(work, "v-slot-2040"), "300x3 400x1 500x1") << "the unlinked copy keeps its length";
    EXPECT_EQ(sawn(work), "300x3 400x1 500x1");
}

// R-LIB-015 C6: parts that are bought say what was changed from their size, so that two lines can be told apart.
TEST(copies, a_bought_part_says_what_differs_from_its_size) {
    Work work;
    work.good(commands::part("Bench"));
    const auto &track = builtin("t-track").text, &washer = builtin("flat-washer-metric").text;
    ASSERT_EQ(work.insert(track, rail_of("", 0)), "ok");
    ASSERT_EQ(work.insert(track, rail_of(R"("L":"12 in")", 100)), "ok");
    ASSERT_EQ(work.insert(track, rail_of(R"("L":"24 in")", 200)), "ok");
    const auto rows = listed(work, "t-track");
    ASSERT_EQ(rows.size(), 2U);
    EXPECT_EQ(rows[0].count, 1);
    EXPECT_EQ(rows[0].settings, R"({"L":304.8})");
    EXPECT_EQ(rows[1].count, 2);
    EXPECT_EQ(rows[1].settings, "") << "as the size has it";
    ASSERT_EQ(work.insert(washer, rail_of("", 300)), "ok");
    ASSERT_EQ(work.insert(washer, rail_of(R"("depth":"4 mm")", 400)), "ok");
    ASSERT_EQ(listed(work, "flat-washer-metric").size(), 1U);
    EXPECT_EQ(listed(work, "flat-washer-metric")[0].count, 2);
    const auto list = core::library_commands::parts_list(work.model());
    EXPECT_EQ(schema::check(list, *schema::definition("view:parts_list")).value_or(""), "") << json::write(list);
}
