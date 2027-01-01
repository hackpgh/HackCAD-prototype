// What stands in the files of small jobs, read by a controller that knows nothing of the writer (R-CAM-024 to R-CAM-027).
#include "post_work.h"

#include "one_cut.h"
#include "shaped_parts.h"
#include "core/cam/turn.h"

#include <algorithm>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace cam_work;

namespace {

std::vector<std::string> lines_of(const std::string &text) {
    std::vector<std::string> result;
    std::istringstream stream(text);
    for (std::string line; std::getline(stream, line);)
        result.push_back(line);
    return result;
}

cam::Program program_of(Post &post) { return post.program(post.machine); }

/** Three pockets, each with its own bit. */
struct Pockets : Post {
    explicit Pockets(Lies lies = {.margin = 10}) : Post(shaped(90, 40, 12, {{box(5, 5, 25, 35), -4}, {box(35, 5, 55, 35), -5}, {box(65, 5, 85, 35), -6}}), lies) {}
    void cut(const std::vector<double> &out = {30, 30, 30}) {
        const auto all = floors();
        ASSERT_EQ(all.size(), 3U);
        for (std::size_t i = 0; i < 3; ++i) {
            auto bit = flat(6 - static_cast<double>(i), 12);
            bit.reach = out[i];
            bit.name = "Bit " + std::to_string(i + 1);
            bit.drawer = "Drawer " + std::to_string(i + 1);
            add("pocket", {all[i]}, bit);
        }
    }
    void clamp(double over) {
        go(0);
        const double thick = piece->blank_top - piece->blank_bottom;
        for (auto &setup : work.setups)
            setup.holding = {.kind = "clamps", .clamps = {{.x = -40, .y = 5, .width = 38, .depth = 20, .height = thick + over}}};
    }
};

std::string commands_only(const std::string &text) {
    std::string all;
    for (const auto &line : lines_of(text))
        if (!line.starts_with("("))
            all += line + "\n";
    return all;
}

/** What a writer could do wrong, by its name. */
std::vector<std::pair<std::string, std::function<void(std::string &)>>> faults() {
    const auto replaced = [](const std::string &from, const std::string &to) {
        return [from, to](std::string &text) {
            const auto at = text.find(from, text.find("G54"));
            ASSERT_NE(at, std::string::npos) << from;
            text.replace(at, from.size(), to);
        };
    };
    // The settings that count: the last ones before the first movement.
    const auto set = [](const std::string &from, const std::string &to) {
        return [from, to](std::string &text) { text.replace(text.rfind(from, text.find("\nG0 Z")), from.size(), to); };
    };
    return {
             {"a minus is dropped", replaced("Z-", "Z")},
             {"other units", [](std::string &text) { text.replace(text.find("G21"), 3, "G20"); }},
             {"units that change on the way", replaced("G1 X", "G20\nG1 X")},
             {"no way up", [](std::string &text) {
                  // All of it before the first change of the bit.
                  const std::string up = "G0 Z10.000\n";
                  for (auto at = text.rfind(up, text.find("Fit bit")); at != std::string::npos && at > text.rfind("\nG1 ", text.find("Fit bit")); at = text.rfind(up, text.find("Fit bit")))
                      text.erase(at, up.size());
              }},
             {"no way up at first", [](std::string &text) { text.erase(text.find("G0 Z"), 11); }},
             {"a cut as a rapid", replaced("G1 X", "G0 X")},
             {"no feed", [](std::string &text) {
                  const auto at = text.find(" F");
                  text.erase(at, text.find('\n', at) - at);
              }},
             {"another feed", replaced(" F", " F9")},
             {"incremental", set("G90", "G91")},
             {"another plane", set("G17", "G18")},
             {"home", replaced("G1 X", "G28\nG1 X")},
             {"no end", [](std::string &text) { text.erase(text.rfind("M2")); }},
             {"the spindle does not stop", [](std::string &text) { text.erase(text.rfind("M0 (Switch the spindle off)"), 28); }},
             {"a place more", replaced("G1 X", "G1 X1")},
    };
}

} // namespace

