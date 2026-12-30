// Wires, solder bridges and strip cuts on proto boards, what they make of the circuit, and the connections still open (R-ELEC-006,
// R-ELEC-007).
#include "core/electronics/netlist.h"
#include "core/electronics/wiring.h"
#include "core/json.h"
#include "core/model.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "night_light.h"
#include "proto_work.h"
#include "timing.h"

namespace {

using namespace proto_work;

struct Wires : Proto {
    std::string wire(const std::string &from, const std::string &to, const std::string &more = "") {
        return run(make("add_wire", R"({"layout":"layout-1","from":")" + from + R"(","to":")" + to + "\"" + (more.empty() ? "" : "," + more) + "}"));
    }
    std::string between(const char *command, const std::string &from, const std::string &to) {
        return run(make(command, R"({"layout":"layout-1","from":")" + from + R"(","to":")" + to + "\"}"));
    }
    std::string bridge(const std::string &pads) { return run(make("solder_bridge", R"({"layout":"layout-1","holes":[)" + pads + "]}")); }
    std::string cut(const std::string &hole) { return run(make("cut_strip", R"({"layout":"layout-1","hole":")" + hole + "\"}")); }
    std::string rail(const std::string &name, const std::string &net) {
        return run(make("set_rail_net", R"({"layout":"layout-1","rail":")" + name + R"(","net":")" + net + "\"}"));
    }

    /** The parts of the night light where the tutorial puts them, with the top rails on 5V and GND. */
    void tutorial(bool with_button = true) {
        circuit();
        EXPECT_EQ(add("breadboard-half"), "ok");
        put("U1", R"("hole":"d1")");
        put("R1", R"("hole":"b18","to_hole":"b22")");
        put("D1", R"("hole":"c22","to_hole":"c25")");
        if (with_button)
            put("S1", R"("hole":"e27")");
        put("LDR1", R"("hole":"h21","to_hole":"h19")");
        put("R2", R"("hole":"i19","to_hole":"-19")");
        EXPECT_EQ(rail("+", "net-1"), "ok");
        EXPECT_EQ(rail("-", "net-6"), "ok");
    }

    int unmade() const { return int(number(view("proto_board"), "unmade")); }
    std::vector<std::string> open_nets() const {
        std::vector<std::string> result;
        for (const auto &one : list(view("proto_board"), "connections"))
            if (!*one.member("made")->as<bool>())
                result.push_back(text(one, "shown"));
        return result;
    }
    std::string net_of(const std::string &pin) const {
        for (const auto &net : model().netlist->nets)
            if (std::ranges::find(net.pins, pin) != net.pins.end())
                return net.id;
        return {};
    }
    std::set<std::string> joined(const std::string &hole) const { return names(view("joined_holes", R"("hole":")" + hole + "\"")); }
};

} // namespace

// --- R-ELEC-006

TEST(ProtoWires, AWireConnectsAndTheCircuitFollows) {
    Wires work;
    EXPECT_EQ(work.add("breadboard-half"), "ok");
    work.put("arduino-nano", R"("hole":"d1")");
    work.put("resistor", R"("hole":"c18","to_hole":"c22")");
    ASSERT_TRUE(work.model().netlist->nets.empty());
    EXPECT_EQ(work.wire("b7", "e18", R"("bends":["b18"],"style":"flat")"), "ok");
    const auto wire = list(work.view("proto_board"), "wires").front();
    EXPECT_NEAR(number(wire, "length"), 1.4, 1e-9);
    const auto net = work.net_of("R1.1");
    ASSERT_FALSE(net.empty());
    ASSERT_EQ(work.model().netlist->nets.size(), 1u);
    const auto pins = work.model().netlist->nets.front().pins;
    ASSERT_EQ(pins.size(), 2u);
    const auto of_nano = *std::ranges::find_if(pins, [](const std::string &pin) { return pin.starts_with("U1."); });
    EXPECT_EQ(work.unmade(), 0);

    const auto before = work.file();
    EXPECT_TRUE(starts(work.wire("a7", "d18"), "already_joined"));
    EXPECT_TRUE(starts(work.wire("b7", "a30"), "hole_used"));
    EXPECT_TRUE(starts(work.wire("c18", "a30"), "hole_used"));
    EXPECT_NE(work.wire("z7", "a30"), "ok");
    EXPECT_EQ(work.file(), before);

    EXPECT_EQ(work.between("delete_wire", "e18", "b7"), "ok"); // either way round
    EXPECT_EQ(work.net_of("R1.1"), net);
    EXPECT_EQ(work.net_of(of_nano), net);
    EXPECT_EQ(work.unmade(), 1);
    EXPECT_EQ(work.between("remove_connection", of_nano, "R1.1"), "ok");
    EXPECT_EQ(work.net_of("R1.1"), "");
    EXPECT_EQ(work.net_of(of_nano), "");
    EXPECT_EQ(work.unmade(), 0);
    work.document.undo();
    EXPECT_EQ(work.unmade(), 1);
}

