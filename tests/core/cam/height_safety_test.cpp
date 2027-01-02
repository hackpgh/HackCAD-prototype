// What keeps a cut that follows measured heights safe: one spot for Z, heights that stand out, and places that are cut away already.
#include "height_work.h"

#include "core/json.h"
#include "core/session.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <variant>
#include <vector>

using namespace height_work;

namespace {

const std::string SPOT = "top, front-left corner, at X0 Y0";

/** All comments of a file in one line, for a long one is broken into several. */
std::string comments_of(const std::string &text) {
    std::string result;
    std::istringstream lines(text);
    for (std::string line; std::getline(lines, line);) {
        const auto open = line.find('('), close = line.rfind(')');
        if (open != std::string::npos && close != std::string::npos && close > open)
            result += line.substr(open + 1, close - open - 1) + " ";
        else if (const auto begin = line.find(';'); begin != std::string::npos)
            result += line.substr(begin + 1) + " ";
    }
    result.erase(std::unique(result.begin(), result.end(), [](char a, char b) { return a == ' ' && b == ' '; }), result.end());
    return result;
}
std::string words_of(const std::vector<std::string> &all) {
    std::string result;
    for (const auto &one : all)
        result += one + "\n";
    return result;
}
void expect_in(const std::string &text, const std::string &part) { EXPECT_NE(text.find(part), std::string::npos) << "lacks: " << part << "\nin: " << text.substr(0, 4000); }

std::vector<cam::OddHeight> doubts_of(const cam::HeightMap &map) { return cam::doubts_in(map.heights, map.columns, map.rows); }

/** A ring of copper on both sides of a small board, with a hole in the middle that the grid has a point on. */
Layers ring() {
    Layers layers{.width = 80, .height = 80};
    layers.top = Copper{trace({{15, 15}, {65, 15}, {65, 65}, {15, 65}, {15, 15}}, 1.5)};
    layers.bottom = layers.top;
    layers.holes = {{.at = {40, 40}, .size = 1}};
    return layers;
}

} // namespace

// trace: R-CAM-037.TC-8, R-CAM-037.C21, R-CAM-037.C26, R-CAM-036
TEST(height_map, z_is_set_at_one_named_spot_also_after_a_bit_change) {
    for (const auto *mode : {"setup", "bit"}) {
        for (const bool dry_run : {false, true}) {
            SCOPED_TRACE(std::string(mode) + (dry_run ? " dry run" : ""));
            MapMill work;
            work.machine.file_mode = mode;
            ASSERT_EQ(work.import(files(ring())), "");
            ASSERT_EQ(work.job().setups.size(), 2U);
            const auto flat = work.posted(dry_run);
            ASSERT_EQ(reasons_of(flat), "");
            for (const auto &file : flat.files)
                EXPECT_EQ(file.text.find("eight"), std::string::npos) << "a file without a map says nothing of heights";

            // Side A drills the pin holes and the holes first, so the bit is changed before the isolation.
            ASSERT_NE(work.planned().setups[0].operations.front().type, cam::ISOLATE);
            ASSERT_EQ(work.load(work.measured([](double x, double y) { return 0.002 * x - 0.001 * y; })), "");
            ASSERT_EQ(work.turn(true), "");
            const auto posting = work.posted(dry_run);
            const auto read = expect_same_moves(posting, work.planned(), work.machine, dry_run); // and read back
            EXPECT_GT(read.cuts, 100);
            const auto notes = words_of(posting.notes);
            expect_in(notes, SPOT);
            expect_in(notes, "after every bit change");
            expect_in(notes, "Lowest height ");
            expect_in(notes, "do not take another one");
            bool followed = false;
            for (const auto &file : posting.files) {
                const auto said = comments_of(file.text);
                const bool other_side = said.find("setup " + work.job().setups[1].name) != std::string::npos && said.find("setup " + work.job().setups[0].name) == std::string::npos;
                if (followed || other_side)
                    continue;
                expect_in(said, SPOT);
                expect_in(said, "after every bit change");
                followed = said.find("follows the heights") != std::string::npos;
                if (followed)
                    expect_in(said, "Lowest height ");
            }
            EXPECT_TRUE(followed);
            // At the change itself, before the machine stops for it.
            if (std::string(mode) == "setup") {
                const auto &text = posting.files.front().text;
                const auto again = text.find("set Z again only at the spot");
                ASSERT_NE(again, std::string::npos) << text.substr(0, 4000);
                const auto stop = text.find("M0", again);
                ASSERT_NE(stop, std::string::npos);
                std::istringstream between(text.substr(text.find('\n', again) + 1, text.rfind('\n', stop) - text.find('\n', again)));
                for (std::string line; std::getline(between, line);)
                    EXPECT_TRUE(line.find_first_of("XYIJ") == std::string::npos || line.front() == '(' || line.front() == ';') << "it only rises between the words and the stop: " << line;
            }
        }
    }
}

