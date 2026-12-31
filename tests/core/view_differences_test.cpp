// One circuit on a breadboard and on a milled board: what is changed in one leaves the other as it is, which shows the difference
// (R-ELEC-014 C4, C5).
#include "core/electronics/boards.h"
#include "core/electronics/netlist.h"
#include "core/json.h"
#include "core/model.h"
#include "core/schema.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "proto_work.h"
#include "routed.h"

namespace {

using namespace proto_work;

/** The night light complete on a breadboard, layout-1, and routed on a milled board, layout-2. */
struct Both : Proto {
    explicit Both(bool with_circuit = true) {
        if (!with_circuit)
            return;
        circuit();
        EXPECT_EQ(add("breadboard-half"), "ok");
        put("U1", R"("hole":"d1")");
        put("R1", R"("hole":"b18","to_hole":"b22")");
        put("D1", R"("hole":"c22","to_hole":"c25")");
        put("S1", R"("hole":"e27")");
        put("LDR1", R"("hole":"h21","to_hole":"h19")");
        put("R2", R"("hole":"i19","to_hole":"-19")");
        for (const auto *rail : {R"("rail":"+","net":"net-1")", R"("rail":"-","net":"net-6")"})
            EXPECT_EQ(run(make("set_rail_net", R"({"layout":"layout-1",)" + std::string(rail) + "}")), "ok");
        while (unmade() > 0) {
            const auto open = connection(false);
            const auto before = unmade();
            if (!wired(text(*open.member("from"), "hole"), text(*open.member("to"), "hole")) || unmade() >= before)
                throw std::runtime_error("the breadboard cannot be finished");
        }
        EXPECT_EQ(add("milled", R"("width":100,"height":70)"), "ok");
        for (const auto *part : {R"("part":"U1","x":0,"y":20,"rotation":90)", R"("part":"R1","x":-35,"y":-12)", R"("part":"R2","x":-17,"y":-12)",
                                 R"("part":"D1","x":2,"y":-12)", R"("part":"S1","x":20,"y":-12)", R"("part":"LDR1","x":-25,"y":-25)"})
            EXPECT_EQ(run(make("place_on_board", R"({"layout":"layout-2",)" + std::string(part) + "}")), "ok") << part;
        for (auto trace = routed::next_trace(model(), layout(1)); !trace.empty(); trace = routed::next_trace(model(), layout(1)))
            good(trace);
    }

    std::string wire(const std::string &from, const std::string &to) {
        return run(make("add_wire", R"({"layout":"layout-1","from":")" + from + R"(","to":")" + to + "\"}"));
    }
    /** A wire between holes that are joined with these and free. */
    bool wired(const std::string &from, const std::string &to) {
        const auto joined = [&](const std::string &hole) { return names(view("joined_holes", R"("hole":")" + hole + "\"")); };
        const auto ends = joined(to);
        return std::ranges::any_of(joined(from), [&](const std::string &one) { return std::ranges::any_of(ends, [&](const std::string &other) { return wire(one, other) == "ok"; }); });
    }
    /** The first connection of the breadboard that is made, or is not. */
    Value connection(bool made) const {
        for (const auto &one : list(view("proto_board"), "connections"))
            if (*one.member("made")->as<bool>() == made)
                return one;
        throw std::runtime_error("no such connection");
    }
    int unmade() const { return int(number(view("proto_board"), "unmade")); }
    Value milled() const {
        const auto args = *json::parse(R"({"layout":"layout-2"})");
        for (const auto &one : core::electronics::board_apart_views())
            if (std::string("board") == one.name) {
                auto answer = one.read(model(), args, {});
                EXPECT_EQ(schema::check(answer, *schema::definition("view:board")).value_or(""), "") << json::write(answer).substr(0, 2000);
                return answer;
            }
        throw std::runtime_error("no view board");
    }
    std::string copper() const { return json::write(core::electronics::to_json(layout(1).board)); }
    std::string remove(const std::string &from, const std::string &to) {
        return run(make("remove_connection", R"({"layout":"layout-1","from":")" + from + R"(","to":")" + to + "\"}"));
    }
};

} // namespace

