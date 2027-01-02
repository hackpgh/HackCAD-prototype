#include "core/cam/probe_file.h"

#include "height_work.h"

#include <cmath>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace height_work;

namespace {

/** What a controller does with a probing file over a board: read here on its own, line by line. */
struct Probed {
    std::vector<interpreter::Place> touched; ///< In mm of the setup.
    double lowest = 1e9, lowest_sideways = 1e9, fastest = 0;
    bool spindle = false, cuts = false, changes_zero = false, alarm = false;
};
Probed probe(const std::string &text, const cam::Machine &machine, const Ground &ground) {
    Probed result;
    std::istringstream lines(text);
    double unit = 0, x = 0, y = 0, z = 1e9;
    for (std::string line; std::getline(lines, line);) {
        line = line.substr(0, std::min(line.find('('), line.find(';')));
        std::istringstream words(line);
        std::map<char, double> has;
        std::string motion;
        for (std::string word; words >> word;) {
            const double value = std::strtod(word.c_str() + 1, nullptr);
            if (word == "G20" || word == "G21")
                unit = word == "G20" ? 25.4 : 1;
            else if (word == "M3" || word == "M4" || word[0] == 'S')
                result.spindle = true;
            else if (word == "G1" || word == "G2" || word == "G3")
                result.cuts = true;
            else if (word == "G10" || word.starts_with("G92") || word.starts_with("G43"))
                result.changes_zero = true;
            else if (word == "G0" || word == "G38.2")
                motion = word;
            else if (word[0] != 'G' && word[0] != 'M')
                has[word[0]] = value;
        }
        if (motion.empty())
            continue;
        const auto real = [&](char letter, std::size_t axis, double old) { return has.contains(letter) ? has[letter] * unit / (machine.axes[axis].direction * machine.axes[axis].scale) : old; };
        const double to_x = real('X', 0, x), to_y = real('Y', 1, y), to_z = real('Z', 2, z);
        if (std::hypot(to_x - x, to_y - y) > 1e-9)
            result.lowest_sideways = std::min({result.lowest_sideways, z, to_z});
        x = to_x;
        y = to_y;
        result.lowest = std::min(result.lowest, to_z);
        if (motion == "G38.2") {
            result.fastest = std::max(result.fastest, has['F'] * unit);
            if (ground(x, y) < to_z) { // nothing touched on the way: the controller stops with an alarm
                result.alarm = true;
                return result;
            }
            z = ground(x, y);
            result.touched.push_back({x, y, z});
        } else {
            z = to_z;
        }
    }
    return result;
}

std::string file_of(const json::Value &view) {
    const auto *file = view.member("file");
    return file ? word(*file, "text") : "";
}

} // namespace

// trace: R-CAM-037.TC-2, C2, C3, C4, C5, R-CAM-037.C17
TEST(height_map, only_a_machine_with_a_probe_and_its_block_gets_a_file) {
    for (const bool inches : {false, true}) {
        SCOPED_TRACE(inches);
        MapMill work;
        work.machine = probing();
        work.machine.units = inches ? "in" : "mm";
        ASSERT_EQ(work.import(files(wide_board())), "");
        // Nobody said yet what holds the blank, and the probe could hit it.
        EXPECT_NE(MapMill::said(work.heights(), "noFile"), "");
        EXPECT_EQ(file_of(work.heights()), "");
        work.tape();
        const auto view = work.heights();
        EXPECT_EQ(MapMill::said(view, "method"), "probe");
        EXPECT_EQ(MapMill::said(view, "noFile"), "");
        const auto text = file_of(view);
        ASSERT_NE(text, "");
        const auto ground = falling(view);
        const auto run = probe(text, work.machine, ground);
        ASSERT_EQ(run.touched.size(), 15U);
        EXPECT_FALSE(run.spindle);
        EXPECT_FALSE(run.cuts);
        EXPECT_FALSE(run.changes_zero) << "the cut begins from the same zero";
        EXPECT_GE(run.lowest, -3 - 0.001);
        EXPECT_LE(run.fastest, 50 + 1e-3);
        const auto planned = work.planned();
        double over = 0;
        for (const auto &one : planned.setups[0].obstacles)
            over = std::max(over, one.box.high.z);
        EXPECT_GE(run.lowest_sideways, over + 10 - 0.003);
        // What the machine writes down is taken as it is.
        for (std::size_t i = 0; i < 15; ++i) {
            EXPECT_NEAR(run.touched[i].x, *list(view, "points")[i].member("x")->as<double>(), 0.003);
            EXPECT_NEAR(run.touched[i].y, *list(view, "points")[i].member("y")->as<double>(), 0.003);
        }
    }
    MapMill work;
    ASSERT_EQ(work.import(files(wide_board())), "");
    for (const bool has_probe : {true, false}) {
        work.machine = has_probe ? probing() : known_machine();
        work.machine.dialect.blocks.erase("probe");
        const auto view = work.heights();
        EXPECT_EQ(MapMill::said(view, "method"), "hand");
        EXPECT_NE(MapMill::said(view, "byHand"), "");
        EXPECT_EQ(file_of(view), "");
        EXPECT_EQ(list(view, "points").size(), 15U);
    }
}

