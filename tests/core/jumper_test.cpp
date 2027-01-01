// Jumpers of a milled board (R-ELEC-018): where they go, what they join and how they become traces again.
#include "core/electronics/board_form.h"
#include "core/electronics/carrier.h"
#include "core/electronics/jumper_body.h"
#include "core/electronics/linked.h"
#include "core/files.h"
#include "core/library/parts_list.h"

#include <cmath>
#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "jumper_work.h"

namespace {

using namespace jumper_work;

double length(const Value &jumper) {
    const auto ends = places(jumper, "points");
    return std::hypot(ends[1].x - ends[0].x, ends[1].y - ends[0].y);
}

std::map<double, int> holes_of(const Drawn &work) {
    std::map<double, int> result;
    const auto form = core::electronics::form_of(work.model(), work.layout());
    for (const auto &hole : std::get<core::electronics::BoardForm>(form).holes)
        ++result[std::round(hole.shape.radius * 200) / 100];
    return result;
}

/** The lines of the parts list with a name, as `shown: note: count`. */
std::vector<std::string> bought(const Drawn &work, const std::string &name) {
    std::vector<std::string> result;
    for (const auto &row : list(core::library_commands::parts_list(work.model()), "rows"))
        if (text(row, "name").find(name) != std::string::npos)
            result.push_back(text(row, "shown") + ": " + text(row, "note") + ": " + std::to_string(int(number(row, "count"))));
    return result;
}

/** Two pads of one net with an area between them that no copper may be in, from the front edge to the rear one. */
struct Walled : Assisted {
    explicit Walled(double width) : Assisted(R"("width":80,"height":40,"copper":1)") {
        part("resistor", -25, 0);
        part("resistor", 25, 0);
        connect("R1.2", "R2.1");
        put("add_keep_out", board_work::points({{-width / 2, -20}, {width / 2, -20}, {width / 2, 20}, {-width / 2, 20}}));
    }
    std::size_t open() const { return list(view("board_check"), "unrouted").size(); }
    json::Array jumpers() const { return list(view("board"), "jumpers"); }
    Value plan() const { return view("jumper_plan", R"("from":"R1.2","to":"R2.1")"); }
    std::string make_of(const Value &plan) { return jumper_work::make_of(*this, plan); }
};

} // namespace

// trace: R-ELEC-018.TC-1, C1, C2, C3, C5, C7, R-ELEC-018.V1
TEST(jumper, joins_what_a_trace_cuts_off) {
    Cut work;
    ASSERT_EQ(work.open(), 1U);
    ASSERT_EQ(work.kinds(), std::vector<std::string>{});
    EXPECT_EQ(holes_of(work).at(0.9), 8);
    work.jump();
    EXPECT_EQ(work.open(), 0U);
    EXPECT_EQ(work.kinds(), std::vector<std::string>{});
    EXPECT_EQ(faults(work.view("board"), 70, 50), std::vector<std::string>{});
    for (const auto &[net, pieces] : groups(work.view("board")))
        EXPECT_EQ(pieces, 1U) << net;
    ASSERT_EQ(work.jumpers().size(), 1U);
    const auto jumper = work.jumpers()[0];
    EXPECT_EQ(text(jumper, "id"), "J1");
    EXPECT_EQ(text(jumper, "shown"), "5V");
    EXPECT_NEAR(length(jumper), 5.08, 1e-6); // past 0.6 mm of trace with 0.4 mm of gap on both sides, two rings of 2 mm need 3.4 mm
    EXPECT_EQ(number(jumper, "steps"), 2);
    EXPECT_EQ(number(jumper, "drill"), 0.9);
    EXPECT_EQ(number(jumper, "size"), 2);
    EXPECT_EQ(holes_of(work).at(0.9), 10);
    EXPECT_EQ(bought(work, "umper"), std::vector<std::string>{"0.2 in: J1: 1"});
    // One step takes it away with the traces that lead to it.
    EXPECT_TRUE(work.document.undo());
    EXPECT_TRUE(work.jumpers().empty());
    EXPECT_EQ(work.open(), 1U);
    EXPECT_TRUE(work.document.redo());
    EXPECT_EQ(work.open(), 0U);
}