// R-ELEC-014 TC-1
TEST(view_differences, one_circuit_two_boards) {
    Both work;
    ASSERT_EQ(work.unmade(), 0);
    ASSERT_EQ(number(work.milled(), "open"), 0);
    ASSERT_TRUE(list(work.milled(), "extras").empty());
    const auto copper = work.copper();

    ASSERT_EQ(work.remove("U1.A0", "LDR1.2"), "ok");
    EXPECT_EQ(work.copper(), copper);
    const auto board = work.milled();
    EXPECT_EQ(number(board, "open"), 0);
    const auto extras = list(board, "extras");
    ASSERT_EQ(extras.size(), 1u);
    EXPECT_FALSE(*extras[0].member("nets")->as<bool>());
    EXPECT_TRUE(text(extras[0], "one") == "U1.A0" || text(extras[0], "other") == "U1.A0") << json::write(extras[0]);
    const auto traces = list(board, "traces");
    const auto trace = std::ranges::find_if(traces, [&](const Value &one) { return text(one, "id") == text(extras[0], "item"); });
    ASSERT_NE(trace, traces.end());
    EXPECT_EQ(text(*trace, "shown"), "A0");

    // The other way: a connection added on the board is an airwire of the breadboard, where nothing is added.
    work.put("resistor", R"("hole":"b26","to_hole":"b30")");
    work.good(make("place_on_board", R"({"layout":"layout-2","part":"R3","x":35,"y":-12})"));
    const auto unmade = work.unmade();
    const auto wires = work.layout(0).wires.size();
    ASSERT_EQ(work.run(make("connect_pins", R"({"from":"U1.D2","to":"R3.1"})")), "ok");
    EXPECT_EQ(work.unmade(), unmade + 1);
    EXPECT_EQ(work.layout(0).wires.size(), wires);
    EXPECT_EQ(number(work.milled(), "open"), 1);
    work.good(routed::next_trace(work.model(), work.layout(1)));
    EXPECT_EQ(number(work.milled(), "open"), 0);
    EXPECT_EQ(work.unmade(), unmade + 1);
}

// The net itself goes when its only connection is taken away: the trace stays, on no net, and is right again when the pins are joined.
TEST(view_differences, a_trace_outlives_its_net) {
    Both work(false);
    ASSERT_EQ(work.add("breadboard-half"), "ok");
    ASSERT_EQ(work.add("milled", R"("width":80,"height":60)"), "ok");
    work.put("resistor", R"("hole":"b2","to_hole":"b6")");
    work.put("resistor", R"("hole":"b12","to_hole":"b16")");
    const auto pins = R"({"from":"R1.1","to":"R2.1"})";
    work.good(make("connect_pins", pins));
    work.good(make("place_on_board", R"({"layout":"layout-2","part":"R1","x":0,"y":10})"));
    work.good(make("place_on_board", R"({"layout":"layout-2","part":"R2","x":0,"y":-10})"));
    work.good(routed::next_trace(work.model(), work.layout(1)));
    const auto drawn = work.layout(1).board.traces.at(0);
    ASSERT_EQ(number(work.milled(), "open"), 0);

    ASSERT_EQ(work.remove("R1.1", "R2.1"), "ok");
    EXPECT_TRUE(work.model().netlist->nets.empty());
    ASSERT_EQ(work.layout(1).board.traces.size(), 1u);
    EXPECT_EQ(work.layout(1).board.traces[0].points.size(), drawn.points.size());
    ASSERT_EQ(list(work.milled(), "extras").size(), 1u);
    EXPECT_EQ(text(list(work.milled(), "extras")[0], "item"), drawn.id);
    const auto read = core::from_json(*json::parse(work.file()));
    ASSERT_TRUE(std::holds_alternative<core::Model>(read));
    EXPECT_EQ(std::get<core::Model>(read).layouts.at(1)->board.traces.size(), 1u);

    work.good(make("connect_pins", pins));
    EXPECT_TRUE(list(work.milled(), "extras").empty());
    EXPECT_EQ(number(work.milled(), "open"), 0);
    EXPECT_EQ(text(list(work.milled(), "traces")[0], "net"), work.model().netlist->nets.at(0).id);
}
