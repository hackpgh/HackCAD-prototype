// Machine profiles (R-CAM-004): what the built-in one says, and which values keep a machine from being ready.
#include "../temporary.h"
#include "cam_work.h"
#include "core/cam/gcode_template.h"
#include "core/schema.h"
#include "hackcad/hc_library.h"

#include <cmath>
#include <filesystem>
#include <limits>
#include <memory>

using namespace cam_work;

namespace {

/** The names of what blocks a machine, in one line. */
std::string blocking(const cam::Machine &machine) {
    std::string names;
    for (const auto &one : cam::blockers(machine))
        names += one.name + " " + one.reason + "; ";
    return names;
}

cam::Machine from(const std::string &file) {
    const auto all = machines(file);
    EXPECT_TRUE(all.faulty.empty()) << all.faulty.front().reason;
    return all.machines.back();
}

constexpr const char *DESK_MILL = R"json({"id":"desk-mill","name":"Desk mill (test)","units":"mm","spindle":{"control":"hand"},"fileMode":"setup","bitsetter":true,"zRemeasure":"bitsetter","bitsetterStart":"controller",
    "template":{"name":"test","extension":"nc","blocks":{"start":"G21","end":"M2"}}})json";

} // namespace

// trace: R-CAM-004.TC-1, C1, C6
TEST(machines, the_shapeoko_comes_with_its_published_values_and_is_ready) {
    const auto all = machines();
    ASSERT_EQ(all.machines.size(), 1U);
    const auto &machine = all.machines.front();
    EXPECT_EQ(machine.name, "Shapeoko 3 XL");
    EXPECT_EQ(machine.travel, (std::array<cam::Value, 3>{812, 406, 76}));
    for (const auto *value : {"travel", "maxFeed", "spindle"}) {
        const auto &origin = machine.origins.at(value);
        EXPECT_EQ(origin.origin, "published") << value;
        EXPECT_FALSE(origin.source.empty() || origin.link.empty() || origin.date.empty()) << value;
    }
    EXPECT_EQ(machine.control, "hand");
    EXPECT_EQ(machine.file_mode, "setup");
    EXPECT_EQ(machine.z_remeasure, "hand");
    EXPECT_FALSE(machine.probe || machine.bitsetter || machine.tapping);
    EXPECT_NE(machine.dialect.blocks.at("bit_change").find("M0"), std::string::npos); // a pause for each bit
    EXPECT_EQ(blocking(machine), "");
    EXPECT_EQ(schema::check(cam::to_json(all), *schema::definition("machines")).value_or(""), "");
}

// trace: R-CAM-004.TC-2, C2, C3, C4, C8
TEST(machines, every_missing_value_is_named_until_it_is_there) {
    auto mill = from(DESK_MILL);
    EXPECT_EQ(blocking(mill), "travel X missing; travel Y missing; travel Z missing; highest feed X and Y missing; highest feed Z missing; spindle range missing; bit-change block missing; ");
    EXPECT_EQ(cam::short_text(cam::blockers(mill)), "travel missing and 4 more");
    mill.travel = {300, 180, 45};
    mill.feed_xy = 2000;
    mill.feed_z = 500;
    mill.lowest = 5000;
    mill.highest = 12000;
    EXPECT_EQ(blocking(mill), "bit-change block missing; ");
    mill.file_mode = "bit"; // then the block is not needed
    EXPECT_EQ(blocking(mill), "");
    mill.air_cut = "outstanding"; // R-CAM-030
    EXPECT_EQ(blocking(mill), "air cut not confirmed yet; ");
}

// trace: R-CAM-004.TC-3, C2, C5
TEST(machines, one_wrong_value_is_enough_and_is_named) {
    const auto changed = [](auto change) {
        auto machine = shapeoko();
        change(machine);
        return blocking(cam::machine_of(cam::to_json(machine))); // also after it went to the window and back
    };
    EXPECT_EQ(changed([](cam::Machine &m) { m.travel[2] = 0; }), "travel Z must be over 0; ");
    EXPECT_EQ(changed([](cam::Machine &m) { m.travel[0] = std::numeric_limits<double>::quiet_NaN(); }), "travel X not a number; ");
    EXPECT_EQ(changed([](cam::Machine &m) { m.feed_xy = -1; }), "highest feed X and Y must be over 0; ");
    EXPECT_EQ(changed([](cam::Machine &m) { m.lowest = 20000, m.highest = 10000; }), "spindle range the lowest speed is over the highest; ");
    const auto claims = from(R"({"id":"shiny","name":"Shiny","ready":true,"blocking":[]})");
    EXPECT_NE(blocking(claims).find("travel X missing"), std::string::npos);
    EXPECT_FALSE(*cam::to_json(claims).member("ready")->as<bool>());
}