// trace: R-ELEC-018.C3
TEST(jumper, is_as_short_as_the_rules_allow) {
    // Two rings of 2 mm on both sides of the area: 2.54, 5.08, 7.62 and 10.16 mm.
    for (const auto &[width, steps] : std::vector<std::pair<double, double>>{{0.2, 1}, {2.5, 2}, {4, 3}, {6.5, 4}}) {
        Walled work(width);
        const auto found = work.plan();
        ASSERT_EQ(text(found, "problem"), "") << width;
        EXPECT_EQ(number(found, "steps"), steps) << width;
        ASSERT_EQ(work.make_of(found), "ok");
        EXPECT_EQ(work.kinds(), std::vector<std::string>{});
        EXPECT_EQ(work.open(), 0U);
    }
}

// trace: R-ELEC-018.C2
TEST(jumper, takes_the_place_of_a_trace) {
    Cut work(false);
    ASSERT_EQ(work.apply(work.suggest("net-4"), "net-4"), "ok");
    std::string trace;
    for (const auto &one : list(work.view("board"), "traces"))
        if (text(one, "net") == "net-4")
            trace = text(one, "id");
    const auto open = work.open();
    const auto named = R"("trace":")" + trace + "\"";
    const auto found = work.plan(named);
    ASSERT_EQ(text(found, "problem"), "");
    ASSERT_EQ(work.make_of(found, named + ","), "ok");
    EXPECT_EQ(work.open(), open);
    EXPECT_EQ(text(work.jumpers().at(0), "net"), "net-4");
    EXPECT_EQ(work.kinds(), std::vector<std::string>{});
    EXPECT_THROW((void)work.trace(trace), std::runtime_error);
}

// trace: R-ELEC-018.TC-2, C4
TEST(jumper, is_refused_where_two_inches_do_not_reach) {
    Assisted work(R"("width":100,"height":40,"copper":1)");
    work.part("resistor", -41, 0);
    work.part("resistor", 41, 0);
    work.connect("R1.2", "R2.1");
    work.put("add_keep_out", board_work::points({{-31.75, -20}, {31.75, -20}, {31.75, 20}, {-31.75, 20}}));
    const auto before = json::write(work.view("board"));
    const auto found = work.view("jumper_plan", R"("from":"R1.2","to":"R2.1")");
    EXPECT_NE(text(found, "problem").find("2.0 in"), std::string::npos) << text(found, "problem");
    EXPECT_FALSE(found.member("jumper"));
    EXPECT_EQ(json::write(work.view("board")), before);
}

// trace: R-ELEC-018.TC-2, C6, C7
TEST(jumper, becomes_a_resistor_when_its_leads_reach) {
    Walled work(2.5);
    ASSERT_EQ(work.make_of(work.plan()), "ok");
    ASSERT_EQ(work.on("change_jumper", R"("jumper":"J1","part":"resistor")"), "ok");
    const auto one = work.jumpers().at(0);
    EXPECT_EQ(text(one, "id"), "R3"); // the circuit has R1 and R2
    EXPECT_EQ(work.open(), 0U);
    EXPECT_EQ(work.kinds(), std::vector<std::string>{});
    EXPECT_TRUE(bought(work, "umper").empty());
    EXPECT_EQ(bought(work, "0 Ω"), std::vector<std::string>{"0.2 in: R3: 1"});
    EXPECT_EQ(work.body("board_component-4").name, "R3 0 Ω resistor");
    ASSERT_EQ(work.on("change_jumper", R"("jumper":"R3","part":"wire")"), "ok");
    EXPECT_EQ(text(work.jumpers().at(0), "id"), "J1");

    Assisted tight(R"("width":60,"height":40,"copper":1)");
    tight.part("resistor", -15, 0);
    tight.part("resistor", 15, 10);
    tight.connect("R1.2", "R2.1");
    tight.put("add_jumper", R"("net":")" + tight.net_of("R1.2") + R"(","x":0,"y":-8,"steps":1)");
    const auto before = json::write(tight.view("board"));
    EXPECT_NE(tight.on("change_jumper", R"("jumper":"J1","part":"resistor")").find("0.2 to 1.2 in"), std::string::npos);
    EXPECT_EQ(json::write(tight.view("board")), before);
}

