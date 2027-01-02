// Show as breadboard (R-ELEC-045): what HackCAD makes of a circuit is walked over hole by hole.
#include "core/electronics/breadboard_maker.h"
#include "core/electronics/legs.h"
#include "core/electronics/wiring.h"

#include <cmath>

#include "breadboard_circuits.h"
#include "breadboard_walk.h"
#include "proto_work.h"

namespace {

using breadboard_circuits::at_random;
using breadboard_circuits::model_of;
using breadboard_circuits::net;
using breadboard_circuits::part_of;
using core::electronics::MadeBreadboard;
using core::electronics::make_breadboard;
using core::electronics::Netlist;
using core::electronics::Placement;
using core::electronics::Wire;
using commands::make;
using json::Value;

struct Breadboard : proto_work::Proto {
    Value plan() const {
        for (const auto &one : core::electronics::breadboard_apart_views())
            if (std::string_view(one.name) == "breadboard_plan") {
                auto result = one.read(model(), *json::parse("{}"), {});
                EXPECT_EQ(schema::check(result, *schema::definition("view:breadboard_plan")).value_or(""), "") << json::write(result);
                return result;
            }
        throw std::runtime_error("no view");
    }
    std::string show(const std::string &args = "") { return run(make("show_as_breadboard", "{" + args + "}")); }
};

// Every part goes into the same holes when it is put there by hand, flat wires pass no leg and no body, and only wires between boards
// are flexible unless `flexible` says otherwise.
void expect_buildable(const core::Model &model, const MadeBreadboard &made) {
    const auto holes = core::electronics::holes_of(made.layout);
    std::set<std::string> taken;
    for (const auto &placement : made.layout.placements)
        for (const auto &[pin, hole] : placement.holes)
            taken.insert(hole);
    for (const auto &wire : made.layout.wires)
        taken.insert({wire.from, wire.to});
    std::size_t flexible = 0;
    for (const auto &wire : made.layout.wires) {
        const bool apart = core::electronics::board_of(wire.from) != core::electronics::board_of(wire.to);
        EXPECT_TRUE(!apart || wire.style == "flexible") << wire.from << " " << wire.to;
        if (wire.style == "flexible") {
            flexible += apart ? 0 : 1;
            continue;
        }
        std::vector<std::string> way{wire.from};
        way.insert(way.end(), wire.bends.begin(), wire.bends.end());
        way.push_back(wire.to);
        for (std::size_t at = 0; at + 1 < way.size(); ++at) {
            const auto *from = holes.named(way[at]), *to = holes.named(way[at + 1]);
            ASSERT_TRUE(from && to) << way[at] << " " << way[at + 1];
            const double x = to->at.x - from->at.x, y = to->at.y - from->at.y, length = std::hypot(x, y);
            for (const auto &name : taken) {
                if (name == way[at] || name == way[at + 1])
                    continue;
                const auto *hole = holes.named(name);
                const double along = ((hole->at.x - from->at.x) * x + (hole->at.y - from->at.y) * y) / length;
                const double off = std::abs((hole->at.x - from->at.x) * y - (hole->at.y - from->at.y) * x) / length;
                EXPECT_FALSE(along > 0 && along < length && off < 0.6) << "the wire " << wire.from << " to " << wire.to << " passes over " << name;
            }
        }
    }
    EXPECT_EQ(flexible, made.flexible);
    for (const auto &placement : made.layout.placements) {
        auto rest = made.layout;
        std::erase_if(rest.placements, [&](const Placement &one) { return one.part == placement.part; });
        core::electronics::Aim aim{.middle = {}, .hole = placement.holes.front().second, .to_hole = {}, .rotation = placement.rotation};
        if (core::electronics::span_of(model, holes, placement))
            aim.to_hole = placement.holes.back().second;
        const auto again = core::electronics::fit(model, rest, placement.part, aim);
        ASSERT_TRUE(again);
        EXPECT_EQ(again->reason, "") << again->text;
        EXPECT_EQ(again->placement.holes, placement.holes);
    }
}

MadeBreadboard made_of(Netlist netlist) {
    const auto model = model_of(std::move(netlist));
    auto made = make_breadboard(model, {});
    EXPECT_EQ(made.problem, "");
    EXPECT_EQ(made.layout.placements.size() + made.left_out.size(), model.netlist->parts.size());
    breadboard_walk::expect_right(*model.netlist, made.layout, made.unmade);
    expect_buildable(model, made);
    return made;
}

} // namespace