// trace: R-CAM-024/TC-4
TEST(post, first_up_alone_over_the_clamps) {
    Pockets job;
    job.cut();
    job.clamp(25);
    job.ready();
    const auto posting = job.post();
    ASSERT_EQ(posting.files.size(), 1U) << reasons_of(posting);
    const auto program = program_of(job);
    const auto read = run_file(posting.files[0], program, job.machine, 0, false);
    ASSERT_TRUE(read.first);
    EXPECT_NEAR(read.first->z, 35, 1e-6);
    for (const auto &motion : read.motions)
        if (motion.kind == interpreter::Motion::Kind::rapid) {
            if (std::hypot(motion.to.x - motion.from.x, motion.to.y - motion.from.y) > 1e-6)
                EXPECT_GE(motion.from.z, 35 - 1e-6);
            else
                EXPECT_GE(motion.to.z, 2 - 1e-6);
        }
    expect_same_moves(posting, program, job.machine, false);
}

// trace: R-CAM-025.C7, R-CAM-030.C7
TEST(post, a_machine_that_nobody_tested_says_so_in_every_file) {
    Pockets job;
    job.cut();
    job.ready();
    for (const bool dry_run : {false, true}) {
        const auto posting = job.post(dry_run);
        ASSERT_FALSE(posting.files.empty()) << reasons_of(posting);
        EXPECT_NE(posting.untested.find("no air-cut test confirms them"), std::string::npos) << posting.untested;
        for (const auto &file : posting.files)
            EXPECT_NE(file.text.find("Nobody has checked the directions"), std::string::npos);
    }
    job.machine.air_cut = "confirmed";
    job.machine.air_cut_of = cam::air_cut_key(job.machine);
    const auto posting = job.post();
    ASSERT_FALSE(posting.files.empty()) << reasons_of(posting);
    EXPECT_EQ(posting.untested, "");
    EXPECT_EQ(posting.files[0].text.find("Nobody has checked"), std::string::npos);
}

// trace: R-CAM-024/TC-3
TEST(post, a_job_that_does_not_fit_under_the_spindle_names_both_heights) {
    Post job(shaped(60, 40, 60, {}));
    job.add("contour", job.walls(), flat(6, 65));
    job.work.setups[0].holding = {.kind = "clamps", .clamps = {{.x = -40, .y = 5, .width = 38, .depth = 20, .height = 80}}};
    job.ready(1);
    expect_refused(job.post(), "z_travel", "90.5 mm");
    expect_refused(job.post(), "z_travel", "76 mm");
}

// trace: R-CAM-027/TC-1
TEST(post, a_dry_run_is_the_same_job_higher_up) {
    Pockets job;
    job.cut();
    job.clamp(25);
    for (const bool hand : {true, false}) {
        job.machine = hand ? known_machine() : started();
        job.ready();
        const auto real = job.post(false), dry = job.post(true);
        ASSERT_EQ(dry.files.size(), 1U) << reasons_of(dry);
        const auto program = program_of(job);
        expect_same_moves(dry, program, job.machine, true);
        const auto a = run_file(real.files.at(0), program, job.machine, 0, false), b = run_file(dry.files[0], program, job.machine, 0, true);
        ASSERT_EQ(a.motions.size(), b.motions.size());
        const double raise = 35 + 6; // from the deepest pocket to the safe height
        double lowest = 1e9;
        for (std::size_t i = 0; i < a.motions.size(); ++i) {
            EXPECT_NEAR(b.motions[i].to.z - a.motions[i].to.z, raise, 1e-6);
            EXPECT_EQ(b.motions[i].to.x, a.motions[i].to.x);
            EXPECT_EQ(b.motions[i].to.y, a.motions[i].to.y);
            EXPECT_EQ(b.motions[i].feed, a.motions[i].feed);
            EXPECT_EQ(b.motions[i].bit, a.motions[i].bit);
            lowest = std::min(lowest, b.motions[i].to.z);
        }
        EXPECT_NEAR(lowest, 35, 1e-6);
        EXPECT_FALSE(b.commands.contains("M3") || b.commands.contains("M4"));
        EXPECT_NE(lines_of(dry.files[0].text)[0].find("DRY RUN"), std::string::npos);
        EXPECT_EQ(dry.files[0].name, "router-table_A-DRYRUN.nc");
        EXPECT_EQ(dry.files[0].text.find("leave the spindle off") != std::string::npos, hand);
        EXPECT_EQ(dry.files[0].text.find("Switch the spindle on"), std::string::npos);
    }
}