TEST(ProtoWires, TwoNamedNetsAreNotJoined) {
    Wires work;
    work.tutorial();
    const auto before = work.file();
    const auto refused = work.wire("+3", "-3");
    EXPECT_TRUE(starts(refused, "net_name_conflict")) << refused;
    EXPECT_NE(refused.find("5V and GND"), std::string::npos) << refused;
    EXPECT_EQ(work.file(), before);
}

TEST(ProtoWires, AWireBringsAPinIntoTheNetOfARail) {
    Wires work;
    work.tutorial();
    EXPECT_EQ(work.net_of("U1.D2"), "net-2");
    EXPECT_EQ(work.add("milled", R"("width":80,"height":60)"), "ok");
    work.put("resistor", R"("hole":"a24","to_hole":"a30")");
    EXPECT_EQ(work.net_of("R3.2"), "");
    EXPECT_EQ(work.wire("b30", "-25"), "ok");
    EXPECT_EQ(work.net_of("R3.2"), "net-6");
    EXPECT_EQ(text(list(work.view("proto_board"), "wires").front(), "colour"), "black");
}

TEST(ProtoWires, FlatWiresComeInSteps) {
    Wires work;
    EXPECT_EQ(work.add("breadboard-half"), "ok");
    EXPECT_EQ(work.wire("a1", "b3"), "ok"); // 0.224 in
    EXPECT_EQ(work.wire("a5", "a8"), "ok");
    EXPECT_EQ(work.wire("a10", "a12", R"("style":"flexible")"), "ok");
    const auto wires = list(work.view("proto_board"), "wires");
    EXPECT_NEAR(number(wires[0], "length"), 0.3, 1e-9);
    EXPECT_NEAR(number(wires[1], "length"), 0.3, 1e-9);
    EXPECT_FALSE(wires[2].member("length")->as<double>());
    EXPECT_EQ(text(wires[0], "colour"), "grey");
}

TEST(ProtoWires, ColoursStayWithTheirNets) {
    Wires work;
    work.tutorial();
    std::map<std::string, std::string> colours;
    for (const auto &net : work.model().netlist->nets)
        colours[net.name] = core::electronics::wire_colour(&net);
    EXPECT_EQ(colours["5V"], "red");
    EXPECT_EQ(colours["GND"], "black");
    EXPECT_EQ((std::set<std::string>{colours["5V"], colours["GND"], colours["D2"], colours["D9"], colours["A0"], "grey"}).size(), 6u);
    const auto read = core::from_json(*json::parse(work.file()));
    for (const auto &net : std::get<core::Model>(read).netlist->nets)
        EXPECT_EQ(core::electronics::wire_colour(&net), colours[net.name]);
}

