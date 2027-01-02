// What is asked about measured heights before they count: a block of them in the wrong unit agrees with itself, so the zero and the steps
// between neighbours are looked at too; and heights that were meant for the points of another grid.
#include "height_work.h"

#include "core/json.h"

#include <cmath>
#include <cstddef>
#include <functional>
#include <string>
#include <utility>
#include <vector>

using namespace height_work;

namespace {

void expect_in(const std::string &text, const std::string &part) { EXPECT_NE(text.find(part), std::string::npos) << "lacks: " << part << "\nin: " << text.substr(0, 3000); }

struct Asked : MapMill {
    explicit Asked(const Layers &layers = wide_board()) {
        EXPECT_EQ(import(files(layers)), "");
        EXPECT_EQ(turn(true), "");
    }
    void middle() { good("change_job", {{"job", text(job().id)}, {"zero", zero("top", "center")}}); }

    std::string whole() const {
        const auto view = heights();
        const auto *doubt = view.member("doubt");
        return doubt ? said(*doubt, "text") : "";
    }
    /** Types the height of every point, those for which `wrong` says so with inches chosen by mistake. */
    void type_all(const Ground &ground, const std::function<bool(int)> &wrong) {
        int point = 0;
        const auto view = heights();
        for (const auto &one : cam_work::list(view, "points")) {
            ++point;
            ASSERT_EQ(type(point, ground(*one.member("x")->as<double>(), *one.member("y")->as<double>()), 0, wrong(point)), "");
        }
    }
    void expect_no_file(const std::string &why) {
        for (const bool dry_run : {false, true}) {
            const auto posting = posted(dry_run);
            EXPECT_TRUE(posting.files.empty());
            EXPECT_TRUE(has(posting, "height_map", why)) << reasons_of(posting);
        }
    }
    /** Confirms one question after the other until none is left; gives how many there were. */
    int confirm_all() {
        int count = 0;
        for (auto asked = question(); !asked.empty() && count < 50; asked = question(), ++count)
            EXPECT_EQ(confirm(asked), "");
        return count;
    }
};

/** Copper that lies 0.04 to 0.05 mm under the zero, as somebody reads it in mm. */
double low(double x, double) { return -0.04 - 0.0001 * x; }

} // namespace

// trace: R-CAM-037.TC-13, R-CAM-037.C22
TEST(height_map, a_whole_map_in_the_wrong_unit_is_asked_about_at_the_zero) {
    for (const bool middle : {false, true}) {
        SCOPED_TRACE(middle);
        Asked work;
        if (middle)
            work.middle();
        work.type_all(&low, [](int) { return true; });
        ASSERT_TRUE(work.map().complete());
        ASSERT_LT(*work.map().heights[7], -1.0);
        work.expect_no_file("really read in inches");
        ASSERT_EQ(work.confirm(work.question()), "");
        const auto asked = work.question();
        expect_in(asked, "zero of the job");
        expect_in(asked, middle ? "Point 8" : "Point 1");
        expect_in(asked, " mm, entered as -0.04");
        expect_in(asked, " in");
        EXPECT_EQ(asked.find("only ") != std::string::npos, !middle) << "how near it is, outside of the grid";
        work.expect_no_file("zero of the job");
        EXPECT_EQ(work.confirm(asked), "");
        EXPECT_EQ(work.question(), "");
        EXPECT_EQ(reasons_of(work.posted()), "");
        // It counts for these heights only.
        ASSERT_EQ(work.type(15, -0.041, 0, true), "");
        EXPECT_NE(work.question(), "");
        work.expect_no_file("really read in inches");
        EXPECT_EQ(work.confirm_all(), 2);
    }
}

