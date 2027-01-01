// The controller board that is ready to insert, and the suggestion of KiCad (R-ELEC-013).
#include "core/electronics/board.h"
#include "core/electronics/netlist.h"
#include "core/modules.h"

#include <algorithm>
#include <set>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "board_work.h"

namespace {

using board_work::Boarded;
using board_work::Drawn;
using board_work::list;
using board_work::number;
using board_work::text;
using commands::make;
using core::electronics::Net;
using core::electronics::Netlist;

constexpr const char *CONTROLLER = R"({"template":"game-controller"})";

const Net *net_with(const Netlist &netlist, const std::string &pin) { return core::electronics::net_of(netlist, pin); }

std::string pin_on(const Net &net, const std::string &part) {
    const auto found = std::ranges::find_if(net.pins, [&](const std::string &pin) { return pin.starts_with(part + "."); });
    return found == net.pins.end() ? "" : found->substr(part.size() + 1);
}

struct Controller : Boarded {
    Controller() {
        good(make("add_net", R"({"name":"5V","role":"supply"})"));
        good(make("add_net", R"({"name":"GND"})"));
        good(make("insert_board_template", CONTROLLER));
    }
    const Netlist &netlist() const { return *model().netlist; }
    std::vector<std::string> named(const std::string &library) const {
        std::vector<std::string> all;
        for (const auto &part : netlist().parts)
            if (part.library == library)
                all.push_back(part.designator);
        return all;
    }
};

// R-ELEC-013.TC-1 (C1, C2, C3): it is routed, and its ground is the one of the project.
TEST(board_template, comes_routed_into_a_project_with_nets) {
    const Controller work;
    EXPECT_EQ(work.kinds(), std::vector<std::string>());
    EXPECT_EQ(list(work.view("board_check"), "unrouted").size(), 0U);
    const auto board = work.view("board");
    EXPECT_EQ(number(board, "open"), 0);
    EXPECT_EQ(number(board, "copper"), 2);
    EXPECT_EQ(list(board, "extras").size(), 0U);
    EXPECT_NEAR(number(*board.member("rules"), "width"), 0.6, 1e-9);
    EXPECT_NEAR(number(*board.member("rules"), "clearance"), 0.4, 1e-9);
    for (const auto &trace : list(board, "traces")) {
        EXPECT_GE(number(trace, "width"), 0.6 - 1e-9);
        EXPECT_FALSE(*trace.member("locked")->as<bool>());
    }
    std::vector<std::string> names;
    for (const auto &net : work.netlist().nets)
        names.push_back(net.name);
    EXPECT_EQ(std::ranges::count(names, "5V"), 1);
    EXPECT_EQ(std::ranges::count(names, "GND"), 1);
    EXPECT_EQ(std::set<std::string>(names.begin(), names.end()).size(), names.size());
}

// R-ELEC-013.TC-1 (C1): every control has a pin of its own on the Pi, the axes through the ADC.
TEST(board_template, every_control_has_a_pin) {
    const Controller work;
    const auto &netlist = work.netlist();
    const auto pi = work.named("raspberry-pi-zero-2-w").at(0), adc = work.named("ads1115-adc").at(0), stick = work.named("analog-stick").at(0);
    const auto *ground = net_with(netlist, adc + ".GND1");
    ASSERT_NE(ground, nullptr);
    EXPECT_EQ(ground->name, "GND");
    const auto switches = work.named("tactile-button");
    ASSERT_EQ(switches.size(), 10U);
    std::set<std::string> values, pins;
    for (const auto &one : switches) {
        const auto *signal = net_with(netlist, one + ".1");
        ASSERT_NE(signal, nullptr) << one;
        EXPECT_EQ(signal->pins.size(), 2U) << signal->name;
        pins.insert(pin_on(*signal, pi));
        EXPECT_EQ(net_with(netlist, one + ".2"), ground) << one;
        values.insert(core::electronics::part_named(netlist, one)->value);
    }
    EXPECT_EQ(pins, (std::set<std::string>{"26", "29", "31", "32", "33", "35", "36", "37", "38", "40"})); // general pins of the Pi
    EXPECT_EQ(values, (std::set<std::string>{"A", "B", "Down", "Left", "Right", "Select", "Start", "Up", "X", "Y"}));
    for (const auto &[axis, input] : {std::pair("VR1-2", "AIN0"), std::pair("VR2-2", "AIN1")})
        EXPECT_EQ(net_with(netlist, stick + "." + axis), net_with(netlist, adc + "." + input)) << axis;
    EXPECT_EQ(net_with(netlist, adc + ".SDA"), net_with(netlist, pi + ".3"));
    EXPECT_EQ(net_with(netlist, adc + ".SCL"), net_with(netlist, pi + ".5"));
    // The inputs of the ADC stay below its supply: both ends of the stick hang on the same 3.3 V as it.
    for (const auto &pin : {adc + ".VIN", stick + ".VR1-1", stick + ".VR2-1"})
        EXPECT_EQ(net_with(netlist, pin), net_with(netlist, pi + ".1")) << pin;
    EXPECT_NE(net_with(netlist, adc + ".VIN"), ground);
}

// R-ELEC-013.TC-1 (C3): what is inserted is the member's own; the next one is as the first was, with names and IDs of its own.
TEST(board_template, a_changed_board_does_not_change_the_next_one) {
    Controller work;
    const auto first = work.named("tactile-button").at(0);
    const auto before = work.layout().placements.front().spot->at;
    work.put("place_on_board", R"("part":")" + first + R"(","x":0,"y":30)");
    work.good(make("insert_board_template", CONTROLLER));
    ASSERT_EQ(work.model().layouts.size(), 2U);
    const auto &second = *work.model().layouts.back();
    EXPECT_EQ(second.placements.front().spot->at.x, before.x);
    EXPECT_EQ(second.placements.front().spot->at.y, before.y);
    EXPECT_EQ(work.layout().placements.front().spot->at.y, 30);
    std::set<std::string> ids, names;
    std::size_t count = 0;
    for (const auto &layout : work.model().layouts)
        for (const auto &trace : layout->board.traces) {
            ids.insert(trace.id);
            ++count;
        }
    EXPECT_GT(count, 0U);
    EXPECT_EQ(ids.size(), count);
    for (const auto &net : work.netlist().nets)
        EXPECT_TRUE(names.insert(net.name).second) << net.name;
    EXPECT_NE(net_with(work.netlist(), "S1.1"), net_with(work.netlist(), "S11.1"));
    EXPECT_EQ(net_with(work.netlist(), "S1.2"), net_with(work.netlist(), "S11.2")); // one ground
    ASSERT_NE(net_with(work.netlist(), "U4.1"), nullptr);
    EXPECT_NE(net_with(work.netlist(), "U2.1"), net_with(work.netlist(), "U4.1")); // two supplies stay apart
}

TEST(board_template, one_undo_takes_it_away) {
    Boarded work;
    work.good(make("insert_board_template", CONTROLLER));
    ASSERT_EQ(work.model().layouts.size(), 1U);
    work.document.undo();
    EXPECT_TRUE(work.model().layouts.empty());
    EXPECT_EQ(work.run(make("insert_board_template", R"({"template":"no-such-board"})")).find("ok"), std::string::npos);
}

// R-ELEC-013.C4: more than 50 connections of the parts on this board; a no is kept with the board.
TEST(board_template, kicad_is_suggested_above_fifty_connections) {
    Drawn work(R"("width":200,"height":200)");
    const auto connect = [&](int from, int to) {
        for (int i = from; i < to; ++i) {
            work.part("tactile-button", -90 + 12 * (i % 15), -90 + 12 * (i / 15));
            const auto part = "S" + std::to_string(i + 1);
            work.good(make("connect_pins", R"({"from":")" + part + R"(.1","to":")" + part + R"(.2"})"));
        }
    };
    connect(0, 50);
    EXPECT_EQ(number(work.view("board"), "too_many"), 0);
    connect(50, 51);
    EXPECT_EQ(number(work.view("board"), "too_many"), 51);
    work.put("take_off_board", R"("part":"S1")"); // it stays in the circuit, but its connection is none of this board
    EXPECT_EQ(number(work.view("board"), "too_many"), 0);
    connect(51, 53);
    EXPECT_EQ(number(work.view("board"), "too_many"), 52);
    work.good(make("decline_kicad", R"({"layout":"layout-1"})"));
    connect(53, 58);
    EXPECT_EQ(number(work.view("board"), "too_many"), 0);
    const auto kept = core::electronics::to_json(work.layout().board);
    const auto read = core::electronics::board_of(&kept);
    EXPECT_TRUE(std::get<core::electronics::Board>(read).stays_here);
}

} // namespace
