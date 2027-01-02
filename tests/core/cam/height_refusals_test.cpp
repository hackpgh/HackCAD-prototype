#include "height_work.h"

#include "core/json.h"

#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace height_work;

namespace {

std::vector<std::string> lines_of(const std::string &text) {
    std::vector<std::string> result;
    std::istringstream stream(text);
    for (std::string line; std::getline(stream, line);)
        result.push_back(line);
    return result;
}
std::string joined(const std::vector<std::string> &lines) {
    std::string result;
    for (const auto &one : lines)
        result += one + "\n";
    return result;
}
/** A line with one of its three numbers changed. */
std::string with(const std::string &line, std::size_t place, const std::string &number) {
    std::istringstream words(line);
    std::vector<std::string> all;
    for (std::string word; words >> word;)
        all.push_back(word);
    all.at(place) = number;
    return all[0] + " " + all[1] + " " + all[2];
}
void expect_says(const std::string &text, const std::vector<std::string> &words) {
    EXPECT_NE(text, "");
    for (const auto &one : words)
        EXPECT_NE(text.find(one), std::string::npos) << text << "\nlacks: " << one;
}
bool tells(const cam::Posting &posting, const std::string &words) { return posting.files.empty() && has(posting, "height_map", words); }

/** A board that is measured and whose map is on. */
struct Measured : MapMill {
    Measured() {
        EXPECT_EQ(import(files(wide_board())), "");
        ground = falling(heights());
        EXPECT_EQ(load(measured(ground)), "");
        EXPECT_EQ(turn(true), "");
        EXPECT_EQ(reasons_of(posted()), "");
    }
    Ground ground;
};

} // namespace

// trace: R-CAM-037.TC-3, C6, C7
TEST(height_map, wrong_results_are_refused_with_the_point) {
    MapMill work;
    ASSERT_EQ(work.import(files(wide_board())), "");
    const auto good = lines_of(work.measured(falling(work.heights())));
    ASSERT_EQ(good.size(), 15U);
    const auto changed = [&](std::size_t line, std::size_t place, const std::string &number) {
        auto lines = good;
        lines[line] = with(lines[line], place, number);
        return joined(lines);
    };
    auto fourteen = good;
    fourteen.erase(fourteen.begin() + 8);
    expect_says(work.load(joined(fourteen)), {"Point 9", "14 of 15"});
    expect_says(work.load(changed(3, 2, "nan")), {"Point 4"});
    expect_says(work.load(changed(3, 2, "inf")), {"Point 4"});
    std::istringstream fifth(good[4]);
    double x = 0;
    fifth >> x;
    expect_says(work.load(changed(4, 0, std::to_string(x + 2))), {"Point 5", "2 mm"});
    expect_says(work.load(changed(6, 2, "-2.4")), {"Point 7 is 2.4 mm low. Measure it again."});
    expect_says(work.load(changed(6, 2, "1.6")), {"Point 7 is 1.6 mm high. Measure it again."});
    auto twice = good;
    twice.push_back(good[2]);
    expect_says(work.load(joined(twice)), {"Point 3", "twice"});
    expect_says(work.load("[PRB:-10.000,-20.000,-30.000:1]\n"), {"position of the machine"});
    expect_says(work.load(changed(0, 2, "0,1")), {"Line 1", "point for the decimals"});
    expect_says(work.load(""), {"missing"});
    // A file of a machine in inches read as mm is another grid.
    expect_says(work.load(work.measured(falling(work.heights()), 0, true)), {"another grid"});
    EXPECT_TRUE(work.map().heights.empty()) << "a refused file leaves nothing behind";
    // Exactly at the edge of what is taken.
    EXPECT_EQ(work.load(changed(6, 2, "-1.5")), "");
    expect_says(work.type(7, -2.4), {"Point 7 is 2.4 mm low. Measure it again."});
}