// trace: R-CAM-037.TC-8, R-CAM-037.C21
TEST(height_map, a_file_without_a_map_does_not_change_when_another_side_has_one) {
    MapMill work;
    work.machine.file_mode = "bit";
    ASSERT_EQ(work.import(files(ring())), "");
    const auto flat = work.posted();
    ASSERT_EQ(work.load(work.measured([](double, double) { return 0.05; }, 1), 1), "");
    ASSERT_EQ(work.turn(true, 1), "");
    const auto posting = work.posted();
    ASSERT_EQ(reasons_of(posting), "");
    ASSERT_EQ(posting.files.size(), flat.files.size());
    int same = 0, other = 0;
    for (std::size_t i = 0; i < flat.files.size(); ++i) {
        const bool is_same = posting.files[i].text == flat.files[i].text;
        (is_same ? same : other) += 1;
        EXPECT_EQ(is_same, comments_of(posting.files[i].text).find("The heights of setup") == std::string::npos) << posting.files[i].name;
    }
    EXPECT_GT(same, 0);
    EXPECT_GT(other, 0);
}

// trace: R-CAM-037.C21
TEST(height_map, a_sensor_for_the_bits_sets_z_again_by_itself) {
    MapMill work;
    work.machine = started();
    ASSERT_EQ(work.import(files(ring())), "");
    ASSERT_EQ(work.load(work.measured([](double, double) { return 0.05; })), "");
    ASSERT_EQ(work.turn(true), "");
    const auto posting = work.posted();
    expect_same_moves(posting, work.planned(), work.machine, false);
    ASSERT_FALSE(posting.files.empty());
    const auto said = comments_of(posting.files.front().text);
    expect_in(said, SPOT);
    EXPECT_EQ(said.find("after every bit change"), std::string::npos);
    EXPECT_EQ(said.find("set Z again only"), std::string::npos);
}

// trace: R-CAM-037.TC-8, R-CAM-037.C21
TEST(height_map, a_zero_that_cannot_be_touched_is_refused) {
    MapMill work;
    ASSERT_EQ(work.import(files(wide_board())), "");
    ASSERT_EQ(work.load(work.measured(falling(work.heights()))), "");
    ASSERT_EQ(work.turn(true), "");
    ASSERT_EQ(reasons_of(work.posted()), "");
    // A hole of an earlier operation is where Z is set, in the middle of the board.
    auto layers = wide_board();
    layers.holes.push_back({.at = {50, 40}, .size = 1});
    MapMill middle;
    ASSERT_EQ(middle.import(files(layers)), "");
    middle.good("change_job", {{"job", text(middle.job().id)}, {"zero", zero("top", "center")}});
    middle.good("move_operation", {{"operation", text(middle.operation("Isolation").id)}, {"to", num(1)}});
    ASSERT_EQ(middle.job().setups[0].operations[0].type, "drill");
    expect_in(MapMill::said(middle.heights(), "problem"), "cuts the blank away there before. Choose another zero on the top");
    ASSERT_EQ(middle.load(middle.measured([](double, double) { return 0.05; })), "");
    ASSERT_EQ(middle.turn(true), "");
    const auto posting = middle.posted();
    EXPECT_TRUE(posting.files.empty());
    expect_in(reasons_of(posting), "Choose another zero on the top, where nothing is cut, and measure the heights again.");

    // And something that stands there.
    auto program = work.planned();
    EXPECT_EQ(cam::spot_fault(program, 0, 1.6), "");
    program.setups[0].obstacles.push_back({.box = {{-10, -10, -5}, {1, 1, 12}}, .name = "Clamp 7", .keep = 2});
    expect_in(cam::spot_fault(program, 0, 1.6), "because Clamp 7 is there. Move it, or choose another zero");
    program.setups[0].obstacles.back().box = {{-10, -10, -5}, {-2, 1, 12}};
    EXPECT_EQ(cam::spot_fault(program, 0, 1.6), "");
}