// R-ELEC-045 TC-1
TEST(ShowAsBreadboard, the_night_light_stands_on_a_half_breadboard_and_nothing_else_changes) {
    Breadboard work;
    work.circuit();
    EXPECT_EQ(work.run(make("add_layout", R"({"type":"milled","width":60,"height":40})")), "ok");
    const auto board = json::write(core::electronics::to_json(work.layout())), netlist = json::write(core::electronics::to_json(*work.model().netlist)), before = work.file();
    const auto plan = work.plan();
    EXPECT_EQ(proto_work::text(plan, "name"), "Half breadboard");
    EXPECT_EQ(proto_work::number(plan, "placed"), 6);
    ASSERT_EQ(work.show(), "ok");
    ASSERT_EQ(work.model().layouts.size(), 2U);
    const auto &layout = work.layout(1);
    EXPECT_EQ(layout.type, "breadboard-half");
    EXPECT_EQ(layout.placements.size(), 6U);
    EXPECT_EQ(breadboard_walk::expect_right(*work.model().netlist, layout), 30U + 10U);
    expect_buildable(work.model(), make_breadboard(work.model(), {}));
    EXPECT_EQ(layout.rails.at("+"), "net-1");
    EXPECT_EQ(layout.rails.at("-"), "net-6");
    const auto nano = std::ranges::find(layout.placements, "U1", &Placement::part);
    std::set<bool> halves;
    for (const auto &[pin, hole] : nano->holes)
        halves.insert(hole.front() <= 'e');
    EXPECT_EQ(halves.size(), 2U);
    const auto wiring = core::electronics::wiring_of(work.model().netlist.get(), layout);
    EXPECT_TRUE(wiring.extras.empty());
    EXPECT_TRUE(std::ranges::all_of(wiring.connections, &core::electronics::Connection::made));
    EXPECT_EQ(json::write(core::electronics::to_json(work.layout())), board);
    EXPECT_EQ(json::write(core::electronics::to_json(*work.model().netlist)), netlist);
    const auto after = work.file();
    EXPECT_TRUE(work.document.undo());
    EXPECT_EQ(work.file(), before);
    EXPECT_TRUE(work.document.redo());
    EXPECT_EQ(work.file(), after);
}

// R-ELEC-045 TC-1
TEST(ShowAsBreadboard, two_controllers_take_a_full_breadboard_or_more) {
    Netlist netlist;
    netlist.parts = {part_of("arduino-nano", "U1"), part_of("arduino-nano", "U2")};
    std::vector<std::string> ground{"U1.GND1", "U2.GND1"};
    for (int at = 1; at <= 12; ++at) {
        const auto name = "R" + std::to_string(at);
        netlist.parts.push_back(part_of("resistor", name));
        net(netlist, "", "signal", {"U" + std::to_string(1 + (at % 2)) + ".D" + std::to_string(2 + (at / 2)), name + ".1"});
        ground.push_back(name + ".2");
    }
    net(netlist, "5V", "supply", {"U1.5V", "U2.5V"});
    net(netlist, "GND", "ground", ground);
    const auto made = made_of(std::move(netlist));
    EXPECT_EQ(made.layout.type, "breadboard-full");
    EXPECT_EQ(made.unmade, 0U);
    EXPECT_EQ(made.left_out.size(), 0U);
}

// R-ELEC-045 TC-2
TEST(ShowAsBreadboard, a_part_without_legs_is_named_with_the_reason) {
    Breadboard work;
    work.circuit();
    auto model = work.model();
    auto netlist = *model.netlist;
    for (const auto &[library, name] : {std::pair("usb-c-power", "J1"), std::pair("raspberry-pi-zero-2-w", "U2"), std::pair("esp32-devkitc-v4", "U3")})
        netlist.parts.push_back(part_of(library, name));
    netlist.nets.front().pins.push_back("J1." + netlist.parts.at(6).pins.front().number);
    netlist.nets.front().pins.push_back("U3.3V3");
    const auto made = made_of(netlist);
    std::map<std::string, std::string> reasons;
    for (const auto &one : made.left_out) {
        reasons[one.part] = one.reason;
        EXPECT_TRUE(one.text.starts_with(one.part + " ")) << one.text;
    }
    EXPECT_EQ(reasons["J1"], "surface");
    EXPECT_EQ(reasons["U2"], "too_close");
    EXPECT_EQ(made.layout.placements.size() + made.left_out.size(), 9U);
    EXPECT_EQ(made.unmade, 0U);
}