// trace: R-CAM-037.TC-3, C10
TEST(height_map, copper_beyond_the_grid_is_refused_and_never_guessed) {
    Measured work;
    // The passes go farther out than the ones that were measured.
    work.change(work.operation("Isolation").id, {{"passes", num(12)}});
    ASSERT_TRUE(work.map().complete());
    const auto posting = work.posted();
    EXPECT_TRUE(tells(posting, "beyond the grid")) << reasons_of(posting);
    expect_says(MapMill::said(work.heights(), "problem"), {"beyond the grid", "Clear"});
}

// trace: R-CAM-037.TC-4, C11, C12
TEST(height_map, no_file_while_points_are_missing_or_after_the_zero_moved) {
    MapMill work;
    ASSERT_EQ(work.import(files(wide_board())), "");
    ASSERT_EQ(work.turn(true), "");
    EXPECT_TRUE(tells(work.posted(), "0 of 15 points")) << reasons_of(work.posted());
    for (int point = 1; point <= 11; ++point)
        ASSERT_EQ(work.type(point, 0.01 * point), "");
    EXPECT_EQ(*work.heights().member("count")->as<double>(), 11);
    const auto posting = work.posted();
    EXPECT_TRUE(tells(posting, "11 of 15 points")) << reasons_of(posting);
    EXPECT_TRUE(tells(work.posted(true), "11 of 15 points")) << "no dry run of it either";
    for (int point = 12; point <= 15; ++point)
        ASSERT_EQ(work.type(point, 0.01 * point), "");
    EXPECT_EQ(reasons_of(work.posted()), "");

    work.good("change_job", {{"job", text(work.job().id)}, {"zero", zero("top", "center")}});
    EXPECT_TRUE(work.map().heights.empty());
    const auto moved = work.posted();
    EXPECT_TRUE(tells(moved, "zero")) << reasons_of(moved);
    const auto proof = work.last;
    ASSERT_EQ(work.turn(false), "");
    EXPECT_TRUE(work.posted(false, {}, &proof).files.empty());
    EXPECT_EQ(reasons_of(work.posted()), "");
}

// trace: R-CAM-037.C12
TEST(height_map, a_change_of_what_was_measured_drops_the_heights) {
    const std::vector<std::pair<std::string, std::function<void(Measured &)>>> changes{
        {"blank", [](Measured &work) { work.good("change_job", {{"job", text(work.job().id)}, {"blank", margin(7)}}); }},
        {"machine", [](Measured &work) { work.good("change_job", {{"job", text(work.job().id)}, {"machine", ref("other", "Other")}}); }},
        {"grid", [](Measured &work) { work.good("change_height_map", {{"setup", text(work.setup())}, {"columns", num(6)}}); }},
    };
    for (const auto &[name, change] : changes) {
        SCOPED_TRACE(name);
        Measured work;
        change(work);
        EXPECT_TRUE(work.map().heights.empty());
        EXPECT_TRUE(work.map().on) << "it stays on, so nobody cuts flat by mistake";
        EXPECT_NE(work.map().dropped, "");
        EXPECT_TRUE(work.posted().files.empty());
    }
}

// trace: R-CAM-037.C12
TEST(height_map, another_scale_or_direction_of_the_machine_makes_the_heights_old) {
    for (const int what : {0, 1, 2}) {
        Measured work;
        if (what == 0)
            work.machine.axes[2].scale = 1.03;
        else if (what == 1)
            work.machine.axes[0].direction = -1;
        else
            work.machine.units = "in";
        const auto posting = work.posted();
        EXPECT_TRUE(tells(posting, "after the heights were measured")) << reasons_of(posting);
        expect_says(MapMill::said(work.heights(), "problem"), {"after the heights were measured"});
        expect_says(work.type(3, 0.1), {"Clear"});
    }
}

