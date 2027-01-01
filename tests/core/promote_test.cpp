// A breadboard made into a milled board or a perfboard of the same circuit: its connections, the names of its rails, the places of the
// parts and the boards that are too small (R-ELEC-017).
#include "core/commands.h"
#include "core/electronics/board.h"
#include "core/electronics/boards.h"
#include "core/electronics/holes.h"
#include "core/electronics/layout.h"
#include "core/electronics/legs.h"
#include "core/electronics/netlist.h"
#include "core/electronics/placed.h"
#include "core/electronics/wiring.h"
#include "core/files.h"
#include "core/json.h"
#include "core/model.h"
#include "core/refusal.h"
#include "core/schema.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "night_light.h"
#include "proto_work.h"

namespace {

using core::Model;
using core::electronics::Layout;
using core::electronics::Net;
using core::electronics::Netlist;
using core::electronics::PITCH;
using json::Value;
using proto_work::list;
using proto_work::text;

Model opened(const Value &document) {
    auto made = core::from_json(document);
    if (const auto *refused = std::get_if<core::Refusal>(&made))
        ADD_FAILURE() << refused->reason;
    return std::get<Model>(made);
}

/** The night light on a half breadboard; its first `parts` and nets of the circuit, all unless told otherwise. */
Model night_light_wired() {
    proto_work::Proto work;
    work.add("breadboard-half");
    work.circuit();
    return opened(night_light::wired(work.model()));
}

Value arguments(const std::string &more) { return *json::parse(R"({"layout":"layout-1",)" + more + "}"); }

/** What `promote_board` makes of a model, or the reason why not. */
std::variant<Model, std::string> promoted(const Model &model, const std::string &more) {
    const auto args = arguments(more);
    EXPECT_EQ(schema::check({json::Object{{"type", {"promote_board"}}, {"args", args}}}, *schema::definition("command:promote_board")).value_or(""), "");
    auto made = core::electronics::promote_commands().front().apply(model, args);
    if (const auto *refused = std::get_if<core::Refusal>(&made))
        return refused->reason;
    return opened(core::to_json(std::get<core::Applied>(made).model)); // what comes of it can be saved and opened
}

Model made(const Model &model, const std::string &more) {
    auto result = promoted(model, more);
    if (const auto *why = std::get_if<std::string>(&result))
        throw std::runtime_error(*why);
    return std::get<Model>(std::move(result));
}

std::string why_not(const Model &model, const std::string &more) {
    const auto result = promoted(model, more);
    const auto *why = std::get_if<std::string>(&result);
    return why ? *why : "promoted";
}

Value plan(const Model &model, const std::string &more) {
    const auto args = arguments(more);
    EXPECT_EQ(schema::check(args, *schema::definition("query:promote_plan")).value_or(""), "");
    auto result = core::electronics::promote_apart_views().front().read(model, args, {});
    EXPECT_EQ(schema::check(result, *schema::definition("view:promote_plan")).value_or(""), "");
    return result;
}

std::vector<std::string> strings(const Value &value, const char *name) {
    std::vector<std::string> result;
    for (const auto &one : list(value, name))
        result.push_back(*one.as<std::string>());
    return result;
}

/** The model with another netlist. */
template <typename Change> Model with_netlist(Model model, Change change) {
    auto netlist = *model.netlist;
    change(netlist);
    model.netlist = std::make_shared<const Netlist>(std::move(netlist));
    return model;
}
template <typename Change> Model with_breadboard(Model model, Change change) {
    auto layout = *model.layouts.front();
    change(layout);
    model.layouts.front() = std::make_shared<const Layout>(std::move(layout));
    return model;
}

core::electronics::Wire red_wire(const std::string &from, const std::string &to) { return {.from = from, .to = to, .bends = {}, .style = "flat", .colour = "red", .net = {}}; }

std::string on_net(const Model &model, const std::string &pin) {
    const auto *net = core::electronics::net_of(*model.netlist, pin);
    return net ? net->name : "none";
}

/** The parts of a board from left to right, by the places of their outlines' middles. */
std::vector<std::string> in_order(std::vector<std::pair<double, std::string>> places) {
    std::ranges::sort(places);
    std::vector<std::string> result;
    for (auto &[x, part] : places)
        result.push_back(std::move(part));
    return result;
}

const std::string BLANK = R"("type":"milled","width":70,"height":50,"copper":1)";

// [R-ELEC-017 TC-1] The night light on a blank of 70 × 50 mm: the same six parts from left to right, 2 mm inside the edge, ten open
// connections and no copper; the breadboard stays as it was.
TEST(promote, puts_the_night_light_on_a_blank) {
    const auto before = night_light_wired();
    const auto after = made(before, BLANK);
    ASSERT_EQ(after.layouts.size(), 2);
    EXPECT_EQ(json::write(core::electronics::to_json(*after.layouts.front())), json::write(core::electronics::to_json(*before.layouts.front())));
    const auto &board = *after.layouts.back();
    EXPECT_EQ(board.type, "milled");
    EXPECT_EQ(board.netlist, before.layouts.front()->netlist);
    EXPECT_TRUE(board.board.traces.empty() && board.board.vias.empty() && board.board.jumpers.empty());

    const auto parts = core::electronics::placed_parts(after, board);
    ASSERT_EQ(parts.size(), 6);
    for (const auto &part : parts)
        for (const auto &corner : part.outline) {
            EXPECT_LE(std::abs(corner.x), 33 + 1e-6) << part.part;
            EXPECT_LE(std::abs(corner.y), 23 + 1e-6) << part.part;
        }
    std::vector<std::pair<double, std::string>> there, here;
    const auto holes = core::electronics::holes_of(*before.layouts.front());
    for (const auto &one : before.layouts.front()->placements)
        there.emplace_back(core::electronics::with_spot(before, holes, one).spot->at.x, one.part);
    for (const auto &part : parts)
        here.emplace_back(part.spot.at.x, part.part);
    EXPECT_EQ(in_order(here), in_order(there));

    const auto nano = std::ranges::find(parts, "U1", &core::electronics::PlacedPart::part);
    EXPECT_EQ(nano->pads.size(), 30);
    for (const auto &pad : nano->pads)
        EXPECT_NEAR(pad.hole->radius, 0.5, 1e-9) << pad.pin; // of the sockets
    EXPECT_EQ(core::electronics::connections(*after.netlist), 10);
    EXPECT_EQ(on_net(after, "U1.5V"), "5V");
    EXPECT_EQ(on_net(after, "U1.GND1"), "GND");
}

// [R-ELEC-017 TC-1] A wire on the breadboard, and two legs in one column, whose connection the circuit does not have: both are in it afterwards.
TEST(promote, takes_connections_of_the_breadboard_into_the_circuit) {
    const auto before = with_netlist(night_light_wired(), [](Netlist &netlist) {
        std::erase_if(netlist.nets, [](const Net &net) { return net.name == "D9" || net.name == "LED_A"; });
    });
    ASSERT_EQ(core::electronics::net_of(*before.netlist, "U1.D9"), nullptr);
    const auto after = made(before, BLANK);
    EXPECT_EQ(core::electronics::net_of(*after.netlist, "U1.D9"), core::electronics::net_of(*after.netlist, "R1.1"));
    EXPECT_NE(core::electronics::net_of(*after.netlist, "U1.D9"), nullptr);
    EXPECT_EQ(core::electronics::net_of(*after.netlist, "R1.2"), core::electronics::net_of(*after.netlist, "D1.1"));
    EXPECT_NE(core::electronics::net_of(*after.netlist, "R1.2"), nullptr);
    EXPECT_EQ(core::electronics::connections(*after.netlist), 10);
}

// [R-ELEC-017 C2] A board that joins two nets with names is not promoted without a word; an open connection is counted.
TEST(promote, names_what_the_breadboard_does_not_agree_with) {
    const auto crossed = with_breadboard(night_light_wired(), [](Layout &layout) { layout.wires.push_back(red_wire("b2", "b6")); });
    EXPECT_TRUE(why_not(crossed, BLANK).starts_with("net_name_conflict")) << why_not(crossed, BLANK);
    EXPECT_EQ(crossed.layouts.size(), 1);

    EXPECT_EQ(*plan(night_light_wired(), BLANK).member("unwired")->as<double>(), 0);
    const auto open = with_breadboard(night_light_wired(), [](Layout &layout) { layout.wires.erase(layout.wires.begin(), layout.wires.begin() + 2); });
    EXPECT_EQ(*plan(open, BLANK).member("unwired")->as<double>(), 2);
    EXPECT_EQ(core::electronics::connections(*made(open, BLANK).netlist), 10);
}

/** The night light with nets only where nothing touches a rail; 5V goes over the rail +. */
Model over_rails() {
    auto model = with_netlist(night_light_wired(), [](Netlist &netlist) {
        std::erase_if(netlist.nets, [](const Net &net) { return net.name == "5V" || net.name == "GND"; });
    });
    return with_breadboard(std::move(model), [](Layout &layout) {
        layout.rails.clear();
        for (auto &wire : layout.wires)
            wire.net.clear();
        layout.wires.front() = red_wire("i4", "+4");
        layout.wires.push_back(red_wire("a2", "+2"));
    });
}

// [R-ELEC-017 TC-2] The rails get their names from the pins on them, and the member is asked where the pins say nothing.
TEST(promote, names_the_rails) {
    const auto after = made(over_rails(), BLANK);
    for (const char *pin : {"U1.5V", "LDR1.1"})
        EXPECT_EQ(on_net(after, pin), "5V") << pin;
    for (const char *pin : {"U1.GND1", "U1.GND2", "D1.2", "S1.2", "R2.2"})
        EXPECT_EQ(on_net(after, pin), "GND") << pin;
    EXPECT_EQ(core::electronics::net_of(*after.netlist, "U1.5V")->role, "supply");
    EXPECT_EQ(core::electronics::net_of(*after.netlist, "U1.GND1")->role, "ground");

    const auto nameless = with_breadboard(over_rails(), [](Layout &layout) {
        layout.wires.front() = red_wire("a15", "+4"); // R1 and LDR1, with D9 taken off
        std::erase_if(layout.wires, [](const auto &wire) { return wire.from == "g15"; });
    });
    const auto asked = with_netlist(nameless, [](Netlist &netlist) { std::erase_if(netlist.nets, [](const Net &net) { return net.name == "D9"; }); });
    const auto why = why_not(asked, BLANK);
    EXPECT_TRUE(why.starts_with("rail_needs_name")) << why;
    EXPECT_NE(why.find("the rail +"), std::string::npos) << why;
    const auto rails = list(plan(asked, BLANK), "rails");
    ASSERT_EQ(rails.size(), 1);
    EXPECT_EQ(text(rails.front(), "rail"), "+");
    EXPECT_EQ(strings(rails.front(), "pins").size(), 2);

    const auto typed = made(asked, BLANK + R"(,"rails":{"+":"VMOT"})");
    EXPECT_EQ(on_net(typed, "R1.1"), "VMOT");
    EXPECT_EQ(on_net(typed, "LDR1.1"), "VMOT");
    EXPECT_TRUE(why_not(asked, BLANK + R"(,"rails":{"+":"D2"})").starts_with("name_taken"));
}

/** The night light and another photoresistor that is not on the breadboard. */
Model with_one_more() {
    proto_work::Proto work;
    work.add("breadboard-half");
    work.circuit();
    work.good(night_light::photoresistor()); // LDR2, on no net
    return opened(night_light::wired(work.model()));
}

std::pair<double, double> pair_of(const Value &plan, const char *name) {
    const auto both = list(plan, name);
    return {*both.at(0).as<double>(), *both.at(1).as<double>()};
}

// [R-ELEC-017 TC-3] A blank that is too small is refused with the size that is needed, which then works; a part that is not on the
// breadboard goes beside the others and is named.
TEST(promote, says_how_large_a_board_must_be) {
    const auto model = with_one_more();
    const auto low_size = R"("type":"milled","width":30,"height":20)";
    const auto answer = plan(model, low_size);
    const auto [width, height] = pair_of(answer, "least");
    EXPECT_GE(std::max(width, height), 43);
    EXPECT_EQ(text(answer, "problem"), "board_too_small: These parts need at least " + std::to_string(int(width)) + " × " + std::to_string(int(height)) + " mm. Pick a larger blank.");
    EXPECT_EQ(why_not(model, low_size), text(answer, "problem"));
    EXPECT_EQ(strings(answer, "beside"), std::vector<std::string>{"LDR2"});
    made(model, R"("type":"milled","width":)" + std::to_string(int(width)) + R"(,"height":)" + std::to_string(int(height)));

    const auto after = made(model, R"("type":"milled")"); // as large as the parts need
    const auto parts = core::electronics::placed_parts(after, *after.layouts.back());
    ASSERT_EQ(parts.size(), 7);
    const auto more = std::ranges::find(parts, "LDR2", &core::electronics::PlacedPart::part);
    for (const auto &part : parts)
        if (part.part != "LDR2") {
            EXPECT_FALSE(core::electronics::overlap(part.outline, more->outline)) << part.part;
        }
}

// [R-ELEC-017 C4] The side of the parts, two copper sides and the bit are those that were asked for; a mirrored board keeps the order.
TEST(promote, takes_the_settings) {
    const auto after = made(night_light_wired(), R"("type":"milled","copper":2,"side":"bottom","bit":{"kind":"v","angle":30,"tip":0.1,"depth":0.1})");
    const auto &board = *after.layouts.back();
    EXPECT_EQ(board.board.copper, 2);
    EXPECT_TRUE(board.board.bit.has_value());
    for (const auto &placement : board.placements)
        EXPECT_FALSE(placement.spot->top) << placement.part;
    const auto rules = *plan(night_light_wired(), BLANK + R"(,"bit":{"kind":"v","angle":30,"tip":0.1,"depth":0.1})").member("rules");
    EXPECT_NEAR(*rules.member("width")->as<double>(), 0.6, 1e-9);
    EXPECT_NEAR(*rules.member("clearance")->as<double>(), 0.4, 1e-9);

    const auto whole = pair_of(plan(night_light_wired(), R"("type":"milled")"), "size"), least = pair_of(plan(night_light_wired(), R"("type":"milled","priority":"size")"), "size");
    EXPECT_LE(least.first * least.second, whole.first * whole.second);
}

// [R-ELEC-017 TC-3] On a perfboard every pin is on a hole, as far from the others as on the breadboard, and nothing is connected.
TEST(promote, makes_a_perfboard) {
    const auto before = with_one_more();
    const auto after = made(before, R"("type":"perfboard")");
    const auto &board = *after.layouts.back();
    EXPECT_EQ(board.type, "perfboard");
    EXPECT_TRUE(board.wires.empty());
    ASSERT_EQ(board.placements.size(), 7);
    const auto wiring = core::electronics::wiring_of(after.netlist.get(), board);
    EXPECT_EQ(wiring.connections.size(), 10);
    EXPECT_TRUE(std::ranges::none_of(wiring.connections, &core::electronics::Connection::made));

    const auto there = core::electronics::holes_of(*before.layouts.front()), here = core::electronics::holes_of(board);
    std::map<std::string, std::pair<double, double>> off; // from the hole on the breadboard to that on the perfboard
    for (const auto &old : before.layouts.front()->placements) {
        const auto now = std::ranges::find(board.placements, old.part, &core::electronics::Placement::part);
        for (const auto &[pin, hole] : old.holes) {
            const auto leg = std::ranges::find(now->holes, pin, &std::pair<std::string, std::string>::first);
            ASSERT_NE(leg, now->holes.end()) << old.part << "." << pin;
            const auto from = there.named(hole)->at, to = here.named(leg->second)->at;
            off[old.part + "." + pin] = {to.x - from.x, to.y - from.y};
        }
    }
    for (const auto &[pin, way] : off) {
        EXPECT_NEAR(way.first, off.begin()->second.first, 1e-6) << pin;
        EXPECT_NEAR(way.second, off.begin()->second.second, 1e-6) << pin;
    }
    const auto [columns, rows] = pair_of(plan(before, R"("type":"perfboard","columns":5,"rows":5)"), "least");
    EXPECT_EQ(why_not(before, R"("type":"perfboard","columns":5,"rows":5)"),
              "board_too_small: These parts need at least " + std::to_string(int(columns)) + " × " + std::to_string(int(rows)) + " holes. Pick a larger board.");
    EXPECT_EQ(board.columns, int(columns));
}

} // namespace