// trace: R-ELEC-018.TC-2, C8, C11
TEST(jumper, is_a_wire_above_the_board_and_no_part_of_the_circuit) {
    Cut work;
    const auto circuit = json::write(core::electronics::to_json(*work.model().netlist));
    work.jump();
    EXPECT_EQ(json::write(core::electronics::to_json(*work.model().netlist)), circuit); // what the schematic and the breadboard are drawn from
    EXPECT_EQ(work.body("board_component-7").name, "J1 jumper");
    const auto wire = work.measures("board_component-7");
    EXPECT_NEAR(wire.high.z, 1.6 + 1 + 0.644, 1e-6);
    EXPECT_LT(wire.low.z, 0); // its legs go through
    EXPECT_NEAR(std::max(wire.high.x - wire.low.x, wire.high.y - wire.low.y), 5.08 + 0.644, 1e-6);
}

// A case around the board (R-ELEC-026 C4) leaves room for the wire and for the resistor in its place, which are as high as their bodies.
TEST(jumper, has_its_room_in_a_case) {
    Walled work(2.5);
    ASSERT_EQ(work.make_of(work.plan()), "ok");
    for (const std::string part : {"wire", "resistor"}) {
        if (part == "resistor")
            ASSERT_EQ(work.on("change_jumper", R"("jumper":"J1","part":"resistor")"), "ok");
        const auto model = work.model();
        const double high = core::electronics::height_of(core::electronics::form_of(work.layout(), work.layout().board.jumpers.at(0)));
        EXPECT_NEAR(work.measures(part == "wire" ? "board_component-3" : "board_component-4").high.z, 1.6 + high, 1e-6) << part;
        for (const auto &feature : model.parts.at(0)->features)
            if (feature->type == "board") {
                const auto carrier = core::electronics::carrier_of(model, feature->id);
                ASSERT_TRUE(std::holds_alternative<core::electronics::Carrier>(carrier)) << part;
                EXPECT_GE(std::get<core::electronics::Carrier>(carrier).above, 1.6 + high - 1e-6) << part;
            }
    }
}

// trace: R-ELEC-018.TC-3, C9
TEST(jumper, becomes_copper_when_nothing_is_in_the_way) {
    Cut work;
    work.jump();
    const auto before = json::write(work.view("board"));
    const auto blocked = work.view("jumper_trace", R"("jumper":"J1")");
    EXPECT_EQ(text(blocked, "problem"), "");
    EXPECT_FALSE(*blocked.member("made")->as<bool>());
    ASSERT_EQ(list(blocked, "nets").size(), 1U) << json::write(blocked);
    EXPECT_EQ(*list(blocked, "nets")[0].as<std::string>(), "net-2");
    EXPECT_EQ(json::write(work.view("board")), before);

    work.put("delete_board_items", R"("items":[")" + work.d2() + "\"]");
    const auto free = work.view("jumper_trace", R"("jumper":"J1")");
    ASSERT_TRUE(*free.member("made")->as<bool>()) << json::write(free);
    ASSERT_EQ(work.on("make_trace", R"("jumper":"J1","change":)" + json::write(*free.member("change"))), "ok");
    EXPECT_TRUE(work.jumpers().empty());
    EXPECT_EQ(groups(work.view("board")).at("net-1"), 1U);
    EXPECT_EQ(work.open(), 1U); // D2
    EXPECT_EQ(work.kinds(), std::vector<std::string>{});
    for (const auto &part : work.model().parts)
        for (const auto &feature : part->features)
            EXPECT_NE(feature->name, "J1 jumper");
}

// trace: R-ELEC-018.C2, C5
TEST(jumper, is_known_to_the_design_check_and_to_route_assist) {
    Cut work;
    work.jump();
    // A piece of the trace of D2 that comes too near one of its pads.
    const auto pad = places(work.jumpers().at(0), "points")[1];
    work.put("add_trace", R"("layer":"bottom",)" + board_work::points({{pad.x - 0.5, -14}, {pad.x - 0.5, -14.45}, {pad.x + 0.5, -14.45}, {pad.x + 0.5, -14}}));
    EXPECT_FALSE(work.kinds().empty());
    EXPECT_TRUE(work.document.undo());
    // What is drawn anew keeps away from its pads and keeps what it joins.
    for (const auto &one : list(work.view("board"), "traces"))
        work.unlock(text(one, "id"));
    const auto tidy = work.suggest("");
    ASSERT_EQ(text(tidy, "problem"), "");
    if (!list(*tidy.member("change"), "traces").empty()) {
        ASSERT_EQ(work.apply(tidy, ""), "ok");
    }
    EXPECT_EQ(work.open(), 0U);
    EXPECT_EQ(faults(work.view("board"), 70, 50), std::vector<std::string>{});
    for (const auto &[net, pieces] : groups(work.view("board")))
        EXPECT_EQ(pieces, 1U) << net;
}