// trace: R-CAM-037.TC-13, R-CAM-037.C22
TEST(height_map, a_block_of_heights_in_the_wrong_unit_is_asked_about) {
    for (const int wrong : {5, 10}) {
        SCOPED_TRACE(wrong);
        Asked work;
        work.type_all(&low, [&](int point) { return point <= wrong; });
        ASSERT_TRUE(work.map().complete());
        work.expect_no_file("really read in inches");
        EXPECT_GE(work.confirm_all(), 2);
        // With the zero in the middle of the board too, or with the last ones wrong.
        Asked other;
        other.middle();
        other.type_all(&low, [&](int point) { return point > wrong; });
        other.expect_no_file("really read in inches");
        // Every step between the two blocks is asked about by itself.
        EXPECT_GE(other.confirm_all(), 5);
        EXPECT_EQ(reasons_of(other.posted()), "");
    }
    // What is said of a step: both places, their heights and the unit of each.
    Asked work;
    work.middle();
    work.type_all(&low, [](int point) { return point <= 5; });
    ASSERT_EQ(work.confirm(work.question()), "");
    const auto asked = work.question();
    expect_in(asked, "Point 1 and point 6 are neighbours");
    expect_in(asked, "entered as -0.036 in, and point 6");
    expect_in(asked, "entered in mm");
    expect_in(work.whole(), "more");
}

// trace: R-CAM-037.TC-13, R-CAM-037.C22
TEST(height_map, one_height_everywhere_that_is_far_from_the_zero_is_asked_about) {
    for (const bool middle : {false, true})
        for (const double height : {-1.2, 1.2}) {
            SCOPED_TRACE(height);
            Asked work;
            if (middle)
                work.middle();
            ASSERT_EQ(work.load(work.measured([&](double, double) { return height; })), "");
            work.expect_no_file("zero of the job");
            expect_in(work.question(), "entered in mm");
        }
}

// trace: R-CAM-037.TC-13, R-CAM-037.C22
TEST(height_map, far_from_the_zero_a_board_may_slope_more_and_the_question_says_so) {
    const Layers layers{.width = 300, .height = 60, .top = Copper{trace({{200, 15}, {280, 15}, {280, 45}, {200, 45}}, 1.5)}};
    const auto asked = [&](double height) {
        Asked work(layers);
        EXPECT_EQ(work.load(work.measured([&](double, double) { return height; })), "");
        EXPECT_EQ(reasons_of(work.posted()).empty(), work.question().empty());
        return work.question();
    };
    EXPECT_EQ(asked(-0.55), "");
    const auto away = asked(-0.7);
    expect_in(away, "A long board may slope so much, but a wrong unit or sign is more likely.");
    EXPECT_EQ(away.find("only"), std::string::npos);
    EXPECT_EQ(away.find("so short a way"), std::string::npos);
}

/** An even slope: 0 at the front-left corner of the board and 0.05 lower at the right of the isolation, read to 0.01. */
double even(double x, double) { return std::round(-0.05 * x) / 100; }

// trace: R-CAM-037.TC-15, R-CAM-037.C22
TEST(height_map, an_even_slope_in_the_wrong_unit_is_asked_about) {
    for (const auto &[columns, rows] : {std::pair{5, 3}, {7, 5}}) {
        SCOPED_TRACE(columns);
        Asked work;
        if (columns != 5) { // 5 by 3 is what a new map has
            ASSERT_EQ(work.refused("change_height_map", {{"setup", text(work.setup())}, {"columns", num(columns)}, {"rows", num(rows)}}), "");
        }
        work.type_all(&even, [](int) { return true; });
        ASSERT_TRUE(work.map().complete());
        ASSERT_NEAR(*work.map().heights[static_cast<std::size_t>(columns) - 1], -1.27, 1e-6);
        // First the unit, with an example.
        const auto unit = work.question();
        expect_in(unit, "All " + std::to_string(columns * rows) + " heights were entered in inches, but the machine works in mm.");
        expect_in(unit, " in is -1.");
        expect_in(unit, "Were they really read in inches?");
        work.expect_no_file("really read in inches");
        EXPECT_EQ(work.confirm(unit), "");
        // Then, once for all of them, that the board would lie so far from the zero.
        const auto away = work.question();
        EXPECT_NE(away, unit);
        expect_in(away, "the farthest");
        expect_in(away, " mm, entered as -0.0");
        work.expect_no_file("the farthest");
        EXPECT_EQ(work.confirm(away), "");
        EXPECT_EQ(work.question(), "");
        EXPECT_EQ(reasons_of(work.posted()), "");
        EXPECT_EQ(reasons_of(work.posted(true)), "");
        // Both stay answered in the file of the project, and both are asked again after another height.
        EXPECT_TRUE(cam::open_questions(cam::height_map_of(*json::parse(json::write(cam::to_json(work.map()))))).empty());
        ASSERT_EQ(work.type(1, -0.011, 0, true), "");
        EXPECT_EQ(work.confirm_all(), 2);
    }
}