// trace: R-CAM-037.TC-9, R-CAM-037.C22
TEST(height_map, a_height_that_stands_out_has_to_be_confirmed) {
    MapMill work;
    ASSERT_EQ(work.import(files(wide_board())), "");
    const auto ground = falling(work.heights());
    ASSERT_EQ(work.load(work.measured(ground)), "");
    ASSERT_EQ(work.turn(true), "");
    ASSERT_EQ(reasons_of(work.posted()), "");
    EXPECT_FALSE(work.heights().member("doubt"));

    // Minus 0.05 was meant in mm, and inches were chosen.
    ASSERT_EQ(work.type(8, -0.05, 0, true), "");
    EXPECT_NEAR(*work.map().heights[7], -1.27, 1e-9);
    expect_in(work.question(), "1 of 15 heights was entered in inches, but the machine works in mm. Point 8, for example: -0.05 in is -1.27 mm.");
    EXPECT_TRUE(work.posted().files.empty());
    ASSERT_EQ(work.confirm(), "");
    const auto view = work.heights();
    ASSERT_TRUE(view.member("doubt"));
    EXPECT_EQ(*view.member("doubt")->member("point")->as<double>(), 8);
    expect_in(*view.member("doubt")->member("text")->as<std::string>(), "Point 8 is 1.27 mm lower than the points around it suggest. It is -1.27 mm, entered as -0.05 in. Measure it again, or confirm it if it is right.");
    EXPECT_TRUE(list(view, "points")[7].member("doubtful"));
    EXPECT_FALSE(list(view, "points")[6].member("doubtful")) << "its neighbours are right";
    for (const bool dry_run : {false, true}) {
        const auto posting = work.posted(dry_run);
        EXPECT_TRUE(posting.files.empty());
        EXPECT_TRUE(has(posting, "height_map", "Point 8 is 1.27 mm lower")) << reasons_of(posting);
    }

    expect_in(work.confirm("Point 3 is right"), "is not open any more");
    EXPECT_EQ(work.confirm(), "");
    EXPECT_FALSE(work.heights().member("doubt"));
    EXPECT_EQ(reasons_of(work.posted()), "");
    EXPECT_TRUE(work.map().confirmed == std::vector<std::size_t>{7});
    // It stays confirmed in the file of the project.
    EXPECT_TRUE(cam::open_questions(cam::height_map_of(*json::parse(json::write(cam::to_json(work.map()))))).empty());
    // Another height beside it, and it has to be looked at again; as well after a new file.
    ASSERT_EQ(work.type(7, 0.05), "");
    EXPECT_TRUE(work.heights().member("doubt"));
    EXPECT_TRUE(work.posted().files.empty());
    ASSERT_EQ(work.type(8, 0), "");
    EXPECT_EQ(reasons_of(work.posted()), "");
}