// trace: R-CAM-027/TC-3
TEST(post, a_dry_run_that_does_not_fit_is_refused) {
    Post job(shaped(60, 40, 41, {{box(10, 10, 50, 30), -40}}));
    job.add("pocket", job.floors(), flat(8, 42));
    job.work.setups[0].holding = {.kind = "clamps", .clamps = {{.x = -40, .y = 5, .width = 38, .depth = 20, .height = 66}}};
    job.ready(1);
    const auto dry = job.post(true);
    expect_refused(dry, "z_travel", "110 mm");
    expect_refused(dry, "z_travel", "76 mm");
    EXPECT_FALSE(has(job.post(false), "z_travel")) << "the real one needs 75 mm";
}

// trace: R-CAM-026/TC-1
TEST(post, a_bit_is_changed_up_and_with_the_spindle_off) {
    Pockets job;
    job.cut();
    job.machine = started();
    job.ready();
    const auto posting = job.post();
    ASSERT_EQ(posting.files.size(), 1U) << reasons_of(posting);
    EXPECT_EQ(expect_same_moves(posting, program_of(job), job.machine, false).changes, 2);
    const auto all = lines_of(posting.files[0].text);
    int changes = 0;
    for (std::size_t i = 0; i < all.size(); ++i) {
        if (!all[i].starts_with("M0 (TEST CHANGE"))
            continue;
        ++changes;
        ASSERT_GT(i, 3U);
        ASSERT_LT(i + 10, all.size());
        EXPECT_EQ(all[i], "M0 (TEST CHANGE T" + std::to_string(changes + 1) + ")");
        EXPECT_EQ(all[i - 3], "G0 Z10.000");
        EXPECT_EQ(all[i - 2], "M5");
        EXPECT_EQ(all[i - 1], "G4 P3");
        EXPECT_EQ(all[i + 1], "G21");
        EXPECT_EQ(all[i + 2], "G91.1");
        EXPECT_EQ(all[i + 3], "G90 G17 G94");
        EXPECT_EQ(all[i + 4], "G54");
        EXPECT_EQ(all[i + 5], "G0 Z10.000");
        EXPECT_TRUE(all[i + 6].starts_with("M3 S")) << all[i + 6];
        EXPECT_TRUE(all[i + 7].starts_with("G4 P")) << all[i + 7];
        EXPECT_TRUE(all[i + 8].starts_with("G0 X")) << all[i + 8];
        EXPECT_TRUE(all[i + 9].starts_with("G0 Z")) << all[i + 9];
    }
    EXPECT_EQ(changes, 2);
}

/** The height is a number, whatever is written beside it and in whichever letters: a file with a bit change was refused for its comment. */
// trace: R-CAM-026.C2, R-CAM-026.C3
TEST(post, a_start_with_a_comment_beside_its_height_still_changes_bits) {
    for (const std::string up : {"G0 Z{safe_height}", "G0 Z{safe_height} (up)", "g0 z{safe_height}", "g00 z {safe_height} (Z up) "}) {
        SCOPED_TRACE(up);
        Pockets job;
        job.cut();
        job.machine = started();
        job.machine.dialect.blocks["start"] = "G90 G94 G17\nG54\n" + up;
        job.machine.dialect.blocks["bit_change"] = "M0 (TEST CHANGE T{tool_number})\nG0 Z{safe_height}";
        ASSERT_EQ(cam::template_problem(job.machine).value_or(""), "");
        job.ready();
        const auto posting = job.post();
        EXPECT_EQ(reasons_of(posting), "");
        EXPECT_EQ(posting.files.size(), 1U);
    }
}