// R-ELEC-045 C6
TEST(ShowAsBreadboard, a_breadboard_that_is_there_is_kept_until_it_is_drawn_again) {
    Breadboard work;
    work.circuit();
    work.good(make("show_as_breadboard", "{}"));
    const auto first = json::write(core::electronics::to_json(work.layout()));
    work.put("R1", R"("hole":"b25","to_hole":"b29")");
    const auto moved = work.file();
    EXPECT_TRUE(work.show().find("breadboard_exists") != std::string::npos);
    EXPECT_EQ(work.file(), moved);
    EXPECT_EQ(proto_work::text(work.plan(), "existing"), "layout-1");
    work.good(make("show_as_breadboard", R"({"layout":"layout-1"})"));
    EXPECT_EQ(json::write(core::electronics::to_json(work.layout())), first);
    EXPECT_EQ(work.model().layouts.size(), 1U);
    EXPECT_TRUE(work.document.undo());
    EXPECT_EQ(work.file(), moved);
    EXPECT_NE(work.show(R"("layout":"layout-9")"), "ok");
}

// R-ELEC-045 C1 to C4
TEST(ShowAsBreadboard, circuits_at_random_are_wired_as_their_netlists_say) {
    std::set<std::string> names, reasons;
    std::size_t flexible = 0, unmade = 0;
    for (std::uint64_t seed = 1; seed <= 60; ++seed) {
        SCOPED_TRACE(seed);
        const auto made = made_of(at_random(seed, 3 + (seed % 23)));
        names.insert(core::electronics::layout_name(made.layout));
        flexible += made.flexible;
        unmade += made.unmade;
        for (const auto &one : made.left_out)
            reasons.insert(one.reason);
    }
    EXPECT_EQ(reasons, std::set<std::string>{"off_grid"}); // the battery plugs with 2 mm between their legs
    EXPECT_GE(names.size(), 2U);
    EXPECT_EQ(unmade, 0U);
    RecordProperty("flexible", int(flexible));
}

// R-ELEC-045 C2
TEST(ShowAsBreadboard, a_large_circuit_takes_several_boards_joined_by_flexible_wires) {
    const auto made = made_of(at_random(7, 70));
    EXPECT_GE(made.layout.boards, 2);
    EXPECT_TRUE(std::ranges::any_of(made.layout.wires, [](const Wire &wire) { return wire.style == "flexible"; }));
    const auto back = core::electronics::layout_of(core::electronics::to_json(made.layout));
    ASSERT_TRUE(std::holds_alternative<core::electronics::Layout>(back)) << std::get<core::Refusal>(back).reason;
    EXPECT_EQ(json::write(core::electronics::to_json(std::get<core::electronics::Layout>(back))), json::write(core::electronics::to_json(made.layout)));
}

// R-ELEC-045 C4
TEST(ShowAsBreadboard, what_finds_no_room_on_four_boards_is_named) {
    const auto made = made_of(at_random(3, 260));
    EXPECT_EQ(made.layout.boards, 4);
    EXPECT_TRUE(std::ranges::any_of(made.left_out, [](const auto &one) { return one.reason == "no_room"; }));
    EXPECT_TRUE(std::ranges::all_of(made.left_out, [](const auto &one) { return one.reason == "no_room" || one.reason == "off_grid"; }));
}

// The same circuit gives the same breadboard on every computer.
TEST(ShowAsBreadboard, the_layout_is_the_same_everywhere) {
    std::uint64_t sum = 1469598103934665603ULL;
    for (std::uint64_t seed = 1; seed <= 12; ++seed)
        for (const char sign : json::write(core::electronics::to_json(make_breadboard(model_of(at_random(seed, 4 + seed)), {}).layout)))
            sum = (sum ^ std::uint64_t(static_cast<unsigned char>(sign))) * 1099511628211ULL;
    EXPECT_EQ(sum, 557923609019035617ULL);
}

TEST(ShowAsBreadboard, it_stops_when_nobody_waits) {
    std::size_t asked = 0;
    const auto made = make_breadboard(model_of(at_random(5, 200)), [&] { return ++asked > 20; });
    EXPECT_EQ(made.problem, "stopped");
}

TEST(ShowAsBreadboard, a_circuit_without_parts_says_so) {
    EXPECT_EQ(make_breadboard(core::Model{}, {}).problem, "The circuit has no parts yet.");
    Netlist netlist;
    netlist.parts = {part_of("usb-c-power", "J1")};
    const auto made = make_breadboard(model_of(netlist), {});
    EXPECT_EQ(made.problem, "No part of this circuit can stand on a breadboard.");
    EXPECT_EQ(made.left_out.size(), 1U);
}