// trace: R-CAM-037.TC-9, R-CAM-037.C22
TEST(height_map, a_loaded_height_that_stands_out_has_to_be_confirmed_wherever_it_is) {
    for (std::size_t wrong = 0; wrong < 15; ++wrong) {
        SCOPED_TRACE(wrong + 1);
        for (const double by : {0.35, -0.5, 1.2}) {
            MapMill work;
            if (wrong % 4 != 0 && by != 0.35)
                continue;
            ASSERT_EQ(work.import(files(wide_board())), "");
            const auto ground = falling(work.heights());
            std::size_t i = 0;
            ASSERT_EQ(work.load(work.measured([&](double x, double y) { return ground(x, y) + (i++ == wrong ? by : 0); })), "");
            const auto open = doubts_of(work.map());
            ASSERT_EQ(open.size(), 1U);
            EXPECT_EQ(open.front().point, wrong);
            EXPECT_NEAR(open.front().by, by, 0.01);
        }
    }
    // A warped board that rises evenly to a corner does not ask for anything.
    MapMill work;
    ASSERT_EQ(work.import(files(wide_board())), "");
    ASSERT_EQ(work.load(work.measured([](double x, double y) { return 0.00012 * x * y; })), "");
    EXPECT_TRUE(doubts_of(work.map()).empty());
}

// trace: R-CAM-037.TC-9, R-CAM-037.C26
TEST(height_map, the_lowest_and_the_highest_height_are_said_in_mm_too) {
    for (const bool inches : {false, true}) {
        SCOPED_TRACE(inches);
        MapMill work(inches ? "in_decimals" : "mm");
        work.machine.units = inches ? "in" : "mm";
        ASSERT_EQ(work.import(files(wide_board())), "");
        ASSERT_EQ(work.load(work.measured(falling(work.heights()), 0, inches), 0, inches), "");
        ASSERT_EQ(work.turn(true), "");
        const auto posting = work.posted();
        ASSERT_EQ(reasons_of(posting), "");
        for (const auto &said : {words_of(posting.notes), comments_of(posting.files.front().text)}) {
            expect_in(said, "Lowest height -0.2 mm");
            expect_in(said, "highest 0.2 mm");
            EXPECT_EQ(said.find("0.2 mm or ") != std::string::npos, inches) << said.substr(0, 3000);
        }
    }
}

// trace: R-CAM-037.TC-10, R-CAM-037.C23
TEST(height_map, a_point_that_is_cut_away_before_is_marked_and_never_probed) {
    MapMill work;
    work.machine = probing();
    ASSERT_EQ(work.import(files(ring())), "");
    ASSERT_EQ(work.job().setups.size(), 2U);
    for (std::size_t i = 0; i < 2; ++i)
        params_fixtures::run(work, command("change_job", {{"job", text(work.job().id)}, {"setup", text(work.setup(i))}, {"workholding", {json::Object{{"kind", text("tape")}}}}}));
    const auto hindered = [&](std::size_t place) {
        std::vector<std::size_t> result;
        const auto view = work.heights(place);
        std::size_t i = 0;
        for (const auto &point : list(view, "points")) {
            ++i;
            if (point.member("hindered"))
                result.push_back(i);
        }
        return result;
    };
    const auto has_file = [&](std::size_t place) { return work.heights(place).member("file") != nullptr; };
    const auto holes = work.operation("Holes").id;
    // Drilled after the isolation of side B, and the pin holes lie outside of the board: everything is free.
    EXPECT_TRUE(hindered(0).empty());
    EXPECT_TRUE(hindered(1).empty());
    EXPECT_TRUE(has_file(1));
    // Before the isolation of the same side, the copper of the middle point is gone.
    work.good("move_operation", {{"operation", text(holes)}, {"to", num(0)}});
    EXPECT_TRUE(hindered(0).empty()) << "the other side is measured before";
    EXPECT_EQ(hindered(1), std::vector<std::size_t>{8});
    EXPECT_FALSE(has_file(1));
    expect_in(MapMill::said(work.heights(1), "noFile"), "Point 8 is on or next to a place that Holes");
    expect_in(MapMill::said(work.heights(1), "noFile"), "cuts away before");
    // By hand the other points can be measured all the same.
    EXPECT_EQ(MapMill::said(work.heights(1), "problem"), "");
    // Through the board in setup A: free there after its isolation, and gone on side B, with X mirrored.
    work.good("move_operation", {{"operation", text(holes)}, {"to", num(2)}, {"setup", text(work.setup(0))}});
    EXPECT_TRUE(hindered(0).empty());
    EXPECT_TRUE(has_file(0));
    EXPECT_EQ(hindered(1), std::vector<std::size_t>{8});
    EXPECT_FALSE(has_file(1));
    work.good("move_operation", {{"operation", text(holes)}, {"to", num(1)}});
    EXPECT_EQ(hindered(0), std::vector<std::size_t>{8});
    EXPECT_FALSE(has_file(0));
    // Switched off, nothing is cut there.
    work.good("change_operation", {{"operation", text(holes)}, {"on", json::Value{false}}});
    EXPECT_TRUE(hindered(0).empty());
    EXPECT_TRUE(hindered(1).empty());
}