// trace: R-CAM-037.C12, R-CAM-037.C14
TEST(height_map, heights_count_from_a_zero_on_the_copper_only) {
    MapMill work;
    ASSERT_EQ(work.import(files(wide_board())), "");
    work.good("change_job", {{"job", text(work.job().id)}, {"zero", zero("bottom", "front_left")}});
    expect_says(MapMill::said(work.heights(), "problem"), {"top of the blank"});
    ASSERT_EQ(work.turn(true), "");
    EXPECT_TRUE(tells(work.posted(), "top of the blank")) << reasons_of(work.posted());
}

// trace: R-CAM-037.C12, R-CAM-036, R-CAM-037.C13
TEST(height_map, each_side_of_a_board_is_measured_by_itself) {
    MapMill work;
    auto layers = wide_board();
    layers.bottom = Copper{trace({{15, 15}, {70, 15}, {70, 60}}, 1.5)};
    ASSERT_EQ(work.import(files(layers)), "");
    ASSERT_EQ(work.job().setups.size(), 2U);
    ASSERT_NE(work.job().setups[0].flip, work.job().setups[1].flip);
    const auto lines = work.measured([](double x, double y) { return 0.002 * x + 0.001 * y; }, 0);
    ASSERT_EQ(work.load(lines, 0), "");
    EXPECT_TRUE(work.map(1).heights.empty()) << "one side says nothing about the other";
    ASSERT_EQ(work.turn(true, 1), "");
    const auto posting = work.posted();
    EXPECT_TRUE(tells(posting, "0 of 15")) << reasons_of(posting);
    EXPECT_NE(work.load(lines, 1), "") << "the file of side A is not taken for side B";

    // Measured too, both are followed, each in its own coordinates.
    const Ground other = [](double x, double y) { return 0.1 - 0.001 * x + 0.002 * y; };
    ASSERT_EQ(work.load(work.measured(other, 1), 1), "");
    ASSERT_EQ(work.turn(true, 0), "");
    EXPECT_EQ(expect_same_moves(work.posted(), work.planned(), work.machine, false).files > 1, true);
}

// trace: R-CAM-037.C12, R-CAM-036, R-CAM-037.C13
TEST(height_map, the_file_of_one_side_is_refused_on_the_other_when_their_grids_are_the_same) {
    MapMill work;
    auto layers = wide_board();
    layers.top = Copper{trace({{15, 15}, {85, 15}, {85, 65}, {15, 65}, {15, 15}}, 1.5)};
    layers.bottom = layers.top;
    layers.holes = {};
    ASSERT_EQ(work.import(files(layers)), "");
    ASSERT_EQ(work.job().setups.size(), 2U);
    const auto lines = work.measured([](double x, double y) { return 0.002 * x + 0.001 * y; }, 0);
    ASSERT_EQ(work.load(lines, 0), "");
    expect_says(work.load(lines, 1), {work.job().setups[0].name, "measured by itself"});
}

// trace: R-CAM-037.C12
TEST(height_map, heights_are_kept_in_the_project_and_a_damaged_file_gives_none) {
    Measured work;
    const auto &map = work.map();
    const auto kept = cam::height_map_of(*json::parse(json::write(cam::to_json(map))));
    EXPECT_EQ(json::write(cam::to_json(kept)), json::write(cam::to_json(map)));
    EXPECT_TRUE(kept.complete());
    for (const auto &[from, to] : {std::pair{"\"heights\":[", "\"heights\":[0,"}, {"\"columns\":5", "\"columns\":4"}, {"\"area\":[", "\"area\":[1,"}, {"\"measuredFor\":", "\"measured\":"}, {"\"heights\":[", "\"heights\":[7,"}}) {
        auto text = json::write(cam::to_json(map));
        const auto at = text.find(from);
        ASSERT_NE(at, std::string::npos) << from;
        text.replace(at, std::string(from).size(), to);
        const auto damaged = cam::height_map_of(*json::parse(text));
        EXPECT_FALSE(damaged.complete()) << to;
        EXPECT_TRUE(damaged.on) << "it still holds the G-code back";
    }
}