// trace: R-ELEC-018.C1
TEST(jumper, is_put_by_hand_and_its_pads_are_changed) {
    Cut work;
    EXPECT_NE(work.on("add_jumper", R"("net":"net-9","x":0,"y":-20)"), "ok");
    work.put("add_jumper", R"("net":"net-6","x":5,"y":-20,"rotation":90,"steps":1)");
    work.put("add_jumper", R"("net":"net-6","x":15,"y":-20)");
    ASSERT_EQ(work.jumpers().size(), 2U);
    EXPECT_NEAR(length(work.jumpers()[1]), 7.62, 1e-9);
    EXPECT_EQ(text(work.jumpers()[1], "id"), "J2");
    EXPECT_NEAR(places(work.jumpers()[0], "points")[1].y, -17.46, 1e-9);
    work.put("change_jumper", R"("jumper":"J2","drill":1,"size":2.4)");
    EXPECT_EQ(number(work.jumpers()[1], "drill"), 1);
    EXPECT_EQ(number(work.jumpers()[1], "size"), 2.4);
    EXPECT_NE(work.on("change_jumper", R"("jumper":"J2","drill":2.4)"), "ok");
    EXPECT_NE(work.on("add_jumper", R"("net":"net-6","x":15,"y":-22,"steps":21)"), "ok");
    work.put("delete_board_items", R"("items":["J1"])");
    ASSERT_EQ(work.jumpers().size(), 1U);
    EXPECT_EQ(text(work.jumpers()[0], "id"), "J2");
}

// trace: R-ELEC-018.C5
TEST(jumper, is_there_when_the_project_is_opened_again) {
    Cut work;
    work.jump();
    work.put("add_jumper", R"("net":"net-6","x":15,"y":-20)");
    work.put("change_jumper", R"("jumper":"J2","part":"resistor")");
    auto read = core::open_bytes(core::pack(work.model(), nullptr), "board.hackcad");
    ASSERT_TRUE(std::holds_alternative<core::Project>(read));
    const auto &opened = *std::get<core::Project>(read).model.layouts.front();
    ASSERT_EQ(opened.board.jumpers.size(), 2U);
    EXPECT_EQ(core::pack(std::get<core::Project>(read).model, nullptr), core::pack(work.model(), nullptr));
    EXPECT_TRUE(opened.board.jumpers.at(1).resistor);
}

// trace: R-ELEC-020.C7
TEST(jumper, is_not_for_a_board_from_kicad) {
    Cut work;
    work.jump();
    const auto linked = work.with([](core::electronics::Layout &layout) { layout.board.link = std::make_shared<const core::electronics::Linked>(); });
    const auto asked = [&](const std::string &name, const std::string &args) {
        for (const auto &[known, read] : core::apart_views())
            if (known == name)
                return text(read(linked, *json::parse(args), {}), "problem");
        return std::string("no view");
    };
    EXPECT_NE(asked("jumper_plan", R"({"layout":"layout-1","from":"U1.5V","to":"LDR1.1"})").find("linked_read_only"), std::string::npos);
    EXPECT_NE(asked("jumper_trace", R"({"layout":"layout-1","jumper":"J1"})").find("linked_read_only"), std::string::npos);
    for (const auto &command : core::electronics::jumper_commands()) {
        const auto outcome = command.apply(linked, *json::parse(R"({"layout":"layout-1","net":"net-1","jumper":"J1","x":0,"y":0})"));
        ASSERT_TRUE(std::holds_alternative<core::Refusal>(outcome)) << command.name;
        EXPECT_NE(std::get<core::Refusal>(outcome).reason.find("linked_read_only"), std::string::npos) << command.name;
    }
}