// trace: R-CAM-037.C5, R-CAM-037.C16
TEST(height_map, a_probe_that_touches_nothing_stops_the_program) {
    MapMill work;
    work.machine = probing();
    ASSERT_EQ(work.import(files(wide_board())), "");
    work.tape();
    const auto run = probe(file_of(work.heights()), work.machine, [](double, double) { return -5; });
    EXPECT_TRUE(run.alarm);
    EXPECT_TRUE(run.touched.empty());
    // A block that goes on without an alarm, goes deeper, or does more is not used.
    for (const auto *block : {"G38.3 Z{probe_depth} F{probe_feed}", "G38.2 Z-10 F50", "G38.2 Z{probe_depth} F500", "G38.2 Z{probe_depth} F{probe_feed}\nG10 L20 P1 Z0", "G38.2 Z{probe_depth} F{probe_feed}\nG92 Z0", "M3 S1000\nG38.2 Z{probe_depth} F{probe_feed}", "G91\nG38.2 Z{probe_depth} F{probe_feed}", "G38.2 Z{probe_depth} F{probe_feed}\nG1 Z-1 F50", "G38.2 Z{probe_depth} F{probe_feed}\nG38.2 Z{probe_depth} F{probe_feed}", "G4 P1"}) {
        SCOPED_TRACE(block);
        work.machine.dialect.blocks["probe"] = block;
        const auto view = work.heights();
        EXPECT_EQ(MapMill::said(view, "method"), "hand");
        EXPECT_EQ(file_of(view), "");
    }
}

// trace: R-CAM-037.C2, R-CAM-037.C18
TEST(height_map, a_machine_that_is_not_set_up_gets_no_probing_file) {
    MapMill work;
    ASSERT_EQ(work.import(files(wide_board())), "");
    work.machine = probing();
    work.machine.units.clear();
    EXPECT_EQ(file_of(work.heights()), "");
    work.machine = probing();
    work.machine.feed_z.reset();
    EXPECT_EQ(file_of(work.heights()), "");
}

// trace: R-CAM-037.C2, R-CAM-037.C4, R-CAM-037.C5, R-CAM-037.C18
TEST(height_map, a_damaged_probing_file_is_found) {
    const auto machine = probing();
    const cam::Probing wanted{.machine = machine, .points = {{10, 10}, {20, 10}, {10, 20}, {20, 20}}, .safe = 10, .stem = "board", .heading = {"Test"}};
    const auto made = cam::probe_file(wanted);
    ASSERT_TRUE(std::holds_alternative<cam::NamedText>(made)) << std::get<std::string>(made);
    const auto text = std::get<cam::NamedText>(made).text;
    EXPECT_FALSE(cam::read_probe_file(wanted, text)) << text;
    const auto with = [&](const std::string &from, const std::string &to) {
        auto other = text;
        const auto at = other.find(from);
        EXPECT_NE(at, std::string::npos) << from << "\n" << text;
        if (at != std::string::npos)
            other.replace(at, from.size(), to);
        return other;
    };
    for (const auto &[from, to] : std::vector<std::pair<std::string, std::string>>{{"Z-3", "Z-4"}, {"Z-3", "Z3"}, {"G38.2", "G38.3"}, {"G38.2", "G1"}, {"F50", "F500"}, {"F50", ""}, {"X20", "X21"}, {"Z10", "Z5"}, {"G21", "G20"}, {"G90", "G91"}, {"G38.2", "M3 S1000\nG38.2"}, {"G38.2", "G92 Z0\nG38.2"}, {"G38.2", "G0 Z0\nG38.2"}}) {
        SCOPED_TRACE(from + " -> " + to);
        EXPECT_TRUE(cam::read_probe_file(wanted, with(from, to)));
    }
    EXPECT_TRUE(cam::read_probe_file(wanted, text.substr(0, text.rfind("G38.2"))));
}