TEST(ProtoWires, SolderBridges) {
    Wires work;
    EXPECT_EQ(work.add("perfboard", R"("columns":24,"rows":18)"), "ok");
    const auto joined = [&](const std::string &a, const std::string &b) {
        const auto wiring = core::electronics::wiring_of(nullptr, work.layout());
        return wiring.island_of(a) == wiring.island_of(b);
    };
    EXPECT_EQ(work.bridge(R"("c3","c4")"), "ok");
    EXPECT_TRUE(joined("c3", "c4"));
    EXPECT_EQ(work.joined("c3").size(), 2u);
    EXPECT_EQ(work.bridge(R"("c4","c3")"), "ok");
    EXPECT_FALSE(joined("c3", "c4"));
    const auto before = work.file();
    EXPECT_TRUE(starts(work.bridge(R"("c3","c5")"), "not_adjacent"));
    EXPECT_TRUE(starts(work.bridge(R"("c3","d4")"), "not_adjacent"));
    EXPECT_NE(work.bridge(R"("c3")"), "ok");
    EXPECT_NE(work.cut("c3"), "ok");
    EXPECT_EQ(work.file(), before);
    // A trail of solder is one step, and leaves the bridges that are there.
    EXPECT_EQ(work.bridge(R"("c4","c5")"), "ok");
    EXPECT_EQ(work.bridge(R"("c3","c4","c5","d5")"), "ok");
    EXPECT_EQ(work.layout().bridges.size(), 3u);
    EXPECT_TRUE(joined("c3", "d5"));
    work.document.undo();
    EXPECT_EQ(work.layout().bridges.size(), 1u);

    for (const auto *type : {"breadboard-mini", "stripboard"}) {
        Wires other;
        EXPECT_EQ(other.add(type, type == std::string("stripboard") ? R"("columns":24,"rows":10)" : ""), "ok");
        EXPECT_NE(other.bridge(R"("a1","a2")"), "ok") << type;
    }
}

TEST(ProtoWires, StripCuts) {
    Wires work;
    EXPECT_EQ(work.add("stripboard", R"("columns":24,"rows":10)"), "ok");
    EXPECT_EQ(work.cut("c10"), "ok");
    EXPECT_EQ(work.joined("c1").size(), 9u);
    EXPECT_EQ(work.joined("c11").size(), 14u);
    EXPECT_FALSE(work.joined("c11").count("c10"));
    // Nothing goes into a cut hole, from above or below.
    EXPECT_TRUE(starts(work.wire("c10", "d1"), "hole_used"));
    EXPECT_TRUE(starts(work.wire("c10", "d1", R"("side":"bottom")"), "hole_used"));
    EXPECT_TRUE(starts(work.place("resistor", R"("hole":"c10","to_hole":"f10")"), "hole_used"));
    EXPECT_EQ(work.cut("c10"), "ok");
    EXPECT_EQ(work.joined("c1").size(), 24u);
    work.put("resistor", R"("hole":"c4","to_hole":"d8")");
    EXPECT_TRUE(starts(work.cut("c4"), "hole_used"));
    EXPECT_NE(work.cut("z4"), "ok");
}

TEST(ProtoWires, AStripThatIsWholeAgainConnectsLikeAWire) {
    Wires work;
    EXPECT_EQ(work.add("stripboard", R"("columns":24,"rows":10)"), "ok");
    EXPECT_EQ(work.cut("c10"), "ok");
    work.put("resistor", R"("hole":"c4","to_hole":"f4")");
    work.put("resistor", R"("hole":"c14","to_hole":"f14")");
    work.good(make("add_net", R"({"name":"IN","role":"signal","pins":["R1.1"]})"));
    work.good(make("add_net", R"({"name":"OUT","role":"signal","pins":["R2.1"]})"));
    const auto before = work.file();
    EXPECT_TRUE(starts(work.cut("c10"), "net_name_conflict"));
    EXPECT_EQ(work.file(), before);
    work.document.undo(); // OUT
    EXPECT_EQ(work.cut("c10"), "ok");
    EXPECT_EQ(work.net_of("R2.1"), work.net_of("R1.1"));
}