// trace: R-CAM-037.TC-15, R-CAM-037.C22
TEST(height_map, heights_in_mm_on_a_machine_in_inches_are_asked_about) {
    Asked work;
    work.machine.units = "in";
    // -0.0004 to -0.002 was read in inches and mm was chosen: the cut would be almost flat.
    work.type_all([](double x, double) { return -0.00002 * x; }, [](int) { return false; });
    ASSERT_TRUE(work.map().complete());
    const auto asked = work.question();
    expect_in(asked, "All 15 heights were entered in mm, but the machine works in inches.");
    expect_in(asked, ": -0.002 mm is -0.00008 in.");
    expect_in(asked, "Were they really read in mm?");
    work.expect_no_file("really read in mm");
    EXPECT_EQ(work.confirm(asked), "");
    EXPECT_EQ(work.question(), "");
    EXPECT_EQ(reasons_of(work.posted()), "");

    // A file too, and a machine whose Z counts down: the numbers are said as they stand there.
    Asked down;
    down.machine.units = "in";
    down.machine.axes[2].direction = -1;
    ASSERT_EQ(down.load(down.measured([](double, double) { return -0.254; })), "");
    expect_in(down.question(), "0.254 mm is 0.01 in");
    EXPECT_EQ(down.question().find("-0.254"), std::string::npos);
}

// trace: R-CAM-037.TC-15, R-CAM-037.C22
TEST(height_map, the_unit_of_some_heights_is_asked_about_too) {
    Asked work;
    work.type_all([](double, double) { return -0.01; }, [](int point) { return point == 8 || point == 9; });
    const auto asked = work.question();
    expect_in(asked, "2 of 15 heights were entered in inches");
    expect_in(asked, "Point 8, for example: -0.01 in is -0.254 mm.");
    work.expect_no_file("really read in inches");
    // Under all limits nothing else is asked.
    EXPECT_EQ(work.confirm_all(), 1);
    EXPECT_EQ(reasons_of(work.posted()), "");
    Asked one;
    one.type_all([](double, double) { return -0.01; }, [](int point) { return point == 8; });
    expect_in(one.question(), "1 of 15 heights was entered in inches");
}

// trace: R-CAM-037.TC-15, R-CAM-037.C22
TEST(height_map, a_board_within_the_limits_in_the_unit_of_the_machine_gets_no_question) {
    for (const bool inches : {false, true})
        for (const double most : {0.6, -0.6}) {
            SCOPED_TRACE(most);
            Asked work;
            work.machine.units = inches ? "in" : "mm";
            ASSERT_EQ(work.load(work.measured([&](double x, double) { return std::min(x / 88.0, 1.0) * most; }, 0, inches), 0, inches), "");
            EXPECT_EQ(work.question(), "");
            EXPECT_EQ(reasons_of(work.posted()), "");
        }
    // All points at 0 are the same in each unit.
    Asked flat;
    ASSERT_EQ(flat.load(flat.measured([](double, double) { return 0; }, 0, true), 0, true), "");
    EXPECT_EQ(flat.question(), "");
    // A little more than that, in the unit of the machine, is one question about all.
    Asked more;
    ASSERT_EQ(more.load(more.measured([](double x, double) { return x * -0.0075; })), "");
    const auto asked = more.question();
    expect_in(asked, "the farthest");
    expect_in(asked, "entered in mm");
    more.expect_no_file("the farthest");
    EXPECT_EQ(more.confirm_all(), 1);
}