/** No block and no name of a member's own starts the spindle in a dry run, or while a hand is at the bit. */
// trace: R-CAM-025.C11, R-CAM-027.C2
TEST(post, no_block_starts_the_spindle_in_a_dry_run) {
    for (const std::string command : {"M3 S10000", "M03 S10000", "m3 s10000", "M4 S10000", "M13 S10000", "m013 s10000", "M14", "M98 P5", "G65 P5", "M103"})
        for (const std::string block : {"start", "bit_change", "spindle_stop", "end"}) {
            SCOPED_TRACE(command + " in " + block);
            Pockets job;
            job.cut();
            job.machine = started();
            job.work.machine = {job.machine.id, job.machine.name};
            job.machine.dialect.commands = {"M3", "m4", "M13", "m013", "M14", "M98", "G65", "m103"};
            job.machine.dialect.blocks[block] = command + "\n" + job.machine.dialect.blocks[block];
            EXPECT_NE(cam::template_problem(job.machine).value_or("").find("the block `" + block + "`, line 1, has "), std::string::npos);
            expect_refused(job.post(true), "machine_not_ready");
        }
    // And the reader does not trust the template: whatever got into the file, wherever.
    Pockets job;
    job.cut();
    job.machine = started();
    job.machine.dialect.commands = {"M13", "M14", "M98", "M103"};
    job.ready();
    for (const std::string line : {"M3 S10000", "M03 S10000", "m3 s10000", "M4 S10000", "M13 S10000", "m013 s10000", "M14 S10000", "M98 P5", "M103"})
        for (const std::string before : {"G54\n", "G1 X", "M0 (TEST CHANGE", "M5\n", "M2\n"}) {
            SCOPED_TRACE(line + " before " + before);
            const auto posting = job.post(true, [&](std::string &text) {
                const auto at = text.find(before);
                ASSERT_NE(at, std::string::npos);
                text.insert(at, line + "\n");
            });
            expect_refused(posting, "read_back", "line ");
        }
}

/** The numbers as they stand in the file, written down by hand: an axis that goes only 98 mm when it is told 100 is told 100 for 98. */
// trace: R-CAM-024.C15
TEST(post, the_scale_of_an_axis_makes_the_told_way_longer) {
    Post job(shaped(118, 80, 12, {{box(10, 10, 108, 70), -4}}), {.margin = 10});
    job.add("pocket", job.floors(), flat(6, 20));
    const auto lowest_and_highest = [&](char axis) {
        job.ready();
        const auto posting = job.post();
        EXPECT_EQ(reasons_of(posting), "");
        double low = 1e9, high = -1e9;
        for (const auto &line : lines_of(posting.files.at(0).text))
            if (line.starts_with("G1 "))
                if (const auto at = line.find(axis); at != std::string::npos) {
                    const double value = std::stod(line.substr(at + 1));
                    low = std::min(low, value), high = std::max(high, value);
                }
        return std::pair(low, high);
    };
    // The bit of 6 mm goes 92 mm from wall to wall, and 4 mm deep. A path keeps within 0.002 mm at each of the two walls.
    const auto [left, right] = lowest_and_highest('X');
    EXPECT_NEAR(right - left, 92, 0.005);
    job.machine.axes[0].scale = 100.0 / 98.0;
    job.machine.axes[2].scale = 1.05;
    const auto [far_left, far_right] = lowest_and_highest('X');
    EXPECT_NEAR(far_right - far_left, 93.878, 0.005);
    EXPECT_NEAR(far_left, left * 1.020408, 0.002);
    EXPECT_NEAR(lowest_and_highest('Z').first, -4.2, 0.002);
}

/** Where a controller knows how to be told from where the centre of an arc counts, it is told before the first arc and after each bit. */
// trace: R-CAM-024.C23
TEST(post, the_way_of_arcs_is_said_where_the_controller_knows_it) {
    Post job(drawings::plate({drawings::hole("simple", R"("custom","diameter":20)", drawings::THROUGH, {{50, 30}})}, 100, 60, 8), {.margin = 0});
    job.add("bore", job.round(), flat(6));
    job.machine = started();
    job.ready();
    const auto known = job.post();
    ASSERT_EQ(known.files.size(), 1U) << reasons_of(known);
    const auto read = interpreter::read(known.files[0].text, {.safe = 10, .over = 2, .arcs = true});
    EXPECT_EQ(read.all(), "");
    EXPECT_TRUE(std::ranges::any_of(read.motions, [](const interpreter::Motion &motion) { return motion.kind == interpreter::Motion::Kind::arc; }));
    expect_refused(job.post(false, [](std::string &text) {
        for (auto at = text.find("G91.1\n"); at != std::string::npos; at = text.find("G91.1\n"))
            text.erase(at, 6);
    }), "read_back", "from where its centre counts");
    job.machine.dialect.controller.clear();
    job.ready();
    const auto unnamed = job.post();
    ASSERT_EQ(unnamed.files.size(), 1U) << reasons_of(unnamed);
    EXPECT_EQ(unnamed.files[0].text.find("G91"), std::string::npos);
    EXPECT_NE(unnamed.files[0].text.find(" I"), std::string::npos);
}

