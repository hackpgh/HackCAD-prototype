// The files of the router table as a controller reads them (R-CAM-024, R-CAM-025).
#include "post_work.h"

#include "core/cam/turn.h"
#include "round_bits.h"
#include "table_program.h"

#include <clocale>
#include <locale>
#include <set>
#include <string>

using namespace cam_work;

namespace {

/** Writes numbers as in Germany: a comma for a point, and points between the thousands. */
struct German : std::numpunct<char> {
    char do_decimal_point() const override { return ','; }
    char do_thousands_sep() const override { return '.'; }
    std::string do_grouping() const override { return "\3"; }
};

/** The router table, simulated and with its hold confirmed. */
struct Table : testing::Test {
    RouterTable table;
    cam::Machine machine = known_machine();
    cam::Program program = router_table(table);
    cam::Job job = table.job();

    Table() {
        for (auto &tool : job.tools)
            tool.bit->drawer = "Drawer " + std::to_string(tool.number);
        const auto model = table.document().snapshot();
        job.setups[1].pins = cam::new_pins(*model, job, 1, 2).pins; // thin ones: the outline has to get past them
        auto planned = cam::program_of(*model, job, &machine);
        EXPECT_TRUE(planned.program) << planned.problem;
        if (planned.program)
            program = *std::move(planned.program);
    }

    cam::Posting post(bool dry_run = false, const std::string &project = "Router table") {
        const auto model = table.document().snapshot();
        const auto left = cam::blanks_of(*model, job, cam::place(*model, job.body, job.blank), &cam::never_stop);
        for (std::size_t i = 0; i < job.setups.size(); ++i)
            job.setups[i].holding.confirmed = cam::grip_of(*model, job, i, left[i]).key;
        auto proof = prove(*model, job, machine);
        return cam::post(*model, job, {machine}, &proof, {.written = {.project = project, .date = "2026-12-31", .version = "0.1"}, .dry_run = dry_run});
    }
};

} // namespace

// trace: R-CAM-024/TC-1, R-CAM-025/TC-3
TEST_F(Table, its_files_do_what_its_paths_say_in_any_language) {
    const std::locale before = std::locale::global(std::locale(std::locale(), new German));
    const std::string numbers = std::setlocale(LC_NUMERIC, nullptr);
    std::setlocale(LC_ALL, "de_DE.UTF-8");
    const auto posting = post();
    std::setlocale(LC_ALL, numbers.c_str());
    std::locale::global(before);

    ASSERT_EQ(posting.files.size(), 2U) << reasons_of(posting);
    EXPECT_EQ(posting.files[0].name, "router-table_A.nc");
    EXPECT_EQ(posting.files[1].name, "router-table_B.nc");
    const auto compared = expect_same_moves(posting, program, machine, false);
    EXPECT_GT(compared.cuts, 500);
    EXPECT_GT(compared.arcs, 50);
    for (const auto &file : posting.files) {
        EXPECT_EQ(file.text.find(','), file.text.find(',') < file.text.find("G21") ? file.text.find(',') : std::string::npos) << "a comma in a command";
        EXPECT_LT(file.text.find("G21"), file.text.find("G0"));
    }
    std::string heading;
    for (const auto &line : posting.files[1].heading)
        heading += line + "\n";
    for (const std::string words : {"21 x 15 x 0.75 in", "top, front-left corner", "Turn the blank over", "Setup B", "file 2 of 2", "CUTS FOR REAL", "drawer", "2026-12-31", "Shapeoko 3 XL"})
        EXPECT_NE(heading.find(words), std::string::npos) << words << " is not in\n" << heading;
}

// trace: R-CAM-028.C2
TEST_F(Table, the_free_space_around_its_zero) {
    const auto posting = post();
    ASSERT_EQ(posting.room.size(), 2U) << reasons_of(posting);
    for (const auto &room : posting.room) {
        // The zero is the front left corner on top of a blank of 21 x 15 x 0.75 in, and the outline goes a little into the board.
        EXPECT_GE(room.right, 533.4);
        EXPECT_GE(room.back, 381);
        EXPECT_LT(room.right, 533.4 + 25.4);
        EXPECT_LT(room.back, 381 + 25.4);
        EXPECT_GE(room.left, 0);
        EXPECT_GE(room.down, 19.05);
        EXPECT_NEAR(room.up, 10, 0.01);
        EXPECT_EQ(room.raised, 0);
    }
}

/** The holes of the pins go 6 mm into the board under a blank of 19.05 mm. */
// trace: R-CAM-028/TC-1, R-CAM-028.C2
TEST(post_room, the_holes_of_the_pins_need_the_most_room_below) {
    Post job(shaped(60, 40, 19.05, {{box(10, 10, 40, 30), -6}}), {.margin = 18});
    job.turn("x");
    job.add("contour", job.walls(), flat(3), cutting({{"tabs", tabs(4, 6, 5)}}));
    job.work.setups[1].pins = cam::new_pins(*job.document().snapshot(), job.work, 1, 6).pins;
    job.go(0);
    job.add("pin_holes", {}, drill(6, 60), cutting(at_speed(3000)));
    job.ready();
    const auto posting = job.post();
    ASSERT_EQ(posting.room.size(), 2U) << reasons_of(posting);
    EXPECT_NEAR(posting.room[0].down, 25.05, 0.01);
}

// trace: R-CAM-024/TC-2
TEST_F(Table, inches_go_the_same_way) {
    machine.units = "in";
    const auto posting = post();
    const auto compared = expect_same_moves(posting, program, machine, false);
    EXPECT_GT(compared.cuts, 500);
    std::string all;
    for (const auto &file : posting.files)
        all += file.text;
    EXPECT_EQ(all.find("G21"), std::string::npos);
    EXPECT_NE(all.find("Z-0.3750"), std::string::npos);
}

// trace: R-CAM-025/TC-4
TEST_F(Table, no_name_becomes_a_command) {
    const auto moves_of = [](const cam::Posting &posting) {
        std::string all;
        for (const auto &file : posting.files) {
            std::istringstream lines(file.text);
            for (std::string line; std::getline(lines, line);)
                if (!line.starts_with("("))
                    all += line.substr(0, line.find('(')) + "\n";
        }
        return all;
    };
    const auto plain = moves_of(post(false, "top"));
    ASSERT_FALSE(plain.empty());
    for (auto &tool : job.tools)
        tool.bit->name = "Fr\xc3\xa4ser 6 mm (neu) ! ~ ? ; % \n M3 S99999";
    const auto posting = post(false, "top) G0 Z-50 ;\nG0 X500 !");
    EXPECT_EQ(moves_of(posting), plain);
    expect_same_moves(posting, program, machine, false);
}