// trace: R-CAM-004.C2, R-CAM-025.C2, C3
TEST(machines, a_template_with_an_unknown_block_or_place_names_it_with_its_line) {
    auto machine = shapeoko();
    const auto good = machine.dialect;
    machine.dialect.blocks["start"] = "G21\nG90 {speed}";
    EXPECT_EQ(blocking(machine), "G-code template the block `start`, line 2, has an unknown place {speed}; ");
    machine.dialect.blocks["start"] = "G21\nG90 {units";
    EXPECT_EQ(cam::template_problem(machine).value_or(""), "the block `start`, line 2, has a { without a }");
    machine.dialect = good;
    machine.dialect.blocks["coolant"] = "M8";
    EXPECT_EQ(cam::template_problem(machine).value_or(""), "the block `coolant` is unknown");
    machine.dialect = good;
    machine.dialect.blocks["end"] = " \n";
    EXPECT_EQ(cam::template_problem(machine).value_or(""), "the block `end` is empty");
    machine.dialect = good;
    machine.dialect.extension.clear();
    EXPECT_EQ(cam::template_problem(machine).value_or(""), "the file extension is missing");
}

// trace: R-CAM-025.TC-1, C2, C3, C4, C8, C10, C11, C12, R-CAM-026.C14
TEST(machines, a_block_that_moves_sideways_or_changes_the_meaning_of_the_job_is_refused_with_its_line) {
    const auto said = [](const char *name, const char *block, auto change) {
        auto machine = shapeoko();
        machine.dialect.blocks[name] = block;
        change(machine);
        EXPECT_FALSE(cam::blockers(machine).empty()) << block;
        EXPECT_FALSE(*cam::to_json(machine).member("ready")->as<bool>()) << block;
        return cam::template_problem(machine).value_or("");
    };
    const auto as_it_is = [](cam::Machine &) {};
    const auto starts = [](const std::string &text, const std::string &with) { return text.starts_with(with) ? std::string() : text + " | " + with; };
    struct Case {
        const char *block;
        const char *text;
        const char *problem;
    };
    for (const auto &one : std::vector<Case>{
             {"start", "G90\nG0 Z{tool_lenght}", "the block `start`, line 2, has an unknown place {tool_lenght}"},
             {"end", "M5\nG0 X0 Y0\nM2", "the block `end`, line 2, moves along X"},
             {"start", "G90\nG20", "the block `start`, line 2, has G20, which changes the units"},
             {"start", "G90\nG91", "the block `start`, line 2, has G91, and no G90 after it"},
             {"start", "G90\nG92 Z0", "the block `start`, line 2, has G92, which moves the machine or its zero"},
             {"start", "G90 G54\nG0 Z-5", "the block `start`, line 2, moves Z to a place of its own"},
             {"start", "G90.1", "the block `start`, line 1, has G90.1"},
             {"start", "G90 (one", "the block `start`, line 1, has a ( without a )"},
             {"start", "G90\n{tool_name}", "the block `start`, line 2, has `_`, which is no G-code"},
             {"start", "G90\n$H", "the block `start`, line 2, has `$H`, which is no G-code"},
             {"start", "G90\n%", "the block `start`, line 2, has `%`, which is no G-code"},
             {"start", "G90 (Fr\xC3\xA4ser)", "the block `start`, line 1, has a character that a controller may not read"},
             {"start", "G90 (Ready!)", "the block `start`, line 1, has"},
             {"start", "G90 (Ready?)", "the block `start`, line 1, has"},
             {"start", "G90 (about ~ 3 mm)", "the block `start`, line 1, has"},
             {"start", "G90 (this line goes on and on and on and on and on and on and on and on)", "the block `start`, line 1, is longer than 70 characters"},
             {"bit_change", "M0\nM6 T{tool_number}", "the block `bit_change`, line 2, has M6, which Grbl does not know"},
             {"bit_change", "M0\nG81 Z-3 R1 F100", "the block `bit_change`, line 2, has G81, which Grbl does not know"},
             {"bit_change", "M0\nM3 S10000", "the block `bit_change`, line 2, has M3, which starts the spindle"},
             {"bit_change", "M0\nM2", "the block `bit_change`, line 2, has M2, which ends the program there"},
             {"bit_change", "(Fit bit {tool_number})", "the block `bit_change` does not stop the machine"},
             {"spindle_stop", "M4", "the block `spindle_stop`, line 1, has M4, which turns the spindle backwards"},
             {"end", "M5", "the block `end` does not finish with M2 or M30"},
             {"end", "M2\nM5", "the block `end` does not finish with M2 or M30"}})
        EXPECT_EQ(starts(said(one.block, one.text, as_it_is), one.problem), "") << one.text;
    // Without the name of a controller only what every one takes; what the profile names itself is let through.
    const auto unnamed = [](cam::Machine &machine) { machine.dialect.controller.clear(); };
    EXPECT_EQ(starts(said("end", "M5\nM30", unnamed), "the block `end`, line 2, has M30, which not every controller knows"), "");
    auto named = shapeoko();
    named.dialect.blocks["bit_change"] = "T{tool_number} M6";
    named.dialect.commands = {"M6"};
    EXPECT_EQ(cam::template_problem(cam::machine_of(cam::to_json(named))).value_or(""), "");
    named.dialect.commands = {"m06"};
    EXPECT_EQ(cam::template_problem(named).value_or(""), "");
    // A name of the member's own does not let a spindle start pass, however it is written (R-CAM-025 C11).
    const auto trusted = [](cam::Machine &machine) { machine.dialect.commands = {"M3", "M4", "M13", "m13", "M14", "M98", "G65", "M103"}; };
    for (const char *command : {"M3 S1000", "M03", "m3", "M4", "M13 S1000", "M013", "m13", "M14", "m014", "M98 P2", "G65 P2", "M103"})
        for (const char *block : {"start", "end", "spindle_start", "spindle_stop", "bit_change", "probe", "spindle_reverse"}) {
            const std::string name = block, word = cam::read_line(command).words.at(0).text;
            if (!(name == "spindle_start" && word == "M3") && !(name == "spindle_reverse" && word == "M4"))
                EXPECT_EQ(starts(said(block, command, trusted), "the block `" + name + "`, line 1, has " + word), "") << command;
        }
    EXPECT_EQ(said("start", "G90\nM13", as_it_is), "the block `start`, line 2, has M13, which Grbl does not know. Leave it out");
    // A spindle that the file starts needs a file that starts it.
    const auto by_file = [](cam::Machine &machine) { machine.control = "gcode"; };
    EXPECT_EQ(starts(said("spindle_start", "M3", by_file), "the block `spindle_start` does not start the spindle"), "");
    EXPECT_EQ(starts(said("spindle_stop", "(stop)", by_file), "the block `spindle_stop` does not stop the spindle"), "");
}