/** Two setups never get one name, whatever they are called. */
// trace: R-CAM-024.C24
TEST(post, setups_with_the_same_name_have_files_of_their_own) {
    const std::string longest(60, 'x');
    for (const auto &names : std::vector<std::vector<std::string>>{{"Top 3", "Top", "Top"}, {"A", "a", "A"}, {"Top", "top!", "TOP-2"}, {longest, longest, longest}, {"b-3", "B", "b"}}) {
        Post job(shaped(60, 40, 12, {{box(10, 10, 50, 30), -4}}), {.margin = 14, .above = 1, .under = 1});
        job.add("pocket", job.floors(), flat(6, 20));
        for (const auto *flip : {"x", "none"}) {
            job.turn(flip);
            job.add("face", {}, flat(12, 20));
        }
        for (std::size_t i = 0; i < 3; ++i)
            job.work.setups[i].name = names[i];
        for (std::size_t i = 1; i < 3; ++i)
            job.work.setups[i].pins = cam::new_pins(*job.document().snapshot(), job.work, i, 3).pins;
        job.ready(1);
        const auto posting = job.post();
        ASSERT_EQ(posting.files.size(), 3U) << names[1] << ": " << reasons_of(posting);
        std::set<std::string> different;
        for (const auto &file : posting.files) {
            auto name = file.name;
            for (char &letter : name)
                letter = letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter;
            EXPECT_TRUE(different.insert(name).second) << file.name;
        }
    }
}

// trace: R-CAM-026/TC-4
TEST(post, a_file_for_each_bit) {
    Pockets job;
    job.cut();
    job.machine.file_mode = "bit";
    job.ready();
    const auto posting = job.post();
    ASSERT_EQ(posting.files.size(), 3U) << reasons_of(posting);
    EXPECT_EQ(expect_same_moves(posting, program_of(job), job.machine, false).changes, 0);
    for (std::size_t i = 0; i < 3; ++i) {
        const auto &file = posting.files[i];
        EXPECT_EQ(file.name, "router-table_A_0" + std::to_string(i + 1) + ".nc");
        ASSERT_EQ(file.bits.size(), 1U);
        EXPECT_EQ(file.bits[0].name, "Bit " + std::to_string(i + 1));
        EXPECT_NE(file.text.find("touch off Z"), std::string::npos);
        EXPECT_EQ(file.text.find("Fit bit"), std::string::npos) << "a change in a file that has one bit";
    }
}

// trace: R-CAM-026/TC-5, R-CAM-024/TC-5
TEST(post, how_far_a_bit_sticks_out_is_in_no_command) {
    for (const std::string mode : {"setup", "bit"}) {
        std::vector<std::string> texts;
        for (const auto &out : {std::vector<double>{20, 30, 45}, std::vector<double>{45, 20, 30}}) {
            Pockets job;
            job.cut(out);
            job.machine.file_mode = mode;
            job.ready();
            std::string all;
            for (const auto &file : job.post().files)
                all += commands_only(file.text);
            EXPECT_FALSE(all.empty());
            for (const std::string code : {"G10", "G43", "G49", "G92", "G53", "G28", "G30", "M6"})
                EXPECT_EQ(all.find(code), std::string::npos) << code;
            texts.push_back(all);
        }
        EXPECT_EQ(texts[0], texts[1]);
    }
}