// trace: R-CAM-037.TC-15, R-CAM-037.C22
TEST(height_map, one_question_is_about_the_zero_and_the_farthest_height) {
    Asked work;
    ASSERT_EQ(work.load(work.measured([](double x, double) { return -0.5 - 0.005 * x; })), "");
    const auto asked = work.question();
    expect_in(asked, "zero of the job");
    expect_in(asked, "Point 1, the nearest one, is ");
    expect_in(asked, "the farthest");
    EXPECT_EQ(work.confirm_all(), 1);
    EXPECT_EQ(reasons_of(work.posted()), "");
}

// trace: R-CAM-037.TC-15, R-CAM-037.C22
TEST(height_map, a_far_height_beside_one_with_its_own_question_is_asked_about) {
    Asked work;
    ASSERT_EQ(work.load(work.measured([](double x, double y) { return x > 80 && y > 40 ? -1.45 : x * -0.0078; })), "");
    std::string all;
    int count = 0;
    for (auto asked = work.question(); !asked.empty() && count < 20; asked = work.question(), ++count) {
        all += asked + " ";
        ASSERT_EQ(work.confirm(asked), "");
    }
    // Each number that is far off was named, and none is called the farthest that is not.
    expect_in(all, "-1.45 mm");
    expect_in(all, "is far from 0 too");
    EXPECT_EQ(all.find("is the farthest"), std::string::npos);
    EXPECT_EQ(reasons_of(work.posted()), "");
}

// trace: R-CAM-037.TC-15, R-CAM-037.C22
TEST(height_map, an_answer_that_was_given_already_is_called_so) {
    Asked work;
    ASSERT_EQ(work.load(work.measured([](double, double) { return -0.254; }, 0, true), 0, true), "");
    const auto asked = work.question();
    ASSERT_EQ(work.confirm(asked), "");
    const auto again = work.confirm(asked);
    expect_in(again, "was confirmed already");
    EXPECT_EQ(again.find("changed"), std::string::npos);
    // After another height the old answer counts for nothing.
    ASSERT_EQ(work.load(work.measured([](double, double) { return -0.3048; }, 0, true), 0, true), "");
    expect_in(work.confirm(asked), "is not open any more");
}

// trace: R-CAM-037.TC-13, R-CAM-037.C22
TEST(height_map, an_honest_board_is_not_asked_about) {
    const auto tilted = [](double length) { return [length](double x, double y) { return (length * x / 100) + 0 * y; }; };
    for (const bool middle : {false, true})
        for (const double length : {0.3, -0.3}) {
            Asked work;
            if (middle)
                work.middle();
            ASSERT_EQ(work.load(work.measured(tilted(length))), "");
            EXPECT_EQ(work.question(), "");
            EXPECT_EQ(reasons_of(work.posted()), "");
        }
    // One that is bent by 0.4 mm over its length, held at the corner of the zero.
    Asked work;
    ASSERT_EQ(work.load(work.measured([](double x, double) { return 0.4 * (1 - std::cos(x * 3.14159 / 100)) / 2; })), "");
    EXPECT_EQ(work.question(), "");
}

// trace: R-CAM-037.TC-13, R-CAM-037.C22
TEST(height_map, what_was_confirmed_counts_until_a_height_changes) {
    const auto begin = [](Asked &work) {
        ASSERT_EQ(work.load(work.measured([](double x, double) { return 1.2 + x / 1000; })), "");
        ASSERT_EQ(work.confirm(work.question()), "");
        ASSERT_EQ(reasons_of(work.posted()), "");
        // It stays with the project.
        const auto kept = cam::height_map_of(*json::parse(json::write(cam::to_json(work.map()))));
        ASSERT_TRUE(cam::open_questions(kept).empty());
    };
    {
        Asked work;
        begin(work);
        ASSERT_EQ(work.type(15, 1.21), ""); // far from the zero
        EXPECT_NE(work.question(), "");
        work.undo();
        EXPECT_EQ(work.question(), "");
        ASSERT_EQ(work.load(work.measured([](double x, double) { return 1.2 + x / 1001; })), "");
        EXPECT_NE(work.question(), "");
    }
    {
        Asked work;
        begin(work);
        ASSERT_EQ(work.refused("change_height_map", {{"setup", text(work.setup())}, {"clear", json::Value{true}}}), "");
        ASSERT_EQ(work.load(work.measured([](double x, double) { return 1.2 + x / 1000; })), "");
        EXPECT_NE(work.question(), "");
    }
    // Only what is asked now can be confirmed: not a question about a height that has changed meanwhile.
    Asked work;
    ASSERT_EQ(work.load(work.measured([](double, double) { return 1.2; })), "");
    const auto old = work.question();
    ASSERT_EQ(work.load(work.measured([](double, double) { return -1.2; })), "");
    expect_in(work.confirm(old), "is not open any more");
    expect_in(work.confirm(""), "is not open any more");
    EXPECT_NE(work.question(), "");
}