// #119 refuses this until the strips under the Nano are cut.
TEST(ProtoWires, ANanoOnAStripboardWithItsStripsCut) {
    Wires work;
    EXPECT_EQ(work.add("stripboard", R"("columns":24,"rows":18)"), "ok");
    const std::string place = R"("hole":"b4","rotation":0)";
    const auto refused = work.place("arduino-nano", place);
    ASSERT_NE(refused, "ok");
    const auto legs = list(work.view("hole_preview", R"("library":"arduino-nano",)" + place), "legs");
    ASSERT_EQ(legs.size(), 30u);
    // The two legs in each strip are 0.6 in apart; the strip is cut in the hole in the middle between them.
    std::map<char, std::vector<int>> strips;
    for (const auto &leg : legs) {
        const auto hole = text(leg, "hole");
        strips[hole.front()].push_back(std::stoi(hole.substr(1)));
    }
    ASSERT_EQ(strips.size(), 15u);
    for (const auto &[strip, columns] : strips) {
        ASSERT_EQ(columns.size(), 2u);
        EXPECT_NE(work.place("arduino-nano", place), "ok") << strip; // one whole strip is enough to refuse it
        EXPECT_EQ(work.cut(strip + std::to_string((columns[0] + columns[1]) / 2)), "ok");
    }
    EXPECT_EQ(work.place("arduino-nano", place), "ok");
    EXPECT_TRUE(list(work.view("proto_board"), "extras").empty());
}

TEST(ProtoWires, WiresBelowReachPadsWithLegs) {
    Wires work;
    EXPECT_EQ(work.add("perfboard", R"("columns":24,"rows":18)"), "ok");
    work.put("resistor", R"("hole":"c4","to_hole":"c8")");
    work.put("resistor", R"("hole":"f4","to_hole":"f8")");
    EXPECT_TRUE(starts(work.wire("c4", "f4"), "hole_used"));
    EXPECT_EQ(work.wire("c4", "f4", R"("side":"bottom")"), "ok");
    EXPECT_EQ(work.net_of("R1.1"), work.net_of("R2.1"));
    EXPECT_NE(work.net_of("R1.1"), "");
    EXPECT_EQ(work.unmade(), 0);
    // The wire is on the other side, so the hole beside it stays free, and the side is kept in the file.
    const auto read = core::from_json(*json::parse(work.file()));
    ASSERT_TRUE(std::holds_alternative<core::Model>(read));
    EXPECT_TRUE(std::get<core::Model>(read).layouts.front()->wires.front().below);
    EXPECT_EQ(json::write(core::to_json(std::get<core::Model>(read))), work.file());
    Wires bread;
    EXPECT_EQ(bread.add("breadboard-mini"), "ok");
    EXPECT_NE(bread.wire("a1", "a3", R"("side":"bottom")"), "ok");
}

// A board may join what the circuit keeps apart, by a change of the circuit after the wire: it is told, and nothing is changed.
TEST(ProtoWires, AShortIsToldAndTheCircuitStays) {
    Wires work;
    work.tutorial();
    EXPECT_EQ(work.wire("b12", "+12"), "ok");
    EXPECT_TRUE(list(work.view("proto_board"), "extras").empty());
    const auto wired = work.with([](core::electronics::Layout &layout) {
        auto &wire = layout.wires.emplace_back();
        wire.from = "+3";
        wire.to = "-3";
    });
    const auto extras = list(Proto::answer(wired, "proto_board"), "extras");
    ASSERT_EQ(extras.size(), 1u);
    EXPECT_EQ(text(extras.front(), "kind"), "wire");
    EXPECT_EQ(number(extras.front(), "place"), 1);
    const std::set<std::string> joined{text(extras.front(), "one"), text(extras.front(), "other")};
    EXPECT_EQ(joined, (std::set<std::string>{"5V", "GND"}));
}

TEST(ProtoWires, RemovingAConnectionPartsANet) {
    Wires work;
    work.tutorial();
    ASSERT_EQ(work.net_of("D1.2"), "net-6");
    // The LED and the button hang on this one connection. GND keeps the side with the rail, and the two pins are a net of their own.
    const auto open = work.open_nets();
    EXPECT_EQ(work.between("remove_connection", "S1.2", "-"), "ok");
    EXPECT_NE(work.net_of("S1.2"), "net-6");
    EXPECT_NE(work.net_of("S1.2"), "");
    EXPECT_EQ(work.net_of("D1.2"), work.net_of("S1.2"));
    EXPECT_EQ(work.open_nets().size(), open.size() - 1);
    EXPECT_NE(work.between("remove_connection", "S1.2", "-"), "ok");
}