// trace: R-CAM-037.TC-3, R-CAM-037.C6
TEST(height_map, a_heading_with_another_order_is_refused) {
    MapMill work;
    ASSERT_EQ(work.import(files(ring())), "");
    double height = 0.05;
    for (const auto *heading : {"X Y Z\n", "x,y,z\n", "(X Y Z)\n", "# X Y Z\n", "; points of the board\n", "X;Y;Z\n", "Xpos Ypos Zpos\n", "# posX, posY, posZ\n", "x_mm y_mm z_mm\n", "X(mm) Y(mm) Z(mm)\n", "# probed with a tool of 1 mm\n"}) {
        height += 0.01; // the same heights again would change nothing
        EXPECT_EQ(work.load(heading + work.measured([&](double, double) { return height; })), "") << heading;
    }
    for (const auto *heading : {"Y X Z\n", "y,x,z\n", "(Y X Z)\n", "# Y X Z\n", "Z X Y\n", "; columns: Y, X, Z\n", "X Y\n", "Ypos Xpos Zpos\n", "# Ypos Xpos Zpos\n", "YPos,XPos,ZPos\n", "pos_y pos_x pos_z\n", "y_mm;x_mm;z_mm\n", "Point Ypos Xpos Zpos\n"}) {
        const auto said = work.load(heading + work.measured([](double, double) { return 0.3; }));
        expect_in(said, "Line 1 names the columns ");
        expect_in(said, "Only X Y Z can be read, in this order");
    }
}

// trace: R-CAM-037.C7
TEST(height_map, numbers_that_cannot_be_are_refused_in_plain_words) {
    MapMill work;
    ASSERT_EQ(work.import(files(wide_board())), "");
    expect_in(work.type(4, 1.5000001), "Point 4 is more than 1.5 mm high. Measure it again.");
    expect_in(work.type(4, 1e308), "Point 4 is more than 1000 mm high. Measure it again.");
    expect_in(work.type(4, -1e308), "Point 4 is more than 1000 mm low. Measure it again.");
    for (const auto *place : {"1e308", "-1e308"}) {
        const auto said = work.load(std::string(place) + " 0 0\n");
        expect_in(said, "more than 1000 mm beside it");
    }
    EXPECT_TRUE(work.map().heights.empty());
}

// trace: R-CAM-037.TC-4, R-CAM-037.C27
TEST(height_map, the_side_and_the_spot_are_named_where_heights_are_taken) {
    MapMill work;
    ASSERT_EQ(work.import(files(ring())), "");
    const auto first = MapMill::said(work.heights(0), "side"), second = MapMill::said(work.heights(1), "side");
    expect_in(first, work.job().setups[0].name);
    expect_in(first, "the side that is up when the job begins");
    expect_in(second, work.job().setups[1].name);
    expect_in(second, "turned over around ");
    for (std::size_t i = 0; i < 2; ++i) {
        expect_in(MapMill::said(work.heights(i), "zero"), SPOT);
        expect_in(MapMill::said(work.heights(i), "zero"), "The heights of setup " + work.job().setups[i].name);
    }
}