// trace: R-CAM-037.C22
TEST(height_map, the_unit_that_was_entered_is_kept_with_a_height) {
    Asked work;
    ASSERT_EQ(work.load(work.measured([](double, double) { return -1.27; }, 0, true), 0, true), "");
    expect_in(work.question(), "-0.05 in is -1.27 mm");
    ASSERT_EQ(work.confirm(work.question()), "");
    expect_in(work.question(), "-1.27 mm, entered as -0.05 in");
    const auto kept = cam::height_map_of(*json::parse(json::write(cam::to_json(work.map()))));
    EXPECT_EQ(json::write(cam::to_json(kept)), json::write(cam::to_json(work.map())));
    for (const auto *damaged : {"[-0.05]", "7", "[1,2,3,4,5,6,7,8,9,10,11,12,13,14,\"-0.05\"]"}) { // else nobody is asked about the unit
        auto changed = cam::to_json(work.map());
        std::get<json::Object>(changed.content)["inches"] = *json::parse(damaged);
        const auto read = cam::height_map_of(changed);
        EXPECT_TRUE(read.on) << damaged;
        EXPECT_FALSE(read.complete()) << damaged;
    }
    // The same height typed in mm is another entry.
    ASSERT_EQ(work.type(1, -1.27), "");
    expect_in(work.question(), "14 of 15 heights were entered in inches");
    ASSERT_EQ(work.confirm(work.question()), "");
    expect_in(work.question(), "-1.27 mm, entered in mm");
    // A machine whose Z counts down shows a plus number for lower copper, and that was typed.
    Asked down;
    expect_in(MapMill::said(down.heights(), "zero"), "lower than the zero is a minus number");
    down.machine.axes[2].direction = -1;
    expect_in(MapMill::said(down.heights(), "zero"), "lower than the zero is a plus number");
    ASSERT_EQ(down.load(down.measured([](double, double) { return -1.27; }, 0, true), 0, true), "");
    expect_in(down.question(), "0.05 in is 1.27 mm");
    ASSERT_EQ(down.confirm(down.question()), "");
    expect_in(down.question(), "-1.27 mm, entered as 0.05 in");
}