// --- R-ELEC-007

TEST(OpenConnections, TheNightLightBeforeItsWires) {
    Wires work;
    work.tutorial();
    EXPECT_EQ(work.unmade(), 9);
    EXPECT_EQ(work.open_nets(), (std::vector<std::string>{"5V", "5V", "D2", "D9", "A0", "GND", "GND", "GND", "GND"}));
    // In a net, the shortest is first.
    double before = 0;
    std::string net;
    for (const auto &one : list(work.view("proto_board"), "connections")) {
        if (*one.member("made")->as<bool>())
            continue;
        const auto &from = *one.member("from"), &to = *one.member("to");
        const double length = std::hypot(number(from, "x") - number(to, "x"), number(from, "y") - number(to, "y"));
        EXPECT_TRUE(text(one, "net") != net || length >= before - 1e-9);
        net = text(one, "net");
        before = length;
    }

    Wires without;
    without.tutorial(false);
    const auto open = without.open_nets();
    EXPECT_EQ(std::ranges::count(open, "D2"), 0);
    EXPECT_EQ(std::ranges::count(open, "GND"), 3);
}

TEST(OpenConnections, WiresMakeThemOneByOne) {
    Wires work;
    work.tutorial();
    EXPECT_EQ(work.wire("b12", "+12"), "ok");
    EXPECT_EQ(work.unmade(), 8);
    const auto all = list(work.view("proto_board"), "connections");
    EXPECT_EQ(std::ranges::count_if(all, [](const Value &one) { return *one.member("made")->as<bool>() && text(one, "shown") == "5V"; }), 1);
}

// C7: 30 parts with 60 connections on a full breadboard.
TEST(OpenConnections, FastEnoughWhileWiring) {
    Wires work;
    EXPECT_EQ(work.add("breadboard-full"), "ok");
    for (int i = 0; i < 30; ++i) {
        const auto column = std::to_string((i % 15) * 4 + 1), end = std::to_string((i % 15) * 4 + 4);
        const std::string row = i < 15 ? "c" : "h";
        work.put("resistor", R"("hole":")" + row + column + R"(","to_hole":")" + row + end + "\"");
    }
    // 60 pins on two rails.
    EXPECT_EQ(work.run(make("add_net", R"({"name":"5V","role":"supply","pins":[]})")), "ok");
    EXPECT_EQ(work.run(make("add_net", R"({"name":"GND","role":"ground","pins":[]})")), "ok");
    for (int i = 1; i <= 30; ++i) {
        work.good(make("add_to_net", R"({"net":"net-1","pin":"R)" + std::to_string(i) + R"(.1"})"));
        work.good(make("add_to_net", R"({"net":"net-2","pin":"R)" + std::to_string(i) + R"(.2"})"));
    }
    EXPECT_EQ(work.rail("+", "net-1"), "ok");
    EXPECT_EQ(work.rail("-", "net-2"), "ok");
    ASSERT_EQ(work.unmade(), 60);
    const double median = timing::best_within(50, [&] {
        std::vector<double> times;
        for (int i = 0; i < 100; ++i) {
            const auto before = std::chrono::steady_clock::now();
            EXPECT_EQ(i % 2 ? work.between("delete_wire", "a1", "+1") : work.wire("a1", "+1"), "ok");
            const auto view = core::electronics::wiring_of(work.model().netlist.get(), work.layout());
            times.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - before).count());
            EXPECT_EQ(std::ranges::count(view.connections, false, &core::electronics::Connection::made), i % 2 ? 60 : 59);
        }
        std::ranges::sort(times);
        return times[times.size() / 2];
    });
    std::printf("a wire on a board of 30 parts with 60 connections: median %.3f ms\n", median);
    if (timing::SLOW_BUILD.empty() && !timing::SIMULATOR) {
        EXPECT_LE(median, 50 * timing::slower());
    }
}