// trace: R-CAM-026.TC-3, C8, R-CAM-004.C3
TEST(machines, one_file_for_several_bits_needs_to_know_how_z_is_measured_again_and_who_starts_that) {
    auto machine = shapeoko();
    machine.z_remeasure.clear();
    EXPECT_EQ(blocking(cam::machine_of(cam::to_json(machine))), "how Z is measured after a bit change missing; ");
    machine.z_remeasure = "bitsetter";
    EXPECT_EQ(blocking(machine), "how Z is measured after a bit change the machine has no bitsetter; who starts the bitsetter missing; ");
    machine.bitsetter = true;
    EXPECT_EQ(blocking(machine), "who starts the bitsetter missing; ");
    machine.bitsetter_start = "controller";
    EXPECT_EQ(blocking(cam::machine_of(cam::to_json(machine))), "");
    machine.dialect.blocks["bit_change"] = " \n ";
    EXPECT_EQ(blocking(machine), "bit-change block missing; ");
    machine.file_mode = "bit";
    machine.z_remeasure.clear();
    EXPECT_EQ(blocking(machine), "");
}

// trace: R-CAM-004.C1, A-PROF-1
TEST(machines, a_file_of_the_member_counts_before_one_of_the_space_and_a_faulty_one_is_named) {
    const Temporary space, member;
    std::filesystem::create_directory(space.folder() / "machines");
    std::filesystem::create_directory(member.folder() / "machines");
    put(space.path("machines/ours.json"), R"({"id":"shapeoko-3-xl","name":"Shapeoko of the space","travel":{"x":800,"y":400,"z":70}})");
    put(space.path("machines/bad.json"), R"({"id":"bad"})");
    put(member.path("machines/mine.json"), R"({"id":"mine","name":"Mine"})");
    const std::unique_ptr<hc_machines, void (*)(hc_machines *)> loaded(hc_load_machines(space.path("").c_str(), member.path("").c_str()), &hc_free_machines);
    const auto all = *json::parse(hc_machines_text(loaded.get()));
    EXPECT_EQ(schema::check(all, *schema::definition("machines")).value_or(""), "");
    const auto &found = list(all, "machines");
    ASSERT_EQ(found.size(), 2U);
    EXPECT_EQ(word(found[0], "name"), "Shapeoko of the space");
    EXPECT_EQ(word(found[0], "owner"), "space");
    EXPECT_EQ(word(found[1], "owner"), "member");
    ASSERT_EQ(list(all, "problems").size(), 1U);
    EXPECT_NE(word(list(all, "problems").front(), "reason").find("name"), std::string::npos);
}

// trace: R-CAM-004.C6, R-LIB-012
TEST(machines, the_shelf_machines_shows_the_same_travel) {
    const auto part = *json::parse(bytes_of(std::string(HACKCAD_DATA) + "/library/shapeoko-3-xl.json"));
    const auto &travel = *part.member("machine")->member("travel");
    for (std::size_t i = 0; i < 3; ++i)
        EXPECT_DOUBLE_EQ(*list(travel, "to")[i].as<double>() - *list(travel, "from")[i].as<double>(), *shapeoko().travel[i]);
}