// trace: R-CAM-037.TC-14, R-CAM-037.C28
TEST(height_map, a_height_for_the_points_of_another_grid_is_refused) {
    const auto grid = [](Asked &work, int columns, int rows) { return work.refused("change_height_map", {{"setup", text(work.setup())}, {"columns", num(columns)}, {"rows", num(rows)}}); };
    const auto points = [](const char *name, const json::Value &value) { return json::Value{json::Array{json::Value{json::Object{{"point", num(7)}, {name, value}}}}}; };
    Asked work;
    auto old = work.seen(work.heights(), 0);
    old.insert_or_assign("points", points("z", num(0.05)));
    const auto refused = [&](Asked &now, const json::Object &args) {
        const auto before = json::write(cam::to_json(now.map()));
        const auto said = now.refused("set_heights", args);
        EXPECT_EQ(json::write(cam::to_json(now.map())), before);
        return said;
    };
    // 5 x 3 became 3 x 5: as many points, each at another place.
    ASSERT_EQ(grid(work, 3, 5), "");
    expect_in(refused(work, old), "3 columns and 5 rows now");
    expect_in(refused(work, old), "point 7 is at another place");
    auto file = old;
    file.erase("points");
    file.insert_or_assign("text", text("1 1 0\n"));
    expect_in(work.refused("load_heights", file), "3 columns and 5 rows now");
    // Undone and done again it is not either; undone, it is meant for these points again.
    work.undo();
    work.redo();
    ASSERT_EQ(work.map().columns, 3);
    expect_in(refused(work, old), "3 columns and 5 rows now");
    work.undo();
    ASSERT_EQ(work.map().columns, 5);
    EXPECT_EQ(work.refused("set_heights", old), "");

    // A confirmation too.
    Asked asked;
    ASSERT_EQ(asked.load(asked.measured([](double, double) { return 1.2; })), "");
    auto confirm = asked.seen(asked.heights(), 0);
    confirm.insert_or_assign("points", json::Value{json::Array{}});
    confirm.insert_or_assign("confirm", text(asked.question()));
    ASSERT_EQ(grid(asked, 3, 5), "");
    ASSERT_EQ(asked.load(asked.measured([](double, double) { return 1.2; })), "");
    expect_in(refused(asked, confirm), "3 columns and 5 rows now");
    EXPECT_NE(asked.question(), "");
}

// trace: R-CAM-037.TC-10, R-CAM-037.C23
TEST(height_map, a_height_of_a_place_that_is_cut_away_before_is_not_posted) {
    Asked work;
    const auto ground = falling(work.heights());
    ASSERT_EQ(work.load(work.measured(ground)), "");
    ASSERT_EQ(reasons_of(work.posted()), "");
    // A hole in the middle of the board, where point 8 is, drilled before the isolation.
    auto layers = wide_board();
    layers.holes.push_back({.at = {50, 40}, .size = 1});
    Asked drilled(layers);
    ASSERT_EQ(drilled.load(drilled.measured(ground)), "");
    EXPECT_EQ(reasons_of(drilled.posted()), "") << "it is drilled after the isolation";
    drilled.good("move_operation", {{"operation", text(drilled.operation("Holes").id)}, {"to", num(0)}});
    ASSERT_TRUE(drilled.map().complete()) << "the order of the cuts takes no heights away";
    drilled.expect_no_file("Point 8 was measured on or next to a place that Holes");
    drilled.expect_no_file("put that cut after the isolation");
    EXPECT_EQ(MapMill::said(drilled.heights(), "problem"), "") << "its neighbours can still be typed";
    expect_in(MapMill::said(drilled.heights(), "cutAway"), "Point 8 was measured on or next to a place that Holes");
}

// trace: R-CAM-037.TC-8, R-CAM-037.C21
TEST(height_map, the_zero_of_the_job_stays_on_the_top_when_another_side_was_measured) {
    Layers layers{.width = 80, .height = 80, .top = Copper{trace({{15, 15}, {65, 15}, {65, 65}, {15, 65}, {15, 15}}, 1.5)}};
    layers.bottom = layers.top;
    layers.holes = {{.at = {40, 40}, .size = 1}};
    Asked work(layers);
    ASSERT_EQ(work.job().setups.size(), 2U);
    work.middle();
    work.good("move_operation", {{"operation", text(work.operation("Holes").id)}, {"to", num(2)}, {"setup", text(work.setup(0))}});
    ASSERT_EQ(work.turn(false), "");
    expect_in(reasons_of(work.posted()), "Put the zero at the bottom of the blank.");
    // That would make the heights of side A useless, also while its map is off.
    ASSERT_EQ(work.load(work.measured([](double, double) { return 0.05; })), "");
    for (const bool on : {false, true}) {
        if (on)
            ASSERT_EQ(work.turn(true), "");
        const auto reasons = reasons_of(work.posted());
        expect_in(reasons, "Choose another zero on the top, where nothing is cut, and measure the heights again.");
        EXPECT_EQ(reasons.find("Put the zero at the bottom"), std::string::npos);
    }
}
