// Machine profiles (R-CAM-004): what the built-in one says, and which values keep a machine from being ready.
#include "../temporary.h"
#include "cam_work.h"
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

constexpr const char *DESK_MILL = R"json({"id":"desk-mill","name":"Desk mill (test)","fileMode":"setup","bitsetter":true,"zRemeasure":"bitsetter",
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
    EXPECT_EQ(cam::template_problem(machine.dialect).value_or(""), "the block `start`, line 2, has a { without a }");
    machine.dialect = good;
    machine.dialect.blocks["coolant"] = "M8";
    EXPECT_EQ(cam::template_problem(machine.dialect).value_or(""), "the block `coolant` is unknown");
    machine.dialect = good;
    machine.dialect.blocks["end"] = " \n";
    EXPECT_EQ(cam::template_problem(machine.dialect).value_or(""), "the block `end` is empty");
    machine.dialect = good;
    machine.dialect.extension.clear();
    EXPECT_EQ(cam::template_problem(machine.dialect).value_or(""), "the file extension is missing");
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