// trace: R-CAM-026/TC-6
TEST(post, no_bit_is_touched_off_where_the_blank_is_cut_away) {
    for (const bool on_top : {true, false})
        for (const std::string way : {"hand", "bit", "bitsetter"}) {
            SCOPED_TRACE(way + (on_top ? ", zero on top" : ", zero at the bottom"));
            Post job(shaped(60, 40, 10, {{box(10, 10, 50, 30), -5}}), {.margin = 5, .above = 2, .zero_on_top = on_top});
            job.add("face", {}, flat(12));
            job.add("pocket", job.floors(), flat(6));
            if (way == "bitsetter")
                job.machine = started();
            else if (way == "bit")
                job.machine.file_mode = "bit";
            job.ready();
            const auto posting = job.post();
            if (on_top && way != "bitsetter")
                expect_refused(posting, "zero_cut_away", "Put the zero at the bottom");
            else
                expect_same_moves(posting, program_of(job), job.machine, false);
        }
}

// trace: R-CAM-026/TC-7, R-CAM-026.C16
TEST(post, a_switch_that_a_hand_turns_is_told_when) {
    Post job(shaped(60, 40, 12, {{box(5, 5, 25, 35), -4}, {box(35, 5, 55, 35), -5}}));
    const auto floors = job.floors();
    job.add("pocket", {floors[0]}, flat(6));
    job.add("pocket", {floors[1]}, flat(5));
    job.machine = shapeoko();
    job.ready();
    const auto posting = job.post();
    ASSERT_EQ(posting.files.size(), 1U) << reasons_of(posting);
    const auto read = run_file(posting.files[0], program_of(job), job.machine, 0, false);
    ASSERT_EQ(read.stops.size(), 5U);
    const std::vector<std::string> wanted{"Switch the spindle on at ", "Switch the spindle off", "Fit bit 2", "Switch the spindle on at ", "Switch the spindle off"};
    for (std::size_t i = 0; i < 5; ++i) {
        EXPECT_TRUE(read.stops[i].words.starts_with(wanted[i])) << read.stops[i].words;
        ASSERT_TRUE(read.stops[i].z);
        EXPECT_NEAR(*read.stops[i].z, 10, 1e-6);
    }
    EXPECT_FALSE(read.commands.contains("M3"));
    const auto says = [&](std::string_view words) { return std::ranges::any_of(posting.notes, [&](const std::string &note) { return note.find(words) != std::string::npos; }); };
    EXPECT_TRUE(says("Not every program that sends files lets you do that."));
    EXPECT_TRUE(says("one file for each bit"));
}

// trace: R-CAM-024/TC-6
TEST(post, an_axis_that_counts_the_other_way_turns_circles_round) {
    // A round boss, cut around: its zero is at the corner of the blank.
    const auto circles = [](double x_way, double y_way, double x_scale) {
        Post job(drawings::plate({drawings::hole("simple", R"("custom","diameter":20)", drawings::THROUGH, {{50, 30}})}, 100, 60, 8), {.margin = 0});
        job.add("bore", job.round(), flat(6));
        job.machine.axes[0] = {.direction = x_way, .scale = x_scale};
        job.machine.axes[1] = {.direction = y_way};
        job.ready();
        const auto posting = job.post();
        EXPECT_EQ(posting.files.size(), 1U) << reasons_of(posting);
        const auto program = job.program(job.machine);
        expect_same_moves(posting, program, job.machine, false);
        // What the machine itself counts, with nothing taken out again.
        return interpreter::read(posting.files.at(0).text, {.safe = 10, .over = 2});
    };
    const auto plain = circles(1, 1, 1), mirrored = circles(-1, 1, 1), turned = circles(-1, -1, 1), stretched = circles(1, 1, 1.02);
    const auto check = [](const interpreter::Reading &read, double x, double y, bool left) {
        int arcs = 0;
        for (const auto &motion : read.motions)
            if (motion.kind == interpreter::Motion::Kind::arc && std::hypot(motion.from.x - motion.centre_x, motion.from.y - motion.centre_y) > 6) {
                ++arcs;
                EXPECT_NEAR(motion.centre_x, x, 0.002);
                EXPECT_NEAR(motion.centre_y, y, 0.002);
                EXPECT_EQ(motion.counterclockwise, left);
            }
        EXPECT_GT(arcs, 1);
    };
    bool left = false;
    for (const auto &motion : plain.motions)
        if (motion.kind == interpreter::Motion::Kind::arc)
            left = motion.counterclockwise;
    check(plain, 50, 30, left);
    check(mirrored, -50, 30, !left);
    check(turned, -50, -30, left);
    EXPECT_FALSE(stretched.commands.contains("G2") || stretched.commands.contains("G3"));
    // Every point of the short lines lies on a circle of the path, once the scale is taken out.
    int points = 0;
    for (const auto &motion : stretched.motions)
        if (const double x = motion.to.x / 1.02, y = motion.to.y; motion.kind == interpreter::Motion::Kind::line && std::hypot(x - 50, y - 30) > 1) {
            ++points;
            double off = 1e9;
            for (const auto &arc : plain.motions)
                if (arc.kind == interpreter::Motion::Kind::arc)
                    off = std::min(off, std::abs(std::hypot(x - arc.centre_x, y - arc.centre_y) - std::hypot(arc.from.x - arc.centre_x, arc.from.y - arc.centre_y)));
            EXPECT_LT(off, 0.005) << "line " << motion.line;
        }
    EXPECT_GT(points, 50);
}