// trace: R-CAM-037.TC-11, R-CAM-037.C24
TEST(height_map, a_map_that_cannot_be_read_stays_on_also_when_a_project_is_opened) {
    MapMill work;
    ASSERT_EQ(work.import(files(wide_board())), "");
    ASSERT_EQ(work.load(work.measured(falling(work.heights()))), "");
    ASSERT_EQ(work.turn(true), "");
    const auto folder = std::filesystem::temp_directory_path() / "hackcad-height-safety";
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    const auto file = (folder / "board.hackcad").string();
    const auto fault = work.save(file);
    ASSERT_FALSE(fault) << fault->reason;
    std::string saved;
    {
        std::ifstream in(file, std::ios::binary);
        saved.assign(std::istreambuf_iterator<char>(in), {});
    }
    const auto begin = saved.find("\"heightMap\"");
    ASSERT_NE(begin, std::string::npos);
    const auto colon = saved.find(':', begin);
    const bool spaced = saved[colon + 1] == ' ';
    const auto key = [&](const std::string &name, const std::string &value) { return "\"" + name + "\":" + (spaced ? " " : "") + value; };
    const auto opened = [&](const std::string &from, const std::string &to) {
        auto changed = saved;
        const auto at = changed.find(from, begin);
        EXPECT_NE(at, std::string::npos) << from;
        if (at != std::string::npos)
            changed.replace(at, from.size(), to);
        std::ofstream(file, std::ios::binary) << changed;
        return core::Session::open(file, {}, {});
    };
    const auto map_in = [&](const auto &session) { return session->document().snapshot()->jobs.at(0)->setups.at(0).height_map; };
    {
        const auto as_it_was = opened("\"heightMap\"", "\"heightMap\"");
        const auto *session = std::get_if<std::unique_ptr<core::Session>>(&as_it_was);
        ASSERT_TRUE(session);
        EXPECT_TRUE(map_in(*session).complete());
    }
    for (const auto &[from, to] : std::vector<std::pair<std::string, std::string>>{
             {key("on", "true"), key("on", "\"true\"")},
             {key("on", "true"), key("on", "1")},
             {key("on", "true"), key("On", "true")},
             {"\"measuredFor\"", "\"measuredfor\""},
             {"\"columns\"", "\"colums\""},
             {"\"heights\"", "\"height\""},
             {"\"heightMap\"", "\"heightmap\""},
             {"\"heightMap\"", "\"height_map\""},
             {"\"heightMap\"", "\"hightMap\""},
         }) {
        SCOPED_TRACE(from + " -> " + to);
        const auto result = opened(from, to);
        const auto *session = std::get_if<std::unique_ptr<core::Session>>(&result);
        if (!session)
            continue; // a project that does not open posts nothing either
        const auto map = map_in(*session);
        EXPECT_TRUE(map.on) << "never flat in silence";
        EXPECT_FALSE(map.complete());
        expect_in(map.dropped, "could not be read");
    }
    std::filesystem::remove_all(folder);
    for (const auto *damaged : {"7", "\"on\"", "[]", "null", "{}", R"({"on":null})"}) {
        const auto map = cam::height_map_of(*json::parse(damaged));
        EXPECT_TRUE(map.on) << damaged;
        EXPECT_FALSE(map.complete()) << damaged;
    }
}

// trace: R-CAM-037.TC-12, R-CAM-037.C25, R-CAM-035.C10
TEST(height_map, a_levelled_cut_goes_a_little_deeper_than_the_copper_is_thick) {
    MapMill work;
    ASSERT_EQ(work.import(files(wide_board())), "");
    const auto isolation = work.operation("Isolation").id;
    ASSERT_EQ(work.load(work.measured(falling(work.heights()))), "");
    const auto found = [&] { return cam::program_of(*work.document().snapshot(), work.job(), &work.machine, work.store).problem; };
    const double copper = 0.035;
    work.change(isolation, {{"depth", num(copper)}});
    EXPECT_EQ(reasons_of(work.posted()), "") << "a flat cut may go as deep as the copper is thick";
    ASSERT_EQ(work.turn(true), "");
    const auto said = found() + reasons_of(work.posted());
    expect_in(said, "0.045 mm deep");
    expect_in(said, "no copper is left");
    EXPECT_TRUE(work.posted().files.empty());
    EXPECT_NE(work.refused("change_operation", {{"operation", text(isolation)}, {"settings", {json::Object{{"depth", num(copper + 0.005)}}}}}), "");
    work.change(isolation, {{"depth", num(copper + 0.01)}});
    EXPECT_EQ(reasons_of(work.posted()), "");
}