// trace: R-CAM-024/TC-7
TEST(post, a_file_with_a_fault_is_not_given_to_anybody) {
    Pockets job;
    job.cut();
    job.ready();
    ASSERT_EQ(reasons_of(job.post()), "");
    for (const auto &[name, damage] : faults()) {
        SCOPED_TRACE(name);
        const auto posting = job.post(false, damage);
        expect_refused(posting, "read_back", "line ");
    }
}

/** The tests themselves see these faults too, without the reader of the program. */
TEST(post, the_controller_of_the_tests_sees_every_fault) {
    Pockets job;
    job.cut();
    job.ready();
    const auto file = job.post().files.at(0);
    const auto program = program_of(job);
    Pieces wanted;
    const auto ways = ways_of(program.setups[0]);
    for (std::size_t i = 0; i < ways.size(); ++i)
        wanted.add(ways[i].motion, i);
    const auto fine = [&](const std::string &text) {
        const auto read = interpreter::read(text, {.safe = 10, .over = 2, .by_hand = true, .low = -6, .high = 10});
        Pieces cut;
        bool slow = true;
        for (const auto &motion : read.motions)
            if (motion.kind != interpreter::Motion::Kind::rapid) {
                cut.add(motion, 0);
                slow = slow && motion.feed <= 1200;
            }
        return read.faults.empty() && slow && along(cut, wanted, 0.004).empty();
    };
    EXPECT_TRUE(fine(file.text));
    for (const auto &[name, damage] : faults()) {
        auto text = file.text;
        damage(text);
        EXPECT_FALSE(fine(text)) << name;
    }
}

// trace: R-CAM-026.C15
TEST(post, a_thread_is_cut_only_by_a_spindle_that_turns_back) {
    Post job(drawings::plate({drawings::hole("tapped", R"("M5")", drawings::THROUGH, {{20, 20}, {40, 20}})}, 60, 40, 10));
    auto bit = flat(5);
    bit.type = "tap";
    bit.pitch = 0.8;
    auto drill = flat(4.2);
    drill.type = "drill";
    job.add("drill", job.round(), drill);
    job.add("tap", job.round(), bit, {{"spindleSpeed", num(300)}});
    job.machine = started();
    job.machine.lowest = 100;
    job.ready();
    EXPECT_FALSE(job.post().reasons.empty()) << "a machine that does not turn back";
    EXPECT_TRUE(job.post().files.empty());
    job.machine.tapping = true;
    job.ready();
    expect_refused(job.post(), "tap_reversal", "cannot turn its spindle backwards");
    job.machine.dialect.blocks["spindle_reverse"] = "M5\nM4 S{spindle_speed}";
    job.ready();
    const auto posting = job.post();
    ASSERT_EQ(posting.files.size(), 1U) << reasons_of(posting);
    expect_same_moves(posting, program_of(job), job.machine, false);
    int forwards = 0, backwards = 0, down = 0;
    for (const auto &line : lines_of(posting.files[0].text)) {
        forwards += line.starts_with("M3");
        backwards += line.starts_with("M4");
        down += line.starts_with("G1 Z-");
    }
    EXPECT_EQ(forwards, 3); // and once for the drill
    EXPECT_EQ(backwards, 2);
    EXPECT_GE(down, 2);
}
